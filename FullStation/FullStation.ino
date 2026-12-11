#define COPYRIGHT "Copyright [2026] [University Corporation for Atmospheric Research]"
#define VERSION_INFO "FFS-261211"  // Feather Full Station - Release Date

/*
  ======================================================================================================================
   3D-PAWS Feather FullStation
     Author: Robert Bubon
     Version History: see docs/VersionHistory.md (update it and VERSION_INFO with each release)

   Supported
     Board Type : Adafruit Feather M0 LoRaWAN Board https://www.adafruit.com/product/3178
     Board Type : Adafruit Feather M0 WiFi Board    https://www.adafruit.com/product/3010
     Board Type : Adafruit Feather M0 Basic Proto   https://www.adafruit.com/product/2772
     Board Type : Adafruit Feather M0 Adalogger     https://www.adafruit.com/product/2796
     Board Type : Adafruit Feather M4 Express       https://www.adafruit.com/product/3857
     Addon Board: Adalogger FeatherWing - RTC + SD  https://www.adafruit.com/product/2922
     Addon Board: Adafruit eInk Feather Friend      https://www.adafruit.com/product/4446
     Addon Breakout: Adafruit 24LC32 I2C EEPROM     https://www.adafruit.com/product/5146
     Addon Breakout: Adafruit Mini GPS PA1010D      https://www.adafruit.com/product/4415

   Board Type to Select When Compiling
     M0 = Adafruit Feather M0 (SAMD21)
     M4 = Adafruit Feather M4 Express (SAMD51)

   Required Libraries:
    adafruit-HTU21DF        https://github.com/adafruit/Adafruit_HTU21DF_Library - I2C ADDRESS 0x40
    adafruit-BusIO          https://github.com/adafruit/Adafruit_BusIO
    Adafruit_MCP9808        https://github.com/adafruit/Adafruit_MCP9808_Library - I2C ADDRESS 0x18
    Adafruit_BMP3XX         https://github.com/adafruit/Adafruit_BMP3XX          - I2C ADDRESS 0x77 and (SD0 to GND = 0x76)
    Adafruit_BMP5xx         https://github.com/adafruit/Adafruit_BMP5xx          - I2C ADDRESS 0x47 and 0x47
    Adafruit_GFX            https://github.com/adafruit/Adafruit-GFX-Library
    Adafruit_Sensor         https://github.com/adafruit/Adafruit_Sensor
    Adafruit_SHT31          https://github.com/adafruit/Adafruit_SHT31           - I2C ADDRESS 0x44 and 0x45 when ADR Pin High
    Adafruit_SHT4x          https://github.com/adafruit/Adafruit_SHT4x           - I2C ADDRESS 0x44
    Adafruit_SSD1306        https://github.com/adafruit/Adafruit_SSD1306         - I2C ADDRESS 0x3C
    Adafruit_PM25AQI        https://github.com/adafruit/Adafruit_PM25AQI         - I2C ADDRESS 0x12 - Modified to Compile, Adafruit_PM25AQI.cpp" line 104
    Adafruit LTR390         https://github.com/adafruit/Adafruit_LTR390          - I2C ADDRESS 0x53
    Adafruit EPD            https://github.com/adafruit/Adafruit_EPD
    RTCLibrary              https://github.com/adafruit/RTClib
    SdFat                   https://github.com/greiman/SdFat.git - 1.0.16 by Bill Greiman
    SENS0390                https://wiki.dfrobot.com/Ambient_Light_Sensor_0_200klx_SKU_SEN0390 - DFRobot_B_LUX_V30B - 1.0.1 I2C ADDRESS 0x94
    EEPROM                  https://docs.particle.io/reference/device-os/api/eeprom/eeprom/ , https://www.adafruit.com/product/5146
    SpatkFun_I2C_GPS        https://github.com/sparkfun/SparkFun_I2C_GPS_Arduino_Library - I2C ADDRESS 0x10
    LeafSens                https://github.com/tinovi/LeafArduinoI2c                     - I2C ADDRESS 0x61
    i2cArduino              https://github.com/tinovi/i2cArduino                         - I2C ADDRESS 0x63
    BH1750                  https://github.com/claws/BH1750                              - I2C ADDRESS 0x23
    MCCI_LoRaWAN_LMIC_library https://github.com/mcci-catena/arduino-lmic
    WiFi101                 http://www.arduino.cc/en/Reference/WiFi101
    FlashStorage            https://github.com/cmaglie/FlashStorage
  ======================================================================================================================
*/

