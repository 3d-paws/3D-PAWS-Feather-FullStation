/*
 * ======================================================================================================================
 *  time.cpp - Time Management Functions
 * 
 *  We read all time references directly from the RTC clock. System clock is not set or used
 * ====================================================================================================================== 
 */
#include "include/features.h"

#include "include/ssbits.h"
#include "include/output.h"
#include "include/support.h"
#include "include/gps.h"
#include "include/notecard.h"
#include "include/lorawan.h"
#include "include/wifi.h"
#include "include/main.h"
#include "include/time.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
RTC_PCF8523 rtc;
DateTime now;

char timestamp[128];
bool RTC_valid = false;
bool RTC_exists = false;
unsigned long LastTimeUpdate = 0;
unsigned long NoClockRecheckTime = 0;

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/* 
 *=======================================================================================================================
 * rtc_unixtime() - 
 *=======================================================================================================================
 */
uint32_t rtc_unixtime() {
  now = rtc.now();
  return (now.unixtime());
}


/* 
 *=======================================================================================================================
 * rtc_timestamp() - Read from RTC and set timestamp string
 *=======================================================================================================================
 */
void rtc_timestamp() {
  now = rtc.now(); // get the current rtc date-time

  // ISO_8601 Time Format
  sprintf (timestamp, "%d-%02d-%02dT%02d:%02d:%02d", 
    now.year(), now.month(), now.day(),
    now.hour(), now.minute(), now.second());
}

/* 
 *=======================================================================================================================
 * rtc_refresh() - Get time from WiFi network or GPS and refresh the RTC
 *=======================================================================================================================
 */
bool rtc_refresh() {
  Output("RTC:Refresh");

#if ENABLE_NOTECARD
  if (notecard_exists) {
    if (notecard_rtc_sync()) { // This will set RTC_valid to true when time obtained
      // All is good with geting time from notecade. 
      
      // We have a GPS module and we think it is on. We really want it off.
      // So lets get the time from it. Ignoring if it fails. Force RTC_valid to true. Since we have notecard.
      if (gps_exists && gps_on) {
        if (gps_wake()) {
          if (!gps_aquire()) {
            gps_sleep(GPS_STANDBY_MODE);   // Time came from the network; don't leave a GPS with no fix running
          }
        }
      }
      return(true);
    }
    else if (gps_exists && gps_wake()) { // We did not get time from notecard. Try GPS
      return(gps_aquire()); 
    }
    return(false);
  }
#else
  if (false) {
  }
#endif // ENABLE_NOTECARD

#if ENABLE_LORAWAN
  else if (LW_valid) {
    // We are a LoRaWAN Device and have no network clock source so look at gps device

    if (gps_exists && gps_wake()) {
      return(gps_aquire());
    }
    return(false);
  }
#endif // ENABLE_LOWAWAN

#if ENABLE_WIFI
  else if (WiFi_valid) {  // This will set RTC_valid to true when time obtained
    if (WiFi_UpdateTime()) {
      // All is good with geting time from WiFi. 

      // We have a GPS module and we think it is on. We really want it off.
      // So lets get the time from it. Ignoring if it fails. Force RTC_valid to true. Since we have notecard.
      if (gps_exists && gps_on) {
        if (gps_wake()) {
          if (!gps_aquire()) {
            gps_sleep(GPS_STANDBY_MODE);   // Time came from the network; don't leave a GPS with no fix running
          }
        }
      }
      return(true);
    }
    else if (gps_exists && gps_wake()) { // We did not get time from wifi. Try GPS
      return(gps_aquire()); 
    }
    return(false);
  }
#endif  // ENABLE_WIFI

  else {
    if (gps_exists && gps_wake()) {
      return(gps_aquire());
    }
    return(false);
  }
}

/*
 * ======================================================================================================================
 * rtc_Update_Check() - Called every loop() pass. When the refresh time is reached, update the RTC from
 *   Notecard / WiFi / GPS (rtc_refresh()). On success refresh again in RTC_UPDATE_INTERVAL hours,
 *   on failure try again in 5 minutes.
 *   A refresh can take a long time (GPS). If an observation came due while we were busy, push it out
 *   60 seconds so the observation has 60 seconds of continuous 1 second samples.
 * ======================================================================================================================
 */
void rtc_Update_Check() {
  if ((int32_t)(millis() - nextTimeRefresh) >= 0) {
    if (rtc_refresh()) {
      // Time should be set and gps should be off, lets get a gps time update in N hours.
      nextTimeRefresh = millis() + (3600 * RTC_UPDATE_INTERVAL) * 1000;
    }
    else {
      // Lets try again in 5 minutes
      nextTimeRefresh = millis() + (5 * 60) * 1000;
    }

    // If it's time for an obs, delay so we have 60 seconds of continuous samples before reporting
    if ((int32_t)(millis() - Time_of_next_obs) >= 0) {
      Time_of_next_obs = millis() + 60000;
    }
  }
}

/* 
 *=======================================================================================================================
 * rtc_initialize()
 *=======================================================================================================================
 */
