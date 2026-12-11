/*
 * ======================================================================================================================
 *  gps.cpp - GPS Functions
 * ======================================================================================================================
 */
#include "include/output.h"
#include "include/time.h"
#include "include/support.h"
#include "include/main.h"
#include "include/obs.h"
#include "include/gps.h"


/*
Adafruit Mini GPS PA1010D - UART and I2C - STEMMA QT
  https://www.adafruit.com/product/4415

https://www.quora.com/How-long-does-it-take-to-get-a-GPS-fix
The GPS needs to know where are satellites are.

For a cold start, where it has zero information, it needs to start by locating all satellites and getting a rough 
estimate of the satellite tracks. If it finds one satellite it can get this rough information - called almanac - 
from that satellite. But this information is repeatedly sent with a period of 12.5 minutes. So a very long wait. 
But newer GPS can normally listen to 12 or more satellites concurrently, so a more common time for a cold start 
may be 2–4 minutes.

For a warm start, the GPS receiver has a rough idea about the current time, position (within 100 km) and speed 
and have a valid almanac (not older than 180 days). Then it can focus on getting the more detailed orbital 
information for the satellites. This is called ephemeris. This information is valid for 4 hours and each 
satellite repeats it every 30 seconds. An older GPS may need about 45 seconds for this, but many newer GPS 
can cut down this by listening to many satellites concurrently and hopefully quickly get the relevant data 
for enough satellites to get a fix.

If the GPS has valid ephemeris data (i.e. max 4 hours old) and haven’t moved too far or changed speed too 
much, it can get a fix within seconds. The really old GPS receivers needed over 20 seconds but new GPS 
normally might need about 2 seconds.

The very slow speed waiting for the relevant almanac and ephemeris data can be solved by using Assisted 
GPS (A-GPS) where the receiver has access to side channel communication. A mobile phone may use Internet 
to retrieve the almanac very quickly and may even use the seen cellular towers or WiFi networks to get a 
rough location estimate, making it possible to use this rough location to retrieve th ephemeris data over 
the side channel. So with A-GPS it’s possible to even do warm or cold starts within a few seconds. But 
without side channel communication, even the best of the best receivers often needs 40 seconds or more 
if they have no recent information cached in the GPS module - they just have to wait for the relevant 
data to be transmitted by any of the located and tracked satellites.

The PA1010D, “Backup mode” is a low-power state entered by sending the GPS sleep command, typically 
$PMTK225,4∗2F, which puts the module into backup mode. In this mode, the module keeps only minimal 
state so it can resume faster than from a full cold start, and the datasheet notes the board has a 
dedicated WAKE pin for low-power/standby operation.

If using the Adafruit library over UART or I2C, the practical approach is to send that sleep command 
to the module; some users note that waking back up may be easier over UART than over I2C depending on 
the library setup.

The PA1010D’s highest normal operating current is about 36 mA at 3.3 V during acquisition; in regular 
tracking it’s about 28 mA, and Adafruit’s product page rounds it to about 30 mA during navigation.

For standby mode, send this command over the GPS serial interface
gpsSerial.println("$PMTK161,0*28");
Adafruit’s datasheet says standby mode stops navigation, reduces current, and can be exited by 
sending any byte to the serial port
gpsSerial.write('X');
If you want the module to wake by command rather than “any byte,” the documented way to return
from low-power to full power is 
gpsSerial.println("$PMTK225,0*2B");

The PA1010D GPS module typically draws less than 1.0 mA in standby mode, though specific measurements 
and datasheet specifications vary depending on the implementation and hardware configuration

The receiver stops searching for and tracking satellites. However, it retains internal data (like Ephemeris 
and last known position) to allow for a Hot Start once it is woken up, typically achieving a fix in about 1 second.

myI2CGPS.begin() is just initializing the I2C connection, that typically won’t be a wake command by itself; 
it’s more of a bus/module setup call than an explicit “resume GPS” action.

For backup mode, send
gpsSerial.println("$PMTK225,4*2F");
Datasheet says the WAKE-UP pin must be tied to ground before entering backup mode, and backup mode 
cannot be exited by software; it requires hardware wake behavior instead

In backup mode, the PA1010D is down in the tens of microamps. The datasheet says about 18 µA typical at 3 V

This is a deeper sleep state where the I/O block is also powered off. It similarly stops active tracking 
but uses an internal Real-Time Clock (RTC) to estimate satellite positions while it is down. This enables 
a faster "warm start" when the module is fully powered back on

HDOP Meaning
gps.hdop.hdop() returns the Horizontal Dilution of Precision value from the GPS receiver—a unitless number
(typically 0.5-20) that measures satellite geometry quality for horizontal position accuracy (lat/lon).

  Low HDOP (<1.5): Excellent—satellites well-spread across sky, high confidence in position (±1-3m typical).
  Good (1.5-2.5): Reliable for most uses (±3-5m).
  Poor (>3.0): Clustered satellites or obstructions, avoid trusting position (±10m+ error possible).
  >6: Unusable for precision work.

  Running feather with GPS off =  0.0364 A
  Running feather with GPS on  = ~0.0745 A

GPS wake and recovery (D0 to GPS RST):
  Once in standby the PA1010D does not answer on I2C, so it cannot be woken over I2C. D0 (GPS_RST_PIN)
  is wired to the GPS RST pin and pulsed LOW (gps_reset()). A reset restarts the GPS in full power,
  which ends standby, and also clears a GPS that has hung and is holding the I2C bus.
  D0 is held HIGH the rest of the time so the GPS runs.
  Earlier versions wired D0 to the GPS RX pin and woke it with an RX pulse. That cannot clear a hung GPS:
  a GPS that hung during acquisition locked up the station (log stopped after GPS:AQUIRE).
  Whether a reset keeps the satellite data for a hot start depends on the board's backup supply (to be confirmed).
  Backup mode ($PMTK225,4) is not used: it needs the WAKE pin or a power cycle to exit.

  Note: the SAMD Wire library waits forever if a device holds the I2C bus during a transfer. Code that is
  stuck there cannot pulse the reset. The GPS is reset each time it is woken and whenever it stops answering,
  so it starts each acquisition clean; the watchdog board (A0/A1) remains the recovery for a hang that still happens.
*/

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */
I2CGPS myI2CGPS; // Hook object to the library
TinyGPSPlus gps; // Declare gps object

