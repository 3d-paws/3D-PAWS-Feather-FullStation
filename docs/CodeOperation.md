# Code Operation Notes
[←Top](../README.md)<BR>
> **Applies to:** All boards. Board-specific steps are marked in the text.

### Timing
The main loop runs then calls the background function. This function provides a 1 second delay for the main loop and performs the needed background work.

- Takes the 1 second readings
  - Distance
  - Wind
  - Air
- Makes sure we are WiFi connected (WiFi-only board, `BOARD:M0 WiFi`). A reconnect is tried at most once every 60 seconds.
- Does a Watchdog heartbeat
- Checks for LoRaWAN callbacks
- Turns off the LED if on from a rain gauge tip

In the main loop. Based on what you have configured for observation timing. Observations are performed and then transmitted. Other tasks performed are:

- ### Time Management
  A valid time source is required for normal operation and for observations to be made. The RTC clock is used for all date and time. The system clock is not used.

  If at startup the RTC is found at initialization and has a year greater than or equal to 2026 and less than or equal to 2035. We assume time on the RTC is valid.

  If the RTC is not found, the code reports "ERR:RTC-I2C NOTFOUND", sets the RTC bit in the system health bits (`hth`) and continues. The clock is not valid, so the code enters the invalid RTC mode described below. Entering a time on the serial console will report "RTC:SET FAILED", since there is no clock to set.

  If the RTC is found and does not have valid date (Invalid RTC mode). The code will wait for user input. Prompting on the serial console for date and time. If the serial console jumper is not installed, the console is turned on for this prompt.

     SET RTC w/GMT, ENTER: 
     YYYY:MM:DD:HH:MM:SS

  End the line with Newline, Carriage return or both. An invalid entry reports which field is wrong (for example "Invalid Hour:") and the code keeps waiting.

  While waiting for the user to enter a valid time and date on the serial console, the network and GPS are asked for date and time. If a Notecard is present it is asked first, then the GPS. Without a Notecard, a WiFi board asks the WiFi network, then the GPS; other boards ask the GPS.

  After setting the RTC from one of the above methods, the station resumes normal operation without a reboot ("RTC:VALID, RESUMING"). On resume the rain totals in EEPROM are validated again (the clock may have been bad for days), and if the console was turned on only for the prompt it is turned back off ("SCE:OFF").

- ### Realtime Clock (RTC) periodic refresh.
  The main code loop will update the RTC using the same sources and order as above (Notecard, WiFi network time, or GPS if attached). After a successful update the next refresh is in 4 hours. After a failed update it is tried again in 5 minutes. If this update by some odd chance invalidates the RTC; the code will revert back to the invalid RTC mode and try to obtain date and time from the network or GPS unit. It will stay in this mode until a valid date and time is obtained, then resumes normal operation without a reboot, or until the daily reboot.

- ### Daily Reboot
  A timer started at boot reboots the system after `daily_reboot` hours (default 22, 0 disables). See [Daily Reboot](DailyReboot.md).

### Transmission Failure Handling
On WiFi and LoRaWAN boards, a message that fails to transmit is appended to the Need to Send (N2S) file on the SD card and sent later, after a live observation succeeds. Boards with a Notecard do not use N2S, the Notecard holds messages until it can deliver them. See [Need to Send (N2S)](N2S.md).
