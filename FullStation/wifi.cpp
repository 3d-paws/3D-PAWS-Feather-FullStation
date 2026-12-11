/*
 * ======================================================================================================================
 *  WiFi.h - WiFi Functions
 * ======================================================================================================================
 */

#include "include/features.h"
#if ENABLE_WIFI
#include "include/main.h"
#include "include/nvcf.h"
#include "include/output.h"
#include "include/time.h"
#include "include/support.h"
#include "include/wifi.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
WiFiSSLClient wifi_ssl;
WiFiClient wifi;
bool WiFi_valid = false;          // True if this is a Feather WiFi Board
bool WiFi_info_valid = false;     // True if config file has a valid Info Server (is_*). Optional, set in WiFi_initialize()

/*
 * ======================================================================================================================
 * WiFi.status() returns:
 * WL_NO_SHIELD:      No Wi-Fi shield is present or detected. This indicates that the Wi-Fi hardware is not available.
 * WL_IDLE_STATUS:    The Wi-Fi shield is idle and ready to connect. It indicates that the shield is not currently 
 *                    connected to a network but is prepared to start a connection attempt.
 * WL_NO_SSID_AVAIL:  No SSID (network name) is available. This indicates that the Wi-Fi shield cannot find 
 *                    the specified SSID.
 * WL_SCAN_COMPLETED: A scan for available networks has completed. This status indicates that a network scan is finished, 
 *                    and the device can now proceed to connect to a network.
 * WL_CONNECTED:      The device is successfully connected to a Wi-Fi network. This status indicates that the connection 
 *                    to the specified network is active.
 * WL_CONNECT_FAILED: The attempt to connect to a Wi-Fi network failed. This status indicates that the connection 
 *                    attempt did not succeed.
 * WL_DISCONNECTED:   The device has disconnected from the Wi-Fi network. This status indicates that the connection 
 *                    was lost or terminated.
 * ======================================================================================================================
 */
int WiFiStatus = WL_NO_SHIELD;

bool     WiFi_connecting = false;  // True while WiFi_connect_wait() waits. BackGroundWork() must not reconnect then.
bool     WiFi_tried      = false;  // A connect attempt has been made (WiFi_connect_wait() or BackGroundWork())
uint32_t WiFi_last_try   = 0;      // millis() at the end of the last connect attempt

WiFiUDP udp;
unsigned int UDP_LocalPort = 2390;

char WiFiAuthType[8];

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * WiFi_SendNTP() - Send a NTP request
 * ======================================================================================================================
 */
void WiFi_SendNTP(IPAddress& address) {
  byte packetBuffer[NTP_PACKET_SIZE];
  
  // Initialize packetBuffer
  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  
  // Set the first byte to 0b11100011, which is LI (Leap Indicator) = 3 (not in sync),
  // VN (Version Number) = 4, and Mode = 3 (Client)
  packetBuffer[0] = 0b11100011;
  
  // Send the NTP request
  udp.beginPacket(address, 123);
  udp.write(packetBuffer, NTP_PACKET_SIZE);
  udp.endPacket();
}

/*
 * ======================================================================================================================
 * Wifi_GetTime() - Make a NTP request
 * ======================================================================================================================
 */
unsigned long Wifi_GetTime() {
  IPAddress ntpServerIP;
    
  Output ("WiFi GetTime()");

  if (!WiFi.hostByName(scv.ts_fqdn.c_str(), ntpServerIP)) {  // Do DNS Lookup to get NTP server's IP
    Output ("WiFi NTP DNS ERR");
    return 0;
  }

  if (!udp.begin(UDP_LocalPort)) {   // Start UDP
    Output ("WiFi UDP ERR");
    return 0;
  }

  Output ("WiFi NTP Req");
  WiFi_SendNTP(ntpServerIP);

  unsigned long startMillis = millis();
  Output ("WiFi NTP Wait");
  while (udp.parsePacket() < NTP_PACKET_SIZE) {   // Ignore nothing-yet and short/stray packets
    if (millis() - startMillis >= NTP_TIMEOUT) {
      udp.stop();
      return 0; // Timeout
    }
  }

  Output ("WiFi UDP Read");
  byte packetBuffer[NTP_PACKET_SIZE];
  int n = udp.read(packetBuffer, NTP_PACKET_SIZE);
  udp.stop();                                      // Done with the socket
  if (n < NTP_PACKET_SIZE) {
    Output ("WiFi NTP Short");
    return 0;
  }
  
  unsigned long highWord = word(packetBuffer[40], packetBuffer[41]);
  unsigned long lowWord = word(packetBuffer[42], packetBuffer[43]);
  unsigned long secsSince1900 = highWord << 16 | lowWord;
  
  const unsigned long seventyYears = 2208988800UL; // Epoch starts at 1970
  unsigned long epoch = secsSince1900 - seventyYears; // If Local Time Zone desired add  "+ timeZone * 3600"

  Output ("WiFi NTP OK");
  return (epoch);
}