bool gps_exists=false;
bool gps_valid=false;
bool gps_on=false;


char gps_timestamp[32];

double gps_lat=0.0;
double gps_lon=0.0;
double gps_altm=0.0;
double gps_altf=0.0;
int    gps_sat=0;
float  gps_hdop=9999.9;

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 * ======================================================================================================================
 * gps_reset() - Pulse the PA1010D RST pin LOW. The GPS restarts in full power: this ends standby and
 *   clears a hung GPS (one holding the I2C bus or no longer sending data).
 * =======================================================================================================================
 */
static void gps_reset() {
  Output ("GPS:RESET");
  digitalWrite(GPS_RST_PIN, LOW);
  delay(GPS_RST_LOW_MS);
  digitalWrite(GPS_RST_PIN, HIGH);
}

/*
 * ======================================================================================================================
 * gps_wait_present() - After a wake the PA1010D takes a moment to answer on I2C. Poll instead of a single check.
 * =======================================================================================================================
 */
static bool gps_wait_present(uint32_t timeout_ms) {
  uint32_t start = millis();
  do {
    if (I2C_Device_Exist(GPS_ADDRESS)) {
      return (true);
    }
    delay(50);
  } while ((uint32_t)(millis() - start) < timeout_ms);
  return (false);
}

/*
 * ======================================================================================================================
 * gps_send() - Send one PMTK command in a single I2C write and report whether the GPS ACKed it.
 *   Used in place of myI2CGPS.sendMTKpacket(), which always returns true and, for a short command,
 *   still sends 6 empty I2C transactions 10 ms apart. Commands here are under 64 bytes (SAMD Wire buffer).
 * =======================================================================================================================
 */
