/*
 * ======================================================================================================================
 * sdcard.cpp - SD Card
 * ======================================================================================================================
 */
#include "include/features.h"

#include <SdFat.h>

#include "include/ssbits.h"
#include "include/eeprom.h"
#include "include/time.h"
#include "include/main.h"
#include "include/nvcf.h"
#include "include/output.h"
#include "include/obs.h"
#include "include/lorawan.h"        // LoRaWAN Support Functions
#include "include/wifi.h"
#include "include/feather.h"        // RADIO_SPI_CS
#include "include/sdcard.h"

int SD_ChipSelect = 10;                     // Adafruit Adalogger FeatherWing - PCF8523 RTC with SD
                                            //   Pin #10 for Chip Select (CS) and Card Detect (CD) not connected
                                            // Adafruit Feather M0 Adalogger  - Microcontroller with SD
                                            //   Pin #4 for Chip Select (CS) and Pin #7 for Card Detect (CD)

SdFat SD;                                   // File system object.
// SD;                                      // File system object defined by the SD.h include file.
File SD_fp;
char SD_obsdir[] = "/OBS";                  // Observations stored in this directory. Created at power on if not exist
bool SD_exists = false;                     // Set to true if SD card found at boot
char SD_n2s_file[] = "N2SOBS.TXT";          // Need To Send Observation file
uint32_t SD_n2s_max_filesz = 512 * 60 * 48; // Keep a little over 1 day. When it fills, it is deleted and we start over.
static unsigned long n2s_500_pos = 0xFFFFFFFF;  // N2S file position of the last line that got HTTP 500. A line that
                                                // gets 500 twice in a row is bad data and is skipped; once may be a server fault.
char SD_cnv_file[] = "CNV.TXT";             // File used to clear NV Configuration files. File is deleted after.
char SD_crt_file[] = "CRT.TXT";             // if file exists clear rain totals and delete file
char SD_INFO_FILE[] = "INFO.TXT";           // Store INFO information in this file. Every INFO call will overwrite content

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/* 
 * =======================================================================================================================
 * SD_initialize()
 * 
 * On the LoRa and WiFi boards, Pin 4 is connected to the Reset line of the radio module.
 * - To reset the LoRa or WiFi module, you have to pull Pin 4 LOW.
 * - Because SD_initialize() sets Pin 4 to OUTPUT and immediately drives it HIGH, it keeps the radio/WiFi module 
 *    awake and out of reset.
 * - When SD.begin(4) tries to send SPI data, the radio module ignores it because its own Chip Select (Pin 8) 
 *     is held HIGH (disabled) by your code. The SD initialization simply fails safely and moves to Pin 10.
 * =======================================================================================================================
 */
void SD_initialize() {

#if SD_MASK_INTERRUPS
  // Block LoRA DIO interrupts
  noInterrupts(); 
#endif 
#if ENABLE_LORAWAN || ENABLE_WIFI
  // Disable LoRA SPI0 Chip Select pin 8 so it does not use SPI
  pinMode(RADIO_SPI_CS, OUTPUT);
  digitalWrite(RADIO_SPI_CS, HIGH);
#endif
  
  // Array of potential SD Chip Select pins to test
  int pinsToTest[] = {SD_ADALOGGER_CS, SD_FEATHERWING_CS};
  bool sdInitialized = false;

  for (int i = 0; i < 2; i++) {
    int currentPin = pinsToTest[i];
    sprintf (Buffer32Bytes, "Checking SD on PIN[%d]", currentPin);
    Output (Buffer32Bytes);

    // Set current pin to output and pull high before checking
    pinMode(currentPin, OUTPUT);
    digitalWrite(currentPin, HIGH);

    // Initialize with 12 MHz using the current pin
    if (SD.begin(currentPin, SD_SCK_MHZ(12))) {
      // Success! Update your global tracker and save the working pin
      SD_ChipSelect = currentPin; 
      sdInitialized = true;
      
      // Output the specific pin that was found
      if (currentPin == SD_ADALOGGER_CS) {
        Output("SD Found on Pin #4");
      } else {
        Output("SD Found on Pin #10");
      }
      break; // Exit the loop early since we found a working card
    } else {
      // Ensure the failed pin is left high so it doesn't float / interfere
      digitalWrite(currentPin, HIGH);
    }
  }

  // Handle results based on whether a pin was successfully bound
  if (!sdInitialized) {
    Output("SD:INIT ERR");
    SystemStatusBits |= SSB_SD;  // Turn On Bit - SD missing at boot
  }
  else {
    if (!SD.exists(SD_obsdir)) {
      if (SD.mkdir(SD_obsdir)) {
        Output("SD:MKDIR OBS OK");
        Output("SD:Online");
        SD_exists = true;
      }
      else {
        Output("SD:MKDIR OBS ERR");
        Output("SD:Offline");
        SystemStatusBits |= SSB_SD;  // Turn On Bit     
      } 
    }
    else {
      Output("SD:Online");
      Output("SD:OBS DIR Exists");
      SD_exists = true;
    }
  }

#if SD_MASK_INTERRUPS
  // Enable LoRA DIO interrupts
  interrupts();
#endif
}


