/*
 * ======================================================================================================================
 *  notecard_ntn_obs.cpp - Notecard Compact Template Functions (NTN) for observations
 *
 *  When an NTN method (cn, wn, wcn) is set, notecard_initialize() puts a compact template on the obs
 *  queue. Every note added to a templated queue must match it, whichever transport the Notecard uses.
 *  The info queue template is in notecard_ntn_info.cpp.
 * ======================================================================================================================
 */
#include "include/features.h"
#if ENABLE_NOTECARD

#include "include/support.h"
#include "include/output.h"
#include "include/nvcf.h"
#include "include/sensor_bmp.h"
#include "include/sensor_sht.h"
#include "include/sensor_mcp.h"
#include "include/sensor_htu.h"
#include "include/sensor_pm25aqi.h"
#include "include/sensor_tlw.h"
#include "include/sensor_bh1750.h"
#include "include/sensor_ltr390.h"
#include "include/derived.h"
#include "include/sensor_rgop.h"
#include "include/main.h"
#include "include/notecard.h"
#include "include/notecard_ntn_obs.h"
#include "include/obs.h"

/*
 * ======================================================================================================================
 * nc_add_template_body() - build template body from active sensors
 * 
 * Template value | Compact type            | C/C++ equivalent      | Typical range / use 
 * -------------- | ----------------------- | --------------------- | ---------------------------------------------------
 * 11             | 1-byte signed integer   | int8_t                | −128 to 127 
 * 12             | 2-byte signed integer   | int16_t               | −32,768 to 32,767
 * 14             | 4-byte signed integer   | int32_t               | −2,147,483,648 to 2,147,483,647
 * 18             | 8-byte signed integer   | int64_t               | Very large signed counters/timestamps
 * 21             | 1-byte unsigned integer | uint8_t               | 0 to 255
 * 22             | 2-byte unsigned integer | uint16_t              | 0 to 65,535
 * 24             | 4-byte unsigned integer | uint32_t              | 0 to 4,294,967,295
 * 28             | 8-byte unsigned integer | uint64_t              | Very large non-negative counters
 * 14.1           | 4-byte float            | float / float32_t     | Sensor values with fractions
 * 18.1           | 8-byte float            | double / float64_t    | Higher precision, 8-byte cost
 * true           | Boolean                 | bool                  | true or false
 * "text"         | String                  | const char * / string | Variable length; avoid for satellite-critical telemetry
 * ======================================================================================================================
 */
