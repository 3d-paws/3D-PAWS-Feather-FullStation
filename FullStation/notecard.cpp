/*
 * ======================================================================================================================
 *  notecard.cpp - Notecard Functions
 * ======================================================================================================================
 */
#include "include/features.h"
#if ENABLE_NOTECARD

#include "include/support.h"
#include "include/ssbits.h"
#include "include/output.h"
#include "include/time.h"
#include "include/nvcf.h"
#include "include/sensor_bmp.h"
#include "include/sensor_sht.h"
#include "include/sensor_mcp.h"
#include "include/sensor_htu.h"
#include "include/sensor_pm25aqi.h"
#include "include/sensor_tlw.h"
#include "include/derived.h"
#include "include/sensor_rgop.h" 
#include "include/main.h"
#include "include/notecard_pi.h"
#include "include/notecard.h"
#include "include/notecard_ntn_obs.h"
#include "include/notecard_ntn_info.h"



/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
bool notecard_exists = false;
bool notecard_ntn_enabled = false;
Notecard notecard;

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 *=======================================================================================================================
 * notecard_restart() - It's a firmware restart, not a power cycle
 * 
 * Blues warns against using it routinely in production, since a reboot followed by re-registration can 
 * consume extra cellular data and event credits
 *=======================================================================================================================
 */
void notecard_restart() {
  if (!notecard_exists) {
    return;
  }

  J *req = notecard.newRequest("card.restart");
  if (req == NULL) {
    Output("NC:MEM ERR");
    return;
  }

  // sendRequest() always frees req, even on failure
  if (!notecard.sendRequest(req)) {
    Output("NC:RESTART ERR");
  }
}

/*
 *=======================================================================================================================
 * notecard_hubsync() - Force the Notecard to synchronize its state outward to Notehub.
 *=======================================================================================================================
 */