/* 
 * =======================================================================================================================
 * SD_LogObservation() - Call rtc_timestamp() prior to set now variable
 * =======================================================================================================================
 */
void SD_LogObservation(char *observations) {
  char SD_logfile[24];
  File fp;
    
  if (!SD_exists) {
    Output ("SD:NOT EXIST");
    return;
  }

  if (!RTC_valid) {
    Output ("SD:RTC NOT VALID");
    return;
  }

  sprintf (SD_logfile, "%s/%4d%02d%02d.log", SD_obsdir, now.year(), now.month(), now.day());
  Output (SD_logfile);

#if SD_MASK_INTERRUPS
  // Block LoRA DIO interrupts
  noInterrupts();
#endif
#if ENABLE_LORAWAN || ENABLE_WIFI
  // Disable LoRA SPI0 Chip Select
  pinMode(RADIO_SPI_CS, OUTPUT);
  digitalWrite(RADIO_SPI_CS, HIGH);
#endif
     
  fp = SD.open(SD_logfile, FILE_WRITE); 
  if (fp) {
    fp.println(observations);
    fp.close();
    SystemStatusBits &= ~SSB_SD;  // Turn Off Bit
    Output ("OBS Logged to SD");
  }
  else {
    SystemStatusBits |= SSB_SD;  // Turn On Bit - Note this will be reported on next observation
    Output ("SD:Open(Log)ERR");
    // At thins point we could set SD_exists to false and/or set a status bit to report it
    // sd_initialize();  // Reports SD NOT Found. Library bug with SD
  }
#if SD_MASK_INTERRUPS
  // Enable LoRA DIO interrupts
  interrupts();
#endif  
}

/* 
 * =======================================================================================================================
 * SD_N2S_Delete()
 * =======================================================================================================================
 */
bool SD_N2S_Delete() {
  bool result;

#if SD_MASK_INTERRUPS
  // Block LoRA DIO / WiFi interrupts
  noInterrupts();
#endif
#if ENABLE_LORAWAN || ENABLE_WIFI
  // Disable LoRA / WiFi SPI0 Chip Select
  pinMode(RADIO_SPI_CS, OUTPUT);
  digitalWrite(RADIO_SPI_CS, HIGH);
#endif
  
  if (SD_exists && SD.exists(SD_n2s_file)) {
    if (SD.remove (SD_n2s_file)) {
      SystemStatusBits &= ~SSB_N2S; // Turn Off Bit
      Output ("N2S->DEL:OK");
      eeprom.n2sfp = 0;  // File is gone, the next N2S file starts at 0
      n2s_500_pos = 0xFFFFFFFF;  // Positions in the old file mean nothing now
      EEPROM_Update();
      result = true;
    }
    else {
      // The file is still there. Keep n2sfp so lines already sent are not sent again,
      // and save it, so a reboot does not resend them (SD_N2S_Publish() only saves it when a pass stops early).
      Output ("N2S->DEL:ERR");
      SystemStatusBits |= SSB_SD; // Turn On Bit
      EEPROM_Update();
      result = false;
    }
  }
  else {
    Output ("N2S->DEL:NF");
    if (SD_exists) {
      // Card is there and has no N2S file. With no card leave n2sfp alone (see EEPROM_Validate()).
      eeprom.n2sfp = 0;
      EEPROM_Update();
    }
    result = true;
  }
#if SD_MASK_INTERRUPS
  // Enable LoRA DIO / WiFi interrupts
  interrupts();  
#endif  
  return (result);
}