/*
 * ======================================================================================================================
 * WiFi_UpdateTime() - Function to get network time and set rtc
 * ======================================================================================================================
 */
bool WiFi_UpdateTime() {

  WiFiStatus = WiFi.status();

  if ((WiFiStatus == WL_CONNECTED) && RTC_exists) {
    unsigned long networktime = Wifi_GetTime();

    DateTime dt_networktime = DateTime(networktime);
    if ((dt_networktime.year() >= TM_VALID_YEAR_START) && (dt_networktime.year() <= TM_VALID_YEAR_END)) {
      Output("WiFi NTP->RTC SET");
      rtc.adjust(dt_networktime);

      // Lets check the RTC after setting
      now = rtc.now();

      if ((now.year() >= TM_VALID_YEAR_START) &&
          (now.year() <= TM_VALID_YEAR_END) &&
          (now.month() >= 1) &&
          (now.month() <= 12) &&
          (now.day() >= 1) &&
          (now.day() <= 31)) {

        rtc_timestamp();
        sprintf (msgbuf, "%sW", timestamp);
        Output (msgbuf);
        RTC_valid = true;
        Output("RTC:VALID");
        return (true);
      }
      else {
        // After Setting the RTC with NTP time, our test shows we now made it invalid.
        RTC_valid = false;
        Output ("RTC:NOT VALID");
      }
    }
    else {
      Output("WiFi NTP BAD");
    }
  }
  return (false);
}

/*
 * ======================================================================================================================
 * WiFi_NSLookup()
 * ======================================================================================================================
 */
void WiFi_NSLookup(char *host) {
  IPAddress ip;  // Stores resolved IP

  Output("WiFi:NS");
  if (WiFi.status() == WL_CONNECTED) {
    int result = WiFi.hostByName(host, ip);
    if (result == 1) {
      snprintf(msgbuf, sizeof(msgbuf), "WiFi IP: %s->%d.%d.%d.%d", host, ip[0], ip[1], ip[2], ip[3]);
    }
    else {
      snprintf(msgbuf, sizeof(msgbuf), "WiFi IP: %s->0.0.0.0", host);
    }
    Output(msgbuf);
  }
}

/* 
 *=======================================================================================================================
 * WiFi_connect - return true if called WiFi.begin
 *   wifi_wepkey set  -> WEP   (wifi_pw is ignored, WEP has no separate password)
 *   wifi_pw set      -> WPA/2
 *   neither set      -> Open
 *=======================================================================================================================
 */
bool WiFi_connect() {
  if (scv.wifi_ssid != "") {
    sprintf (msgbuf, "WiFiCon SSID: [%s]", scv.wifi_ssid.c_str());
    Output(msgbuf);

    if (scv.wifi_wepkey != "") {
      // Connect to WEP-secured network. WEP has no separate password, wifi_pw is ignored.
      // WiFi101 needs begin(ssid, key_idx, key). key_idx 0 = the router's first key (Key 1).
      // Key must be 10 (64-bit) or 26 (128-bit) hex characters or the WINC1500 rejects it.
      strcpy (WiFiAuthType, "WEP");
      sprintf (msgbuf, "WiFi Type: %s", WiFiAuthType);
      Output(msgbuf);
      if ((scv.wifi_wepkey.length() != 10) && (scv.wifi_wepkey.length() != 26)) {
        Output ("WiFi WEP KEY LEN ERR");
        return (false);
      }
      WiFiStatus = WiFi.begin(scv.wifi_ssid.c_str(), (uint8_t) 0, scv.wifi_wepkey.c_str());
      return (true);
    }
    else if (scv.wifi_pw != "") {
      // connect to WPA-encrypted Wifi network
      strcpy (WiFiAuthType, "WPA/2");
      sprintf (msgbuf, "WiFi Type: %s", WiFiAuthType);
      Output(msgbuf);
      WiFiStatus = WiFi.begin(scv.wifi_ssid.c_str(), scv.wifi_pw.c_str());
      return (true);
    }
    else {
      // Connect to Open WiFi Network
      strcpy (WiFiAuthType, "Open");
      sprintf (msgbuf, "WiFi Type: %s", WiFiAuthType);
      Output(msgbuf);
      WiFiStatus = WiFi.begin(scv.wifi_ssid.c_str());
      return (true);
    }
  }
  else {
    // Error no SID defined
    sprintf (msgbuf, "WiFi CONERR: NO SSID");
    Output(msgbuf);
    return(false);
  }
}

