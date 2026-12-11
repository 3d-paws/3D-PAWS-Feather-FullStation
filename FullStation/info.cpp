/*
 * ======================================================================================================================
 *  info.cpp - Station Information Functions
 * ======================================================================================================================
 */
#include "include/features.h"

#include "include/wifi.h"
#include "include/lorawan.h"
#include "include/notecard.h"
#include "include/info_wifi.h"
#include "include/info_notecard.h"
#include "include/info_logger.h"
#include "include/info_lorawan.h"
#include "include/nvcf.h"
#include "include/output.h"
#include "include/main.h"
#include "include/info.h"

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * INFO_Do() - Get and Send System Information
 * =======================================================================================================================
 */
void INFO_Do() {
  Output ("INFO_Do()");
#if ENABLE_NOTECARD
  if (notecard_exists) {
    INFO_Do_NoteCard();
  }
#else
  if (false) {
  }
#endif // ENABLE_NOTECARD

#if ENABLE_WIFI
  else if (WiFi_valid) {
    INFO_Do_WiFi();   // Info Server is optional. Without one INFO is not sent, but INFO.TXT is still written.
  }
#endif // ENABLE_WIFI

#if ENABLE_LORAWAN
  else if (LW_valid) {
    // Hold off if joined and the LMIC TX path is not free (queued, on air, or RX windows open).
    // LMIC_queryTxReady() is the same test LMIC_setTxData2() uses. Not joined: INFO goes to N2S, no wait.
    if (LW_isJoined() && !LMIC_queryTxReady()) {
      Output ("INFO:LW BUSY");
      nextinfo = millis() + 60000;   // Try again in 1 minute, not every loop() pass
      return;
    }
    Output ("INFO:LW READY");
    INFO_Do_LoRaWAN();
  }
#endif // ENABLE_LORAWAN

  else { // We are a logging board aka no network
    INFO_Do_Logger();
  }
  nextinfo = millis() + INFO_TIME_INTERVAL;
}

/*
 * ======================================================================================================================
 * INFO_Check() - Called every loop() pass. Send INFO when it is due.
 *   At power on nextinfo is 0, so the first INFO goes out on the first pass (LoRaWAN OTAA sets nextinfo
 *   1 minute out to give the join time). INFO_Do() sets nextinfo for the next call, except when LoRaWAN
 *   is busy, then it returns early and INFO is tried again in 1 minute.
 * ======================================================================================================================
 */
void INFO_Check() {
  if ((int32_t)(millis() - nextinfo) >= 0) {
    INFO_Do();
  }
}