/* 
 * =======================================================================================================================
 * SD_NeedToSend_Add()
 * =======================================================================================================================
 */
void SD_NeedToSend_Add(char *observation) {
  File fp;

  if (!SD_exists) {
    return;
  }

#if SD_MASK_INTERRUPS
  // Block LoRA DIO / WiFi interrupts
  noInterrupts();
#endif
#if ENABLE_LORAWAN || ENABLE_WIFI
  // Disable LoRA / WiFi SPI0 Chip Select
  pinMode(RADIO_SPI_CS, OUTPUT);
  digitalWrite(RADIO_SPI_CS, HIGH);
#endif
  
  fp = SD.open(SD_n2s_file, FILE_WRITE); // Open the file for reading and writing, starting at the end of the file.
                                         // It will be created if it doesn't already exist.
  if (fp) {  
    if (fp.size() > SD_n2s_max_filesz) {
      fp.close();
      Output ("N2S:Full");
      if (SD_N2S_Delete()) {
        // Only call ourself again if we truely deleted the file. Otherwise infinate loop.
        SD_NeedToSend_Add(observation); // Now go and log the data
      }
    }
    else {
      fp.println(observation); //Print data, followed by a carriage return and newline, to the File
      fp.close();
      SystemStatusBits &= ~SSB_SD;  // Turn Off Bit
      SystemStatusBits |= SSB_N2S; // Turn on Bit that says there are entries in the N2S File
      Output ("N2S:OBS Added");
    }
  }
  else {
    SystemStatusBits |= SSB_SD;  // Turn On Bit - Note this will be reported on next observation
    Output ("N2S:Open Error");
    // At thins point we could set SD_exists to false and/or set a status bit to report it
    // sd_initialize();  // Reports SD NOT Found. Library bug with SD
  }
#if SD_MASK_INTERRUPS
  // Enable LoRA DIO / WiFi interrupts
  interrupts();
#endif
}

/* 
 * =======================================================================================================================
 * SD_NeedToSend_Status() - Send back the state 
 * =======================================================================================================================
 */
void SD_NeedToSend_Status(char *status) {

  if (SD_exists) {
#if SD_MASK_INTERRUPS
    // Block LoRA DIO / WiFi interrupts
    noInterrupts();
#endif 
#if ENABLE_LORAWAN || ENABLE_WIFI
    // Disable LoRA / WiFi SPI0 Chip Select
    pinMode(RADIO_SPI_CS, OUTPUT);
    digitalWrite(RADIO_SPI_CS, HIGH);
#endif

    if (SD.exists(SD_n2s_file)) {
      File fp = SD.open(SD_n2s_file, FILE_WRITE);
      if (fp) {
        sprintf (status, "%lu", (unsigned long) fp.size());
        fp.close();
      }
      else {
        sprintf (status, "-1");
      }
    }
    else {
      sprintf (status, "\"NF\"");
    }
#if SD_MASK_INTERRUPS
    // Enable LoRA DIO / WiFi interrupts
    interrupts(); 
#endif
  }
  else {
    sprintf (status, "\"!SD\"");
  }
}

/* 
 *=======================================================================================================================
 * SD_ClearRainTotals() -- If CRT.TXT exists on SD card clear rain totals - Checked at Boot
 *=======================================================================================================================
 */
void SD_ClearRainTotals() {
  if (!SD_exists) {
    return;                               // No card, so no CRT.TXT to act on
  }
  if (!SD.exists(SD_crt_file)) {
    Output ("CRT:OK-NF");
    return;
  }
  if (!RTC_valid) {
    Output ("CRT:ERR-CLK");               // Leave CRT.TXT, the next call with a valid clock will do it
    return;
  }
  if (!eeprom_exists) {
    Output ("CRT:ERR-NOEP");              // Leave CRT.TXT on the card, no EEPROM to clear
    return;
  }
  if (SD.remove (SD_crt_file)) {
    Output ("CRT:OK-CLR");
    uint32_t current_time = rtc_unixtime();
    EEPROM_ClearRainTotals(current_time);
    EEPROM_Dump();
  }
  else {
    Output ("CRT:ERR-RM");
  }
}

