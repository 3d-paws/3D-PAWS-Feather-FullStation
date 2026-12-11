/*
 * ======================================================================================================================
 *  mux.cpp - PCA9548 I2C MUX
 * ======================================================================================================================
 */
#include "include/qc.h"
#include "include/obs.h"
#include "include/output.h"
#include "include/support.h"
#include "include/main.h"
#include "include/sensor_tsm.h"
#include "include/mux.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
bool MUX_exists = false;
MULTIPLEXER_STR mux[MUX_CHANNELS];
MULTIPLEXER_STR *mc;
CH_SENSOR *chs;
const char *sensor_type[] = {"UNKN", "bmp", "bme", "b38", "b39", "htu", "sht", "mcp", "hdc", "lps", "tlw", "tsm", "si"};

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/* 
 *=======================================================================================================================
 * mux_deselect_all() - set mux channel
 *=======================================================================================================================
 */
void mux_deselect_all() {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(0);
  Wire.endTransmission();  
}

/* 
 *=======================================================================================================================
 * mux_channel_set() - set mux channel
 *=======================================================================================================================
 */
bool mux_channel_set(uint8_t channel) {
  if (channel >= MUX_CHANNELS) return (false);
/*
  sprintf (Buffer32Bytes, "MUX:CHANNEL:%d SET", channel);
  Output (Buffer32Bytes);
*/
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << channel);
  if (Wire.endTransmission() != 0) {   // NACK - mux is still on the previous channel
    sprintf (Buffer32Bytes, "MUX:CH%d SET ERR", channel);
    Output (Buffer32Bytes);
    return (false);
  }
  return (true);
}

/* 
 *=======================================================================================================================
 * mux_obs_do() - do obs for mux devices
 *=======================================================================================================================
 */
void mux_obs_do(int &sidx) {
  if (MUX_exists) {
    Output("MUX:OBSDO");
 
    for (int c=0; c<MUX_CHANNELS; c++) {
      if (mux[c].inuse) {
        bool chan_ok = mux_channel_set(c);   // false = still on previous channel, do not read
        for (int s = 0; s < MAX_CHANNEL_SENSORS; s++) {

          // Tinovi Soil Moisture
          if (mux[c].sensor[s].type == m_tsm) {
            float e25 = -999.9;
            float ec  = -999.9;
            float vwc = -999.9;
            float t   = QC_ERR_T;
            // newReading() waits 300ms then returns state: -1 no response, 0 sensor error, 1 ok
            if (chan_ok && (tsm.newReading() == 1)) {
              e25 = tsm.getE25();
              ec  = tsm.getEC();
              vwc = tsm.getVWC();
              t   = qc_temperature(tsm.getTemp());
            }
            else {
              sprintf (Buffer32Bytes, "TSM-%d:READ ERR", mux[c].sensor[s].id);
              Output (Buffer32Bytes);
            }

            sprintf (Buffer32Bytes, "tsme25-%d", mux[c].sensor[s].id);
            strcpy (obs.sensor[sidx].id, Buffer32Bytes);
            obs.sensor[sidx].type = F_OBS;
            obs.sensor[sidx].f_obs = e25;
            OBS_Next(sidx);

            sprintf (Buffer32Bytes, "tsmec-%d", mux[c].sensor[s].id);
            strcpy (obs.sensor[sidx].id, Buffer32Bytes);
            obs.sensor[sidx].type = F_OBS;
            obs.sensor[sidx].f_obs = ec;
            OBS_Next(sidx);

            sprintf (Buffer32Bytes, "tsmvwc-%d", mux[c].sensor[s].id);
            strcpy (obs.sensor[sidx].id, Buffer32Bytes);
            obs.sensor[sidx].type = F_OBS;
            obs.sensor[sidx].f_obs = vwc;
            OBS_Next(sidx);

            sprintf (Buffer32Bytes, "tsmt-%d", mux[c].sensor[s].id);
            strcpy (obs.sensor[sidx].id, Buffer32Bytes);
            obs.sensor[sidx].type = F_OBS;
            obs.sensor[sidx].f_obs = (float) t;
            OBS_Next(sidx);
          } // Tinovi Soil Moisture
        } // for
      } // in use
    } // for channels
    mux_deselect_all(); // When done with MUX set to channel 0
  } // MUX_exists
  else { // No MUX so check main i2c bus for Sensor
    tsm_obs_do(sidx);
  } // No MUX
}

