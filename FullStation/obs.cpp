/*
 * ======================================================================================================================
 *  obs.cpp - Observation Reporting Functions
 * ======================================================================================================================
 */
#include "include/features.h"

#include "include/ssbits.h"
#include "include/feather.h"
#include "include/eeprom.h"
#include "include/wifi.h"
#include "include/sensor_rgop.h"
#include "include/sensor_wind.h"
#include "include/nvcf.h"
#include "include/sdcard.h"
#include "include/output.h"
#include "include/mux.h"
#include "include/dsmux.h"
#include "include/lorawan.h"
#include "include/support.h"
#include "include/time.h"
#include "include/sensor_bmp.h"
#include "include/sensor_sht.h"
#include "include/sensor_mcp.h"
#include "include/sensor_htu.h"
#include "include/sensor_pm25aqi.h"
#include "include/sensor_tlw.h"
#include "include/sensor_tsm.h"
#include "include/sensor_bh1750.h"
#include "include/sensor_ltr390.h"
#include "include/derived.h"
#include "include/main.h"
#include "include/notecard.h"
#include "include/obs_notecard.h"
#include "include/obs_wifi.h"
#include "include/obs_lorawan.h"
#include "include/obs.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
OBSERVATION_STR obs;
char obsbuf[MAX_OBS_SIZE];      // Url that holds observations for HTTP GET
char *obsp;                     // Pointer to obsbuf
int obs_dropped = 0;            // Observations dropped because all MAX_SENSORS slots were in use


/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * OBS_Clear() - Set OBS to not in use
 * ======================================================================================================================
 */
void OBS_Clear() {
  obs.inuse =false;
  for (int s=0; s<MAX_SENSORS; s++) {
    obs.sensor[s].inuse = false;
  }
}

/*
 * ======================================================================================================================
 * OBS_Next() - Mark the current observation in use and advance sidx.
 *              Once all MAX_SENSORS slots are used, sidx stays at MAX_SENSORS. That is a scratch slot
 *              (obs.sensor has MAX_SENSORS+1 entries) that is never output, so further observations are dropped
 *              instead of writing past the end of the array.
 * ======================================================================================================================
 */
void OBS_Next(int &sidx) {
  if (sidx < MAX_SENSORS) {
    obs.sensor[sidx++].inuse = true;
  }
  else {
    obs_dropped++;
  }
}

/*
 * ======================================================================================================================
 * OBS_Decimals() - Decimal places used when a float observation is printed. Default 1.
 *   Tags whose sensor resolves finer than 0.1 and where that matters get more.
 *   Used by OBS_AppendSensors() and OBS_Send_LoRaWAN() so every output has the same precision.
 * ======================================================================================================================
 */
int OBS_Decimals(const char *id) {
  static const struct { const char *id; int dp; } table[] = {
    {"vbv",    2},   // Voltaic battery volts, 0-3.3V ADC, 0.1V is ~3% of range (bv is also %.2f)
    {"ltruvi", 2},   // UV index, low values collapse to 0.0 / 0.1 at 1 decimal
  };
  for (size_t i = 0; i < sizeof(table)/sizeof(table[0]); i++) {
    if (strcmp(id, table[i].id) == 0) {
      return (table[i].dp);
    }
  }
  return (1);
}

/*
 * ======================================================================================================================
 * OBS_AppendSensors() - Append every in-use sensor to buf as JSON (,"id":v) or URL (&id=v).
 *   Used by OBS_LOG_Add(), OBS_Build_JSON(), OBS_Build_WiFi() and OBS_N2S_Add_WiFi().
 *   Never writes past size; always leaves room for a closing "}" and the NUL.
 *   When the buffer is full: that sensor is left out, the loop moves on in case a shorter one still fits,
 *   and OBS:BUF FULL is printed once. The observation still goes out with every sensor that fit.
 *   Returns false if any were left out.
 * ======================================================================================================================
 */
