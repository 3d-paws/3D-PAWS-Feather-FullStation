/*
 * ======================================================================================================================
 *  notecard_ntn_info.cpp - Notecard Compact Template Functions (NTN) for info messages
 *
 *  When an NTN method (cn, wn, wcn) is set, notecard_initialize() puts a compact template on the info
 *  queue. Every note added to a templated queue must match it, whichever transport the Notecard uses.
 *  The obs queue template is in notecard_ntn_obs.cpp.
 * ======================================================================================================================
 */
#include "include/features.h"
#if ENABLE_NOTECARD

#include "include/support.h"
#include "include/output.h"
#include "include/nvcf.h"
#include "include/main.h"
#include "include/notecard.h"
#include "include/notecard_ntn_info.h"

/*
 *=======================================================================================================================
 * notecard_set_t_info() - Set template for info messages
 *=======================================================================================================================
 */
bool notecard_set_t_info() {
  Output("NC:STI");
  // Create INFO template
  J *TemplateReq_Info = notecard.newRequest("note.template");
  if (TemplateReq_Info == NULL) {
    Output("NC:STI NEW ERR");
    return(false);
  }
  JAddStringToObject(TemplateReq_Info, "file", scv.nc_qo_info.c_str());
  JAddStringToObject(TemplateReq_Info, "format", "compact");
  JAddNumberToObject(TemplateReq_Info, "port", scv.nc_qo_port_info);

  J *body = JAddObjectToObject(TemplateReq_Info, "body");
  if (body == NULL) {
    Output("NC:STI BODY ERR");
    JDelete(TemplateReq_Info);            // Not sent yet, so we must free it
    return (false);
  }
  JAddStringToObject(body, "info", "1"); // 1= is saying we have a payload (pl) of type 1
                                         // A note will include a tag "pl":"Base64 text string so it cannot break JSON syntax"
                                         // A 150 byte source message will be ~200 byte Base64 message
  if (notecard.sendRequestWithRetry(TemplateReq_Info, scv.nc_rr)) {  // Retry for up to 5 seconds
    Output("NC:STI OK");
  }
  else {
    Output("NC:STI ERR");
    return (false);
  }
  return (true);
}

/*
 *=======================================================================================================================
 * notecard_clr_t_info() - Set template for info messages
 *=======================================================================================================================
 */
bool notecard_clr_t_info() {
  Output("NC:CTI");
  // Create INFO template
  J *TemplateReq_Info = notecard.newRequest("note.template");
  if (TemplateReq_Info == NULL) {
    Output("NC:CTI NEW ERR");
    return(false);
  }
  JAddStringToObject(TemplateReq_Info, "file", scv.nc_qo_info.c_str());

  if (notecard.sendRequestWithRetry(TemplateReq_Info, scv.nc_rr)) {  // Retry for up to 5 seconds
    Output("NC:CTI OK");
  }
  else {
    Output("NC:CTI ERR");
    return (false);
  }
  return (true);
}

#endif // ENABLE_NOTECARD
