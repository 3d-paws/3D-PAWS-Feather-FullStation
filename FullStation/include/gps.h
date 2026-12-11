/*
 * ======================================================================================================================
 *  gps.h - GPS Definations
 * 
 * Adafruit Mini GPS PA1010D - UART and I2C - STEMMA QT https://www.adafruit.com/product/4415
 * ======================================================================================================================
 */
#include <SparkFun_I2C_GPS_Arduino_Library.h> // Command and control the I2C GPS module
#include <TinyGPS++.h>                        // Parse GPS data stream

#define GPS_ADDRESS 0x10
#define GPS_RST_PIN 0  // D0 wired to the PA1010D RST pin (active LOW). Held HIGH so the GPS runs.
                       // A LOW pulse resets the GPS: this wakes it from standby and clears a hung GPS.
#define GPS_RST_LOW_MS   50    // How long RST is held LOW
#define GPS_BOOT_MS      3000  // How long to wait for the GPS to answer on I2C after a reset

#define GPS_STANDBY_MODE 0
#define GPS_PERIODIC_MODE 2
// GPS_BACKUP_MODE (1) removed: backup mode needs the WAKE pin or a power cycle to exit.

// Extern variables
extern bool   gps_exists;
extern bool   gps_valid;
extern char   gps_timestamp[32];
extern double gps_lat;
extern double gps_lon;
extern double gps_altm;
extern double gps_altf;
extern int    gps_sat;
extern float  gps_hdop;
extern bool   gps_on;

// Function prototypes
void gps_displayInfo();
bool gps_wake();
void gps_sleep(int mode);
bool gps_aquire();
void gps_keepoff();
void gps_Update_Check();
void gps_initialize();


