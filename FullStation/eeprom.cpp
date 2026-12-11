/*
 * ======================================================================================================================
 *  eeprom.cpp - EEPROM Functions
 * ======================================================================================================================
 */
#include <Adafruit_EEPROM_I2C.h>
#include <RTClib.h>

#include "include/qc.h"
#include "include/nvcf.h"
#include "include/main.h"
#include "include/output.h"
#include "include/sdcard.h"
#include "include/obs.h"         // MAX_OBS_SIZE, the longest N2S line
#include "include/sensor_rgop.h"
#include "include/time.h"
#include "include/eeprom.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
EEPROM_NVM eeprom;
uint8_t *eeprom_ptr;

int  eeprom_address = 0;
bool eeprom_valid = false;
bool eeprom_exists = false;

Adafruit_EEPROM_I2C eeprom_i2c;

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/* 
 *=======================================================================================================================
 * EEPROM_ChecksumCompute()
 *=======================================================================================================================
 */
unsigned long EEPROM_ChecksumCompute() {
  unsigned long checksum=0;

  checksum += (unsigned long) eeprom.rgt1;
  checksum += (unsigned long) eeprom.rgp1;
  checksum += (unsigned long) eeprom.rgt2;
  checksum += (unsigned long) eeprom.rgp2;
  checksum += (unsigned long) eeprom.rgts;
  checksum += (unsigned long) eeprom.n2sfp;
  return (checksum);
}

/* 
 *=======================================================================================================================
 * EEPROM_ChecksumUpdate()
 *=======================================================================================================================
 */
void EEPROM_ChecksumUpdate() {
  eeprom.checksum = EEPROM_ChecksumCompute();
}

/* 
 *=======================================================================================================================
 * EEPROM_Valid()
 *=======================================================================================================================
 */
bool EEPROM_Valid() {
  unsigned long checksum = EEPROM_ChecksumCompute();

  if (checksum == eeprom.checksum) {
    if ((eeprom.rgts == 0) ||   // Never valid: every write sets rgts to a real time. Catches an all-zero record.
        !isfinite(eeprom.rgt1) || (eeprom.rgt1 < 0.0) ||
        !isfinite(eeprom.rgp1) || (eeprom.rgp1 < 0.0) ||
        !isfinite(eeprom.rgt2) || (eeprom.rgt2 < 0.0) ||
        !isfinite(eeprom.rgp2) || (eeprom.rgp2 < 0.0) ||
        (eeprom.n2sfp > (SD_n2s_max_filesz + MAX_OBS_SIZE + 1) )) {  // File can pass max by one line:
                                                                     // MAX_OBS_SIZE-1 chars + CR LF (sdcard.cpp:257)
      return (false);    
    }
    else {
      return (true);
    }
  }
  else {
    return (false);
  }
}


/* 
 *=======================================================================================================================
 * EEPROM_ClearRainTotals() - Clear rain totals only. N2S file position (n2sfp) is kept.
 *                            Requires system clock to be valid
 *=======================================================================================================================
 */
void EEPROM_ClearRainTotals(uint32_t current_time) {
  if (!eeprom_exists) {
    return;
  }
  // The whole record is written, n2sfp included. If the record has not been read from the chip
  // (clock not yet valid, or EEPROM read error) the in-memory copy is all zero and writing it
  // would erase the N2S file position. Rain totals are cleared once a good read is made.
  if (!eeprom_valid) {
    Output("EEPROM RT CLR SKIP:NOT VALID");
    return;
  }
  eeprom.rgt1 = 0.0;
  eeprom.rgp1 = 0.0;
  eeprom.rgt2 = 0.0;
  eeprom.rgp2 = 0.0;
  eeprom.rgts = current_time;
  EEPROM_ChecksumUpdate();
  eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
}

/*
 *=======================================================================================================================
 * EEPROM_Reset() - Reset all EEPROM fields to default values. Rain totals cleared and N2S file position set to 0.
 *                  Requires system clock to be valid
 *=======================================================================================================================
 */
