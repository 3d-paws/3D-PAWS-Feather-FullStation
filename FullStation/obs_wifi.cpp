/*
 * ======================================================================================================================
 *  obs.cpp - Observation Reporting WiFi Functions
 * ======================================================================================================================
 */
#include "include/features.h"

#if ENABLE_WIFI

#include "include/ssbits.h"
#include "include/feather.h"
#include "include/wifi.h"
#include "include/nvcf.h"
#include "include/sdcard.h"
#include "include/output.h"
#include "include/obs_wifi.h"
#include "include/obs.h"
#include "include/main.h"


/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * OBS_N2S_Add_WiFi() - Save OBS to N2S file
 * ======================================================================================================================
 */
void OBS_N2S_Add_WiFi() {
  if (obs.inuse) {     // Sanity check
    char ts[32];
   
    memset(obsbuf, 0, sizeof(obsbuf));

    // Modify System Status and Set From Need to Send file bit
    obs.hth |= SSB_FROM_N2S; // Turn On Bit

    tm *dt = gmtime(&obs.ts);
    sprintf (obsbuf, "%s?key=%s&instrument_id=%d&",
      scv.ls_urlpath.c_str(), scv.ls_apikey.c_str(), scv.ls_instr_id);
    sprintf (obsbuf+strlen(obsbuf), "devid=%s&at=%d-%02d-%02dT%02d%%3A%02d%%3A%02d",
      DeviceID,
      dt->tm_year+1900, dt->tm_mon+1,  dt->tm_mday,
      dt->tm_hour, dt->tm_min, dt->tm_sec);
    sprintf (obsbuf+strlen(obsbuf), "&bv=%.2f",obs.bv); 
    sprintf (obsbuf+strlen(obsbuf), "&hth=%lu", obs.hth);
   
    OBS_AppendSensors(obsbuf, sizeof(obsbuf), true);   // URL: &id=value
    Serial_writeln (obsbuf);
    SD_NeedToSend_Add(obsbuf); // Save to N2F File
    Output("OBS-> N2S");
  }
  else {
    Output("OBS->N2S OBS:Empty");
  }
}


/*
 * ======================================================================================================================
 * OBS_Build_WiFi() - Create observation in obsbuf from structure obs for sending
 * 
 * Example at=2022-05-17T17%3A40%3A04&hth=8770 .....
 * ======================================================================================================================
 */
bool OBS_Build_WiFi() {
  Output("OBSBLDWIFI()"); 
  if (obs.inuse) {     // Sanity check  
    memset(obsbuf, 0, sizeof(obsbuf));
    tm *dt = gmtime(&obs.ts);

    sprintf (obsbuf, "%s?key=%s&instrument_id=%d&devid=%s",
      scv.ls_urlpath.c_str(), scv.ls_apikey.c_str(), scv.ls_instr_id, DeviceID);

    sprintf (obsbuf+strlen(obsbuf), "&at=%d-%02d-%02dT%02d%%3A%02d%%3A%02d",
      dt->tm_year+1900, dt->tm_mon+1,  dt->tm_mday,
      dt->tm_hour, dt->tm_min, dt->tm_sec);
    sprintf (obsbuf+strlen(obsbuf), "&bv=%.2f", obs.bv); 
    sprintf (obsbuf+strlen(obsbuf), "&hth=%lu", 
      obs.hth);  

    OBS_AppendSensors(obsbuf, sizeof(obsbuf), true);   // URL: &id=value

    Output("OBSBLDWIFI:OK");
    Serial_writeln (obsbuf);
    return (true);
  }
  else {
    Output("OBSBLDWIFI:NOTINUSE");
    return (false);
  }
}

/*
 * ======================================================================================================================
 * OBS_Send_WiFi() - From obs structure build and send observation via wifi
 * ======================================================================================================================
 */
void OBS_Send_WiFi() {
  if (OBS_Build_WiFi()) {  // Build Observation to Send in obsbuf
    // WiFi_Send() returns 0=not sent (retry), -code=rejected by server (do not resend), 1=Sent
    int result = WiFi_Send(obsbuf, scv.ls_fqdn.c_str(), scv.ls_port, scv.ls_urlpath.c_str(), METHOD_GET, scv.ls_apikey.c_str());
    if (result == 1) {
      Output("FS->PUB OK");
      OBS_Clear();
      // Check if we have any N2S only if we have not added to the file while trying to send OBS
      SD_N2S_Publish();
    }
    else if ((result < 0) && (result != -500)) {
      // Server rejected this observation - do not save, it would be rejected again (still in the SD daily log)
      sprintf (Buffer32Bytes, "FS->PUB ERR:%d", -result);
      Output(Buffer32Bytes);
      OBS_Clear();
    }
    else {
      // Not sent, or HTTP 500 (server fault or bad data - can't tell). Queue it; N2S skips it if the 500 repeats.
      Output((result == -500) ? "FS->PUB ERR:500 N2S" : "FS->PUB FAILED");
      OBS_N2S_Add_WiFi();
      OBS_Clear();
    }
  }
}

#endif // ENABLE_WIFI