/* 
 *=======================================================================================================================
 * WiFi_connect_wait()
 *=======================================================================================================================
 */
void WiFi_connect_wait(int wait_seconds) {
  Output ("WiFiConnWait");
  if (WiFi_connect()) {
    // Wait until connected or timeout. BackGroundWork() below must not start another WiFi.begin().
    WiFi_connecting = true;
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < (wait_seconds*1000)) {
      BackGroundWork(); // Burns 1 Second
    }
    WiFi_connecting = false;

    IPAddress ip = WiFi.localIP();
    char ipStr[16]; // Buffer to hold the IP address as a string
    sprintf(msgbuf, "WiFi IP: %d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    Output(msgbuf);
  
    long rssi = WiFi.RSSI();
    sprintf(msgbuf, "WiFi RSSI: %ld", rssi);
    Output(msgbuf);
  }
  WiFi_tried    = true;             // Counts as an attempt for BackGroundWork()'s retry timer
  WiFi_last_try = millis();
}

/*
 *=======================================================================================================================
 * WiFi_HTTP_Result() - Map the HTTP status line ("HTTP/1.1 201 Created") to the WiFi_Send() result
 *   1     = accepted (any 2xx)
 *   -code = server rejected this data (400, 413, 414, 422, 500). Resending will not help, skip it.
 *           Exception: the live obs and INFO senders queue -500 to N2S (a 500 may be a server outage);
 *           SD_N2S_Publish() still skips a line that gets a 500 again.
 *   0     = not sent, try again later (no/unreadable reply, 401/403/404 config problems, 408, 429, 502-504 ...)
 *=======================================================================================================================
 */
static int WiFi_HTTP_Result(const char *status_line) {
  int code = 0;
  if (sscanf(status_line, "HTTP/%*d.%*d %d", &code) != 1) {
    return (0);   // No reply or unreadable status line
  }
  if ((code >= 200) && (code <= 299)) {
    return (1);
  }
  if ((code == 400) || (code == 413) || (code == 414) || (code == 422) || (code == 500)) {
    return (-code);
  }
  return (0);
}