void EEPROM_Reset(uint32_t current_time) {
  if (!eeprom_exists) {
    return;
  }
  eeprom.rgt1  = 0.0;
  eeprom.rgp1  = 0.0;
  eeprom.rgt2  = 0.0;
  eeprom.rgp2  = 0.0;
  eeprom.rgts  = current_time;
  eeprom.n2sfp = 0;
  EEPROM_ChecksumUpdate();
  eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
}

/*
 *=======================================================================================================================
 * EEPROM_LastRollover() - Most recent rollover time that has passed (today's, or yesterday's if today's is still ahead).
 *   Using this instead of today's rollover catches a rollover missed because loop() was blocked across 00:00 UTC.
 *=======================================================================================================================
 */
static uint32_t EEPROM_LastRollover(uint32_t current_time) {
  uint32_t seconds_at_0000     = current_time - (current_time % 86400);
  uint32_t seconds_at_rollover = seconds_at_0000 + (scv.rtro_hour * 3600) + (scv.rtro_minute * 60);
  if (current_time > seconds_at_rollover) {
    return (seconds_at_rollover);           // Today's rollover has passed
  }
  return (seconds_at_rollover - 86400);     // Not yet today, so the last one was yesterday's
}

/*
 *=======================================================================================================================
 * EEPROM_TimeToRollOver() -
 * 
 * Note: When we see it is time in the main loop() to rollover, we call Do_OBS(). Which calls raingauge_obs_do().
 *       That then calls EEPROM_UpdateRainTotals(rg1, rg2) which will rotate the for a new day
 *=======================================================================================================================
 */
bool EEPROM_TimeToRollOver() {
  if (!scv.aqs && RainEnabled() && eeprom_valid) {
    uint32_t current_time        = rtc_unixtime();

    // Don't signal a rollover from a bad clock. OBS_Do() would be skipped, rgts never updated,
    // and we would be asked to rollover again every second.
    if ((now.year() < TM_VALID_YEAR_START) || (now.year() > TM_VALID_YEAR_END)) {
      return (false);
    }

    // If rgts is at or before the last rollover, today's totals belong to the prior day.
    // rgts is the time of the last rain update or the last rollover (or EEPROM init time).
    // Work with in memory copy of eeprom rain gauge time stamp
    if (eeprom.rgts <= EEPROM_LastRollover(current_time)) {
      Output ("RollOverTime");
      return (true);
    }
  }
  return (false);
}

/*
 *=======================================================================================================================
 * EEPROM_ReadRecord() - Read the rain record (block 0) into eeprom, with retries.
 *   Returns false if every read failed. The caller must not write the chip in that case:
 *   a failed read leaves eeprom unchanged (all zero at boot), and writing it back would erase
 *   good rain totals and the N2S file position.
 *=======================================================================================================================
 */
static bool EEPROM_ReadRecord() {
  for (int i=0; i<3; i++) {
    if (eeprom_i2c.read(eeprom_address, eeprom_ptr, sizeof(eeprom))) {
      return (true);
    }
    delay(10);
  }
  return (false);
}

/*
 *=======================================================================================================================
 * EEPROM_Validate() - Check status of EEPROM information and determine status
 *                       Requires system clock to be valid
 *=======================================================================================================================
 */