static bool gps_send(const char *cmd) {
  Wire.beginTransmission(GPS_ADDRESS);
  Wire.write((const uint8_t *) cmd, strlen(cmd));
  bool ok = (Wire.endTransmission() == 0);
  delay(10);                          // The module needs about 10 ms to process incoming bytes
  return (ok);
}

/*
 * ======================================================================================================================
 * gps_wake() - 36 mA at 3.3 V during acquisition; in regular tracking it's about 28 mA
 *
 * If the GPS is still running (a failed gps_aquire() leaves it on), it is left alone so the acquisition
 * in progress is kept (#110). Otherwise it is in standby, or running but no longer answering (hung),
 * and is reset with a LOW pulse on its RST pin.
 * =======================================================================================================================
 */
bool gps_wake() {
  if (!gps_exists) {
    return (false);
  }

  // Still running: keep the acquisition going.
  if (gps_on && I2C_Device_Exist(GPS_ADDRESS)) {
    Output ("GPS:ON");
    return (true);
  }

  // In standby or hung: reset it.
  gps_reset();
  if (!gps_wait_present(GPS_BOOT_MS)) {
    gps_on = false;
    Output ("GPS:WAKE NR");           // No response after a reset. The daily power-cycle reboot is the next recovery.
    return (false);
  }

  gps_on = true;                      // It answers, so it is running, even if begin() fails below
  Output ("GPS:ON");
  if (myI2CGPS.begin()) {
    Output("GPS:WAKE OK");
    return (true);
  }
  Output("GPS:WAKE ERR");
  return (false);
}

/*
 * ======================================================================================================================
 * gps_sleep() - GPS_STANDBY_MODE (used) or GPS_PERIODIC_MODE
 *
 * Standby is confirmed: in standby the GPS stops answering on I2C. If it still answers after the command
 * (sent twice), gps_on stays true so rtc_refresh() will wake/acquire/sleep it again later.
 *
 * Caveat: I have seen the gps PPS led stuck on when put to sleep. Okay to ignore.
 * =======================================================================================================================
 */
void gps_sleep(int mode) {
  if (mode == GPS_PERIODIC_MODE) {
    /*
     * PA1010D $PMTK225,2,4000,15000,24000,90000*16 Command Parameters
     * -----------------------------------------------------------
     * Parameter     | Value (ms) | Meaning
     * --------------|------------|---------
     * Type          | 2          | Periodic Standby Mode (stops acquisition during sleep)
     * Run_time      | 4000       | 4s full navigation/tracking (~28mA)
     * Sleep_time    | 15000      | 15s standby (~200µA)
     * 2nd_Run_time  | 24000      | 24s extended nav (if no fix in first cycle)
     * 2nd_Sleep_time| 90000      | 90s extended sleep
     */
    gps_send("$PMTK225,2,4000,15000,24000,90000*16\r\n");
    gps_on = false;
    Output ("GPS MODE:PERIODIC");
    return;
  }

  // Standby - under 1.0 mA. Woken by a LOW pulse on GPS RST (gps_reset()).
  for (int attempt = 0; attempt < 2; attempt++) {
    if (!gps_send("$PMTK161,0*28\r\n")) {
      Output ("GPS:STBY SEND ERR");
    }
    delay(200);
    if (!I2C_Device_Exist(GPS_ADDRESS)) {
      gps_on = false;
      Output ("GPS MODE:STANDBY");
      return;
    }
  }
  gps_on = true;                      // Still answering, so it is running
  Output ("GPS:STBY FAILED");
}

/* 
 *=======================================================================================================================
 * gps_displayInfo() - 
 *=======================================================================================================================
 */
