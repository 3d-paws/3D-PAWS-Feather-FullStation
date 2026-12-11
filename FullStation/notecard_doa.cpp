/*
 * ======================================================================================================================
 *  notecard_doa.cpp - Handle Notecard DO Action Functions
 * ======================================================================================================================
 */
#include "include/features.h"
#if ENABLE_NOTECARD

#include "include/qc.h"
#include "include/support.h"
#include "include/output.h"
#include "include/time.h"
#include "include/nvcf.h"
#include "include/eeprom.h"
#include "include/feather.h"
#include "include/info_notecard.h"
#include "include/main.h"
#include "include/sdcard.h"
#include "include/sensor_rgop.h"
#include "include/derived.h"
#include "include/notecard.h"
#include "include/notecard_doa.h"
#include "include/notecard_dfu.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
unsigned long nc_doa_check_time=300000; // 5 minutes after boot ask note card if there is a DOA, value 5*60*1000 ms
static bool doa_reboot = false;   // Set when a DOA changed hardware setup that only setup() applies

/*
 * doa_save_reboot() - Save config, then reboot after this batch of DOAs so setup() applies it
 *   (interrupts, AS5600, OP1/OP2 pins, AQS power, MSLP and the NTN obs template). Only setup() configures these.
 *   Reboot even if the save failed: setup() reloads whichever config was stored (SD if it has one, else EEPROM),
 *   so the station never runs with a change only half applied. saveConfig() is false with no SD card even when
 *   EEPROM saved, so that case must reboot too.
 */
static void doa_save_reboot() {
  if (saveConfig()) {
    Output ("NVSave:OK");
  }
  else {
    Output ("NVSave:ERR, REBOOT RELOADS STORED CFG");
  }
  doa_reboot = true;
}

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * doa_parse_int() - Parse a whole-number DoA argument.
 *   Valid only if printing the number back gives the same text, so "05", "+5", " 5", "5.0" and "5x" are
 *   rejected (same rule as the docs, NoteHubDoActions.md "Parameter formatting rules").
 * ======================================================================================================================
 */
static bool doa_parse_int(const char *s, int *out) {
  char buf[12];
  int v = atoi(s);
  snprintf(buf, sizeof(buf), "%d", v);
  if (strcmp(buf, s) != 0) {
    return (false);
  }
  *out = v;
  return (true);
}

/*
 * ======================================================================================================================
 * notecard_doa_perform() - Do, DoAction Request
 * ======================================================================================================================
 */