void rtc_initialize() {

  if (!rtc.begin()) { // Always returns true
     Output("RTC:NF ERR");
     SystemStatusBits |= SSB_RTC; // Turn on Bit
     return;
  }
 
  if (!I2C_Device_Exist(PCF8523_ADDRESS)) {
    Output("ERR:RTC-I2C NOTFOUND");
    SystemStatusBits |= SSB_RTC; // Turn on Bit
    delay (5000);
    return;
  }

  RTC_exists = true; // We have a clock hardware connected

  rtc_timestamp();
  sprintf (msgbuf, "%sR", timestamp);
  Output (msgbuf);

  // Do a validation check on the year. 
  // Asumption is: If RTC not set, it will not have the current year.
  
  if ((now.year() >= TM_VALID_YEAR_START) && (now.year() <= TM_VALID_YEAR_END) && 
      (now.month() >= 1) && (now.month() <=12) &&
      (now.day() >= 1) && (now.day() <=31)) {
    RTC_valid = true;
    Output("RTC:VALID");
  }
  else {
    Output ("RTC:NOT VALID");
  }
}

/*
 * =======================================================================================================================
 * rtc_readserial() - check for serial input, validate for rtc, set rtc, report result
 *                    Accepts YYYY:MM:DD:HH:MM:SS ended by CR, LF or CR+LF (any Serial Monitor line ending)
 *                    Input is kept between calls so a line arriving in pieces is not lost
 * =======================================================================================================================
 */
bool rtc_readserial()
{
  static char buffer[32];
  static int cnt = 0;
  char *p, *token;
  int year, month, day, hour, minute, second;

  while (Serial.available()) {
    char c = Serial.read();

    if ((c == '\r') || (c == '\n')) {
      if (cnt == 0) {
        continue;                // Empty line or 2nd char of CR+LF - ignore
      }
      buffer[cnt] = '\0';        // Line complete, no CR/LF in buffer
      cnt = 0;
    }
    else {
      if (cnt < (int)sizeof(buffer) - 1) {
        buffer[cnt++] = c;
      }
      continue;                  // Keep reading until end of line
    }

    // Validate User input for a good date and time
    p = &buffer[0];
    token = strtok_r(p, ":", &p);
    if (token && isnumeric(token) && (year = atoi (token)) && (year >= TM_VALID_YEAR_START) && (year <= TM_VALID_YEAR_END) ) {
      token = strtok_r(p, ":", &p);
      if (token && isnumeric(token) && (month = atoi (token)) && (month >= 1) && (month <= 12) ) {
        token = strtok_r(p, ":", &p);
        if (token && isnumeric(token) && (day = atoi (token)) &&
             (
               ( (day>=1  && day<=31) && (month==1 || month==3 || month==5 || month==7 || month==8 || month==10 || month==12) ) ||
               ( (day>=1  && day<=30) && (month==4 || month==6 || month==9 || month==11) ) ||
               ( (day>=1  && day<=28) && (month==2) ) ||
               ( (day==29)            && (month==2) && ( (year%400==0) || ( (year%4==0) && (year%100!=0) ) ) )
              )
           ) {
          token = strtok_r(p, ":", &p);
          if (token && isnumeric(token) && ((hour = atoi (token)) >= 0) && (hour <= 23)) {
            token = strtok_r(p, ":", &p);
            if (token && isnumeric(token) && ((minute = atoi (token)) >= 0) && (minute <= 59)) {
              token = strtok_r(p, ":", &p);
              if (token && isnumeric(token) && ((second = atoi (token)) >= 0) && (second <= 59)) {
                DateTime set_time(year, month, day, hour, minute, second);
                rtc.adjust(set_time);
                Output("RTC: Set");
                rtc_timestamp();   // Reads the RTC back into now
                Output (timestamp);

                // Read back: the RTC must now hold what was entered (allow 2 s for the I2C write and read).
                // Catches a missing RTC, a failed I2C write or a stopped oscillator.
                int32_t diff = (int32_t)(now.unixtime() - set_time.unixtime());
                if ((diff >= 0) && (diff <= 2)) {
                  RTC_valid = true;
                  Output("RTC:VALID");
                  return(true);
                }
                Output("RTC:SET FAILED");
                return(false);
              }
              else {
                snprintf (msgbuf, sizeof(msgbuf), "Invalid Second: %s", token ? token : "");
                Output(msgbuf);
                return(false);
              }
            }
            else {
              snprintf (msgbuf, sizeof(msgbuf), "Invalid Minute: %s", token ? token : "");
              Output(msgbuf);
              return(false);
            }
          }
          else {
            snprintf (msgbuf, sizeof(msgbuf), "Invalid Hour: %s", token ? token : "");
            Output(msgbuf);
            return(false);
          }
        }
        else {
          snprintf (msgbuf, sizeof(msgbuf), "Invalid Day: %s", token ? token : "");
          Output(msgbuf);
          return(false);
        }
      }
      else {
        snprintf (msgbuf, sizeof(msgbuf), "Invalid Month: %s", token ? token : "");
        Output(msgbuf);
        return(false);
      }
    }
    else {
      snprintf (msgbuf, sizeof(msgbuf), "Invalid Year: %s", token ? token : "");
      Output(msgbuf);
      return(false);
    }
  } // while
  return(false);
}