/* 
 * =======================================================================================================================
 * SD_UpdateInfoFile() - Update INFO.TXT file 
 * =======================================================================================================================
 */
void SD_UpdateInfoFile(char *info) {
  // Update INFO.TXT file
  if (SD_exists) {
#if SD_MASK_INTERRUPS
    // Block LoRA DIO / WiFi interrupts
    noInterrupts(); 
#endif 
#if ENABLE_LORAWAN || ENABLE_WIFI
    // Disable LoRA / WiFi SPI0 Chip Select
    pinMode(RADIO_SPI_CS, OUTPUT);
    digitalWrite(RADIO_SPI_CS, HIGH);
#endif

    File fp = SD.open(SD_INFO_FILE, FILE_WRITE | O_TRUNC); 
    if (fp) {
      fp.println(info);
      fp.close();
      SystemStatusBits &= ~SSB_SD;  // Turn Off Bit
      Output ("INFO->SD OK");
      // Output ("INFO Logged to SD");
    }
    else {
      SystemStatusBits |= SSB_SD;  // Turn On Bit - Note this will be reported on next observation
      Output ("SD:Open(Info)ERR");
    }
#if SD_MASK_INTERRUPS
    // Enable LoRA DIO / WiFi interrupts
    interrupts();
#endif 
  }
  else {
    Output ("INFO->!SD");
  }
}

/* 
 *=======================================================================================================================
 * SD_N2S_Publish()
 *=======================================================================================================================
 */