void gps_displayInfo()
{
  if (gps_valid) {
    Output ("GPN INFO:");
    sprintf(msgbuf, " DATE:%d-%02d-%02d",
      gps.date.year(),
      gps.date.month(),
      gps.date.day());
    Output(msgbuf);
  
    sprintf(msgbuf, " TIME:%02d:%02d:%02d",
      gps.time.hour(),
      gps.time.minute(),
      gps.time.second());
    Output(msgbuf);

    sprintf(msgbuf, " LAT:%f", gps_lat);
    Output(msgbuf);
    sprintf(msgbuf, " LON:%f", gps_lon);
    Output(msgbuf);
    sprintf(msgbuf, " ALT:%fm",  gps_altm);
    Output(msgbuf);
    sprintf(msgbuf, " ALT:%fft", gps_altf);
    Output(msgbuf);
    sprintf(msgbuf, " SAT:%d", gps_sat);
    Output(msgbuf);
    sprintf(msgbuf, " HDOP:%f", gps_hdop);
    Output(msgbuf);
    sprintf(msgbuf, " ON:%d", (gps_on)?1:0);
    Output(msgbuf);
  }
  else{
    Output("GPS:!VALID");
  }
}

/*
 *=======================================================================================================================
 * gps_keepoff() - The GPS answers on I2C while we think it is in standby, so it is running. Put it back to
 *                 standby. In standby it does not answer on I2C.
 *=======================================================================================================================
 */
void gps_keepoff() {
  if (gps_exists && (gps_on==false) && I2C_Device_Exist(GPS_ADDRESS)) {
    Output("GPS KEEPOFF()");
    gps_sleep(GPS_STANDBY_MODE);      // About 0.5 s. If it fails gps_on is set true and rtc_refresh() handles it.
  }
}

/*
 *=======================================================================================================================
 * gps_Update_Check() - Called every loop() pass. Make sure a GPS we put in standby stays there.
 *=======================================================================================================================
 */
void gps_Update_Check() {
  if (gps_exists && (gps_on==false)) {
    gps_keepoff();
  }
}

/* 
 *=======================================================================================================================
 * gps_aquire() - return true if aquired
 * 
 * Assume the GPS is on and gps_wake() was called before this function.
 * 
 * If we do not aquire gps time, we leave the gps powered on.
 * If we stop calling gps.encode(myI2CGPS.read()); then gps data becomes stale.
 *=======================================================================================================================
 */