/*
   ======================================================================================================================
   Pin Definitions for Feather M0 / M4
   Board Part
         icle    Arduino  Info & Usage                   Grove Shield Connector  eInk Feather Friend
   ======================================================================================================================
   RST                                                                           eInk RESET
   3V            3v3 Power                                                       eInk 3.3v
   ARef
   GND                                                                           eInk GND
   A0            A0       WatchDog Trigger               Grove A0
   A1            A1       WatchDog Heartbeat             Grove A0
   A2            A2       Interrupt For Anemometer       Grove A2
   A3            A3       Interrupt For Rain Gauge 1     Grove A2
   A4            A4       Option Pin 1                   Grove A4
   A5            A5       Option Pin 2                   Grove A4
   SCK           SCK      SPI0 Clock                     Not on Grove            eInk SCK
   MOS           MOSI     Used by FeatherWing SD         Not on Grove            eInk MOSI
   MIS           MISO     Used by FeatherWing SD         Not on Grove            eInk MISO
   RX0    D10    D0       GPS RST pin (GPS_RST_PIN)      Grove UART
   TX1    D9     D1       Connects to DIO1 for LoRaWAN   Grove UART
   io1    NC     DIO1     Connects to D1 for LoRaWAN     Not on Grove

   BAT           VBAT Power
   En            Control - Connect to ground to disable the 3.3v regulator
   USB           VBUS Power
   13     D8     D13      LED                            Not on Grove
   12     D7     D12      Serial Console Enable          Not on Grove
   11     D6     D11                                     Not on Grove
   10     D5     D10      Used by FeatherWing SD CS      Grove D4                eInk DC - Data/Command, High=Data Low=Command *SEE EINK NOTE
   9      D4     D9/A7    eInk FINK_CS / Bat Voltage     Grove D4                eInk FINK_CS  --  M4 Battery pin is D20/A6
   6      D3     D6       eInk SRAM_CS                   Grove D2                eInk SRAM_CS
   5      D2     D5       eInk DC                        Grove D2                eInk SD_CS  *SEE EINK NOTE
   SCL           D3       i2c Clock                      Grove I2C_1
   SDA           D2       i2c Data                       Grove I2C_1
   RST

   EINK NOTE
     We using the Adalogger FeatherWing - RTC + SD board and not use the SD option on the eInk Feather Friend board.
     Pin conflicts are going to be addressed on the Adafruit eInk Feather Friend board by moving D10 eInk DC pin to D5 (eInk SD_CS) pin
       Cut trace on D10 (eInk DC) and on D5 (eInk SD_CS).
       Solder a jumper wire from the internal side of D10 (eInk DC) to pin side D5 (eInk SD_CS)

   Not exposed on headers
   D8 = LoRa NSS aka Chip Select CS
   D4 = LoRa Reset
   D3 = LoRa DIO0

   D8 = WiFI
   D7 = WiFI
   D4 = WiFI
   D2 = WiFI
   ======================================================================================================================
*/

/*
   ======================================================================================================================
   Add SDUBoot Support for UPDATE.BIN on SD card
   ======================================================================================================================
*/
#include "boot/SDU.h"

/*
  =======================================================================================================================
   Local Includes
  =======================================================================================================================
*/
#include "include/ssbits.h"         // System Status Bits
#include "include/feather.h"        // Feather Related Board Functions and Definations
#include "include/support.h"        // Support Functions

#include "include/output.h"         // Serial and OLED Output Functions
#include "include/epd.h"            // ePaper Display

#include "include/nvcf.h"           // Non Volitile Configuration
#include "include/sdcard.h"         // SD Card Functions
#include "include/time.h"           // Time Management Functions

#include "include/eeprom.h"         // EEPROM Functions
#include "include/gps.h"            // GPS Support Functions
#include "include/mux.h"            // Mux Functions for mux connected sensors
#include "include/dsmux.h"          // Dallas One Wire Mux Functions 

#include "include/wifi.h"           // Wifi Functions
#include "include/lorawan.h"        // LoRaWAN Functions
#include "include/notecard_dfu.h"   // Notecard Device Firmware Update Functions
#include "include/notecard_doa.h"   // Notecard Device DO Action Functions
#include "include/notecard.h"       // Notecard Functions

