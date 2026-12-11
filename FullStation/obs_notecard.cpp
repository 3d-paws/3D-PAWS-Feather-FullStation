/*
 * ======================================================================================================================
 *  obs.cpp - Observation Reporting Notecard Functions
 * ======================================================================================================================
 */
#include "include/features.h"

#if ENABLE_NOTECARD

#include "include/nvcf.h"
#include "include/output.h"
#include "include/notecard.h"
#include "include/notecard_ntn_obs.h"
#include "include/obs.h"

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * OBS_Send_NoteCard() - From obs structure build and send observation via notecard
 * 
 * Notecard buffers notes in its own flash whenever the network is unavailable and delivers them once connectivity 
 * returns, so no need for N2S support
 * ======================================================================================================================
 */
void OBS_Send_NoteCard() {
  Output("OBS->NC");
  if (!notecard_ntn_enabled) {
    // Queue Terrestrial Transmission, no template (c, w, wc, or NTN turned off because a template failed)
    if (OBS_Build_JSON()) {
      // obsbuf has the JSON of observation to send.

      // Enable below for NoteCard Debug
      // notecard_hubsync_status();  
      // notecard_wireless_status();
      // notecard_wifi_status();

      notecard_qtt_obs(obsbuf);
    }
  }
  else {
    // NTN enabled (cn, wn, wcn): obs.qo has a compact template, so every note must match it
    // whichever transport is used. Send the templated body built from the obs structure.
    Output("OBS->NC NTN");
    notecard_qnt_obs();
  }

  OBS_Clear(); 
}

#endif // ENABLE_NOTECARD