bool gps_aquire() {
  static const unsigned long timeoutMs     = 30000UL;
  static const unsigned long feedbackMs    = 1000UL;
  static const unsigned long freshnessMs   = 2000UL;
  static const uint8_t       GPS_MIN_SATS  = 4;
  static const double        GPS_MAX_HDOP  = 2.5;

  // Do not trust GPS data from a previous acquisition.
  gps_valid = false;

  if (!gps_exists) {
    return false;
  }
  Output ("GPS:AQUIRE");

  // Clear date/time update flags from a previous acquisition.
  // Reading value() clears the update flag without erasing the value.
  (void)gps.date.value();
  (void)gps.time.value();

  const unsigned long acquisitionStart = millis();
  unsigned long lastFeedback = acquisitionStart;

  while (millis() - acquisitionStart < timeoutMs) {
    const unsigned long currentMillis = millis();

    if (SerialConsoleEnabled && (currentMillis - lastFeedback >= feedbackMs)) {
      Serial.print(".");
      lastFeedback = currentMillis;
    }

    if (!myI2CGPS.available()) {
      // Each empty available() reads 255 bytes over I2C (26 ms at 100 kHz). Pause so the bus is not
      // held busy for the whole 30 s. The GPS sends ~500 bytes/s at 1 Hz, so this still keeps up.
      delay(5);
      continue;
    }

    // Evaluate only after a complete, checksum-valid sentence.
    if (!gps.encode(myI2CGPS.read())) {
      continue;
    }

    // Capture these flags before reading date/time values.
    const bool dateUpdated = gps.date.isUpdated();
    const bool timeUpdated = gps.time.isUpdated();

    // Clear the flags after each completed sentence so updates
    // cannot accumulate across separate sentences.
    (void)gps.date.value();
    (void)gps.time.value();

    // Require a sentence that updated both date and time.
    if (!dateUpdated || !timeUpdated) {
      continue;
    }

    // All fields used to qualify the fix must be valid.
    if (!gps.date.isValid() ||
        !gps.time.isValid() ||
        !gps.location.isValid() ||
        !gps.altitude.isValid() ||
        !gps.satellites.isValid() ||
        !gps.hdop.isValid()) {
      continue;
    }

    // All fields used to qualify the fix must be recent.
    if (gps.date.age() >= freshnessMs ||
        gps.time.age() >= freshnessMs ||
        gps.location.age() >= freshnessMs ||
        gps.altitude.age() >= freshnessMs ||
        gps.satellites.age() >= freshnessMs ||
        gps.hdop.age() >= freshnessMs) {
      continue;
    }

    // Date/time sanity checks and position-quality requirements.
    if ((gps.date.year() >= TM_VALID_YEAR_START) &&
        (gps.date.year() <= TM_VALID_YEAR_END) &&
        (gps.date.month() >= 1) &&
        (gps.date.month() <= 12) &&
        (gps.date.day() >= 1) &&
        (gps.date.day() <= 31) &&
        (gps.time.hour() <= 23) &&
        (gps.time.minute() <= 59) &&
        (gps.time.second() <= 59) &&
        (gps.satellites.value() >= GPS_MIN_SATS) &&
        (gps.hdop.hdop() < GPS_MAX_HDOP)) {

      gps_valid = true;
      break;
    }
  }

  // Clean up after the progress dots.
  if (SerialConsoleEnabled) {
    Serial.println();
  }

  if (!gps_valid) {
    Output("GPS:NOT AQUIRED");
    return false; // Leave the GPS running on failure.
  }

  // Snapshot GPS data now, before any slow work, so it all comes from one moment.
  gps_lat  = gps.location.lat();
  gps_lon  = gps.location.lng();
  gps_altm = gps.altitude.meters();
  gps_altf = gps.altitude.feet();
  gps_sat  = gps.satellites.value();
  gps_hdop = gps.hdop.hdop();

  // Update RTC_Clock as soon as possible after GPS acquisition.
  rtc.adjust(DateTime(
    gps.date.year(),
    gps.date.month(),
    gps.date.day(),
    gps.time.hour(),
    gps.time.minute(),
    gps.time.second()
  ));

  Output("GPS:AQUIRED");
  Output("GPS->RTC Set");

  // Test RTC after setting.
  now = rtc.now();

  if ((now.year() >= TM_VALID_YEAR_START) &&
      (now.year() <= TM_VALID_YEAR_END) &&
      (now.month() >= 1) && (now.month() <= 12) &&
      (now.day() >= 1) && (now.day() <= 31)) {

    // Put GPS to sleep after validating the RTC.
    gps_sleep(GPS_STANDBY_MODE);

    RTC_valid = true;
    Output("RTC:VALID");

    gps_displayInfo();
    return true;
  }

  RTC_valid = false;  // After Setting the RTC with GPS time, our tests show we now made it invalid.
  gps_valid = false;  // Don't let callers treat a failed RTC check as success

  Output("RTC:CHECK FAILED");
  return false;   // Preserve existing behavior: leave the GPS running on RTC failure.
}

/* 
 *=======================================================================================================================
 * gps_initialize() - 
 *=======================================================================================================================
 */
void gps_initialize() {
  Output("GPS:INIT");
  digitalWrite(GPS_RST_PIN, HIGH);    // Set the level before the pin becomes an output, so RST is not pulsed
  pinMode(GPS_RST_PIN, OUTPUT);
  gps_reset();                        // Start clean: wakes a GPS a soft reboot (SystemReset()) left in standby or hung

  if (gps_wait_present(GPS_BOOT_MS)) {
    if (myI2CGPS.begin()) {
      gps_exists = true;
      Output("GPS:OK");
      gps_on = true;
      Output("GPS:ON");

      gps_aquire();                   // Puts the GPS in standby on success
    }
    else {
      // The GPS answers on I2C but did not respond to begin(), so we can not assume it is on
      Output("GPS:INIT ERR");
    }
  }
  else {
    Output ("GPS:NF");
  }
}