void SD_N2S_Publish() {
  File fp;
  char ch;
  int i;
  int sent=0;

  memset(obsbuf, 0, sizeof(obsbuf));

  Output ("N2S Publish");

  if (SD_exists) {
#if SD_MASK_INTERRUPS
    // Block LoRA DIO / Wifi interrupts
    noInterrupts();
#endif 
#if ENABLE_LORAWAN || ENABLE_WIFI
    // Disable LoRA / Wifi SPI0 Chip Select
    pinMode(RADIO_SPI_CS, OUTPUT);
    digitalWrite(RADIO_SPI_CS, HIGH);
#endif
  
    if (SD.exists(SD_n2s_file)) {
      Output ("N2S:Exists");

      fp = SD.open(SD_n2s_file, FILE_READ); // Open the file for reading, starting at the beginning of the file.

      if (fp) {
        // Delete Empty File or too small of file to be valid
        if (fp.size()<=20) {
          fp.close();

          Output ("N2S:Empty");
          SD_N2S_Delete();
        }
        else {
          // If no eeprom, then we can still use the variable and start from the start of the file and hope.
          // if we loose power before we empty the file, we will have to start all over and retransmit.
          if (eeprom.n2sfp) {
            if (fp.size() < eeprom.n2sfp) {
              // Something wrong. Can not have a file position that is larger than the file.
              // Equal is OK: all lines were sent but the delete failed. Seek to the end, send nothing, delete again.
              eeprom.n2sfp = 0; 
            }
            else {
              fp.seek(eeprom.n2sfp);  // Seek to where we left off last time. 
            }
          } 

          // Loop through each line / obs and transmit
        
          // set timer on when we need to stop sending n2s obs

          uint32_t n2s_start = millis();  // When we started sending N2S
          uint32_t n2s_limit;             // How long (ms) we are allowed to send
          bool send_failed = false;       // Stopped on a failed send - keep the file, retry from n2sfp next time

#if ENABLE_LORAWAN
          if (LW_valid && (scv.obsi < 10)) {
            // Since we have to delay between LoRaWAN transmissions we are going to forget about
            // stopping before the next observation period and just send N2S for 5 minutes
            n2s_limit = 5UL * 60UL * 1000UL; // 5 minutes of sending
          }
          else {
            n2s_limit = ((uint32_t)scv.obsi * 60000UL) - 45000UL; // stop sending before next observations period
          }
#else
          n2s_limit = ((uint32_t)scv.obsi * 60000UL) - 45000UL; // stop sending before next observations period
#endif // ENABLE_LORAWAN

          i = 0;
          while (fp.available() && (i < MAX_OBS_SIZE)) {   // obsbuf is MAX_OBS_SIZE, not MAX_MSGBUF_SIZE
            ch = fp.read();

            if (ch == 0x0A) {  // newline
#if SD_MASK_INTERRUPS
              // Enable LoRA DIO / WiFi interrupts
              interrupts();
#endif

              int send_result=0;
#if ENABLE_LORAWAN
              if (LW_valid) {
                if (strlen(obsbuf) > (size_t) LW_PayloadMax()) {
                  // Can never fit at this SF/region, drop it so it does not block the rest of the N2S file
                  sprintf (Buffer32Bytes, "N2S:SKIP LEN %u", (unsigned) strlen(obsbuf));
                  Output (Buffer32Bytes);
                  send_result = 1;  // Treat as handled so the file position advances
                }
                else {
                  LW_WaitOnTXRXPEND(60); // Probably not needed sind we have a 30s Wait Gap before the LoRa Send
                                         // It returns right away if TXRXPEND has been cleared
                  send_result = (LW_Send(obsbuf)) ? 1 : 0;
                }
              }
#else
              if (false) {
              }
#endif // ENABLE_LORAWAN
#if ENABLE_WIFI
              else if (WiFi_valid) {
                // WiFi_Send() returns 0=not sent (retry), -code=rejected by server (do not resend), 1=Sent

                // Determine the type of message and which server to send to INFO or OBS
                if (strstr(obsbuf, "\"MT\":\"INFO\"") != NULL) {
                  // An INFO line must never hold up the obs behind it. The next INFO replaces it, and INFO.TXT
                  // has the latest. No INFO server, or it did not answer: skip the line (handled as rejected).
                  if (!WiFi_info_valid) {
                    Output ("N2S:INFO NO SVR, SKIP");
                    send_result = -1;
                  }
                  else {
                    send_result = WiFi_Send(obsbuf, scv.is_fqdn.c_str(), scv.is_port, scv.is_urlpath.c_str(), METHOD_POST, scv.is_apikey.c_str());
                    if (send_result == 0) {
                      Output ("N2S:INFO NOT SENT, SKIP");
                      send_result = -1;
                    }
                  }
                }
                else {
                  send_result = WiFi_Send(obsbuf, scv.ls_fqdn.c_str(), scv.ls_port, scv.ls_urlpath.c_str(), METHOD_GET, scv.ls_apikey.c_str());
                }              
              }
#endif  // ENABLE_WIFI

#if SD_MASK_INTERRUPS
              // Block LoRA DIO / Wifi interrupts
              noInterrupts();
#endif
#if ENABLE_LORAWAN || ENABLE_WIFI
              // Disable LoRA / Wifi SPI0 Chip Select
              pinMode(RADIO_SPI_CS, OUTPUT);
              digitalWrite(RADIO_SPI_CS, HIGH);
#endif

              if (send_result == 1) { 
                sprintf (Buffer32Bytes, "N2S[%d]->PUB:OK", sent++);
                Output (Buffer32Bytes);
                Serial_writeln (obsbuf);

                // setup for next line in file
                i = 0;

                // file position is at the start of the next observation or at eof
                // eeprom might not exist, but we can still use the variable to store our offset in.
                eeprom.n2sfp = fp.position();

                BackGroundWork(); // os_runloop_once() will be called but will only do housekeeping and 
                                  // no SPI and no radio_irq_handler() calls

                sprintf (Buffer32Bytes, "N2S[%d] Continue", sent);
                Output (Buffer32Bytes); 

                if ((uint32_t)(millis() - n2s_start) > n2s_limit) {
                  // need to break out so new obs can be made
                  Output ("N2S->TIME2EXIT");
                  break;                
                }
              }

              else if ((send_result == -500) && (eeprom.n2sfp != n2s_500_pos)) {
                // First 500 on this line: may be a server fault, not bad data. Stop and retry it next pass
                // (which only runs after a live obs succeeds). If it gets 500 again it is skipped below.
                n2s_500_pos = eeprom.n2sfp;            // n2sfp is the start of this line
                sprintf (Buffer32Bytes, "N2S[%d]->500 RETRY", sent);
                Output (Buffer32Bytes);
                send_failed = true;
                break;
              }

              else if (send_result < 0) { // Server rejected this data, e.g. HTTP 400 or 500 (Applies to WiFi Only)
                // Suspect we have a bad N2S observation that webserver does not like, move past it.
                sprintf (Buffer32Bytes, "N2S[%d]->ERR:%d", sent++, -send_result);
                Output (Buffer32Bytes);
                Serial_writeln (obsbuf);

                // setup for next line in file
                i = 0;

                // file position is at the start of the next observation or at eof
                // eeprom might not exist, but we can still use the variable to store our offset in.
                eeprom.n2sfp = fp.position();

                BackGroundWork(); // HeartBeat and wind reading, same as the OK path. A server that rejects
                                  // quickly never waits in WiFi_Send(), so without this the WatchDog can fire.

                sprintf (Buffer32Bytes, "N2S[%d] Continue", sent);
                Output (Buffer32Bytes); 

                if ((uint32_t)(millis() - n2s_start) > n2s_limit) {
                  // need to break out so new obs can be made
                  Output ("N2S->TIME2EXIT");
                  break;                
                }             
              }
              else {
                sprintf (Buffer32Bytes, "N2S[%d]->PUB:ERR", sent);
                Output (Buffer32Bytes);
                // On transmit failure, stop processing file.
                // n2sfp still points at the start of this line, so it is retried next time.
                send_failed = true;
                break;
              }
            
            // At this point file pointer's position is at the first character of the next line or at eof
            
            } // Newline
            else if (ch == 0x0D) { // CR, LF follows and will trigger the line to be processed       
             obsbuf[i] = 0; // null terminate then wait for newline to be read to process OBS
            }
            else {
              obsbuf[i++] = ch;
            }

            // Check for Buffer OverRun - leave room in obsbuf for the terminator written on CR
            if (i >= MAX_OBS_SIZE) {
              sprintf (Buffer32Bytes, "N2S[%d]->BOR:ERR", sent);
              Output (Buffer32Bytes);
              fp.close();
#if SD_MASK_INTERRUPS
              // Enable LoRA DIO / WiFi interrupts
              interrupts();
#endif
              SD_N2S_Delete(); // Bad data in the file so delete the file           
              return;
            }
          } // end while 

          if (!send_failed && (fp.available() <= 20)) {
            // Everything was sent (at EOF or some invalid amount left) - delete the file
            fp.close();
#if SD_MASK_INTERRUPS
            // Enable LoRA DIO / WiFi interrupts
            interrupts();
#endif
            SD_N2S_Delete();
          }
          else {
            // We sent 0 or more observations, then a send failed or we ran out of time.
            // eeprom.n2sfp was maintained in the above read loop and points at the first unsent line.
            // Next time this function is called we will seek to eeprom.n2sfp and start from there.
            fp.close();
#if SD_MASK_INTERRUPS          
            // Enable LoRA DIO / WiFi interrupts
            interrupts();
#endif
            EEPROM_Update(); // Update file postion in the eeprom.
          }
        }
      }
      else {
        Output ("N2S->OPEN:ERR");
      }
    }
#if SD_MASK_INTERRUPS
    // Enable LoRA DIO / WiFi interrupts
    interrupts();
#endif
  }
  else {
    Output ("N2S->!SD");
  }
  Output ("N2S Done");
}

/* 
 *=======================================================================================================================
 * SD_CheckN2SandSetSSB() - Check Need 2 Send file and set SystemStatusBits if found
 *=======================================================================================================================
 */
void SD_CheckN2SandSetSSB() {
  if (SD_exists) {
    if (SD.exists(SD_n2s_file)) {
      SystemStatusBits |= SSB_N2S; // Turn on Bit to Report if we have Need to Send Observations
      Output("N2S:Exists");
    }
  }
}
