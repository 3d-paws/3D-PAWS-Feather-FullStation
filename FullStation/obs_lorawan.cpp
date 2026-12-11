/*
 * ======================================================================================================================
 *  obs_larawan.cpp - Observation Reporting LoRaWAN Functions
 * ======================================================================================================================
 */
#include "include/features.h"

#if ENABLE_LORAWAN

#include "include/ssbits.h"
#include "include/sdcard.h"
#include "include/output.h"
#include "include/lorawan.h"
#include "include/obs_lorawan.h"
#include "include/obs.h"


/*
 * ======================================================================================================================
 * OBS_Send_LoRaWAN() - From obs structure build and send 1 or more LoRaWAN packets as needed
 *                      The receiving side will need to use LoRaWAN deveui to identify device. 
 *                      We are not sending the devid in the observation. 
 * ======================================================================================================================
 */
void OBS_Send_LoRaWAN() {
  char header[32];
  char hthbits[32];
  char hthbits_n2s[32];  // hth with SSB_FROM_N2S set, used only for the copy saved to N2S
  char loramsg[256];
  char sensor[48];       // "&" + 9 char id + "=" + value; %.1f of a large float can be 40+ chars
  bool checkN2S=true;
  int sensor_payload;  // LORA_PAYLOAD Buffer Size

  Output("OBS_Send_LW)");
  if (obs.inuse) {                           // Sanity check set by OBS_Take()
    tm *dt = gmtime(&obs.ts);                // OBS_Take() has already obtained the time

    memset(header, 0, sizeof(header));       // Header is included in every lora message
    memset(loramsg, 0, sizeof(loramsg));
    memset(hthbits, 0, sizeof(hthbits));
    memset(hthbits_n2s, 0, sizeof(hthbits_n2s));
    memset(obsbuf, 0, sizeof(obsbuf));       // This will be the lora payload we send

    // Consider adding health to header so we can set the from N2S bit.
    
    // Header is included in every lora message
    sprintf (header, "at=%d-%02d-%02dT%02d%%3A%02d%%3A%02d",         // 23 bytes
      dt->tm_year+1900, dt->tm_mon+1,  dt->tm_mday,
      dt->tm_hour, dt->tm_min, dt->tm_sec);
    sprintf (hthbits, "&hth=%lu", obs.hth);                          // Call it 9 bytes
    sprintf (hthbits_n2s, "&hth=%lu", (obs.hth | SSB_FROM_N2S));     // Turn On Bit for N2S copy

    // Size for the longer of the two so the N2S copy also fits
    sensor_payload = LW_PayloadMax() - (strlen (header) + max(strlen (hthbits), strlen (hthbits_n2s)));

    sprintf (loramsg, "&bv=%.2f", obs.bv); 
    
    for (int s=0; s<MAX_SENSORS; s++) {
      if (obs.sensor[s].inuse) {
        // sprintf (Buffer32Bytes, "PROCESSOBS=%d", s);
        // Output(Buffer32Bytes); 
        switch (obs.sensor[s].type) {
          case F_OBS :
            snprintf (sensor, sizeof(sensor), "&%s=%.*f", obs.sensor[s].id, OBS_Decimals(obs.sensor[s].id), obs.sensor[s].f_obs);
            break;
          case I_OBS :
            snprintf (sensor, sizeof(sensor), "&%s=%d", obs.sensor[s].id, obs.sensor[s].i_obs);
            break;
          case U_OBS :
            snprintf (sensor, sizeof(sensor), "&%s=%lu", obs.sensor[s].id, obs.sensor[s].u_obs);
            break;
          default : // Should never happen
            Output ("WhyAmIHere?");
            continue;          // Do not reuse the previous sensor string
        }
        
        // Will this Sensor observation fit into loramsg - This is how we do not overflow the 256 byte loramsg structure
        if ( (strlen(sensor) + strlen(loramsg)) <= sensor_payload) {
          // Add the sensor to the sensors
          sprintf (loramsg+strlen(loramsg), "%s", sensor);
        }
        else {       
          Output("OBS_Send_LW:SENDING");
          sprintf (obsbuf, "%s%s%s", header, hthbits, loramsg); // Put the parts together and send
          Output (obsbuf);
          if (LW_Send(obsbuf)) {
            Output("OBS_Send_LW:SENT");
          }
          else {
            Output("OBS_Send_LW:PUB FAILED");
            sprintf (obsbuf, "%s%s%s", header, hthbits_n2s, loramsg);  // hthbits stays unchanged for later packets
            Output (obsbuf);
            SD_NeedToSend_Add(obsbuf);
            checkN2S = false;
          }

          // Success or fail we continue on trying to send the rest of the observations

          delay(500); // Its Recommended before sending another message

          // Clear buffers and add the one that would not fit
          memset(loramsg, 0, sizeof(loramsg));
          memset(obsbuf, 0, sizeof(obsbuf));
          sprintf (loramsg+strlen(loramsg), "%s", sensor);
        }
      }
      else {
        // sprintf (Buffer32Bytes, "NOT INUSE=%d", s);
        // Output(Buffer32Bytes);          
      }
    } // for

    // There will always be something to send at this point
    Output("OBS_Send_LW:SENDING-LAST");
    sprintf (obsbuf, "%s%s%s", header, hthbits, loramsg); // Put the parts together and send
    Output (obsbuf);

    if (LW_Send(obsbuf)) {
      Output("OBS_Send_LW:SENT");
    }
    else {
      Output("OBS_Send_LW:PUB FAILED");
      sprintf (obsbuf, "%s%s%s", header, hthbits_n2s, loramsg);  // hthbits stays unchanged for later packets
      Output (obsbuf);
      SD_NeedToSend_Add(obsbuf);
      checkN2S = false;
    }
    
    OBS_Clear(); 

    if (checkN2S) {
      // Check if we have any N2S and if we have not added to the file while trying to send OBS, check
      SD_N2S_Publish();     
    }
  }
  else {
    Output("OBS_Send_LW:NOTINUSE");
  }
}

#endif // ENABLE_LORAWAN
