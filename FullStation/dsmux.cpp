/*
 * ======================================================================================================================
 *  dsmux.cpp - Dallas One Wire Mux Functions for DS2482S-800 8 Channel I2C to 1-Wire Bus Adapter
 * ======================================================================================================================
 */
#include "include/qc.h"
#include "include/obs.h"
#include "include/output.h"
#include "include/dsmux.h"
#include "include/main.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
 Adafruit_DS248x ds248x;

 bool DSMUX_exists = false;
 bool dsmux_sensor_exists[DS248X_CHANNELS];

 /*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 *=======================================================================================================================
 * dsmux_crc8() - Dallas/Maxim 1-Wire CRC8 (polynomial X^8 + X^5 + X^4 + 1)
 *=======================================================================================================================
 */
static uint8_t dsmux_crc8(const uint8_t *data, uint8_t len) {
  uint8_t crc = 0;
  while (len--) {
    uint8_t inbyte = *data++;
    for (uint8_t i = 8; i; i--) {
      uint8_t mix = (crc ^ inbyte) & 0x01;
      crc >>= 1;
      if (mix) {
        crc ^= 0x8C;
      }
      inbyte >>= 1;
    }
  }
  return (crc);
}

/*
 *=======================================================================================================================
 * dsmux_readTemperature() - Read DS18B20 on channel. Returns NAN if no sensor, bus error, or bad CRC
 *=======================================================================================================================
 */
float dsmux_readTemperature(uint8_t channel) {
  // Select the channel on the DS2482-800
  if (!ds248x.selectChannel(channel)) {
    // Handle error if channel selection fails
    Output("DSMUX:Select CH Err");
    return NAN; // Return 'Not a Number' to indicate an error
  }

  // Start temperature conversion
  if (!ds248x.OneWireReset()) {                              // No presence pulse or bus shorted
    sprintf (Buffer32Bytes, "DSMUX:CH%d NO SENSOR", channel);
    Output(Buffer32Bytes);
    return NAN;
  }
  if (!ds248x.OneWireWriteByte(DS18B20_CMD_SKIP_ROM) ||       // Skip ROM command
      !ds248x.OneWireWriteByte(DS18B20_CMD_CONVERT_T)) {      // Convert T command
    Output("DSMUX:CONV ERR");
    return NAN;
  }
  delay(750); // Wait for conversion (750ms for maximum precision)

  // Read scratchpad
  if (!ds248x.OneWireReset()) {
    sprintf (Buffer32Bytes, "DSMUX:CH%d NO SENSOR", channel);
    Output(Buffer32Bytes);
    return NAN;
  }
  if (!ds248x.OneWireWriteByte(DS18B20_CMD_SKIP_ROM) ||       // Skip ROM command
      !ds248x.OneWireWriteByte(DS18B20_CMD_READ_SCRATCHPAD)) {// Read Scratchpad command
    Output("DSMUX:READ ERR");
    return NAN;
  }

  uint8_t data[9];
  for (int i = 0; i < 9; i++) {
    if (!ds248x.OneWireReadByte(&data[i])) {
      Output("DSMUX:READ ERR");
      return NAN;
    }
  }

  // Byte 8 is the CRC of bytes 0-7
  if (dsmux_crc8(data, 8) != data[8]) {
    sprintf (Buffer32Bytes, "DSMUX:CH%d CRC ERR", channel);
    Output(Buffer32Bytes);
    return NAN;
  }

  // Config register (byte 4) bits 4-0 always read 1. All zeros (CRC of zeros is 0) or garbage fails this.
  if ((data[4] & 0x1F) != 0x1F) {
    sprintf (Buffer32Bytes, "DSMUX:CH%d BAD DATA", channel);
    Output(Buffer32Bytes);
    return NAN;
  }

  // Calculate temperature
  int16_t raw = (data[1] << 8) | data[0];

  // 85.0C (0x0550) is the power-on reset value, the conversion did not run (power dip / brownout)
  if (raw == 0x0550) {
    sprintf (Buffer32Bytes, "DSMUX:CH%d 85C RESET", channel);
    Output(Buffer32Bytes);
    return NAN;
  }

  float celsius = (float)raw / 16.0;

  return (celsius);
}

