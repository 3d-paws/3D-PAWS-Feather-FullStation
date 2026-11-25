/*
 * ======================================================================================================================
 *  notecard_pi.cpp - Notecard Power Information Functions
 * ======================================================================================================================
 */

#include "include/support.h"
#include "include/output.h"
#include "include/time.h"
#include "include/nvcf.h"
#include "include/sdcard.h"
#include "include/notecard.h"
#include "include/notecard_pi.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */

/*
 * Single global instance.
 * All readings start invalid; optional indications start unknown.
 */
NC_PowerInformation nc_pi = {
  false, 0.0f, "unknown", -1,
  false,  -1,
  false, 0.0f
};

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 *=======================================================================================================================
 * notecard_pi_set_lipo() - Configure Notecard's LiPo voltage profile.
 *
 * Selects voltage thresholds used to classify the measured supply voltage.
 * Does not detect battery presence or configure the battery charger.
 * Call during Notecard initialization, not before every voltage reading.
 * 
 * After setting mode returns:
 *   "usb"     - USB/line-power state detected.                            - 4.6 V or higher
 *   "high"    - Supply voltage is in the configured high-voltage range.   - 4.0 V to less than 4.6 V
 *   "normal"  - Supply voltage is in the configured normal-voltage range. - 3.5 V to less than 4.0 V
 *   "low"     - Supply voltage is in the configured low-voltage range.    - 3.2 V to less than 3.5 V
 *   "dead"    - Supply voltage is in the configured lowest-voltage range; - Below 3.2 V
 *               does not mean the battery is physically disconnected or at 0 V.
 *   "unknown" - Application default; no usable state has been stored.
 *
 * If you don't set this, mode will only return: 
 *   "usb"     - USB/line power detected
 *   "normal"  - No USB detected) supply ≥ 2.5 V
 *   "dead"    - No USB detected; supply < 2.5 V
 *=======================================================================================================================
 */