void notecard_doa_perform(const char *s) {
  if (!strcmp(s, "REBOOT")) {  // Reboot - We loose untransmitted observations. But they are save to SD.
    Output("DOA:REBOOT");     // Do a SEND before a REBOOT to address the abive issue.
    EEPROM_SaveUnreportedRain();
    delay(1000);

    DeviceReset();
  }

  else if (!strcmp(s, "INFO")) {  // Send System Information
    Output("DOA:INFO");
    INFO_Do_NoteCard();
    notecard_hubsync();
  }

  else if (!strcmp(s, "SEND")) {  // Send OBS Now
    Output("DOA:SEND");
    notecard_hubsync();  
  }

  else if (!strcmp(s, "CRT")) { // Clear Rain Totals
    uint32_t current_time = rtc_unixtime();
    Output("DOA:CRT");
    EEPROM_ClearRainTotals(current_time);
    // Display EEPROM Information 
    // EEPROM_Dump();   
  }

  else if (!strcmp(s, "CNV")) { // Clear NV Config Files
    Output("DOA:CNV");
    nv_deleteConfigIfCnvFileExists(); // this does not return if all went well
  }

  else if (!strcmp(s, "NOWIND")) { 
    Output("DOA:NOWIND");
    scv.wind=false;
    doa_save_reboot();
  }

  else if (!strcmp(s, "DOWIND")) {
    Output("DOA:DOWIND");
    scv.wind=true;
    doa_save_reboot();
  }

  else if (!strcmp(s, "NORAIN")) { 
    Output("DOA:NORAIN");
    scv.rg1=false;
    doa_save_reboot();
  }

  else if (!strcmp(s, "DORAIN")) { 
    Output("DOA:DORAIN");
    scv.rg1=true;
    doa_save_reboot();
  }

  // op1: null,raw,d5m,d10m,rg2      
  // op2: null,raw,voltaic
  else if (!strcmp(s, "OP1D5M")) { // Set 5M Distance Sensor State File
    Output("DOA:OP1D5M");
    scv.op1 = "d5m";
    dg_resolution_adjust = 1.25;
    doa_save_reboot();
  }

  else if (!strcmp(s, "OP1D10M")) { // Set OP1 State File to 10m Distance 
    Output("DOA:OP1D10M");
    scv.op1 = "d10m";
    dg_resolution_adjust = 2.5;
    pinMode(OP1_PIN, INPUT);
    doa_save_reboot();
  }

  else if (!strcmp(s, "OP1RAIN")) { // Set OP1 State File to Rain
    Output("DOA:OP1RAIN");
    scv.op1 = "rg2";
    dg_resolution_adjust = 2.5;
    doa_save_reboot();
  }

  else if (!strcmp(s, "OP1RAW")) { // Set OP1 State File to Raw
    Output("DOA:OP1RAW");
    scv.op1 = "raw";
    dg_resolution_adjust = 2.5;
    pinMode(OP1_PIN, INPUT);
    doa_save_reboot();
  }

  else if (!strcmp(s, "OP1CLR")) {
    Output("DOA:OP1CLR");
    scv.op1 = "null";
    dg_resolution_adjust = 2.5;
    doa_save_reboot();
  }

  else if (!strcmp(s, "OP2RAW")) { // Set OP2 State File to Raw
    Output("DOA:OP2RAW");
    scv.op2 = "raw";
    pinMode(OP2_PIN, INPUT);
    doa_save_reboot();
  }

  else if (!strcmp(s, "OP2VBV")) { // Set OP2 State File to Voltaic Battery Voltage
    Output("DOA:OP2VBV");
    scv.op2 = "voltaic";
    pinMode(OP2_PIN, INPUT);
    doa_save_reboot();
  }
    
  else if (!strcmp(s, "OP2CLR")) { // Clear OP2 State Files
    Output("DOA:OP2CLR");
    scv.op2 = "null";
    doa_save_reboot();
  }

  else if (strncmp(s, "OBSI:", 5) == 0) { // Pattern start of string aka 0 offset
    Output("DOA:OBSI");
    int interval;
    if (doa_parse_int(s + 5, &interval) && ((interval >= 1)) && (interval <= 60)) {
      scv.obsi = interval; // Set running value of elevation
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
    }
    else {
      Output("DOA:OBSI, INVALID INTERVAL");            
    }
  }

  else if (!strcmp(s, "OPTAQS")) { // Enable Air Quality Station
    Output("DOA:OPTAQS");
    scv.aqs = true;
    doa_save_reboot();
  }

  else if (!strcmp(s, "OPTFS")) { // Enable Full Station
    Output("DOA:OPTFS");
    uint32_t current_time = rtc_unixtime();
    EEPROM_ClearRainTotals(current_time);
    scv.aqs = false;
    doa_save_reboot();
  }

  else if (strncmp(s, "SETELEV:", 8) == 0) { // Pattern start of string aka 0 offset
    Output("DOA:SETELEV");
    int elevation;
    if (doa_parse_int(s + 8, &elevation) && 
        ((elevation == QC_ERR_ELEV) || ((elevation >= QC_MIN_ELEV)) && (elevation <= QC_MAX_ELEV))) {
      scv.elevation = elevation; // Set running value of elevation
      doa_save_reboot();         // setup() runs mslp_initialize(), then notecard_initialize() rebuilds the NTN obs template
    }
    else {
      Output("DOA:SETELEV, INVALID ELEV#");           
    }
  }

  else if (strncmp(s, "SETRTRO:", 8) == 0) { // Pattern start of string aka 0 offset
    Output("DOA:SETRTRO");
    int hour = 0;
    int minute = 0;
    bool valid = false;

    const char *rest = s + 8;          // get part after "SETRTRO:"
    const char *colon = strchr(rest, ':');

    // Whole text must match: H or H:MM. Trailing text such as "7x" or "7:30abc" is rejected.
    // The hour follows the doa_parse_int() rules (no "+", spaces or leading zeros).
    if (colon == NULL) {
      // Just H format (minute = 0)
      if (doa_parse_int(rest, &hour) && (hour >= 0) && (hour <= 23)) {
        valid = true;
      }
    }
    else {
      // H:MM format - validate quarter-hour. "0" and "00" are both accepted for the top of the hour.
      char hbuf[4];
      size_t hlen = (size_t)(colon - rest);
      const char *m = colon + 1;
      if ((hlen > 0) && (hlen < sizeof(hbuf))) {
        memcpy(hbuf, rest, hlen);
        hbuf[hlen] = 0;
        if (doa_parse_int(hbuf, &hour) && (hour >= 0) && (hour <= 23)) {
          if      (!strcmp(m, "0") || !strcmp(m, "00")) { minute = 0;  valid = true; }
          else if (!strcmp(m, "15"))                    { minute = 15; valid = true; }
          else if (!strcmp(m, "30"))                    { minute = 30; valid = true; }
          else if (!strcmp(m, "45"))                    { minute = 45; valid = true; }
        }
      }
    }

    // Save to SD and set config values
    if (valid) {
      scv.rtro_hour = hour;
      scv.rtro_minute = minute;
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
    }
    else {
      snprintf(msgbuf, sizeof(msgbuf), "DOA:SETRTRO:%.16s INVALID", rest);   // Show what was sent, not a parsed guess
      Output (msgbuf);
    }
  }

  // NoteCard Settings Do Actions
    else if (strncmp(s, "NCMODE:", 7) == 0) {
    // Notecard's cloud connection mode (continuous,periodic)
    Output("DOA:NCMODE");
    const char *rest = s + 7;          // get part after "NCMODE:"
    // Only going to allow pm=Periodic Mode and cm=Continuous Mode options

    if (!strcmp(rest, "pm") || !strcmp(rest, "cm")) { // Not letting you turn this off  or set greater than a day
      scv.nc_mode = rest;              // scv.nc_mode is still a String (config struct)
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
      notecard_hub_set();   // Apply new mode to the Notecard now, not at next reboot
    }
    else {
      Output("DOA:NCMODE, INVALID INTERVAL");            
    }
  }
  else if (strncmp(s, "NCOBI:", 6) == 0) {
    // Schedule Notecard's sending of queued .qo Notes and send on the scheduled interval
    Output("DOA:NCOBI");
    int interval;
    if (doa_parse_int(s + 6, &interval) && ((interval >= 1)) && (interval <= 1440)) { // Not letting you turn this off  or set greater than a day
      scv.nc_outbound = interval;
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
      notecard_hub_set();   // Apply new outbound interval now
    }
    else {
      Output("DOA:NCOBI, INVALID INTERVAL");            
    }
  }
  else if (strncmp(s, "NCIBI:", 6) == 0) {
    // Schedule Notecard's periodic check for inbound commands & configurations
    Output("DOA:NCIBI");
    int interval;
    if (doa_parse_int(s + 6, &interval) && ((interval >= 1)) && (interval <= 1440)) { // Not letting you turn this off  or set greater than a day
      scv.nc_inbound = interval;
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
      notecard_hub_set();   // Apply new inbound interval now
    }
    else {
      Output("DOA:NCIBI, INVALID INTERVAL");            
    }
  }
  else if (strncmp(s, "NCDFUI:", 7) == 0) {
    // Schedule device to check notecard for a Device Firmware Update
    Output("DOA:NCDFUI");
    int interval;
    if (doa_parse_int(s + 7, &interval) && ((interval >= 1)) && (interval <= 1440)) {
      scv.nc_dfu = interval;
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
      nc_dfu_check_time = millis() + (scv.nc_dfu * 60 * 1000);
    }
    else {
      Output("DOA:NCDFUI, INVALID INTERVAL");            
    }
  }
  else if (strncmp(s, "NCDOAI:", 7) == 0) {
    // Schedule device to check notecard for a Do Action commands
    Output("DOA:NCDOAI");
    int interval;
    if (doa_parse_int(s + 7, &interval) && ((interval >= 1)) && (interval <= 1440)) { 
      scv.nc_doa = interval;
      (saveConfig()) ? Output ("NVSave:OK") : Output ("NVSave:ERR");
      // nc_doa_check_time = millis() + (scv.nc_doa * 60 * 1000); // This happens in notecard_doa_check()
    }
    else {
      Output("DOA:NCDOAI, INVALID INTERVAL");            
    }
  }
  else {
    Output("DOA:UKN"); 
  }
}