void EEPROM_Validate() {
  if (!eeprom_exists) {
    return;
  }

  uint32_t current_time = rtc_unixtime();
  EEPROM_NVM saved = eeprom;   // A failed read can leave a partial record in eeprom; keep the good one

  if (!EEPROM_ReadRecord()) {
    // Leave the chip alone. eeprom_valid stays false, so rain totals and N2S position are not
    // updated this boot. Data on the chip is kept and is used again after the next good boot.
    eeprom = saved;            // Put back what we had (matters when re-run with eeprom_valid true, 5.76)
    Output("EEPROM READ ERR");
    return;
  }
  eeprom_valid = true;   // Record now holds chip data (or is reset below). Set before the
                         // checks so EEPROM_ClearRainTotals() is allowed to run.

  if (!EEPROM_Valid()) {
    EEPROM_Reset(current_time);
    Output("EEPROM CLEARED:CSE"); // Checksum error
  }
  else {
    // If n2sfp is not 0 and the SD card is present but has no n2s file, reset the file offset.
    // With no SD card leave n2sfp alone, so N2S picks up where it left off when the card is back.
    if (eeprom.n2sfp && SD_exists) {
      if (!SD.exists(SD_n2s_file)) {
        eeprom.n2sfp=0;
        EEPROM_ChecksumUpdate();
        eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
      }
    }

    uint32_t seconds_today                 = current_time % 86400;
    uint32_t seconds_at_0000               = current_time - seconds_today;
    uint32_t seconds_at_rollover           = seconds_at_0000 + (scv.rtro_hour * 3600) + (scv.rtro_minute * 60);
    uint32_t seconds_yesterday_at_rollover = seconds_at_rollover - 86400;

    // RT = Rain Total, RO = Rollover, ROY = Yesterday at Rollover
    if (current_time > seconds_at_rollover) {
      // Current time is after today's rollover. Current rain period started at seconds_at_rollover.
      if (eeprom.rgts > seconds_at_rollover) {
        // RT time is in the current period - update RT time
        Output("T>RO, RT>RO - OK");
        eeprom.rgts = current_time;
        EEPROM_ChecksumUpdate();
        eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));          
      }

      else if (eeprom.rgts > seconds_yesterday_at_rollover) {
        // RT time is in the previous period - move today's totals to yesterday
        Output("T>RO, RT<=RO && RT>ROY - Move");
        eeprom.rgp1 = eeprom.rgt1;
        eeprom.rgt1 = 0.0;
        eeprom.rgp2 = eeprom.rgt2;
        eeprom.rgt2 = 0.0;
        eeprom.rgts = current_time;
        EEPROM_ChecksumUpdate();
        eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
      }
      else {
        // RT time is before yesterday at rollover - EEPROM has no valid data - clear EEPROM
        Output("T>RO, RT<=ROY - Clear");
        EEPROM_ClearRainTotals(current_time);
      }
    }
    else { 
      // Current time is before today's rollover. Current rain period started at seconds_yesterday_at_rollover.
      if (eeprom.rgts > seconds_yesterday_at_rollover) {
        // RT time is in the current period - update RT time
        Output("T<RO, RT>ROY - OK");
        eeprom.rgts = current_time;
        EEPROM_ChecksumUpdate();
        eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));          
      }
      else if (eeprom.rgts > (seconds_yesterday_at_rollover - 86400)) { 
        // RT time is in the previous period (after rollover 2 days ago) - move current total to yesterday
        Output("T<RO, RT<=ROY && RT>RO-2d - Move");  
        eeprom.rgp1 = eeprom.rgt1;
        eeprom.rgt1 = 0.0;
        eeprom.rgp2 = eeprom.rgt2;
        eeprom.rgt2 = 0.0;
        eeprom.rgts = current_time;
        EEPROM_ChecksumUpdate();
        eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
      }
      else {
        // RT time is before rollover 2 days ago - EEPROM has no valid data - clear EEPROM
        Output("T<RO, RT<=RO-2d - Clear");
        EEPROM_ClearRainTotals(current_time);
      }
    }
  }
}

/*
 *=======================================================================================================================
 * EEPROM_Validate_Check() - Validate the EEPROM rain record, then show it, act on CRT.TXT and do the AQS rain clear.
 *   Requires a valid clock: called from setup() when RTC_valid, and every loop() pass in normal operation.
 *   The first call runs at once. If the EEPROM read fails, eeprom_valid stays false and the loop() calls
 *   retry once a minute. Dump, CRT.TXT and the AQS clear wait for a good read (they would write the
 *   empty struct to the chip). Once validated, every later call returns at once.
 *=======================================================================================================================
 */
