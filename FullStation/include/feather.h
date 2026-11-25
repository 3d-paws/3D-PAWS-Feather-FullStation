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
#define VBATPIN      A6
#define SAMDSNADDR   0x008061FC
#else
#define VBATPIN      A7
#define SAMDSNADDR   0x0080A00C
#endif
#define LED_PIN      LED_BUILTIN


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
float vbat_get();
void GetDeviceID();
void boardcfg_initialize();