/*
 * ======================================================================================================================
 * notecard_doa_ready() - Process up to 3 Notes from doaction.qi per call.
 * Each Note is deleted when retrieved, BEFORE its action is performed.
 * Budget roughly 50–200 ms per iteration want to stay under 1 second
 * ======================================================================================================================
 */
void notecard_doa_ready() {
  const unsigned int maxNotesPerCall = 3;

  for (unsigned int i = 0; i < maxNotesPerCall; ++i) {
    J *req = notecard.newRequest("note.get");
    if (req == NULL) {
      Output("DOA Check: Could not create request");
      return;
    }

    JAddStringToObject(req, "file", "doaction.qi");
    JAddBoolToObject(req, "delete", true); // Remove Note when retrieved

    J *rsp = notecard.requestAndResponse(req);
    if (rsp == NULL) {
      Output("DOA Check:No response from NC");
      return;
    }

    const char *err = JGetString(rsp, "err");

    if (err != NULL && err[0] != '\0') {
      // An empty inbound queue is normal, not a connection failure.
      if (strstr(err, "{note-noexist}") == NULL) {
        snprintf(msgbuf, sizeof(msgbuf), "DOA NC Error: %s", err);
        Output(msgbuf);
      }

      notecard.deleteResponse(rsp);
      return;
    }

    J *body = JGetObject(rsp, "body");

    if (body != NULL) {
      const char *value = JGetString(body, "DO");

      if (value != NULL && value[0] != '\0') {
        notecard_doa_perform(value);   // value points into rsp, which is deleted after this returns
      }
      else {
        Output("DOA: Missing, empty, or non-string DO field");
      }
    }
    else {
      Output("DOA: No body in Note");
    }

    notecard.deleteResponse(rsp);
  }

  Output("DOA: 3-Note limit reached; will check again next call");
}