void EEPROM_Validate_Check() {
  static uint32_t ep_last_try = 0;
  static bool     ep_tried    = false;

  if (!eeprom_exists || eeprom_valid) {
    return;   // Nothing to do: no EEPROM, or already validated
  }
  if (ep_tried && ((uint32_t)(millis() - ep_last_try) < 60000)) {
    return;   // Wait a minute between retries
  }

  ep_tried    = true;
  ep_last_try = millis();
  EEPROM_Validate();
  if (eeprom_valid) {
    EEPROM_Dump();
    SD_ClearRainTotals(); // Clear if CRT.TXT exists
    if (scv.aqs) {
      // Air Quality Station, rain gauges are not used, clear the rain totals
      EEPROM_ClearRainTotals(rtc_unixtime());
    }
  }
}


/* 
 *=======================================================================================================================
 * EEPROM_UpdateRainTotals() - Add rain to today's totals, then rollover to prior day if it is time.
 *
 *   Rain is added BEFORE the rollover check. The rain passed in was counted since the last observation,
 *   which was before the rollover time. The main loop runs the rollover observation about 1s after the
 *   rollover time (EEPROM_TimeToRollOver() is checked every loop pass, not every obsi), so this rain
 *   belongs to the day that is ending.
 *
 *   Limit: tips are counted, not timestamped. If loop() is blocked across the rollover time
 *   (e.g. a LoRaWAN N2S resend), rain that fell after the rollover until the rollover observation
 *   runs is also added to the day that is ending.
 *=======================================================================================================================
 */
void EEPROM_UpdateRainTotals(float rgt1, float rgt2) {
  if (eeprom_valid) {
    bool update=false;

    uint32_t current_time  = rtc_unixtime();       // Also sets now
    uint32_t last_rollover = EEPROM_LastRollover(current_time);

    // A bad clock (DoA/DFU reboot paths can get here with RTC_valid false) must not move today's totals
    // or set rgts. Still add the rain so no tips are lost; rgts keeps its last good time.
    bool clock_ok = (now.year() >= TM_VALID_YEAR_START) && (now.year() <= TM_VALID_YEAR_END);

    // Only add valid rain to the total - added to the day that is ending if a rollover follows
    if (rgt1>0.0) {
      eeprom.rgt1 += rgt1;
      update=true;
    }
    if (rgt2>0.0) {
      eeprom.rgt2 += rgt2;
      update=true;
    }

    // If rgts is at or before the last rollover (today's or yesterday's), move today's totals to prior day.
    // rgts is tested before it is updated below, so the rollover decision is unchanged
    if (clock_ok && (eeprom.rgts <= last_rollover)) {
      eeprom.rgp1 = eeprom.rgt1;
      eeprom.rgt1 = 0;

      eeprom.rgp2 = eeprom.rgt2;
      eeprom.rgt2 = 0;
      update=true;
    }

    if (update) {
      if (clock_ok) {
        eeprom.rgts = current_time;
      }
      EEPROM_ChecksumUpdate();
      eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
      Output("EEPROM RT UPDATED");
    }
  }
}

/* 
 *=======================================================================================================================
 * EEPROM_SaveUnreportedRain() - 
 *=======================================================================================================================
 */
void EEPROM_SaveUnreportedRain() {
  if (raingauge1_interrupt_count || raingauge2_interrupt_count) {
    unsigned long rgds;     // rain gauge delta seconds, seconds since last rain gauge observation logged
    
    float rain1 = raingauge1_interrupt_count * 0.2;
    rgds = (millis()-raingauge1_interrupt_stime)/1000;  // seconds since last rain gauge observation logged
    rain1 = qc_rain(rain1, rgds);

    float rain2 = raingauge2_interrupt_count * 0.2;
    rgds = (millis()-raingauge2_interrupt_stime)/1000;  // seconds since last rain gauge observation logged
    rain2 = qc_rain(rain2, rgds);
    
    EEPROM_UpdateRainTotals(rain1, rain2);
  }
}