#include "include/sensor_rgop.h"    // Rain and OptionPin Functions
#include "include/sensor_wind.h"    // Rain and OptionPin Functions
#include "include/sensor_bmp.h"     // Bosch I2C Sensor Functions
#include "include/sensor_sht.h"     // Sensirion I2C Sensor Functions
#include "include/sensor_mcp.h"     // MicroChip mcp9808 I2C Sensor Functions
#include "include/sensor_htu.h"     // HTU21DF I2C Sensor Functions
#include "include/sensor_pm25aqi.h" // PM25AQI I2C Sensor Functions
#include "include/sensor_tlw.h"     // Tinovi Leaf Wetness I2C Sensor Functions
#include "include/sensor_tsm.h"     // Tinovi Soil Moisture I2C Sensor Functions
#include "include/sensor_bh1750.h"  // DFRobot SEN0562 I2C Ambient Light Sensor Functions
#include "include/sensor_ltr390.h"  // Adafruit LTR390 I2C UV Light Sensor Functions

#include "include/derived.h"        // Derived OBS Functions
#include "include/obs.h"            // Observation Functions
#include "include/info.h"           // Info Functions
#include "include/main.h"

/*
   ======================================================================================================================
    Globals
   ======================================================================================================================
*/
bool JustPoweredOn = true;               // Used to clear SystemStatusBits set during power on device discovery

char versioninfo[sizeof(VERSION_INFO)];  // allocate enough space including null terminator
char msgbuf[MAX_MSGBUF_SIZE];            // Used to hold messages
char *msgp;                              // Pointer to message text
char Buffer32Bytes[32];                  // General storage

unsigned long Time_of_obs = 0;           // unix time of observation
uint32_t Time_of_next_obs = 0;           // time of next observation

// Local
uint32_t DailyRebootStart = 0;           // millis() when the daily reboot timer started
unsigned long nextTimeRefresh = 0;       // Time of Next Time refresh
unsigned long nextinfo = 0;              // Time of Next INFO transmit

/*
  =======================================================================================================================
   time_to_next_obs() - This will return milliseconds to next observation
  =======================================================================================================================
*/
uint32_t time_to_next_obs() {
  return (uint32_t)millis() + ((uint32_t)scv.obsi * 60000UL);
}

/*
   ======================================================================================================================
   HeartBeat() -
   ======================================================================================================================
*/
void HeartBeat() {
  digitalWrite(HEARTBEAT_PIN, HIGH);
  delay (250);
  digitalWrite(HEARTBEAT_PIN, LOW);
}

/*
   ======================================================================================================================
   BackGroundWork() - Take Sensor Reading, Check LoRa for Messages, Delay 1 Second for use as timming delay
   ======================================================================================================================
*/
void BackGroundWork() {
  uint32_t BGW_start = millis();   // Start of this 1 second timing window

  if (!scv.aqs) {
    if ((nv_op1_state() == OP1_STATE_DIST_5M) || (nv_op1_state() == OP1_STATE_DIST_10M)) {
      DS_TakeReading();
    }

    if (scv.wind) {
      Wind_TakeReading();
    }

    if (PM25AQI_exists) {
      pm25aqi_TakeReading();   // 1 minute averaging - AQS mode takes its own readings
    }
  }

#if ENABLE_WIFI
  // Check WiFi and reconnect - WiFi.begin() blocks, so only try every WIFI_RECONNECT_MS
  // Only on the WiFi-only board. WiFi_valid is also true on bc_m0_wf_nc (WiFi radio found), but there the
  // Notecard is the network and WiFi_initialize() was never called.
  // Not while WiFi_connect_wait() is waiting on its own WiFi.begin(); it calls this function while it waits.
  if ((board_config == bc_m0_wf) && WiFi_valid && !WiFi_connecting && (WiFi.status() != WL_CONNECTED)) {
    if (!WiFi_tried || ((uint32_t)(millis() - WiFi_last_try) >= WIFI_RECONNECT_MS)) {
      WiFi_tried    = true;
      WiFi_connect();
      WiFi_last_try = millis();           // Measure from the end of the attempt
    }
  }
#endif // ENABLE_WIFI

  HeartBeat();  // Burns 250ms

  while ((uint32_t)(millis() - BGW_start) < 1000UL) {
#if ENABLE_LORAWAN
    if (board_config == bc_m0_lw) {
      // LoRaWAN - Process radio callbacks. If EV_TXCOMPLETE arrives, flag clears.
      os_runloop_once(); // Run as often as we can
    }
#else
    if (false) {
    }
#endif // ENABLE_LORAWAN
    else {
      delay(50);
    }
  }

  if (!scv.aqs) {
    if (TurnLedOff) {   // Turned on by rain gauge interrupt handler
      digitalWrite(LED_PIN, LOW);
      noInterrupts();
      TurnLedOff = false;
      interrupts();
    }
  }
}

