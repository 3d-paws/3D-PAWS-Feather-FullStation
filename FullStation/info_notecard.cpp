/*
 * ======================================================================================================================
 *  info_notecard.cpp - Station Information notecard support Functions
 * ======================================================================================================================
 */
#include "include/features.h"
#if ENABLE_NOTECARD

#include "include/ssbits.h"
#include "include/eeprom.h"
#include "include/nvcf.h"
#include "include/mux.h"
#include "include/dsmux.h"
#include "include/sensor_bmp.h"
#include "include/sensor_sht.h"
#include "include/sensor_mcp.h"
#include "include/sensor_htu.h"
#include "include/sensor_pm25aqi.h"
#include "include/sensor_tlw.h"
#include "include/sensor_tsm.h"
#include "include/sensor_rgop.h"
#include "include/sensor_wind.h"
#include "include/sensor_bh1750.h"
#include "include/sensor_ltr390.h"
#include "include/derived.h"
#include "include/sdcard.h"
#include "include/output.h"
#include "include/lorawan.h"
#include "include/support.h"
#include "include/time.h"
#include "include/wifi.h"
#include "include/gps.h"
#include "include/feather.h"
#include "include/notecard.h"
#include "include/main.h"
#include "include/notecard_pi.h"
#include "include/info_notecard.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures 
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * INFO_TT_NoteCard() - Build JSON INFO and Send via notecard, update INFO.TXT
 * =======================================================================================================================
 */
void INFO_TT_NoteCard() {
  char msg[INFO_MSG_SIZE];   // Holds JSON information 
  const char *comma = "";
  float vbat;

  memset(msg, 0, sizeof(msg));

  rtc_timestamp();
  
  vbat = vbat_get();

  sprintf (msg, "{\"MT\":\"INFO\""); // Message Type -> INFO

  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"at\":\"%s\",\"devid\":\"%s\",\"board\":\"%s\",\"ver\":\"%s\"", // Adafruit Feather M0 WiFi
    timestamp, DeviceID, board_config_tag[board_config], versioninfo);

#if ENABLE_LORAWAN
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"lwr\":\"%s\"", LW_Region()); // LW Region: EU868 US915 ...
                                                            // Even though we running logger board. Good to know what Region we are compiled for.