/* 
 *=======================================================================================================================
 * EEPROM_Update() - Write the in memory eeprom structure (n2sfp file position) to the EEPROM.
 *                   Do not change rgts here. rgts is only set when the rain totals change, it is used to
 *                   determine when the rain totals rollover to a new day.
 *=======================================================================================================================
 */
void EEPROM_Update() {
  if (eeprom_valid) {
    // eeprom.rgts = rtc_unixtime(); // removed rjb
    EEPROM_ChecksumUpdate();
    eeprom_i2c.write(eeprom_address, eeprom_ptr, sizeof(eeprom));
    Output("EEPROM UPDATED");
  }
}

/* 
 *=======================================================================================================================
 * EEPROM_Dump() - 
 *=======================================================================================================================
 */
void EEPROM_Dump() {
  EEPROM_NVM e;   // Local copy, a failed or noisy read here must not change the working copy

  if (!eeprom_exists) {
    return;
  }

  if (!eeprom_i2c.read(eeprom_address, (uint8_t *) &e, sizeof(e))) {
    Output("EEPROM DUMP READ ERR");
    return;
  }

  // Same sum as EEPROM_ChecksumCompute(), which only works on the global eeprom
  unsigned long checksum = (unsigned long) e.rgt1 + (unsigned long) e.rgp1 +
                           (unsigned long) e.rgt2 + (unsigned long) e.rgp2 +
                           (unsigned long) e.rgts + (unsigned long) e.n2sfp;

  Output("EEPROM DUMP");

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " RT1:%.2f", e.rgt1);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " RP1:%.2f", e.rgp1);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " RT2:%.2f", e.rgt2);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " RP2:%.2f", e.rgp2);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " RGTS:%lu", e.rgts);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " N2SFP:%lu", e.n2sfp);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " CS:%lu", e.checksum);
  Output (Buffer32Bytes);

  snprintf (Buffer32Bytes, sizeof(Buffer32Bytes), " CSC:%lu", checksum);
  Output (Buffer32Bytes);
}

/*
 *=======================================================================================================================
 * EEPROM_LW_FcntRead() - Read the saved ABP uplink frame counter.
 *   Returns false if there is no EEPROM, the record was never written, the checksum is bad, or the record
 *   belongs to a different device address (new ABP keys = new device on the network server, start at 0).
 *=======================================================================================================================
 */
bool EEPROM_LW_FcntRead(uint32_t devaddr, uint32_t *seqno) {
  EEPROM_LWFC fc;

  if (!eeprom_exists) {
    return (false);
  }
  if (!eeprom_i2c.read(EEPROM_LWFC_ADDR, (uint8_t *) &fc, sizeof(fc))) {
    return (false);
  }
  if ((fc.magic != EEPROM_LWFC_MAGIC) ||
      (fc.checksum != (fc.magic + fc.devaddr + fc.seqnoUp)) ||
      (fc.devaddr != devaddr)) {
    return (false);
  }
  *seqno = fc.seqnoUp;
  return (true);
}

/*
 *=======================================================================================================================
 * EEPROM_LW_FcntSave() - Save the ABP uplink frame counter.
 *=======================================================================================================================
 */
void EEPROM_LW_FcntSave(uint32_t devaddr, uint32_t seqno) {
  EEPROM_LWFC fc;

  if (!eeprom_exists) {
    return;
  }
  fc.magic    = EEPROM_LWFC_MAGIC;
  fc.devaddr  = devaddr;
  fc.seqnoUp  = seqno;
  fc.checksum = fc.magic + fc.devaddr + fc.seqnoUp;
  eeprom_i2c.write(EEPROM_LWFC_ADDR, (uint8_t *) &fc, sizeof(fc));
}

/*
 *=======================================================================================================================
 * EEPROM_initialize() -
 *=======================================================================================================================
 */
void EEPROM_initialize() {
  eeprom_ptr = (uint8_t *) &eeprom;

  if (eeprom_i2c.begin(EEPROM_I2C_ADDR)) {
    Output("EEPROM OK");
    eeprom_exists = true;
  } else {
    Output("EEPROM NF");
  }
}