/* 
 *=======================================================================================================================
 * dsmux_get_sensor_address() - 
 *=======================================================================================================================
 */
bool dsmux_get_sensor_address(int channel, uint8_t *addr) {
  // default to 0s
  for (int i = 0; i < 8; i++) {
    addr[i] = 0;
  }

  // select 1-Wire channel (0–7)
  if (!ds248x.selectChannel((uint8_t)channel)) {
    return (false);
  }

  // reset 1-Wire bus on that channel
  if (!ds248x.OneWireReset()) {
    return (false);
  }

  // reset search state
  if (!ds248x.OneWireSearchReset()) {
    return (false);
  }

  // search for first (and only) device on this channel
  if (!ds248x.OneWireSearch(addr)) {
    // no device found, addr already zeroed
    return (false);
  }

  // got one device address in addr[0..7]
  return (true);
}

/* 
 *=======================================================================================================================
 * dsmux_obs_do() - do obs for dallas temperature sensors
 *=======================================================================================================================
 */
void dsmux_obs_do(int &sidx) {
  if (DSMUX_exists) {
    for (int channel=0; channel<DS248X_CHANNELS; channel++) {
      if (dsmux_sensor_exists[channel]) {
        float t = dsmux_readTemperature(channel);
        t = qc_temperature(t);

        sprintf (Buffer32Bytes, "dst%d", channel);
        strcpy (obs.sensor[sidx].id, Buffer32Bytes);
        obs.sensor[sidx].type = F_OBS;
        obs.sensor[sidx].f_obs = (float) t;
        OBS_Next(sidx);
      }
    }
  }
}

/* 
 *=======================================================================================================================
 * dsmux_info() - add to msg dsmux sensor, Passing msg ptr, msg buffer sz, and pointer to comma
 *=======================================================================================================================
 */
void dsmux_info(char *rest, int size, const char *&comma) {
  if (DSMUX_exists) {
    sprintf (Buffer32Bytes, "%s\"dsmux\":\"", comma);   
    
    int count=0;
    const char *comma1="";
    for (int c=0; c<DS248X_CHANNELS; c++) {
      if (dsmux_sensor_exists[c]) {
        count++;
        sprintf (Buffer32Bytes+strlen(Buffer32Bytes), "%s%d", comma1, c);
        comma1=",";
      }
    }
    if (count) {
      sprintf (Buffer32Bytes+strlen(Buffer32Bytes), "\"");
    }
    else {
      sprintf (Buffer32Bytes+strlen(Buffer32Bytes), "NF\"");
    }

    // can we add with out over flowing?
    int used = strlen(rest);

    if (used + strlen(Buffer32Bytes) < size) {
      sprintf(rest + used, "%s", Buffer32Bytes);
      comma = ",";
    }
    else {
      return;
    }
  }
}

/* 
 *=======================================================================================================================
 * dsmux_initialize() - detect ds mux if found look for sensors
 *=======================================================================================================================
 */
void dsmux_initialize() {
  Output("DSMUX:INIT");

  if (ds248x.begin(&Wire, DSMUX_ADDRESS)) {
    uint8_t addr[8];

    Output ("DSMUX Channel Scan");
    DSMUX_exists = true;
    int count=0;

    for (int channel=0; channel<DS248X_CHANNELS; channel++) {
      dsmux_sensor_exists[channel] = dsmux_get_sensor_address(channel, addr);

      if (dsmux_sensor_exists[channel]) {
        float t = dsmux_readTemperature(channel);

        sprintf (msgbuf, "  dst-%d=%.2f %02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X",
          channel, t, addr[0],addr[1],addr[2],addr[3], addr[4],addr[5],addr[6],addr[7]);
        Output(msgbuf);
        count++;
      }
    }
    sprintf (Buffer32Bytes, "DSMUX %d Found", count);
    Output(Buffer32Bytes);
  } 
  else {
    Output ("DSMUX NF");
    DSMUX_exists = false;
  }
}