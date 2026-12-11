/*
 * ======================================================================================================================
 *  notecard_pi.h - Notecard Power Information Definations
 * ======================================================================================================================
 */
#include "features.h"
#if ENABLE_NOTECARD

/*
 *=======================================================================================================================
 * NC_PowerInformation - Flat structure for Notecard power information.
 *
 * Group validity:
 *   true  = The latest query succeeded and required fields were present.
 *   false = The latest query failed or required fields were missing.
 *
 * Failed queries preserve previous values and timestamps.
 * Check the corresponding validity flag before using a reading.
 *
 * Timestamps:
 *   Host millis() when the corresponding response was successfully stored.
 *   These are not UTC timestamps or power-transition timestamps.
 *
 * Optional Boolean indications:
 *   -1 = Unknown / field not provided.
 *    0 = No.
 *    1 = Yes.
 *=======================================================================================================================
 */
typedef struct {
  // card.voltage
  bool supply_valid;
  float volts;                       // Notecard supply voltage; not necessarily LiPo voltage.
  char power_state[24];              // Example: "usb", "high", "normal", "low", "dead".
  int8_t usb_present;                // -1 = unknown, 0 = no, 1 = yes.

  // card.carrier
  bool carrier_valid;
  int8_t charging;                   // -1 = unknown, 0 = no, 1 = yes.

  // card.temp
  bool temperature_valid;
  float temperature_c;               // Notecard-local temperature, not battery temperature.
} NC_PowerInformation;

// Extern variables
extern NC_PowerInformation nc_pi;


// Function prototypes
bool notecard_pi_set_lipo();
bool notecard_pi_set_charging();
bool notecard_pi_get();


#endif // ENABLE_NOTECARD