bool notecard_hubsync() {
  Output("NC:HS");

  J *syncReq = notecard.newRequest("hub.sync");
  if (syncReq == NULL) {
    Output("NC:HS NEW ERR");
    return(false);
  }

  // Limit this manual sync to outbound Notefiles only.
  // JAddBoolToObject(syncReq, "out", true);

  // sendRequestWithRetry() takes ownership of syncReq.
  // Do not JDelete(syncReq) after this call.
  if (!notecard.sendRequestWithRetry(syncReq, scv.nc_rr)) {
    Output("NC:HS ERR");
    return(false);
  }

  Output("NC:HS OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_hubsync_status() - Read and print the Notecard synchronization status.
 *
 * Returns true:
 *   A response was received with no API error and no sync alert.
 *
 * Returns false:
 *   Request allocation failed, no response was received, an API error occurred,
 *   or the most recent sync reported an alert.
 *
 * This does not initiate a sync or wait for synchronization to complete.
 *=======================================================================================================================
 */
bool notecard_hubsync_status() {
  Output("NC:HSS");

  J *statusReq = notecard.newRequest("hub.sync.status");
  if (statusReq == NULL) {
    Output("NC:HSS NEW ERR");
    return(false);
  }

  // requestAndResponse() takes ownership of statusReq.
  // The caller must delete the returned response.
  J *statusRsp = notecard.requestAndResponse(statusReq);
  if (statusRsp == NULL) {
    Output("NC:HSS SEND ERR");
    return(false);
  }

  // Print the complete response for troubleshooting.
  char *statusJson = JPrintUnformatted(statusRsp);
  if (statusJson != NULL) {
    Output(statusJson);
    JFree(statusJson);
  } else {
    Output("NC:HSS JSON ERR");
  }

  bool apiError = JHasObjectItem(statusRsp, "err");
  bool syncAlert = JGetBool(statusRsp, "alert");

  JDelete(statusRsp);

  if (apiError) {
    Output("NC:HSS API ERR");
    return(false);
  }

  if (syncAlert) {
    Output("NC:HSS SYNC ALRT");
    return(false);
  }

  Output("NC:HSS READ OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_wireless_status() - Read and print the Notecard wireless status.
 *
 * Returns true if a response was received, printed, and contained no API error.
 * Does not modify wireless settings or initiate a connection.
 * A true return value does not mean the Notecard is connected.
 *=======================================================================================================================
 */
bool notecard_wireless_status() {
  Output("NC:WS");

  J *wirelessReq = notecard.newRequest("card.wireless");
  if (wirelessReq == NULL) {
    Output("NC:WS NEW ERR");
    return(false);
  }

  // requestAndResponse() takes ownership of wirelessReq.
  J *wirelessRsp = notecard.requestAndResponse(wirelessReq);
  if (wirelessRsp == NULL) {
    Output("NC:WS SEND ERR");
    return(false);
  }

  char *wirelessJson = JPrintUnformatted(wirelessRsp);
  if (wirelessJson == NULL) {
    JDelete(wirelessRsp);
    Output("NC:WS JSON ERR");
    return(false);
  }

  Output(wirelessJson);
  JFree(wirelessJson);

  bool apiError = JHasObjectItem(wirelessRsp, "err");

  JDelete(wirelessRsp);

  if (apiError) {
    Output("NC:WS API ERR");
    return(false);
  }

  Output("NC:WS READ OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_wifi_status() - Read and print the current Notecard Wi-Fi configuration.
 *
 * Returns true if a response was received, printed, and contained no API error.
 * Does not modify Wi-Fi settings or confirm connectivity.
 *=======================================================================================================================
 */
bool notecard_wifi_status() {
  Output("NC:WFS");

  J *wifiReq = notecard.newRequest("card.wifi");
  if (wifiReq == NULL) {
    Output("NC:WFS NEW ERR");
    return(false);
  }

  // requestAndResponse() takes ownership of wifiReq.
  J *wifiRsp = notecard.requestAndResponse(wifiReq);
  if (wifiRsp == NULL) {
    Output("NC:WFS SEND ERR");
    return(false);
  }

  char *wifiJson = JPrintUnformatted(wifiRsp);
  if (wifiJson == NULL) {
    JDelete(wifiRsp);
    Output("NC:WFS JSON ERR");
    return(false);
  }

  Output(wifiJson);
  JFree(wifiJson);

  bool apiError = JHasObjectItem(wifiRsp, "err");

  JDelete(wifiRsp);

  if (apiError) {
    Output("NC:WFS API ERR");
    return(false);
  }

  Output("NC:WFS READ OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_scv_validate() - Validate NoteCard Config File Variables
 *=======================================================================================================================
 */
bool notecard_scv_validate() {
  bool ok = true;

  Output("NC:SCV VALIDATE");

  if ((scv.nc_debug < 0) || (scv.nc_debug > 1)) {
    sprintf (msgbuf, "NC:CFG debug not [0 | 1] [%d]. Set to 1", scv.nc_debug);
    scv.nc_debug = 1;
    Output(msgbuf);  
  }
  if (scv.nc_product == "") {
    Output("NC:CFG product not set");
    ok=false;
  }
  if ((scv.nc_mode != "cm") && (scv.nc_mode != "pm") && (scv.nc_mode != "mm")) {
    sprintf (msgbuf, "NC:CFG mode not [cm,pm,mm] but [%.10s]", scv.nc_mode.c_str());
    Output(msgbuf);
    ok=false;
  }
  if ((scv.nc_method != "c")  && (scv.nc_method != "w")  && // (scv.nc_method != "n") &&  // not supporting n-only
      (scv.nc_method != "cn") && (scv.nc_method != "wc") && (scv.nc_method != "wn") && (scv.nc_method != "wcn")) {
    sprintf (msgbuf, "NC:CFG method [c,w,wc...] but [%.10s]", scv.nc_method.c_str());
    Output(msgbuf);
    ok=false;
  }
  if (((scv.nc_method == "w") || (scv.nc_method == "wc") || (scv.nc_method == "wn") || (scv.nc_method == "wcn")) &&
       (scv.nc_wifi_ssid == "") ) {
    Output("NC:CFG wifi_ssid not set");
    ok=false;
  }

  if ((scv.nc_esim_method != "") && (scv.nc_esim_method != "p") && (scv.nc_esim_method != "s") && 
      (scv.nc_esim_method != "dps") && (scv.nc_esim_method != "dsp")) {
    sprintf (msgbuf, "NC:CFG esim_method invalid [%.10s]", scv.nc_esim_method.c_str());
    Output(msgbuf);
    ok=false;
  }

  if (scv.nc_esim_method == "") {     // Force embedded Blues SIM if not set in config
    scv.nc_esim_method = "p";
  }

  if ((scv.nc_esim_method != "p") && (scv.nc_esim_apn == "")) { // aka we have a 2nd sim and apn is null and required
    Output("NC:CFG esim_apn not set");
    ok=false;  
  }
  if ((scv.nc_outbound < 0) || (scv.nc_outbound > 43200)) {
    sprintf (msgbuf, "NC:CFG outbound not [0-43200] [%d]. Set to 10", scv.nc_outbound);
    Output(msgbuf); 
    scv.nc_outbound=10;  
  }
  if ((scv.nc_inbound < 0) || (scv.nc_inbound > 43200)) {
    sprintf (msgbuf, "NC:CFG inbound not [0-43200] [%d]. Set to 60", scv.nc_inbound);
    Output(msgbuf); 
    scv.nc_inbound=60;
  }
  if ((scv.nc_dfu < 0) || (scv.nc_dfu > 1440)) {
    sprintf (msgbuf, "NC:CFG dfu not [0-1440] [%d]. Set to 10", scv.nc_dfu);
    scv.nc_dfu=10;
    Output(msgbuf); 
  }
  if ((scv.nc_doa < 0) || (scv.nc_doa > 1440)) {
    sprintf (msgbuf, "NC:CFG doa not [0-1440] [%d]. Set to 10", scv.nc_doa);
    scv.nc_doa=10;
    Output(msgbuf); 
  }
  return(ok);
}

/*
 *=======================================================================================================================
 * notcard_method() - return notecard's method config based on system config variable svc.nc_method
 *                    Also set if ntn is enabled
 *=======================================================================================================================
 */
const char *notcard_method() {
    if (scv.nc_method == "c") {
        return "cell";
    }

    if (scv.nc_method == "w") {
        return "wifi";
    }

    /* Not supporting ntn only
    if (scv.nc_method == "n") {
        notecard_ntn_enabled = true;
        return "ntn";
    }
    */

    if (scv.nc_method == "cn") {
        notecard_ntn_enabled = true;
        return "cell-ntn";
    }

    if (scv.nc_method == "wc") {
        return "wifi-cell";
    }

    if (scv.nc_method == "wn") {
        notecard_ntn_enabled = true;
        return "wifi-ntn";
    }

    if (scv.nc_method == "wcn") {
        notecard_ntn_enabled = true;
        return "wifi-cell-ntn";
    }

    // This includes unsupported "cw" and "cwn".
    return nullptr;
}

/*
 *=======================================================================================================================
 * notcard_method_terrestrial() - The method without NTN, used when the NTN templates could not be set
 *=======================================================================================================================
 */
const char *notcard_method_terrestrial() {
    if (scv.nc_method == "cn")  return "cell";
    if (scv.nc_method == "wn")  return "wifi";
    if (scv.nc_method == "wcn") return "wifi-cell";
    return notcard_method();
}

/*
 *=======================================================================================================================
 * notecard_update_enable() - Allow firmware downloads from Notehub.
 *
 * Call once during initialization if you want to explicitly enable downloads.
 * This does not initiate synchronization or copy firmware to SD.
 *=======================================================================================================================
 */
bool notecard_update_enable() {
  J *dfuReq = notecard.newRequest("dfu.status");
  if (dfuReq == NULL) {
    Output("NC:UE NEW ERR");
    return false;
  }

  JAddStringToObject(dfuReq, "name", "user");
  JAddBoolToObject(dfuReq, "on", true);

  if (!notecard.sendRequestWithRetry(dfuReq, scv.nc_rr)) {
    Output("NC:UE ERR");
    return false;
  }

  Output("NC:UE ON");
  return true;
}

/*
 *=======================================================================================================================
 * notecard_hub_set() - Send hub.set (product, mode, outbound, inbound) from scv. Used at boot and by NCMODE/NCOBI/NCIBI
 *=======================================================================================================================
 */
bool notecard_hub_set() {
  // =======================================================================================================================
  // hub.set - 
  // Is the Notecard request used to configure how the Notecard identifies itself and communicates with Notehub. 
  // It stores persistent settings in the Notecard, including its Notehub ProductUID, synchronization mode, scheduled 
  // inbound/outbound sync intervals, device serial number, firmware version, and selected advanced power/communication behavior.
  // =======================================================================================================================
  J *hubReq = notecard.newRequest("hub.set");
  if (hubReq == NULL) {
    Output("NC:HSET NEW ERR");
    return (false);
  }

  // Direct Notecard library diagnostic output to the host debug serial port.
  // This is a local host-library setting; it sends no request to, and changes
  // no persistent configuration on, the Notecard.
  JAddStringToObject(hubReq, "product", scv.nc_product.c_str());

  if (scv.nc_mode == "cm") {
    // "continuous" maintains an active network and Notehub connection. 
    // For Cellular Notecards that means keeping the cellular modem powered; 
    // for Wi-Fi devices it maintains association with the AP.
    // Use it for mains-powered devices that need quick remote control, inbound Signals, or low-latency command reception. 
    // It is normally a poor fit for an energy-constrained station because the modem remains active. 
    JAddStringToObject(hubReq, "mode", "continuous");
    JAddNumberToObject(hubReq, "outbound", scv.nc_outbound);
    JAddNumberToObject(hubReq, "inbound",  scv.nc_inbound);
  }
  else if (scv.nc_mode == "mm") {
    // "minimum" blocks automatic connection and synchronization. 
    // The Notecard does not connect simply because it has queued Notes or an inbound timer; 
    // your host MCU must deliberately send hub.sync
    // It is useful when your firmware has its own rigorous power, time-of-day, or sampling policy and you want no autonomous modem wakeups. 
    // However, OTA host and Notecard DFU is unavailable in minimum mode—even if you issue manual syncs—so it is less recoverable for unattended deployments.
    JAddStringToObject(hubReq, "mode", "minimum");
  }
  else {
    // "periodic" is the default after a factory reset. 
    // The Notecard powers its transport radio only when it needs to communicate with Notehub, then powers it down afterward. 
    // This is usually what you want for solar/battery environmental instrumentation.
    JAddStringToObject(hubReq, "mode", "periodic");
    JAddNumberToObject(hubReq, "outbound", scv.nc_outbound);
    JAddNumberToObject(hubReq, "inbound",  scv.nc_inbound);
  }

  // Note that `notecard.sendRequestWithRetry()` always frees the request data
  // structure, and it returns "true" if success or "false" if there is any
  // failure. It is important to use `sendRequestWithRetry()` on the first
  // message from the MCU to the Notecard, because there will always be a
  // hardware race condition on cold boot and the Notecard must be ready to
  // receive and process the message.
  if (notecard.sendRequestWithRetry(hubReq, scv.nc_rr)) {  // Retry for up to 5 seconds
    Output("NC:HSET OK");
    return (true);
  }
  Output("NC:HSET ERR");
  return (false);
}

/*
 *=======================================================================================================================
 * notecard_initialize() - Set "notecard_exists" and initialize if found
 *=======================================================================================================================
 */
void notecard_initialize() {
  Output("NC:INIT");

  if (!I2C_Device_Exist(NOTECARD_I2C_ADDRESS)) {
    Output("NC:NF");
    notecard_exists = false;
    return;
  }

  if (!notecard_scv_validate()) {
    notecard_exists = false;
    return;
  }

  // Notecard does not use N2S. So we should report no n2s file.
  SystemStatusBits &= ~SSB_N2S;  // Turn Off Bit 

  notecard.begin();  // I2C, default address 0x17

  if (SerialConsoleEnabled && scv.nc_debug) {
    notecard.setDebugOutputStream(Serial);  // Echo Notecard request/response traffic to console
  }

  if (!notecard_hub_set()) {
    notecard_exists = false;
    return;
  }

  // =======================================================================================================================
  // card.wireless - Cellular SIM policy
  //   Only when nc_method includes cellular (c, cn, wc, wcn). With nc_method "w" there is no cellular
  //   transport, and on a WiFi-only Notecard there is no modem, so card.wireless can return an error and
  //   stop the Notecard from initializing. nc_esim_method is always set ("p" by default) by
  //   notecard_scv_validate(), so it can not be used to decide this.
  // =======================================================================================================================
  bool nc_cellular = (scv.nc_method == "c")  || (scv.nc_method == "cn") ||
                     (scv.nc_method == "wc") || (scv.nc_method == "wcn");

  if (nc_cellular) {
    J *wirelessReq = notecard.newRequest("card.wireless");
    if (wirelessReq == NULL) {
      Output("NC:CW NEW ERR");
      notecard_exists = false;
      return;
    }

    if (scv.nc_esim_method == "p") {
        JAddStringToObject(wirelessReq, "method", "primary");    // embedded Blues SIM
    }
    else if (scv.nc_esim_method == "s") {
        JAddStringToObject(wirelessReq, "method", "secondary");  // your external SIM
    }
    else if (scv.nc_esim_method == "dps") {
        JAddStringToObject(wirelessReq, "method", "dual-primary-secondary");
    }
    else if (scv.nc_esim_method == "dsp") {
        JAddStringToObject(wirelessReq, "method", "dual-secondary-primary");
    }

    // set the external sim apn
    if (scv.nc_esim_method != "p") {
      JAddStringToObject(wirelessReq, "apn", scv.nc_esim_apn.c_str());
    }

    // Use sendRequestWithRetry() on this first request - the Notecard may still be booting.
    if (notecard.sendRequestWithRetry(wirelessReq, scv.nc_rr)) {  // Retry for up to 5 seconds
        Output("NC:CW OK");
    }
    else {
      notecard_exists = false;
      Output("NC:CW ERR");
      return;
    }
  }
  else {
    Output("NC:CW SKIP NO CELL");
  }

  // =======================================================================================================================
  // card.wifi
  // =======================================================================================================================
  if ((scv.nc_method == "w")  || (scv.nc_method == "wc") ||
      (scv.nc_method == "wn") || (scv.nc_method == "wcn")) {

    J *wifiReq = notecard.newRequest("card.wifi");
    if (wifiReq == NULL) {
      Output("NC:CWF NEW ERR");
      notecard_exists = false;
      return;
    }

    JAddStringToObject(wifiReq, "ssid", scv.nc_wifi_ssid.c_str());
    JAddStringToObject(wifiReq, "password", scv.nc_wifi_pw.c_str());

    if (notecard.sendRequestWithRetry(wifiReq, scv.nc_rr)) {
      Output("NC:CWF OK");
    }
    else {
      notecard_exists = false;
      Output("NC:CWF ERR");
      return;
    }

    notecard_wifi_status();
  }

  // =======================================================================================================================
  // NTN templates - set before card.transport. Notehub must get the templates over cellular/WiFi before
  // any satellite note can be decoded. If a template fails, do not enable NTN this boot.
  // =======================================================================================================================
  const char *method = notcard_method();      // Also sets notecard_ntn_enabled for cn, wn, wcn

  if (notecard_ntn_enabled) {
    bool t_info = notecard_set_t_info();
    bool t_obs  = notecard_set_t_obs();
    if (!t_info || !t_obs) {
      Output("NC:NTN OFF TEMPLATE ERR");
      notecard_ntn_enabled = false;
      method = notcard_method_terrestrial();
      notecard_clr_t_info();                  // Send plain JSON notes this boot, so no template may remain
      notecard_clr_t_obs();
    }
  }
  else {
    // Clear any prior templates, we are not using them (e.g. changed from wcn to wc)
    notecard_clr_t_info();
    notecard_clr_t_obs();
  }

  // =======================================================================================================================
  // card.transport
  // =======================================================================================================================
  J *transportReq = notecard.newRequest("card.transport");
  if (transportReq == NULL) {
    Output("NC:CT NEW ERR");
    notecard_exists = false;
    return;
  }

  JAddStringToObject(transportReq, "method", method);

  if (notecard.sendRequestWithRetry(transportReq, scv.nc_rr)) {
    Output("NC:CT OK");
  }
  else {
    notecard_exists = false;
    Output("NC:CT ERR");
    return;
  }

  // =======================================================================================================================
  // allow host firmware downloads
  // =======================================================================================================================
  notecard_update_enable();
 
  // =======================================================================================================================
  // Provide better voltage reporting when on lipo
  // =======================================================================================================================
  notecard_pi_set_lipo();

  // =======================================================================================================================
  // Turn on dection if we are charging the lipo or not
  // =======================================================================================================================
  notecard_pi_set_charging();

  notecard_hubsync();          // Sends the templates to Notehub over cellular/WiFi (cell-ntn tries cellular first)
  notecard_hubsync_status();

  notecard_exists = true;
}

/*
 *=======================================================================================================================
 * notecard_sync_rtc() - Set the DS3231 from the Notecard's own network-synced clock (card.time), so the
 * RTC never has to be set by hand over serial and can't drift a day off like it did before.
 *
 *   card.time only returns a valid "time" once the Notecard has completed at least one sync with
 *   Notehub, which can take a few seconds after hub.set returns - so this retries briefly rather
 *   than giving up on the first miss. If it never succeeds this boot (e.g. no connectivity yet),
 *   RTC_valid/the clock are simply left as rtc_initialize() already found them, and this is tried
 *   again fresh on the next boot.
 *=======================================================================================================================
 */
bool notecard_rtc_sync() {
  if (!notecard_exists) {
    return (false);
  }

  Output("NC:RTC_SYNC");

  // 2026-01-01 00:00:00 UTC
  constexpr double MIN_EPOCH = 1767225600UL;

  // Ten calendar years: 3652 days, including leap days in 2028 and 2032.
  // Exclusive upper bound: 2036-01-01 00:00:00 UTC
  constexpr double MAX_EPOCH = MIN_EPOCH + (3652UL * 86400UL);

  constexpr int MAX_ATTEMPTS = 5;

  for (int attempt = 0; attempt < MAX_ATTEMPTS; attempt++) {
    J *req = notecard.newRequest("card.time");
    if (req == NULL) {
      Output("NC:RTCS REQ FAIL");
      return (false);
    }

    J *rsp = notecard.requestAndResponse(req);

    if (rsp != NULL) {
      if (!notecard.responseError(rsp) && JHasObjectItem(rsp, "time")) {

        const double value = JGetNumber(rsp, "time");

        notecard.deleteResponse(rsp);
    
        // Validate before converting to an unsigned integer.
        // This also rejects NaN and infinity.
        if (value >= MIN_EPOCH && value < MAX_EPOCH) {
          uint32_t epoch = static_cast<uint32_t>(value);

          rtc.adjust(DateTime(epoch));  // DateTime(uint32_t) takes a Unix epoch directly

          // Test RTC after setting.
          rtc_timestamp();  // Sets the now datetime structures.

          if ((now.year() >= TM_VALID_YEAR_START) &&
              (now.year() <= TM_VALID_YEAR_END) &&
              (now.month() >= 1) &&
              (now.month() <= 12) &&
              (now.day() >= 1) &&
              (now.day() <= 31)) {

            RTC_valid = true;

            sprintf(msgbuf, "NC:RTC SET %s", timestamp);
            Output(msgbuf);

            return (true);
          }
          else {
            // We just set the RTC with a time and date. So we need to invalidate the RTC
            RTC_valid = false;
            Output("NC:RTCS BAD RTC ADJ");
          }
        }
        else {
          // Extracted value failed the date-range check.
          Output("NC:RTCS BAD NC TIME");        
        }
      }
      else {
        // Response contains an error or is missing the time field.
        notecard.deleteResponse(rsp);
        Output("NC:RTCS NO TM RTN");
      }
    }
    else {
      Output("NC:RTCS NO RESP");
    }

    if (attempt + 1 < MAX_ATTEMPTS) {
      Output("NC:RTC_SYNC WAIT");
      if (!RTC_valid) {
        delay(2000);
      }
      else {
        // Delay 2 seconds by doing our background work 
        BackGroundWork();
        BackGroundWork();
      }
    }
  }

  Output("NC:RTCS NF");
  return (false);
}

/*
 *=======================================================================================================================
 * notecard_qtt_obs() - Queue Terrestrial Transmission observation on the Notecard for delivery to Notehub.io
 *
 * We already built a valid JSON observation string, so we simply hand that same string to the Notecard as the note body.
 * Notecard buffers notes in its own flash whenever the network is unavailable and delivers them once connectivity 
 * returns, so no need 2 send
 *=======================================================================================================================
 */
void notecard_qtt_obs(char *obs) {
  if (!notecard_exists) {
    return;
  }

  // Parse the observation first - if it is not valid JSON don't queue an empty note
  J *body = JParse(obs);
  if (body == NULL) {
    Output("NC:QTTO JSON ERR");
    return;
  }

  J *req = notecard.newRequest("note.add");
  if (req == NULL) {
    Output("NC:QTTO NEWERR");
    JDelete(body);              // Not attached to a request yet, so we must free it
    return;
  }

  JAddStringToObject(req, "file", scv.nc_qo_obs.c_str());
  JAddItemToObject(req, "body", body);   // req now owns body, freed with req

  if ((scv.nc_mode == "mm") || (scv.nc_outbound == 0)) { 
    // Minimum Mode - we are responsible for calling hub.sync, aka synchronize with Notehub now
    // No periodic schedule set to connect and transmit, so we must call hub.sync

    // Setting sync to true in request tells the Notecard to initiate synchronization 
    // immediately, rather than waiting for the normal outbound schedule
    JAddBoolToObject(req, "sync", true);
  }

  // requestAndResponse() always frees req, even on failure - same contract as sendRequest(),
  // but it hands us the Notecard's JSON reply instead of just a bool.
  J *rsp = notecard.requestAndResponse(req);
  if (rsp == NULL) {
    Output("NC:QTTO ERR");
    return;
  }

  if (notecard.responseError(rsp)) {
    Output("NC:QTTO ERR");
    JDelete(rsp);
    return;
  }

  // note.add replies {"total": N} - the number of Notes now in the Notefile.
  // Since the note we just queued is the newest, its queue position is N (FIFO, oldest syncs first).
  int qpos = JGetInt(rsp, "total");
  JDelete(rsp);

  if (qpos > 0) {
    char buf[24];
    snprintf(buf, sizeof(buf), "NC:QTTO QPOS %d", qpos);
    Output(buf);
  }
}

/*
 *=======================================================================================================================
 * notecard_qtt_info() - Queue Terrestrial Transmission info on the Notecard for delivery to Notehub.io
 *
 * We already built a valid JSON observation string, so we simply hand that same string to the Notecard as the note body.
 * Notecard buffers notes in its own flash whenever the network is unavailable and delivers them once connectivity 
 * returns, so no need 2 send
 *=======================================================================================================================
 */
void notecard_qtt_info(char *info) {
  if (!notecard_exists) {
    return;
  }

  // Parse the info first - if it is not valid JSON don't queue an empty note
  J *body = JParse(info);
  if (body == NULL) {
    Output("NC:QTTI JSON ERR");
    return;
  }

  J *req = notecard.newRequest("note.add");
  if (req == NULL) {
    Output("NC:QTTI NEW ERR");
    JDelete(body);              // Not attached to a request yet, so we must free it
    return;
  }

  JAddStringToObject(req, "file", scv.nc_qo_info.c_str());
  JAddItemToObject(req, "body", body);   // req now owns body, freed with req

  // Lets force the transmission of info to nothub, ignoring mode and queuing policies
  JAddBoolToObject(req, "sync", true);

  // requestAndResponse() always frees req, even on failure - same contract as sendRequest(),
  // but it hands us the Notecard's JSON reply instead of just a bool.
  J *rsp = notecard.requestAndResponse(req);
  if (rsp == NULL) {
    Output("NC:QTTI ERR");
    return;
  }

  if (notecard.responseError(rsp)) {
    Output("NC:QTTI ERR");
    JDelete(rsp);
    return;
  }

  // note.add replies {"total": N} - the number of Notes now in the Notefile.
  // Since the note we just queued is the newest, its queue position is N (FIFO, oldest syncs first).
  int qpos = JGetInt(rsp, "total");
  JDelete(rsp);

  if (qpos > 0) {
    char buf[24];
    snprintf(buf, sizeof(buf), "NC:QTTI QPOS %d", qpos);
    Output(buf);
  }
}

#endif // ENABLE_NOTECARD