bool OBS_AppendSensors(char *buf, size_t size, bool url) {
  size_t used = strlen(buf);
  bool all = true;
  char item[64];

  for (int s=0; s<MAX_SENSORS; s++) {
    if (!obs.sensor[s].inuse) continue;

    switch (obs.sensor[s].type) {
      case F_OBS :
        snprintf (item, sizeof(item), url ? "&%s=%.*f" : ",\"%s\":%.*f",
                  obs.sensor[s].id, OBS_Decimals(obs.sensor[s].id), obs.sensor[s].f_obs);
        break;
      case I_OBS :
        snprintf (item, sizeof(item), url ? "&%s=%d" : ",\"%s\":%d", obs.sensor[s].id, obs.sensor[s].i_obs);
        break;
      case U_OBS :
        snprintf (item, sizeof(item), url ? "&%s=%lu" : ",\"%s\":%lu", obs.sensor[s].id, obs.sensor[s].u_obs);
        break;
      default : // Should never happen
        Output ("WhyAmIHere?");
        continue;
    }

    size_t n = strlen(item);
    if ((used + n + 2) > size) {          // +2 = closing "}" and NUL
      all = false;
      continue;                           // Skip it, a shorter one later may still fit
    }
    memcpy (buf + used, item, n + 1);
    used += n;
  }

  if (!all) {
    Output ("OBS:BUF FULL");
  }
  return (all);
}

/*
 * ======================================================================================================================
 * OBS_LOG_Add() - Create observation in obsbuf and save to SD card.
 * 
 * {"at":"2022-02-13T17:26:07","css":18,"hth":0,"bcs":2,"bpc":63.2695,.....,"mt2":20.5625}
 * ======================================================================================================================
 */
void OBS_LOG_Add() {
  Output("OBS_LOG_ADD()");
    
  if (obs.inuse) {     // Sanity check

    memset(obsbuf, 0, sizeof(obsbuf));

    // Save the Observation in JSON format
    
    sprintf (obsbuf, "{");

    tm *dt = gmtime(&obs.ts); 
    
    sprintf (obsbuf+strlen(obsbuf), "\"at\":\"%d-%02d-%02dT%02d:%02d:%02d\"",
      dt->tm_year+1900, dt->tm_mon+1,  dt->tm_mday,
      dt->tm_hour, dt->tm_min, dt->tm_sec);
      
    sprintf (obsbuf+strlen(obsbuf), ",\"bv\":%.2f", obs.bv); 
    sprintf (obsbuf+strlen(obsbuf), ",\"hth\":%lu", obs.hth);
    
    OBS_AppendSensors(obsbuf, sizeof(obsbuf), false);   // JSON: ,"id":value
    sprintf (obsbuf+strlen(obsbuf), "}");
    
    Output("OBS->SD");
    Serial_writeln (obsbuf);
    SD_LogObservation(obsbuf); 
  }
  else {
    Output("OBS->SD OBS:Empty");
  }
}

/*
 * ======================================================================================================================
 * OBS_Take() - Take Observations - Should be called once a minute - fill data structure
 * ======================================================================================================================
 */
void OBS_Take() {
  int sidx = 0;
  obs_dropped = 0;
  
  Output("OBS_TAKE()");
  
  // Safty Check for Vaild Time
  if (!RTC_valid) {
    Output ("OBS_Take: TM Invalid");
    return;
  }
  
  OBS_Clear(); // Just do it again as a safty check

  Wind_GustUpdate(); // Update Gust and Gust Direction readings

  obs.inuse = true;
  // obs.ts = rtc_unixtime();
  obs.ts = (time_t) Time_of_obs;

  obs.bv = vbat_get();

  if (!scv.aqs) {
    // Rain Gauge 1 & 2
    raingauge_obs_do(sidx);

    // op1 and op2 observations - minus raingauge2
    op_obs_do(sidx);

    Wind_obs_do(sidx);
  }

  // Do AQ before others since we have a 30s wakeup time when we are in AQS mode
  pm25aqi_obs_do(sidx);

  // Report Any Bosch Sensors
  bmp_obs_do(sidx);

  // Report Any Sensirion Sensors
  sht_obs_do(sidx);

  // Report MicroChip mcp9808 Sensors
  mcp_obs_do(sidx);

  // Report HTU21DF Sensor
  htu_obs_do(sidx);

  // Report Tinovi Leaf Wetness Sensor
  tlw_obs_do(sidx);

  // Tinovi Soil Moisture
  mux_obs_do(sidx); // on the mux or single on main bus.

  // DFRobot SEN0562 I2C Ambient Light Sensor
  bh1750_obs_do(sidx);

  // Adafruit LTR390 UV Light Sensor
  ltr390_obs_do(sidx);

  // Derived Sensors
  derived_obs_do(sidx);

  // Dallas Sensors Temperature on mux
  dsmux_obs_do(sidx);

  // Report if we ran out of observation slots
  if (obs_dropped) {
    sprintf (Buffer32Bytes, "OBS:FULL %d Dropped", obs_dropped);
    Output (Buffer32Bytes);
  }

  // Set this after we read all sensors. So we capture if their state changes
  obs.hth = SystemStatusBits;

  Output("OBS_TAKE(DONE)");
}


