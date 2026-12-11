/*
 * ======================================================================================================================
 * feather.cpp - Feather Related Board Functions and Definations
 * ======================================================================================================================
 */
#include "include/support.h"
#include "include/features.h"
#include "include/output.h"
#include "include/sdcard.h"
#include "include/wifi.h"
#include "include/notecard.h"
#include "include/lorawan.h"
#include "include/nvcf.h"
#include "include/time.h"
#include "include/main.h"
#include "include/obs.h"
#include "include/feather.h"

char DeviceID[17];              // A generated ID based on board's 128-bit serial number converted down to 64bits

const char *board_config_tag[] = {"UNKN", "M0", "M0NC", "LG", "LGNC", "WF", "WFNC", "LW", "LWNC", "M4", "M4NC"};
BOARD_CONFIG board_config = bc_unkn;


const char* pinNames[] = {
  "D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7",
  "D8", "D9", "D10", "D11", "D12", "D13",
  "A0", "A1", "A2", "A3", "A4", "A5"
};

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

 /*
 * ======================================================================================================================
 * SystemReset() - reboot the feather
 * ======================================================================================================================
 */
void SystemReset() {
  // Resets the device, just like hitting the reset button or powering down and back up.
  __disable_irq();     // Prevent pending interrupts from interfering.
  NVIC_SystemReset();  // Trigger system reset [web:4]
}

/*
 * ======================================================================================================================
 * DeviceReset() - Kill power to ourselves and do a cold boot
 * ======================================================================================================================
 */
void DeviceReset() {
  digitalWrite(REBOOT_PIN, HIGH);
  delay(5000);
  // Should not get here if relay / watchdog is connected.
  digitalWrite(REBOOT_PIN, LOW);
  delay(2000); 

  // !!! May never get here when a relay board / watchdog is connected.

  // Resets the device, just like hitting the reset button or powering down and back up.
  SystemReset();
}

/*
 * ======================================================================================================================
 * DailyReboot_Check() - Called every loop() pass. If daily_reboot (hours) is set and that much time has
 *   passed since boot, take a final observation (if the clock is valid) and do a cold boot (DeviceReset()).
 *   The observation is forced so the rain counted since the last observation is reported, not lost.
 * ======================================================================================================================
 */
void DailyReboot_Check() {
  if ((scv.daily_reboot > 0) && ((uint32_t)(millis() - DailyRebootStart) >= ((uint32_t)scv.daily_reboot * 3600000UL))) {
    Output ("Daily Reboot/OBS");

    if (RTC_valid) {
      OBS_Check(true);   // Forced observation, same clock check as the scheduled one
    }

    Output("Rebooting");
    delay(1000);

    DeviceReset();

    // We should never get here, but just incase
    Output("I'm Alive! Why?");
    DailyRebootStart = millis();
  }
}

/*
 *=======================================================================================================================
 * vbat_get() -- return battery voltage
 * 
 * The battery voltage and eInk CS are sharing the same pin. 
 * Reading the pin with analogRead() switches the pin to its analog function. 
 * That releases CS and lets the pin float to the  divider's midpoint, which is about half the battery voltage. 
 * That voltage isn't a clean logic level, and the eInk display may read it as either CS state
 *=======================================================================================================================
 */
float vbat_get() {
  float v = analogRead(VBATPIN);
#if defined(ADAFRUIT_FEATHER_M0) && ENABLE_EPD
  // M0 only: VBATPIN A7 is also D9, the eInk CS. On the M4, VBATPIN is A6 and not shared.
  pinMode(VBATPIN, OUTPUT);     // restore D9 as digital output
  digitalWrite(VBATPIN, HIGH);  // eInk CS idle (deselected)
#endif
  v *= 2.0f;    // we divided by 2, so multiply back
  v *= 3.3f;  // Multiply by 3.3V, our reference voltage
  v /= 4096.0f; // convert to voltage
  return (v);
}

/*
 *=======================================================================================================================
 * FreeRam() -- return free memory
 *=======================================================================================================================
 */
// sbrk() is defined in the toolchain's C library.
// extern "C" stops the C++ compiler from mangling the name, so the linker can find it.
// sbrk(n) moves the end of the heap by n bytes and returns the old end.
extern "C" char *sbrk(int i);

int FreeRam() {
  // A local variable lives on the stack, so its address
  // is roughly the current top of the stack.
  char stack_dummy = 0;

  // sbrk(0) moves the heap end by zero bytes (no change)
  // and returns the current end of the heap.
  // Stack address minus heap end = free bytes between them.
  return &stack_dummy - sbrk(0);
}

/*
 * ======================================================================================================================
 * GetDeviceID() - Build a 16 hex character DeviceID from the chip's 128-bit serial number
 *
 * The compression is done by XORing the first 8 bytes with the last 8 bytes 
 * of the original 16-byte identifier, ensuring all 128 bits contribute to 
 * the final result.
 *
 * The 4 serial number words are NOT contiguous:
 *   SAM D21 Data Sheet 10.3.3 (M0): 0x0080A00C, 0x0080A040, 0x0080A044, 0x0080A048
 *   SAM D5x Data Sheet 9.6    (M4): 0x008061FC, 0x00806010, 0x00806014, 0x00806018
 * The uniqueness of the serial number is guaranteed only when using all 128 bits.
 * ======================================================================================================================
 */