/*
 * ======================================================================================================================
 * WiFi_Send_http() - returns 0 (not sent, retry), 1 (OK), -code (rejected, see WiFi_HTTP_Result())
 * ======================================================================================================================
 */
 int WiFi_Send_http(char *msg, const char *webserver, int webserver_port, const char *webserver_path, int webserver_method, const char *webserver_xapikey) {
  char response[64] = "";
  char buf[96];
  int r, exit_timer=0;
  int posted = 0;

  if (WiFi.status() == WL_CONNECTED) {
    snprintf (buf, sizeof(buf), "WiFi:SEND->%s:%d", webserver, webserver_port);
    Output(buf);

    // WiFi_NSLookup(webserver);

    if (!wifi.connect(webserver, webserver_port)) {
      Output("WiFi:HTTP FAILED");
    }
    else {        
      Output("WiFi:HTTP CONNECTED");
  
      // Make a HTTP request:
      if (webserver_method == METHOD_GET) {
        // Make a HTTP GET request:
        wifi.print("GET ");
        wifi.print(msg); // path
        wifi.println(" HTTP/1.1");
        wifi.print("Host: ");
        wifi.println(webserver);
        wifi.print("X-API-Key: ");
        wifi.println(webserver_xapikey);
        wifi.println("Connection: close");
        wifi.println(); // blank line ends headers
      }
      else {
        // Construct HTTP POST request    
        wifi.print("POST ");
        wifi.print(webserver_path);
        wifi.println(" HTTP/1.1");
        wifi.print("Host: ");
        wifi.println(webserver);
        wifi.println("Content-Type: application/json");
        wifi.print("Content-Length: ");
        wifi.println(strlen(msg));
        wifi.print("X-API-Key: ");
        wifi.println(webserver_xapikey);
        wifi.println("Connection: close");
        wifi.println(); // blank line after headers
        wifi.print(msg);
      }

      Output("WiFi:HTTP SENT");

      // Check every 1s for data. While waiting take Wind Readings every 1s.
      exit_timer = 0;     
      while(wifi.connected() && !wifi.available()) {     
        BackGroundWork(); // Burns 1 Second
        if (++exit_timer >= 60) { // after 1 minutes lets call it quits
          break;
        }
      }
      
      Output("WiFi:HTTP WAIT");
        
      // Read first line of HTTP Response, then get out of the loop
      r=0;
      unsigned long startTime = millis();
      unsigned long timeout = 5000; // 5 seconds timeout 
      bool read_negative_one=false; 
      while ((wifi.connected() || wifi.available() ) && r<63 && (posted == 0)) {
        if (wifi.available()) {
          int val = wifi.read(); //gets byte from buffer 0 = no data, -1 means error
          if (val == -1) {
            // No more data, exit loop
            read_negative_one=true;
            Serial_writeln("");
            Output("READ -1");
            break;           
          }
          else {
            response[r] = (char)val;
            response[++r] = 0;  // Make string null terminated
            if ((response[r-1] == 0x0A) || (response[r-1] == 0x0D)) { // LF or CR - end of status line
              break;
            }
          }
        }
        else {
          // No data available yet, check timeout
          if (millis() - startTime > timeout) {
            Serial_writeln("");
            Serial_writeln("OBS:HTTP RESP TIMEOUT");
            break;
          }
          delay(10); // very short delay to prevent tight loop         
        }
      }

      posted = WiFi_HTTP_Result(response);

      snprintf (buf, sizeof(buf), "WiFi RESP:%s", response);   // WiFi_Send_http()
      Output(buf);

      // Print response as hex
      Serial_write(response, HEX);
      Serial_write("");

      // Early closure of a network connection on the MKR NB 1500 can contribute to communication 
      // instability or the need for modem resets in some edge cases due to how the firmware handles 
      // connection states

      // Read rest of the response after first line - I have seen this hang with unknow characters be read
      if (!read_negative_one) {
        int count=0;
        startTime = millis();   
        timeout = 5000; // 5 seconds timeout
        while (wifi.connected() || wifi.available()) { //connected or data available
          if (wifi.available()) {
            int val = wifi.read(); //gets byte from buffer 0 = no data, -1 means error
            if (val == -1) {
              // No more data, exit loop
              Serial_writeln("");
              Output("READ -1");
              break;           
            }
            else {
              char c = (char)val;
              Serial_write (c);
              if (++count > 1000){
                Serial_writeln("");
                Output("OBS:HTTP RESP BREAK");
                break;
              }
              // Reset startTime each time new data is received
              startTime = millis();
            }
          }
          else {
            // No data available yet, check timeout
            if (millis() - startTime > timeout) {
              Serial_writeln("");
              Output("OBS:HTTP RESP TIMEOUT REST");
              break;
            }
            delay(10); // very short delay to prevent tight loop
          }  
        }
        Serial_writeln("");
      }

      // Server disconnected from clinet. No data left to read. Disconnect client from the server
      wifi.stop();

      sprintf (buf, "WiFi:%sPosted=%d", (posted == 1) ? "" : "Not ", posted);
      Output(buf);
    }
  }
  return (posted);
}

/*
 * ======================================================================================================================
 * WiFi_Send_https() - returns 0 (not sent, retry), 1 (OK), -code (rejected, see WiFi_HTTP_Result())
 * ======================================================================================================================
 */