bool notecard_pi_set_lipo() {
  Output("NC:PISL");

  J *req = notecard.newRequest("card.voltage");
  if (req == NULL) {
    Output("NC:PISL NEW ERR");
    return(false);
  }

  JAddStringToObject(req, "mode", "lipo");

  // sendRequestWithRetry() takes ownership of req.
  // Do not JDelete(req) after this call.
  if (!notecard.sendRequestWithRetry(req, scv.nc_rr)) {
    Output("NC:PISL SEND ERR");
    return(false);
  }

  Output("NC:PISL OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_pi_set_charging() - Enable Notecard's charging-status detection.
 *
 * Configures card.carrier with mode "charging" so Notecard can monitor
 * the carrier's charging-status signal through its AUX_CHARGING pin.
 *
 * Requires compatible carrier hardware with AUX_CHARGING connected
 * to the battery charger's charge-in-progress indicator.
 *
 * Does not enable, disable, or configure the physical battery charger.
 * Call during Notecard initialization, not before every charging-status reading.
 *
 * Read charging status separately using notecard_pi_carrier().
 *=======================================================================================================================
 */
bool notecard_pi_set_charging() {
  Output("NC:PISC");

  J *req = notecard.newRequest("card.carrier");
  if (req == NULL) {
    Output("NC:PISC NEW ERR");
    return(false);
  }

  JAddStringToObject(req, "mode", "charging");

  // sendRequestWithRetry() takes ownership of req.
  // Do not JDelete(req) after this call.
  if (!notecard.sendRequestWithRetry(req, scv.nc_rr)) {
    Output("NC:PISC SEND ERR");
    return(false);
  }

  Output("NC:PISC OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_pi_voltage() - Read instantaneous supply voltage and power state.
 *
 * Updates:
 *   nc_pi.supply_valid
 *   nc_pi.volts
 *   nc_pi.usb_present       // -1 = unknown, 0 = no, 1 = yes. Gets set to 1 if power_state(mode) is usb
 *   nc_pi.power_state:      // beyond usb - the classifications is just a convenient set of thresholds
 *     "usb"     - USB/line-power state detected.                            - 4.6 V or higher
 *     "high"    - Supply voltage is in the configured high-voltage range.   - 4.0 V to less than 4.6 V
 *     "normal"  - Supply voltage is in the configured normal-voltage range. - 3.5 V to less than 4.0 V
 *     "low"     - Supply voltage is in the configured low-voltage range.    - 3.2 V to less than 3.5 V
 *     "dead"    - Supply voltage is in the configured lowest-voltage range; - Below 3.2 V
 *                 does not mean the battery is physically disconnected or at 0 V.
 *     "unknown" - Application default; no usable state has been stored.
 * 
 *   Voltage ranges depend on the configured card.voltage profile.
 *   These are supply-voltage categories, NOT LiPo charge percentages.
 *   After a failed refresh, the previous state remains stored;
 *   check nc_pi.supply_valid before using it.
 *
 * Example response:
 *   {"mode":"normal","value":3.95,"minutes":1440}
 *
 * Example stored values:
 *   volts       = 3.95
 *   power_state = "normal"
 *   usb_present = -1       // Field absent; unknown.
 *

 *
 * Failure preserves previous values and timestamp, but sets supply_valid=false.
 *=======================================================================================================================
 */
bool notecard_pi_voltage() {
  Output("NC:PIV");

  nc_pi.supply_valid = false;

  J *req = notecard.newRequest("card.voltage");
  if (req == NULL) {
    Output("NC:PIV NEW ERR");
    return(false);
  }

  JAddBoolToObject(req, "now", true);

  // Takes ownership of req. Do not JDelete(req) afterward.
  J *rsp = notecard.requestAndResponseWithRetry(req, scv.nc_rr);

  if (rsp == NULL) {
    notecard_exists = false;
    Output("NC:PIV REQ ERR");
    return(false);
  }

  notecard_exists = true;

  const char *err = JGetString(rsp, "err");
  if (err != NULL && err[0] != '\0') {
    Output("NC:PIV RESP ERR");
    Output(err);

    JDelete(rsp);
    return(false);
  }

  bool has_voltage = JIsNumber(JGetObjectItem(rsp, "value"));
  bool has_state = JIsString(JGetObjectItem(rsp, "mode"));

  if (!has_voltage || !has_state) {
    Output("NC:PIV NOVS ERR");

    JDelete(rsp);
    return(false);
  }

  nc_pi.volts = (float)JGetNumber(rsp, "value");

  snprintf(
      nc_pi.power_state,
      sizeof(nc_pi.power_state),
      "%s",
      JGetString(rsp, "mode")
  );

  nc_pi.usb_present =
      JIsBool(JGetObjectItem(rsp, "usb"))
          ? (JGetBool(rsp, "usb") ? 1 : 0)
          : -1;

  nc_pi.supply_valid = true;

  JDelete(rsp);

  Output("NC:PIV OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_pi_carrier() - Read Notecard's carrier charging status.
 *
 * nc_pi.charging:
 *    1 - Charging detection enabled; charging indicated.
 *    0 - Charging detection enabled; charging not indicated.
 *   -1 - Request failed, detection disabled, or invalid charging status.
 *
 * nc_pi.carrier_valid:
 *   true  - Charging status was interpreted successfully (0 or 1).
 *   false - No usable charging status was obtained.
 *
 * Call notecard_pi_set_charging() during initialization before using this function.
 *=======================================================================================================================
 */
bool notecard_pi_carrier() {
  Output("NC:PIC");

  nc_pi.carrier_valid = false;
  nc_pi.charging = -1;

  J *req = notecard.newRequest("card.carrier");
  if (req == NULL) {
    Output("NC:PIC NEW ERR");
    return(false);
  }

  // Takes ownership of req. Do not JDelete(req) afterward.
  J *rsp = notecard.requestAndResponseWithRetry(req, scv.nc_rr);

  if (rsp == NULL) {
    notecard_exists = false;
    Output("NC:PIC READ ERR");
    return(false);
  }

  notecard_exists = true;

  const char *err = JGetString(rsp, "err");
  if (err != NULL && err[0] != '\0') {
    Output("NC:PIC RSP ERR");
    Output(err);

    JDelete(rsp);
    return(false);
  }


  const char *mode = JGetString(rsp, "mode");
  J *charging = JGetObjectItem(rsp, "charging");

  // Output("NC:carrier mode:");
  // Output(mode != NULL ? mode : "(missing)");

  if (mode == NULL || strcmp(mode, "charging") != 0) {
    Output("NC:PIC CRG NF"); // charging = -1 (detection disabled or mode missing)

    JDelete(rsp);
    return(false);
  }

  if (charging == NULL) {
    // Detection enabled; no charging indication reported.
    nc_pi.charging = 0;
  } else if (JIsBool(charging)) {
    nc_pi.charging = JGetBool(rsp, "charging") ? 1 : 0;
  } else {
    Output("NC:PIC -1"); // (invalid status type)

    JDelete(rsp);
    return(false);
  }

  nc_pi.carrier_valid = true;

  /*
  if (nc_pi.charging == 1) {
    Output("NC:charging = 1 (charging indicated)");
  } else {
    Output("NC:charging = 0 (charging not indicated)");
  }
  */

  JDelete(rsp);

  Output("NC:PIC OK");
  return(true);
}


/*
 *=======================================================================================================================
 * notecard_temperature() - Read Notecard-local temperature.
 *
 * Updates:
 *   nc_pi.temperature_valid
 *   nc_pi.temperature_c
 *
 * Example response:
 *   {"value":26.5}
 *
 * Example stored value:
 *   temperature_c = 26.5
 *
 * This is not battery temperature.
 *
 * Failure preserves previous values and timestamp, but sets temperature_valid=false.
 *=======================================================================================================================
 */
bool notecard_temperature() {
  Output("NC:PIT");

  nc_pi.temperature_valid = false;

  J *req = notecard.newRequest("card.temp");
  if (req == NULL) {
    Output("NC:PIT NEW ERR");
    return(false);
  }

  // Takes ownership of req. Do not JDelete(req) afterward.
  J *rsp = notecard.requestAndResponseWithRetry(req, scv.nc_rr);

  if (rsp == NULL) {
    notecard_exists = false;
    Output("NC:PIT REQ ERR");
    return(false);
  }

  notecard_exists = true;

  const char *err = JGetString(rsp, "err");
  if (err != NULL && err[0] != '\0') {
    Output("NC:PIT ERR");
    Output(err);

    JDelete(rsp);
    return(false);
  }

  if (!JIsNumber(JGetObjectItem(rsp, "value"))) {
    Output("NC:PIT VAL ERR");

    JDelete(rsp);
    return(false);
  }

  nc_pi.temperature_c = (float)JGetNumber(rsp, "value");
  nc_pi.temperature_valid = true;

  JDelete(rsp);

  Output("NC:PIT OK");
  return(true);
}

/*
 *=======================================================================================================================
 * notecard_pi_get() - Refresh all Notecard power information.
 *
 * Returns true only when all three functions succeed.
 * Each function independently updates its portion of nc_pi.
 *=======================================================================================================================
 */
bool notecard_pi_get() {
  Output("NC:PI");

  // Call separately to ensure a failure does not skip subsequent requests.
  bool voltage_ok = notecard_pi_voltage();
  bool carrier_ok = notecard_pi_carrier();
  bool temperature_ok = notecard_temperature();

  bool complete = voltage_ok && carrier_ok && temperature_ok;

  Output(complete ? "NC:PI OK" : "NC:PI ?"); // OK or PARTIAL

  return(complete);
}