void GetDeviceID() {
#ifdef ARDUINO_FEATHER_M4
  static const uint32_t sn_addr[4] = { 0x008061FC, 0x00806010, 0x00806014, 0x00806018 };
#else
  static const uint32_t sn_addr[4] = { 0x0080A00C, 0x0080A040, 0x0080A044, 0x0080A048 };
#endif

  // Read the 4 words into 16 bytes, most significant byte first
  uint8_t fullId[16];
  for (int i = 0; i < 4; i++) {
    uint32_t val = *(volatile uint32_t *) sn_addr[i];
    fullId[i*4]     = (val >> 24) & 0xFF;
    fullId[i*4 + 1] = (val >> 16) & 0xFF;
    fullId[i*4 + 2] = (val >> 8)  & 0xFF;
    fullId[i*4 + 3] =  val        & 0xFF;
  }

  // Compress 16 bytes to 8 bytes using XOR (word 0 ^ word 2, word 1 ^ word 3)
  uint8_t compressedId[8];
  for (int i = 0; i < 8; i++) {
    compressedId[i] = fullId[i] ^ fullId[i + 8];
  }

  for (int i = 0; i < 8; i++) {
    sprintf (DeviceID + (i * 2), "%02X", compressedId[i]);
  }
  DeviceID[16] = '\0'; // Ensure null-termination
}

/*
 * ======================================================================================================================
 * boardcfg_initialize() -             
 * ======================================================================================================================
 */
void boardcfg_initialize() {

#if ENABLE_NOTECARD
  // Check for NoteCard before every thing else, since this can plug in to everything else.
  notecard_initialize(); // Sets "notecard_exists"  and initializes if found
#endif // ENABLE_NOTECARD

  if (SD_ChipSelect==SD_ADALOGGER_CS) { // 
    // Adafruit Feather M0 Adalogger  - Microcontroller with SD on board
#if ENABLE_NOTECARD
    if (notecard_exists) {
      board_config = bc_m0_lg_nc;
      Output("BOARD:M0 Logger w/NC");
    }
    else {
      board_config = bc_m0_lg;
      Output("BOARD:M0 Logger");
    }
#else
    board_config = bc_m0_lg;
    Output("BOARD:M0 Logger");
#endif // ENABLE_NOTECARD
  }
  else { 
    // Using Addon Board Adalogger FeatherWing with RTC + SD
#ifdef ARDUINO_FEATHER_M4
    //   Adafruit Feather M4 Express
#if ENABLE_NOTECARD
    if (notecard_exists) {
      board_config = bc_m4_nc;
      Output("BOARD:M4 w/NC");
    }
    else {
      board_config = bc_m4;
      Output("BOARD:M4");
    }
#else
    board_config = bc_m4;
    Output("BOARD:M4");
#endif // ENABLE_NOTECARD
#else
    // See what network solution we have it is going to be WiFi or LoRa
#if ENABLE_WIFI
    WiFi.setPins(8,7,4,2);
    if (WiFi_Feather_Valid()) {
      //   Adafruit Feather M0 WiFi Board
#if ENABLE_NOTECARD
      if (notecard_exists) {
        board_config = bc_m0_wf_nc;
        Output("BOARD:M0 WiFi w/NC");
        WiFi.end();   // Notecard is the network, power down the WINC1500
      }
      else {
        board_config = bc_m0_wf;
        Output("BOARD:M0 WiFi");
        WiFi_initialize();
        (WiFi_valid) ? Output("WiFi Valid") : Output("WiFi NotValid");
      }
#else
      board_config = bc_m0_wf;
      Output("BOARD:M0 WiFi");
      WiFi_initialize();
      (WiFi_valid) ? Output("WiFi Valid") : Output("WiFi NotValid");
#endif // ENABLE_NOTECARD
    }
#else
    if (false) {
    }
#endif // ENABLE_WIFI
    else {
      // Now we need to determine which of the below we have
      //   Adafruit Feather M0 LoRaWAN Board

      // delay (10000); // !!! Removed not sure why I had this - rjb
#if ENABLE_LORAWAN
      if (LW_testRadio()) {
        //   Adafruit Feather M0 LoRaWAN Board
#if ENABLE_NOTECARD
        if (notecard_exists) {
          board_config = bc_m0_lw_nc;
          Output("BOARD:M0 LoRaWAN w/NC");
        }
        else {
          board_config = bc_m0_lw;
          Output("BOARD:M0 LoRaWAN");
          LW_initialize(); // Finish initialization
        }
#else
        board_config = bc_m0_lw;
        Output("BOARD:M0 LoRaWAN");
        LW_initialize(); // Finish initialization
#endif // ENABLE_NOTECARD
        nextinfo = millis() + 60000; // Give LoRaWAN 1 minute time to Join if OTAA
      }
#else 
      if (false) {
      }
#endif // ENABLE_LORAWAN
      else {
        Output("LW Disabled");
        //   Adafruit Feather M0 Basic Proto
#if ENABLE_NOTECARD
        if (notecard_exists) {
          board_config = bc_m0_nc;
          Output("BOARD:M0 w/NC");
        }
        else {
          board_config = bc_m0;
          Output("BOARD:M0");          
        }
#else
        board_config = bc_m0;
        Output("BOARD:M0");    
#endif // ENABLE_NOTECARD
      }
    }
#endif // ARDUINO_FEATHER_M4
  }
}