void nc_add_template_body(J *body) {

  JAddNumberToObject(body, "ts", 24);           // 4 byte unsigned
  JAddNumberToObject(body, "bv", 14.1);         // 4 byte float
  JAddNumberToObject(body, "hth", 24);          // 4 byte unsigned, bit field (unsigned long)

  if (!scv.aqs) {
    // Rain Gauge 1 - Each tip is 0.2mm of rain
    if (scv.rg1) {
      JAddNumberToObject(body, "rg1", 14.1);
      JAddNumberToObject(body, "rgt1", 14.1);
      JAddNumberToObject(body, "rgp1", 14.1);
    }

    // Rain Gauge 2 - Each tip is 0.2mm of rain
    if (nv_op1_state() == OP1_STATE_RAIN) {
      JAddNumberToObject(body, "rg2", 14.1);
      JAddNumberToObject(body, "rgt2", 14.1);
      JAddNumberToObject(body, "rgp2", 14.1);
    }
 
    // OP1 Raw
    if (nv_op1_state() == OP1_STATE_RAW) {   
      JAddNumberToObject(body, "op1r", 14.1);
    }

    // OP1 Distance
    if ((nv_op1_state() == OP1_STATE_DIST_5M) || (nv_op1_state() == OP1_STATE_DIST_10M)) {
      JAddNumberToObject(body, "ds", 14.1);
      JAddNumberToObject(body, "dsr", 14.1);
    }

    // OP2 Raw
    if (nv_op2_state() == OP2_STATE_RAW) {
      JAddNumberToObject(body, "op2r", 14.1);
    }

    // OP2 Voltaic Battery Voltage
    if (nv_op2_state() == OP2_STATE_VOLTAIC) {
      JAddNumberToObject(body, "vbv", 14.1);
      JAddNumberToObject(body, "vpc", 14.1);
    }

    // Wind
    if (scv.wind) {
      JAddNumberToObject(body, "ws", 14.1); // Wind Speed
      JAddNumberToObject(body, "wd", 12);   // Wind Direction -2 Byte signed
      JAddNumberToObject(body, "wg", 14.1); // Wind Gust
      JAddNumberToObject(body, "wgd", 12);  // Wind Gust Direction (Global) -2 Byte signed
    }
  }

  // Air Quality
  if (PM25AQI_exists) {
    JAddNumberToObject(body, "pm1e10", 12);   // Integer counts, -999 on error - 2 byte signed
    JAddNumberToObject(body, "pm1e25", 12);
    JAddNumberToObject(body, "pm1e100", 12);
    JAddNumberToObject(body, "pm1s25", 12);
  }

  // BMP1
  if (BMP_1_exists) {
    JAddNumberToObject(body, "bt1", 14.1);  // BMP1 Temperature
    JAddNumberToObject(body, "bp1", 14.1);  // BMP1 Preasure
  }
  // BMP2
  if (BMP_2_exists) {
    JAddNumberToObject(body, "bt2", 14.1);  // BMP2 Temperature
    JAddNumberToObject(body, "bp2", 14.1);  // BMP2 Preasure

  }

  // SHT1
  if (SHT_1_exists) {
    JAddNumberToObject(body, "st1", 14.1);  // SHT1 Temperature
    JAddNumberToObject(body, "sh1", 14.1);  // SHT1 Humidity
  }
  // SHT2
  if (SHT_2_exists) {
    JAddNumberToObject(body, "st2", 14.1);  // SHT2 Temperature
    JAddNumberToObject(body, "sh2", 14.1);  // SHT2 Humidity
  }

  if (MCP_1_exists) {
    JAddNumberToObject(body, "mt1", 14.1);
  }
  if (MCP_2_exists) {
    JAddNumberToObject(body, "mt2", 14.1);
  }
  if (MCP_3_exists) {
    JAddNumberToObject(body, "gt1", 14.1);  // Globe Temperature 1 (MCP 3)
  }
  if (MCP_4_exists) {
    JAddNumberToObject(body, "gt2", 14.1);  // Globe Temperature 2 (MCP 4)
  }  
  if (HTU_exists) {
    JAddNumberToObject(body, "ht1", 14.1);
    JAddNumberToObject(body, "hh1", 14.1);
  }
  if (TLW_exists) {
    JAddNumberToObject(body, "tlww", 14.1);
    JAddNumberToObject(body, "tlwt", 14.1);
  }

  // DFRobot BH1750 Ambient Light
  if (BH1750_exists) {
    JAddNumberToObject(body, "bhlx", 14.1);
  }

  // LTR390 UV
  if (LTR390_exists) {
    JAddNumberToObject(body, "ltruvc", 14);  // 4 byte signed, 0-1,048,575 counts, -999 on error
    JAddNumberToObject(body, "ltruvi", 14.1);
  }

  // Heat Index Temperature
  if (HI_exists) {
    JAddNumberToObject(body, "hi", 14.1);   
  }
  
  // Wet Bulb Temperature
  if (WBT_exists) {
    JAddNumberToObject(body, "wbt", 14.1);   
  }

  // Wet Bulb Globe Temperature
  if (WBGT_exists) {
    JAddNumberToObject(body, "wbgt", 14.1);
  }

  if (MSLP_exists) {
    JAddNumberToObject(body, "mslp", 14.1);
  }

  // Not templated: Tinovi Soil Moisture on mux (tsm*-N) and Dallas temperatures on mux (dstN).
  // Their tag names depend on the channel. notecard_qnt_obs() leaves them out.
  // Keep nc_ntn_ids[] in step with the tags added here.
}

/*
 *=======================================================================================================================
 * notecard_set_t_obs() - Set template for obs messages
 *=======================================================================================================================
 */
bool notecard_set_t_obs() {
  Output("NC:STO");
  // Create OBS template
  J *TemplateReq_Info = notecard.newRequest("note.template");
  if (TemplateReq_Info == NULL) {
    Output("NC:STO NEW ERR");
    return(false);
  }
  JAddStringToObject(TemplateReq_Info, "file", scv.nc_qo_obs.c_str());
  JAddStringToObject(TemplateReq_Info, "format", "compact");
  JAddNumberToObject(TemplateReq_Info, "port", scv.nc_qo_port_obs);

  J *body = JAddObjectToObject(TemplateReq_Info, "body");
  if (body == NULL) {
    Output("NC:STO BODY ERR");
    JDelete(TemplateReq_Info);            // Not sent yet, so we must free it
    return (false);
  }
  // Fields come from the sensors found at boot. notecard_qnt_obs() only adds tags that are in nc_ntn_ids[],
  // and nc_add_template_body() adds the same tags for the sensors that exist, so every note matches.
  // A setting that changes which sensors report (OP1/OP2, wind, rain, SETELEV) reboots, so this runs again.
  nc_add_template_body(body);

  if (notecard.sendRequestWithRetry(TemplateReq_Info, scv.nc_rr)) {  // Retry for up to 5 seconds
    Output("NC:STO OK");
  }
  else {
    Output("NC:STO ERR");
    return (false);
  }
  return (true);
}

/*
 *=======================================================================================================================
 * notecard_clr_t_obs() - Set template for obs messages
 *=======================================================================================================================
 */
