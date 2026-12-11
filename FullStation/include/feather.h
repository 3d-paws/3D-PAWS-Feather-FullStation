/*
 * ======================================================================================================================
 *  feather.h - Feather Related Board Functions and Definations
 * ======================================================================================================================
 */
//#include <Arduino.h>

/*
 * =======================================================================================================================
 *  Measuring Battery - SEE https://learn.adafruit.com/adafruit-feather-m0-adalogger/power-management
 *  
 *  This voltage will 'float' at 4.2V when no battery is plugged in, due to the lipoly charger output,  so its not a good 
 *  way to detect if a battery is plugged in or not (there is no simple way to detect if a battery is plugged in)
 * =======================================================================================================================
 */

#ifdef ARDUINO_FEATHER_M4
#define VBATPIN      A6            // Not shared with another pin
#else
#define VBATPIN      A7            // Also known as D9, shared with the eInk CS (see vbat_get())
#endif
#define LED_PIN      LED_BUILTIN

// SPI chip select of the onboard radio: RFM95 (M0 LoRa) or ATWINC1500 (M0 WiFi).
// Must be HIGH whenever another SPI device (SD, eInk) is in use.
// On the M0 Adalogger this pin is the green LED; on the M4 Express it is the NeoPixel.
#define RADIO_SPI_CS 8

// Serial number addresses for GetDeviceID() are in feather.cpp (the 4 words are not contiguous)

// m0 = Adafruit Feather M0 Basic Proto
// lg = Adafruit Feather M0 Adalogger
// wf = Adafruit Feather M0 WiFi
// lw = Adafruit Feather M0 LoRaWAN
// m4 = Adafruit Feather M4 Express
// nc = Blues NoteCard
typedef enum {
  bc_unkn, bc_m0, bc_m0_nc, bc_m0_lg, bc_m0_lg_nc, bc_m0_wf, bc_m0_wf_nc, bc_m0_lw, bc_m0_lw_nc, bc_m4, bc_m4_nc 
} BOARD_CONFIG;

// Extern variables
extern char DeviceID[17];
extern const char *board_config_tag[];
extern BOARD_CONFIG board_config;
extern const char* pinNames[];

// Function prototypes
void SystemReset();
void DeviceReset();
void DailyReboot_Check();
float vbat_get();
int FreeRam();
void GetDeviceID();
void boardcfg_initialize();