/*
 * ======================================================================================================================
 * notecard_doa_sync_wait() - Before a DOA reboot with NTN enabled, sync queued obs/info notes to Notehub and wait.
 *
 *   The reboot re-applies the compact templates on obs.qo and info.qo. Notes still queued under the old template
 *   would be lost or mis-decoded, so push them out first. hub.sync does not wait, so poll file.changes.pending
 *   for obs.qo and info.qo every ~5 s until nothing is pending, the sync reports an alert, or DOA_SYNC_WAIT_MS
 *   passes. BackGroundWork() keeps wind/rain/PM sampling and the heartbeat going while we wait.
 *   The caller reboots whatever the result.
 * ======================================================================================================================
 */
#define DOA_SYNC_WAIT_MS   120000UL   // Max time to wait for the sync before rebooting anyway
#define DOA_SYNC_POLL_MS     5000UL   // Time between pending checks

static void notecard_doa_sync_wait() {
  Output("DOA:SYNC");

  if (!notecard_hubsync()) {
    Output("DOA:SYNC ERR");
    return;
  }

  uint32_t start = millis();
  while ((uint32_t)(millis() - start) < DOA_SYNC_WAIT_MS) {
    // Let the sync run. BackGroundWork() takes about 1 second each call.
    uint32_t poll_start = millis();
    while ((uint32_t)(millis() - poll_start) < DOA_SYNC_POLL_MS) {
      BackGroundWork();
    }

    // Any notes still waiting to go out in obs.qo or info.qo?
    J *req = notecard.newRequest("file.changes.pending");
    if (req == NULL) {
      Output("DOA:SYNC NEW ERR");
      return;
    }
    J *files = JCreateArray();
    if (files != NULL) {
      JAddItemToArray(files, JCreateString(scv.nc_qo_obs.c_str()));
      JAddItemToArray(files, JCreateString(scv.nc_qo_info.c_str()));
      JAddItemToObject(req, "files", files);
    }

    // requestAndResponse() takes ownership of req. We must delete rsp.
    J *rsp = notecard.requestAndResponse(req);
    if (rsp == NULL) {
      Output("DOA:SYNC RSP ERR");
      return;
    }
    if (JHasObjectItem(rsp, "err")) {
      Output("DOA:SYNC PEND ERR");
      notecard.deleteResponse(rsp);
      return;
    }
    bool pending = JGetBool(rsp, "pending");
    int  changes = JGetInt(rsp, "changes");
    notecard.deleteResponse(rsp);

    if (!pending) {
      Output("DOA:SYNC OK");
      return;
    }
    snprintf(msgbuf, sizeof(msgbuf), "DOA:SYNC PEND %d", changes);
    Output(msgbuf);

    // Stop waiting if the sync failed (alert) - the notes stay queued on the Notecard
    J *sreq = notecard.newRequest("hub.sync.status");
    if (sreq != NULL) {
      J *srsp = notecard.requestAndResponse(sreq);
      if (srsp != NULL) {
        bool alert = JGetBool(srsp, "alert");
        notecard.deleteResponse(srsp);
        if (alert) {
          Output("DOA:SYNC ALRT");
          return;
        }
      }
    }
  }
  Output("DOA:SYNC TIMEOUT");
}

/*
 * ======================================================================================================================
 * notecard_doa_check() - Check for inbound do action note in queue doaction.qi. Delete note after transfer.
 *   If a DOA set doa_reboot, reboot so setup() applies the change. With NTN enabled, first sync and wait
 *   (notecard_doa_sync_wait) so notes queued under the current templates reach Notehub.
 * ======================================================================================================================
 */
void notecard_doa_check() {
  if (notecard_exists && scv.nc_doa && ((int32_t)(millis() - nc_doa_check_time) >= 0)) {
    Output("DOA:Check");
    notecard_doa_ready();
    nc_doa_check_time = millis() + (scv.nc_doa * 60 * 1000);

    if (doa_reboot) {
      // Hardware setup changed (wind, rain, OP1, OP2, AQS). Only setup() applies it, so reboot.
      Output("DOA:RBT CFG");
      if (notecard_ntn_enabled) {
        notecard_doa_sync_wait();
      }
      EEPROM_SaveUnreportedRain();
      delay(1000);
      DeviceReset();
    }
  }
}

#endif // ENABLE_NOTECARD