bool notecard_clr_t_obs() {
  Output("NC:CTO");
  // Clear OBS template
  J *TemplateReq_Info = notecard.newRequest("note.template");
  if (TemplateReq_Info == NULL) {
    Output("NC:CTO NEW ERR");
    return(false);
  }
  JAddStringToObject(TemplateReq_Info, "file", scv.nc_qo_obs.c_str());

  if (notecard.sendRequestWithRetry(TemplateReq_Info, scv.nc_rr)) {  // Retry for up to 5 seconds
    Output("NC:CTO OK");
  }
  else {
    Output("NC:CTO ERR");
    return (false);
  }
  return (true);
}

/*
 *=======================================================================================================================
 * nc_ntn_ids[] - Observation tags that nc_add_template_body() can put in the compact template.
 *   Keep in step with nc_add_template_body(). Mux tags (dstN, tsm*-N) are not templated and are left out.
 *=======================================================================================================================
 */
static const char *nc_ntn_ids[] = {
  "rg1","rgt1","rgp1","rg2","rgt2","rgp2","op1r","ds","dsr","op2r","vbv","vpc",
  "ws","wd","wg","wgd","pm1e10","pm1e25","pm1e100","pm1s25",
  "bt1","bp1","bt2","bp2","st1","sh1","st2","sh2","mt1","mt2","gt1","gt2",
  "ht1","hh1","tlww","tlwt","bhlx","ltruvc","ltruvi","hi","wbt","wbgt","mslp"
};

static bool nc_ntn_id(const char *id) {
  for (size_t i=0; i<sizeof(nc_ntn_ids)/sizeof(nc_ntn_ids[0]); i++) {
    if (strcmp(id, nc_ntn_ids[i]) == 0) {
      return true;
    }
  }
  return false;
}

/*
 *=======================================================================================================================
 * notecard_qnt_obs() - Queue a compact (templated) observation. Used when NTN is enabled (cn, wn, wcn): obs.qo has
 *   a compact template, so every note in it must match it, whichever transport the Notecard uses (cell, wifi or
 *   satellite). Body is {"ts":unix,"bv":f,"hth":u, tag:value ...}. No devid/at text, Notehub knows the device.
 *=======================================================================================================================
 */
void notecard_qnt_obs() {
  if (!notecard_exists || !obs.inuse) {
    return;
  }

  J *req = notecard.newRequest("note.add");
  if (req == NULL) {
    Output("NC:QNTO NEW ERR");
    return;
  }
  JAddStringToObject(req, "file", scv.nc_qo_obs.c_str());

  J *body = JAddObjectToObject(req, "body");
  if (body == NULL) {
    Output("NC:QNTO BODY ERR");
    JDelete(req);                         // Not sent yet, so we must free it
    return;
  }

  JAddNumberToObject(body, "ts",  (double)(uint32_t) obs.ts);
  JAddNumberToObject(body, "bv",  obs.bv);
  JAddNumberToObject(body, "hth", (double) obs.hth);

  int skipped = 0;
  for (int s=0; s<MAX_SENSORS; s++) {
    if (!obs.sensor[s].inuse) continue;
    if (!nc_ntn_id(obs.sensor[s].id)) {   // Not in template (mux sensors)
      skipped++;
      continue;
    }
    switch (obs.sensor[s].type) {
      case F_OBS : JAddNumberToObject(body, obs.sensor[s].id, obs.sensor[s].f_obs); break;
      case I_OBS : JAddNumberToObject(body, obs.sensor[s].id, obs.sensor[s].i_obs); break;
      case U_OBS : JAddNumberToObject(body, obs.sensor[s].id, (double) obs.sensor[s].u_obs); break;
      default    : skipped++; break;
    }
  }
  if (skipped) {
    char buf[24];
    snprintf(buf, sizeof(buf), "NC:QNTO SKIP %d", skipped);
    Output(buf);
  }

  if ((scv.nc_mode == "mm") || (scv.nc_outbound == 0)) {
    // Minimum Mode - same rule as notecard_qtt_obs(), ask the Notecard to sync now
    JAddBoolToObject(req, "sync", true);
  }

  // requestAndResponse() always frees req, even on failure
  J *rsp = notecard.requestAndResponse(req);
  if (rsp == NULL) {
    Output("NC:QNTO ERR");
    return;
  }

  if (notecard.responseError(rsp)) {
    // Show the Notecard's reason, e.g. a body/template mismatch or too big for the transport
    char buf[64];
    const char *err = JGetString(rsp, "err");
    snprintf(buf, sizeof(buf), "NC:QNTO ERR %s", (err != NULL) ? err : "");
    Output(buf);
    JDelete(rsp);
    return;
  }

  // note.add replies {"total": N} - the number of Notes now in the Notefile.
  int qpos = JGetInt(rsp, "total");
  JDelete(rsp);

  if (qpos > 0) {
    char buf[24];
    snprintf(buf, sizeof(buf), "NC:QNTO QPOS %d", qpos);
    Output(buf);
  }
}

#endif // ENABLE_NOTECARD