/* 
 *=======================================================================================================================
 * mux_scan() - detect connected sensors
 *=======================================================================================================================
 */
void mux_scan() {
  if (MUX_exists) {
    Output("MUX:SCAN");

    int tsm_id = 0; // Tinovi Soil Moisture sensor id counter
    for (int c=0; c<MUX_CHANNELS; c++) {
      if (!mux_channel_set(c)) {
        continue;                        // Could not select, do not credit the previous channel's sensor here
      }
      int s = 0;

      // Test for Tinovi Soil Moisture sensor
      if (I2C_Device_Exist(TSM_ADDRESS)) {
        tsm.init(TSM_ADDRESS);
        mux[c].inuse = true;
        // Tinovi Soil Moisture
        mux[c].sensor[s].state = ONLINE;
        mux[c].sensor[s].type = m_tsm;
        mux[c].sensor[s].id = ++tsm_id; 
        mux[c].sensor[s].address = TSM_ADDRESS;

        sprintf (Buffer32Bytes, "  CH-%d.%d TSM OK", c, s);
        Output (Buffer32Bytes);
        s++;
      }
      else {         
        sprintf (Buffer32Bytes, "  CH-%d TSM NF", c);
        Output (Buffer32Bytes);
      }

      // Test for next sensor type
      
    }
    mux_deselect_all();
  }
}

/* 
 *=======================================================================================================================
 * mux_info() - add to msg mux sensor, Passing msg ptr, msg bubber sz, and pointer to comma
 *=======================================================================================================================
 */
void mux_info(char *rest, int size, const char *&comma) {
  if (MUX_exists) {
    char buf[96];                                   // Worst case 8 TSMs = 69 bytes
    sprintf (buf, "%s\"mux\":\"TSM:", comma);

    int count=0;
    const char *comma1="";
    for (int c=0; c<MUX_CHANNELS; c++) {
      if (mux[c].inuse) {
        
        for (int s = 0; s < MAX_CHANNEL_SENSORS; s++) {
          if (mux[c].sensor[s].type == m_tsm) {
            count++;
            sprintf (buf+strlen(buf), "%s%d(%d.%d)", comma1, mux[c].sensor[s].id, c, s);
            comma1=",";
          }
        }
      }
    }
    if (count) {
      sprintf (buf+strlen(buf), "\"");
    }
    else {
      sprintf (buf+strlen(buf), "NF\"");
    }

    // can we add with out over flowing?
    int used = strlen(rest);

    // can we add with out over flowing?
    if ((used + strlen(buf)) < size) {
      sprintf(rest + used, "%s", buf);
      comma = ",";
    }
    else {
      return;
    }
  }
}

/* 
 *=======================================================================================================================
 * mux_initialize() - detect mux if found look for sensors
 *=======================================================================================================================
 */
void mux_initialize() {
  Output("MUX:INIT");

  Wire.beginTransmission(MUX_ADDR);
  if (Wire.endTransmission() == 0) {
    Output ("MUX OK");
    MUX_exists = true;

    for (int c=0; c<MUX_CHANNELS; c++) {
      mc = &mux[c];
      mc->inuse = false;
      for (int s=0; s<MAX_CHANNEL_SENSORS; s++) {
        chs = &mc->sensor[s];
        chs->state = OFFLINE;
        chs->type = UNKN;
        chs->address = 0x00;
        chs->id = 0;
      }
    }

    mux_scan();
  } 
  else {
    Output ("MUX NF");
    MUX_exists = false;
  }
}