int WiFi_Send_https(char *msg, const char *webserver, int webserver_port, const char *webserver_path, int webserver_method, const char *webserver_xapikey) {
  char response[64]="";
  char buf[96];
  int r, exit_timer=0;
  int posted = 0;

  if (WiFi.status() == WL_CONNECTED) {
    snprintf (buf, sizeof(buf), "WiFi:SEND->%s:%d", webserver, webserver_port);
    Output(buf);

    // WiFi_NSLookup(webserver);

    wifi_ssl.setTimeout(15000);
    wifi_ssl.stop();
    Output("WiFi:SEND->HTTPS");
    if (!wifi_ssl.connect(webserver, webserver_port)) {
      Output("WiFi:HTTPS FAILED");
      wifi_ssl.stop();
    }
    else {        
      Output("WiFi:HTTPS CONNECTED");
      
      // Make a HTTPS request:
      if (webserver_method == METHOD_GET) {
        // Make a HTTPS GET request
        wifi_ssl.print("GET ");
        wifi_ssl.print(msg); // path
        wifi_ssl.println(" HTTP/1.1");
        wifi_ssl.print("Host: ");
        wifi_ssl.println(webserver);
        wifi_ssl.print("X-API-Key: ");
        wifi_ssl.println(webserver_xapikey);
        wifi_ssl.println("Connection: close");
        wifi_ssl.println(); // blank line ends headers
      }
      else {
        // Construct HTTPS POST request    
        wifi_ssl.print("POST ");
        wifi_ssl.print(webserver_path);
        wifi_ssl.println(" HTTP/1.1");
        wifi_ssl.print("Host: ");
        wifi_ssl.println(webserver);
        wifi_ssl.println("Content-Type: application/json");
        wifi_ssl.print("Content-Length: ");
        wifi_ssl.println(strlen(msg));
        wifi_ssl.print("X-API-Key: ");
        wifi_ssl.println(webserver_xapikey);
        wifi_ssl.println("Connection: close");
        wifi_ssl.println(); // blank line after headers
        wifi_ssl.print(msg);
      }

      Output("WiFi:HTTPS SENT");

      // Check every 1s for data. While waiting take Wind Readings every 1s.
      exit_timer = 0;     
      while(wifi_ssl.connected() && !wifi_ssl.available()) {     
        BackGroundWork(); // Burns 1 Second
        if (++exit_timer >= 60) { // after 1 minutes lets call it quits
          break;
        }
      }
      
      Output("WiFi:HTTPS WAIT");
        
      // Read first line of HTTP Response, then get out of the loop
      r=0;
      unsigned long startTime = millis();
      unsigned long timeout = 5000; // 5 seconds timeout 
      bool read_negative_one=false; 
      while ((wifi_ssl.connected() || wifi_ssl.available() ) && r<63 && (posted == 0)) {
        if (wifi_ssl.available()) {
          int val = wifi_ssl.read(); //gets byte from buffer 0 = no data, -1 means error
          if (val == -1) {
            // No more data, exit loop
            read_negative_one=true;
            Serial_writeln("");
            Output("READ -1");
            break;           
          }
          else {
            response[r] = (char)val;
            response[++r] = 0;  // Make string null terminated
            if ((response[r-1] == 0x0A) || (response[r-1] == 0x0D)) { // LF or CR - end of status line
              break;
            }
          }
        }
        else {
          // No data available yet, check timeout
          if (millis() - startTime > timeout) {
            Serial_writeln("");
            Serial_writeln("OBS:HTTPS RESP TIMEOUT");
            break;
          }
          delay(10); // very short delay to prevent tight loop         
        }
      }

      posted = WiFi_HTTP_Result(response);

      snprintf (buf, sizeof(buf), "WiFi:%s", response);        // WiFi_Send_https()
      Output(buf);

      // Print response as hex
      Serial_write(response, HEX);
      Serial_write("");

      // Early closure of a network connection on the MKR NB 1500 can contribute to communication 
      // instability or the need for modem resets in some edge cases due to how the firmware handles 
      // connection states

      // Read rest of the response after first line - I have seen this hang with unknow characters be read
      if (!read_negative_one) {
        int count=0;
        startTime = millis();   
        timeout = 5000; // 5 seconds timeout
        while (wifi_ssl.connected() || wifi_ssl.available()) { //connected or data available
          if (wifi_ssl.available()) {
            int val = wifi_ssl.read(); //gets byte from buffer 0 = no data, -1 means error
            if (val == -1) {
              // No more data, exit loop
              Serial_writeln("");
              Output("READ -1");
              break;           
            }
            else {
              char c = (char)val;
              Serial_write (c);
              if (++count > 1000){
                Serial_writeln("");
                Output("OBS:HTTPS RESP BREAK");
                break;
              }
              // Reset startTime each time new data is received
              startTime = millis();
            }
          }
          else {
            // No data available yet, check timeout
            if (millis() - startTime > timeout) {
              Serial_writeln("");
              Output("OBS:HTTPS RESP TIMEOUT REST");
              break;
            }
            delay(10); // very short delay to prevent tight loop
          }  
        }
        Serial_writeln("");
      }
      
      // Server disconnected from clinet. No data left to read. Disconnect client from the server
      wifi_ssl.stop();

      sprintf (buf, "WiFi:%sPosted", (posted == 1) ? "" : "Not ");
      Output(buf);
    }
  }
  return (posted);
}