/*
 * ======================================================================================================================
 * OBS_Build_JSON() - Create observation in obsbuf for sending to Chords 
 *                    Example {"key":1234,"at":"2022-05-17T17:40:04","hth":0}
 * ======================================================================================================================
 */
bool OBS_Build_JSON() {   
  if (obs.inuse) {     // Sanity check  
    memset(obsbuf, 0, sizeof(obsbuf));
    tm *dt = gmtime(&obs.ts);

    // Save the Observation in JSON format
    
    sprintf (obsbuf, "{");
    sprintf (obsbuf+strlen(obsbuf),"\"devid\":\"%s\"", DeviceID);
    sprintf (obsbuf+strlen(obsbuf), ",\"at\":\"%d-%02d-%02dT%02d:%02d:%02d\"",
      dt->tm_year+1900, dt->tm_mon+1,  dt->tm_mday, dt->tm_hour, dt->tm_min, dt->tm_sec);

    sprintf (obsbuf+strlen(obsbuf), ",\"bv\":%.2f", obs.bv);
    sprintf (obsbuf+strlen(obsbuf), ",\"hth\":%lu", obs.hth);
    
    OBS_AppendSensors(obsbuf, sizeof(obsbuf), false);   // JSON: ,"id":value
    sprintf (obsbuf+strlen(obsbuf), "}");

    Output("OBS->JSON");
    Serial_writeln (obsbuf);
    return (true);
  }
  else {
    Output("OBS->JSON OBS:Empty");
    return (false);
  }
}


/*
 * ======================================================================================================================
 * OBS_Do() - Do Observation Processing, 222 bytes max for LoRaWAN
 * ======================================================================================================================
 */
void OBS_Do() {
  Output("OBS_DO()");

  OBS_Take();           // Take an observation, fill obs data structure
  OBS_LOG_Add();        // Save Observation Data to Log file.

#if ENABLE_NOTECARD
  if (notecard_exists) {
    OBS_Send_NoteCard();
  }
#else
  if (false) {
  }
#endif // ENABLE_NOTECARD
  
#if ENABLE_LORAWAN
  else if (LW_valid) {
    OBS_Send_LoRaWAN();
  }
#endif // ENABLE_LORAWAN

#if ENABLE_WIFI
  else if (WiFi_valid) {
    OBS_Send_WiFi();
  }
#endif // ENABLE_WIFI

  else {
    // Output("No Valid Network"); // We are just logging the observations
  }
}

/*
 * ======================================================================================================================
 * OBS_Check() - Do an observation when one is due, at the daily rain rollover, or when forced
 *   (daily reboot), then schedule the next one. Write to SD and send happen in OBS_Do().
 *
 *   The clock is checked before observing. A bad year is read a second time (a single I2C glitch
 *   should not mark the clock bad). If it is still bad the observation is skipped and RTC_valid is
 *   set false: loop() stops observations, gets the time from Notecard / WiFi / GPS / serial, then
 *   resumes without a reboot and re-runs the EEPROM rain total checks.
 *
 *   force = true skips the due / rollover test (used by the daily reboot).
 * ======================================================================================================================
 */
void OBS_Check(bool force) {
  bool obs_due  = force || ((int32_t)(millis() - Time_of_next_obs) >= 0);
  bool rollover = obs_due ? false : EEPROM_TimeToRollOver(); // Call once - it reads the RTC and prints "RollOverTime"

  if (!obs_due && !rollover) {
    return;
  }

  sprintf(msgbuf, "Do OBS:%lu:%lu | %d",
          (unsigned long)millis(),
          (unsigned long)Time_of_next_obs,
          (int)rollover);
  Output (msgbuf);

  // Check the clock before observing
  now = rtc.now();
  if ((now.year() < TM_VALID_YEAR_START) || (now.year() > TM_VALID_YEAR_END)) {
    delay(100);
    now = rtc.now();   // Read again
  }
  Time_of_obs = now.unixtime();

  if ((now.year() >= TM_VALID_YEAR_START) && (now.year() <= TM_VALID_YEAR_END)) {
    OBS_Do();
  }
  else {
    Output ("OBS_Do() NotRun-Bad TM, RTC INVALID");
    RTC_valid = false;
    SystemStatusBits |= SSB_RTC;  // Turn on Bit
  }

  Time_of_next_obs = time_to_next_obs();
  JPO_ClearBits(); // Clear status bits from boot after we log our first observations
}