#endif // ENABLE_LORAWAN

  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"bv\":%.2f,\"hth\":%lu,\"elev\":%d,\"rtro\":\"%d:%d\"",
    vbat, SystemStatusBits, scv.elevation, scv.rtro_hour, scv.rtro_minute);

  // obs_period (1,5,6,10,15,20,30), 1 minute observation period is the default
  // daily_reboot Number of hours between daily reboots, A value of 0 disables this feature
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"obsi\":\"%dm\",\"t2nt\":\"%ds\",\"drbt\":\"%dh\",\"qc\":%d",
    scv.obsi, (int)((int32_t)(Time_of_next_obs - millis()) / 1000), scv.daily_reboot, scv.qc);

    // Lat and Lon config settings
  if ((scv.lat_deg != 0.0) && (scv.lon_deg != 0.0)) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"lat\":%f,\"lon\":%f", scv.lat_deg, scv.lon_deg);   
  }

  // Discovered Device List
  comma="";
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"devs\":\"");
  if (RTC_exists) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%srtc", comma);
    comma=",";
  }
  if (SD_exists) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%ssd", comma);
    comma=",";
  }
  if (eeprom_exists) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%seeprom", comma);
    comma=",";    
  }
  if (MUX_exists) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%smux", comma);
    comma=",";    
  }
  if (DSMUX_exists) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sdsmux", comma);
    comma=",";    
  }
  if (oled_type) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%soled(%s)", comma, OLED32 ? "32" : "64");  
    comma=",";
  }
  if (gps_exists) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sgps(", comma);
    if (gps_valid) {
      snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "lat:%f,lon:%f,alt:%f,sat:%d", 
        gps_lat, gps_lon, gps_altm, gps_sat);
    }
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ")");
    comma=","; 
  }
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\""); 

  mux_info(msg, sizeof(msg), comma); // MUX SENSORS - tsm
  dsmux_info(msg, sizeof(msg), comma); // DSMUX Temperature Sensors

  // NoteCard
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"nc\":{");
  notecard_pi_get();   // Each part refreshes on its own; report whichever parts read OK
  if (nc_pi.supply_valid) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"v\":%.2f,", nc_pi.volts);
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"ps\":\"%s\",", nc_pi.power_state); // Power State
  }
  if (nc_pi.carrier_valid) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"bcs\":%d,", nc_pi.charging);    // Battery Charging State 0, 1
  }
  if (nc_pi.temperature_valid) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"t\":%.2f,", nc_pi.temperature_c);
  }
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"prod\":\"%s\",",scv.nc_product.c_str());
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"mode\":\"%s\",",scv.nc_mode.c_str());
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"obi\":%d,",scv.nc_outbound);
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"ibi\":%d,",scv.nc_inbound);
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"dfu\":%d,",scv.nc_dfu);
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"doa\":%d,",scv.nc_doa);
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"meth\":\"%s\",",scv.nc_method.c_str());
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"esa\":\"%s\",",scv.nc_esim_apn.c_str());
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"esm\":\"%s\"",scv.nc_esim_method.c_str());
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "}");

  // SENSORS
  comma="";
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), ",\"sensors\":\"");
  bmp_info(msg, sizeof(msg), comma);
  sht_info(msg, sizeof(msg), comma);
  mcp_info(msg, sizeof(msg), comma);
  htu_info(msg, sizeof(msg), comma);
  pm25aqi_info(msg, sizeof(msg), comma);
  tlw_info(msg, sizeof(msg), comma);
  tsm_info(msg, sizeof(msg), comma);
  Wind_info(msg, sizeof(msg), comma);
  bh1750_info(msg, sizeof(msg), comma);
  ltr390_info(msg, sizeof(msg), comma);

  if (scv.rg1) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sRG1(%s)", comma, pinNames[RAINGAUGE1_IRQ_PIN]); 
    comma=",";
  } 
  if (nv_op1_state() == OP1_STATE_RAW) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sOP1R(%s)", comma, pinNames[OP1_PIN]);
    comma=",";
  } 
  if (nv_op1_state() == OP1_STATE_RAIN) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sRG2(%s)", comma, pinNames[RAINGAUGE2_IRQ_PIN]);
    comma=",";
  } 
  if (nv_op1_state() == OP1_STATE_DIST_5M) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%s5MDIST(%s,%d)", 
      comma, pinNames[DISTANCE_GAUGE_PIN], scv.ds_baseline);
    comma=",";
  } 
  if (nv_op1_state() == OP1_STATE_DIST_10M) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%s10MDIST(%s,%d)", 
      comma, pinNames[DISTANCE_GAUGE_PIN], scv.ds_baseline);
    comma=",";
  }
  if (nv_op2_state() == OP2_STATE_RAW) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sOP2R(%s)", comma, pinNames[OP2_PIN]);
    comma=",";
  }
  if (nv_op2_state() == OP2_STATE_VOLTAIC) {
    snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "%sVBV(%s)", comma, pinNames[OP2_PIN]);
    comma=",";
  } 
   // Close off sensors
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "\"");

  // Derived Observatins
  derived_info(msg, sizeof(msg), comma);

  // Adding closing }
  snprintf (msg+strlen(msg), sizeof(msg)-strlen(msg), "}");

  // A full buffer means a field was cut off (the JSON is not valid). Raise INFO_MSG_SIZE in main.h.
  if (strlen(msg) >= (sizeof(msg) - 1)) {
    Output ("INFO:TRUNC");
  }

  Serial_writeln(msg); 

  notecard_qtt_info(msg);   // Queue the info on notecard

  // Update INFO.TXT file
  SD_UpdateInfoFile(msg);
}

/*
 * ======================================================================================================================
 * INFO_Do_NoteCard() - 
 * ======================================================================================================================
 */
void INFO_Do_NoteCard() {
  if (!notecard_ntn_enabled) {   // c, w, wc, or NTN turned off because a template failed
    INFO_TT_NoteCard();
  }
  else {
    // Queue Non Terrestrial Transmission, must use a template because we have a satellite or lorawan notecard option
    // notecard_qnt_info(obsbuf);
  }
}

#endif // ENABLE_NOTECARD