/*
 * ======================================================================================================================
 * WiFi_Send()
 * ======================================================================================================================
 */
int WiFi_Send(char *msg, const char *webserver, int webserver_port, const char *webserver_path, int webserver_method, const char *webserver_xapikey) {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi_connect_wait(30);
  }

  if (WiFi.status() == WL_CONNECTED) {
    // 443 = HTTPS (WiFiSSLClient, site certificate must be loaded on the WINC1500).
    // Any other port (80, 8080, ...) = plain HTTP.
    if (webserver_port == 443) {
      return (WiFi_Send_https(msg, webserver, webserver_port, webserver_path, webserver_method, webserver_xapikey));
    }
    else {
      return (WiFi_Send_http(msg, webserver, webserver_port, webserver_path, webserver_method, webserver_xapikey));
    }
  }
  else {
    return (0); // Not Posted
  }
}

/*
 *=======================================================================================================================
 * WIFI_testRadio() - Test for the Feather M0 ATWINC1500 WiFi module.
 * Call before your normal WiFi initialization.
 *
 * Returns true  = module initialized; then shut down.
 * Returns false = module initialization failed.
 *
 * Does not connect to a WiFi network.
 *=======================================================================================================================
 */
bool WIFI_testRadio() {
  // Feather M0 WiFi: CS, IRQ, RESET, ENABLE
  WiFi.setPins(8, 7, 4, 2);

  if (WiFi.status() == WL_NO_SHIELD) {
    Output("WIFI:RADIO INIT FAILED");
    return false;
  }

  WiFi.end(); // Deinitialize WiFi
  Output("WIFI:RADIO DETECTED");
  return true;
}

/*
 * ======================================================================================================================
 * WiFi_Feather_Valid() - check for the presence of WiFi
 * ======================================================================================================================
 */
bool WiFi_Feather_Valid() {
  // check for the presence of the shield:
  WiFiStatus = WiFi.status(); // Attempts to initialize it again
  if (WiFiStatus == WL_NO_SHIELD) {
    WiFi_valid = false;
  }
  else {
    WiFi_valid = true;
    WiFi.setTimeout(WIFI_BEGIN_TIMEOUT_MS);   // Limit how long WiFi.begin() can block
  }
  return (WiFi_valid);
}

/* 
 *=======================================================================================================================
 * WiFi_initialize()
 *=======================================================================================================================
 */
void WiFi_initialize() {
  Output ("WiFi:INIT");
  sprintf(msgbuf, "WiFi FW: %s", WiFi.firmwareVersion());
  Output(msgbuf); 

  //String fv = WiFi.firmwareVersion();
  //sprintf (msgbuf, "WiFi FW:[%s]", fv);
  //Output(msgbuf);

  // Info Server is optional. If not set, INFO_Do() skips the INFO send over WiFi.
  if ((scv.is_fqdn.length() > 0) && (scv.is_urlpath.length() > 0) &&
      (scv.is_apikey.length() > 0) && (scv.is_port > 0)) {
    WiFi_info_valid = true;
    Output ("WiFi:INFO SVR OK");
  }
  else {
    WiFi_info_valid = false;
    Output ("WiFi:INFO SVR NOT SET");
  }

  // Validate Config File Variables for WiFi and Web Server
  if ( (scv.wifi_ssid == "") ||
       // scv.wifi_pw & scv.wifi_wepkey can be ""
       // Log Server - For example a CHORDS web server
       (scv.ls_fqdn == "") ||
       (scv.ls_port <= 0) ||
       (scv.ls_urlpath == "") ||
       (scv.ls_apikey == "") ||
       (scv.ls_instr_id < 0) ||
       // Time Server
       (scv.ts_fqdn == "")) {

    // Do not halt. A halt here reboots every 5 minutes (watchdog) forever and nothing is logged.
    // Fall back to logger mode: with WiFi_valid false, OBS, INFO and N2S fall through to the
    // logger paths and observations are still saved to the SD card.
    Output("WiFi:INVALID CFG - LOGGER MODE");
    WiFi_valid = false;
    WiFi_info_valid = false;
    WiFi.end();           // Power down the WINC1500
    return;
  }

  WiFi_connect_wait(30);

  WiFi_UpdateTime();
}
#endif // ENABLE_WIFI