/*
   ======================================================================================================================
   setup()
   ======================================================================================================================
*/
void setup() {
  pinMode (LED_PIN, OUTPUT);
  pinMode (REBOOT_PIN, OUTPUT);    // Drive the WatchDog trigger LOW from the start, never floating during boot

  // Deselect every SPI device before anything touches the bus. epd_initialize() is the first SPI user.
  //   Pin 4:  SD CS on Adalogger; radio RESET on M0 LoRa / WiFi (HIGH = out of reset)
  //   Pin 10: SD CS on Adalogger FeatherWing
  //   Pin 8:  Radio CS on M0 LoRa / WiFi (green LED on Adalogger, so only for radio builds)
  //   Pin 9:  eInk CS (shared with VBAT)
  //   Pin 6:  eInk SRAM CS
  pinMode(SD_ADALOGGER_CS, OUTPUT);    digitalWrite(SD_ADALOGGER_CS, HIGH);
  pinMode(SD_FEATHERWING_CS, OUTPUT);  digitalWrite(SD_FEATHERWING_CS, HIGH);
#if ENABLE_LORAWAN || ENABLE_WIFI
  pinMode(RADIO_SPI_CS, OUTPUT);       digitalWrite(RADIO_SPI_CS, HIGH);
#endif
#if ENABLE_EPD
  pinMode(EPD_CS, OUTPUT);             digitalWrite(EPD_CS, HIGH);
  pinMode(SRAM_CS, OUTPUT);            digitalWrite(SRAM_CS, HIGH);
#endif

  Output_Initialize();
  delay(2000); // prevents usb driver crash on startup, do not omit this

#if ENABLE_EPD
  epd_initialize();
#endif

  analogReadResolution(12);  //Set all analog pins to 12bit resolution reads to match the SAMD21's ADC channels

  Serial_writeln(COPYRIGHT);
  strcpy(versioninfo, VERSION_INFO);
  Output (versioninfo);

  GetDeviceID();
  sprintf (msgbuf, "DevID:%s", DeviceID);
  Output (msgbuf);

  Output ("HEARTBEAT SET");
  pinMode (HEARTBEAT_PIN, OUTPUT);
  HeartBeat();

  // Initialize SD card if we have one.
  Output("SD:INIT");
  SD_initialize();
  if (!SD_exists) {
    Output("SD:NF");
  }

  EEPROM_initialize();

  nv_scv_init(); // Requires EEPROM to be initialized prior

  // Set Daily Reboot Timer
  DailyRebootStart = millis();

  rtc_initialize();

  gps_initialize();  // if found gps_aquire() will run;

  if (RTC_valid) {
    // Need a valid clock to validate the EEPROM. Validate, Dump, CRT.TXT, AQS clear.
    // Retried once a minute in loop() on an EEPROM read error.
    EEPROM_Validate_Check();
  }

  // Air Quality Station (aqs=1 in the config)
  OPT_AQS_Initialize(); // Turns on the Air Quality sensor if aqs is set in the config

  if (!scv.aqs) {
    // Optipolar Hall Effect Sensor SS451A - Rain1 Gauge
    if (scv.rg1) {
      pinMode(RAINGAUGE1_IRQ_PIN, INPUT);
      raingauge1_interrupt_count = 0;
      raingauge1_interrupt_stime = millis();
      raingauge1_interrupt_ltime = 0;  // used to debounce the tip
      attachInterrupt(RAINGAUGE1_IRQ_PIN, raingauge1_interrupt_handler, FALLING);
      Output ("RG1:ENABLED");
    }
    else {
      Output ("RG1:NOT ENABLED");
    }

    // Optipolar Hall Effect Sensor SS451A - Rain2 Gauge
    if (nv_op1_state() == OP1_STATE_RAIN) {
      pinMode(RAINGAUGE2_IRQ_PIN, INPUT);
      raingauge2_interrupt_count = 0;
      raingauge2_interrupt_stime = millis();
      raingauge2_interrupt_ltime = 0;  // used to debounce the tip
      attachInterrupt(RAINGAUGE2_IRQ_PIN, raingauge2_interrupt_handler, FALLING);
      Output ("RG2:ENABLED");
    }
    else {
      Output ("RG2:NOT ENABLED");
    }

    if (scv.wind) {
      Output ("WIND:ENABLED");
      as5600_initialize();
      // Optipolar Hall Effect Sensor SS451A - Wind Speed
      pinMode(ANEMOMETER_IRQ_PIN, INPUT);
      anemometer_interrupt_count = 0;
      anemometer_interrupt_stime = millis();
      attachInterrupt(ANEMOMETER_IRQ_PIN, anemometer_interrupt_handler, FALLING);
    }
    else {
      Output ("WIND:DISABLED");
      AS5600_exists = false; // This is set to true by default
    }
  }

  // Scan for i2c Devices and Sensors
  mux_initialize();
  if (!MUX_exists) {
    tsm_initialize(); // Check main bus
  }

  // Scan Dallas 1-Wire Mux for temperature sensors
  dsmux_initialize();

  bmp_initialize(); // Bosch I2C Sensors
  sht_initialize(); // Sensirion I2C Sensors
  mcp_initialize(); // MicroChip mcp9808 Sensors
  htu_initialize(); // HTU21DF Sensor
  pm25aqi_initialize(); // PM25AQI I2C Sensor
  tlw_initialize(); // Tinovi Leaf Mositure Sensor
  bh1750_initialize(); // DFRobot SEN0562 Ambient Light Sensor (BH1750)
  ltr390_initialize(); // Adafruit LTR390 UV Light Sensor

  // Derived Observations
  wbt_initialize();
  hi_initialize();
  wbgt_initialize();
  mslp_initialize();

  boardcfg_initialize(); // Will set notecard_exists

#if ENABLE_NOTECARD
  // Check now, at boot, if the Notecard already holds a firmware image. 
  nc_dfu_check_time = millis();
  notecard_dfu_check(); // if notecard_exists then check for and do feather firmware update if ready
#endif // ENABLE_NOTECARD

  Time_of_next_obs = millis() + 60000; // Give Network some time to connect

  if (RTC_valid) {
    Wind_Distance_Air_Initialize(); // Will call HeartBeat() - Full station call.
  }
  sprintf(msgbuf, "FreeRam:%d",FreeRam());
  Output (msgbuf);

  Output ("Loop()");
  nextTimeRefresh = 0;
}

