# Version History
[←Top](../README.md)<BR>

Current release: **FFS-261208**. The release string is `VERSION_INFO` in `FullStation/FullStation.ino`. Update it and add an entry here with each release.

```
2024-01-01 RJB Initial
2024-03-25 RJB Swapped Rain Gauge Pins Now: A3=RG1, A2=RG2
2024-04-09 RJB Limited the EQ freqs used for TTN to just 868.1 868.3 868.5
2024-04-10 RJB Backed out the above just need to define the additional freqs on device at TTN
2024-04-11 RJB When Serial Console Enabled, EEPRM is cleared at Boot
               System status bit cleared for wind direction
               System status bit setup for eeprom
               Stopped clearing the GPS status bit if not found at boot
2024-04-14 RJB Converted to OTAA
2024-04-21 RJB Increased wait time to resend from 5s to 10. This helped with n2s sending.
               Changed how long we stay in n2s sending base on interval of obs (1s, 5s 15s)
2024-04-30 RJB Fixed bug in Station Monitor
               Station Monitor Line 3 now delays 5s between updates
2024-06-10 RJB Modified SF.h - isValidHexString(), hexStringToUint32(), SDC.h - SD_findKey()
               Added HI, WBT, WBGT
2024-06-23 RJB Copyright Added
2024-07-17 RJB Removed #include <ArduinoLowPower.h> not needed
2024-07-18 RJB Pin changes A2 Wind, A3 RG1, A4 RG2, A5, Distance
2024-08-09 RJB Merged changed into LoRaWAN code base to support WiFi boards
               Renamed to FullStaion LoRaWan WiFi or FSLW
2024-08-14 RJB Quality check added to WiFi NTP time
               Changed OBS_Send to look for http error code 500. For N2S being sent a 500 response
               means I move past that in the N2S file
               If year is not valid we will not send a observation.
               Added define statements for valid start and end years
2024-08-25 RJB hih8_getTempHumid() modified removing Wire.endTransmission() call.
               pm25aqi_initialize() now calls I2C_Device_Exist(PM25AQI_ADDRESS) instead of doing wire call directly.
2024-08-26 RJB Moved the WiFi connection check / reconnect to WiFi_Send()
2024-08-27 RJB Changed Distance sensor to multiply raw value by 5 for 5m, 10 for 10m, OBS will be in mm
2024-10-07 RJB Improved hi_calculate() function.
2024-11-05 RJB Discovered BMP390 first pressure reading is bad. Added read pressure to bmx_initialize()
               Bug fixes for 2nd BMP sensor in bmx_initialize() using first sensor data structure
               Now will only send humidity if bmx sensor supports it.
2025-01-26 RJB Added support for Tinovi moisture sensors (Leaf, Soil, Multi Level Soil)
               Added support for GetDeviceID()
               Added support for observation intervals 1,5,6,10,15,20,30
2025-09-11 RJB In OBS fixed casting bug on rain collection. Added (float)
               (rain > (((float) rgds / 60) * QC_MAX_RG))
               Added tmsms5 that was forgotten
2025-09-17 RJB Renamed WRDB.h to WRDA.h
               Added SD_crt_file file
               Added clear rain totals CRT.TXT

2026-02-19 RJB Release Major Update
               Added lora wan options to config file
               Added SDU boot
               SD_ClearRainTotals(); // Clear from EEPROM if CRT.TXT exists
               Added INFO_Do()
               Library Update and Changes
               Changed SD to SdFat 2.3.0
               Add Adafruit_ZeroDMA, LeafArduinoI2c, i2cArduino, i2cMultiArd
               MCCI LoRaWAN LMIC library 4.1.1 -> 5.0.1
               BMP280 2.6.2 -> 2.6.8
               BMP3XX 2.1.2 -> 2.1.6
               BusIO 1.11.6 -> 1.17.4
               GFX 1.11.1 -> 1.12.4
               HTU21DF 1.1.0 -> 1.1.2
               MCP9808 2.0.0 -> 2.0.2
               PM25_AQI 1.0.6 -> 2.0.0
               SHT31 2.2.0 -> 2.2.2
               SI1145 1.2.0 -> 1.2.2
               SSD1306 2.5.3-> 2.5.16
               Unified_Sensor 1.1.5 -> 1.1.15
               VEML7700 2.1.2 -> 2.1.6
               RTClib 2.0.3 -> 2.1.4
               Fixed bug in Wind_SampleDirection(), if AS5600 went offline we would stop doing wind.
               Moved A4/A5 to OP1/OP2
               Added OP2 option to read voltaic voltage
               Documentation Added

2026-02-24 RJB Setup RTC refresh every 4 hours
               Added #defines for the OP pin value check

2026-02-26 RJB Removed the support for Tinovi MultiLevel Soil Moisture (4 Soil and 2 Temperature)
2026-03-02 RJB AQS set tot the 3 environmental readings
               Bug Fix added in setup()
               mslp_initialize();
               hdc_initialize();
               lps_initialize();
               Bug Wind_Distance_Air_Initialize() has bit OR not logic OR
2026-03-04 RJB Info WiFi now reports LoRaWAN region (lwr)
2026-03-17 RJB Bug fix in statmon.cpp BMX identification
               Added DSMUX 1-Wire support for 8 temperature sensors dst0-7
               Added pinmode INPUT to wind rain OP1, and OP2
               Added support to set rain total rollover
               Added rtro range changed to 0-23 :00,15,30,45
2026-03-20 RJB Modified EEPROM_UpdateRainTotals() to only update eeprom on change.
2026-03-29 RJB Added volatile to interrupt routine variable definations, moved TurnLedOff defination to wrda
2026-04-12 RJB Changed GetDeviceID() to be a length of 16 instead of 24
               Bug Fix OBS_N2S_Add(); DeviceID unneeded param
2026-04-15 RJB Disabled interrupts when reading and setting shared values with the ISRs
               Created functions to obtain rg1 and rg2 values
               Modified rain ISR to only call millis() once.
               It is possible for the RTC PCF8523 or its library to give you a month value of 0 added check.
               Update GPS to power down the unit
               Removed support for VEML7700 Lux sensor address 0x10 collides with GPS
               Changed GetDeviceID() to be a length of 16 instead of 24
               Change from Serial to Output("DSMUX:Select CH Err");
               Code clean up on BMX processing in OBS and Station monitor, utilizing BMX_1_type from initializtion
               Code clean up switch to %.2f on sprintf
               Add BMP581 and SMT45 - rework the i2c 0x44 - 0x47 sensore handling
2026-04-20 RJB We now send multiple loRaWAN obs messages if we have payloads greater than 222 bytes.
2026-04-29 RJB Correction in Wind_SampleSpeed() on delta_ms.
2026-04-30 RJB Added SHT Serial Number to initialization output and INFO. Also heater info.
2026-07-28 RJB Fixed bugs
               In OBS_Build_WiFi() added & in sprintf (obsbuf+strlen(obsbuf), "&at=%d-%02d-%02dT%02d%%3A%02d%%3A%02d"
               In OBS_Send_LoRaWAN() added & in sprintf (loramsg, "&bv=%.2f", obs.bv)
               In void OBS_Do() changed to use OBS Log server not Info server on the send
               In WiFi_Send_http(s) functions handling -1 from read and and printing of the rest of the response
               EEPROM Init check if n2sfp is not 0 and there is no n2s file then reset the file offset

2026-10-26 RJB Major Update with Blues NoteCard Support Added
               We now check if SD Card is on a
                   Adafruit Adalogger FeatherWing with CS Pin #10 or a
                   Adafruit Feather M0 Adalogger with CS Pin #4
               9% program space left. Need to conserve
                 Removed HIH sensor support
                 Removed the Station Monitor code.
                 Just BMP390 and BMP588 supported so no humidity reported aka bh1 or bh2
                 Removed LPS35HW Pressure and Temperature
                 Removed HDC302x Temperature Humidity
               Changed pi from 3.14156 to 3.14159
               Moved BMP,SHT,MCP,HTU,pm25aqi to their own sensor files. Sensors_i2c_44_47 files removed
               Broke down wdra in to sensor_wind and sensor_rgop
               Removed support for Silicon Labs Si1145 - I2C - UV/IR/Visible Light Sensor
               Sensors.h & .cpp became derived.h & .cpp
               Renamed FS-LoRaWiFi src directory and main code file to FullStation
               Bug fix, on the chunking of LoRaWAN packects I missed adding the one that would not fit when buffer full
                 Also got rid of the need for count variable in OBS_Send_LoRaWAN()
               Bug fix, vbat_get() changes to 4096.0f resolution and made everything a float.
               Bug fix, removed the /100.0f from the bmp58x.
               Brokedown info in to 4 files
               Added Sensors ltr390 and bh1750

2026-10-29 RJB NoteCard Remote Update added
               Updated the SDUBoot code to support Adalogger FeatherWing (SD pin 10) or Adafruit Feather M0 Adalogger (SD pin 4)
               Reworking the Time aquire and GPS code

2026-11-05 RJB NoteCard Do Action support added
               Bug Fix in nv_readConfig() ... if (n <= 0) break; Seperates this out
2026-11-11 RJB Added Do Action's NCOBI,NCIBI,NCDFUI,NCDOAI
               Added to INFO Notecard JASON section "NC" with configuration settings
               Added Support Adafruit Feather M4 Express (SAMD51) board
               Added to INFO notecard's board voltage and temperature
2026-11-25 RJB Release to Github

2026-11-28 RJB Added features.h to conditionally compile WiFi, LoRaWAN, Notecard to save on flash memory usage
               Moved GPS Reset from Pin D5 to D0
               Moved LoRa DIO  from Pin D6 to D1
               Update Adafruit_GFX_Library from 1.12.4 to 2.0.0
2026-12-03 RJB Claude Used to look over the code.
              
2026-12-06 RJB Made QC on observations an option, qc 0=Disabled (default) 1=Enabled
               Added qc.cpp with qc_temperature(), qc_pressure(), qc_humidity(), qc_heatindex(),
                 qc_windspeed(), qc_winddirection(), qc_light(), qc_rain(), qc_elevation()
               Replaced inline QC checks in sensor, mux, dsmux, eeprom and derived code with qc_ function calls
               qc_ functions return the QC error value for NaN even when QC is disabled
               Changed, Wet Bulb Temperature (wbt) now only requires SHT_1 (MCP_1 was not used in the calculation)
               
               
```