/*
   ======================================================================================================================
   loop() -
   ======================================================================================================================
*/
void loop() {
  // Output ("LOOP");

  if (!RTC_valid) {
    // Must get time from user
    static bool first = true;
    static bool console_forced = false;   // We turned the console on for the time prompt; turn it off on resume

    delay (1000);

    if (first) {
      // Enable Serial if not already
      if ((digitalRead(SCE_PIN) != LOW) && !SerialConsoleEnabled) {
        Serial.begin(9600);
        delay(2000);
        SerialConsoleEnabled = true;
        console_forced = true;
      }

      // Show invalid time and prompt for UTC Time
      rtc_timestamp();   // Reads the RTC into now and sets timestamp (ISO 8601)
      Output(timestamp);
      Output("SET RTC w/GMT, ENTER:");
      Output("YYYY:MM:DD:HH:MM:SS");
      first = false;
    }

    // Now two things can happen. User enters valid time or we get time from GPS

    rtc_readserial(); // check for serial input, validate for rtc, set rtc, report result

    if (!RTC_valid) {
      rtc_refresh(); // Get time from WiFi / GPS / NoteCard
    }

    if (RTC_valid) {
      Output("RTC:VALID, RESUMING");
      first = true;   // Show the prompt again if the clock goes bad later
      // No reboot. The clock may have been bad for days, so re-run the rain total checks setup() does
      // with a good clock (rollover, clear totals over 2 days old). If the EEPROM was never validated,
      // EEPROM_Validate_Check() below handles it. BackGroundWork() kept the wind arrays current.
      if (eeprom_valid) {
        EEPROM_Validate();
      }
      // The SCE jumper is off, so put the console back the way setup() left it.
      // Done last so the resume messages above still reach serial.
      if (console_forced) {
        Output("SCE:OFF");
        SerialConsoleEnabled = false;
        console_forced = false;
      }
    }
  } // !RTC_Valid

  // Normal Operation
  else {
    // Retry the EEPROM validate (once a minute) if setup()'s read failed. Returns at once when validated.
    EEPROM_Validate_Check();

#if ENABLE_LORAWAN
    // Make sure an OTAA device is joined
    LW_Join_Check();
#endif // ENABLE_LORAWAN

    // Send INFO
    INFO_Check();

    // Perform an Observation, Write to SD, Send OBS (when due or at rain rollover)
    OBS_Check();
  }

  // Update the RTC clock
  rtc_Update_Check();

  // Make sure the GPS stays off
  gps_Update_Check();

#if ENABLE_NOTECARD
  // Check if it's time to check with notecard for a DFU, if so ask notcard, and if dfu ready then do it.
  notecard_dfu_check();
  notecard_doa_check();
#endif // ENABLE_NOTECARD

  // Daily Reboot, only if daily_reboot is set
  DailyReboot_Check();

  BackGroundWork();
}
