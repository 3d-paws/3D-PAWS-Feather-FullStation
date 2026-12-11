/*
 * ======================================================================================================================
 * qc.cpp - Quality Control checks for observations
 *
 * Each function takes an observation value and, when quality control is enabled (scv.qc == 1),
 * returns the QC'd value: the value itself if it is in range, otherwise the QC_ERR_* value for that
 * observation type. When quality control is disabled (scv.qc == 0) the value passed in is returned
 * unmodified, except NaN which is always returned as the QC_ERR_* value so the JSON stays valid.
 * qc_winddirection() and qc_elevation() take int values, which cannot be NaN.
 *
 * Min, max and error values come from include/qc.h.
 * ======================================================================================================================
 */
#include <Arduino.h>
#include "include/qc.h"
#include "include/nvcf.h"

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/*
 *=======================================================================================================================
 * qc_temperature() - Temperature in deg C
 *=======================================================================================================================
 */
float qc_temperature(float t) {
  if (scv.qc == 0) {
    return (isnan(t) ? QC_ERR_T : t);
  }
  return ((isnan(t) || (t < QC_MIN_T) || (t > QC_MAX_T)) ? QC_ERR_T : t);
}

/*
 *=======================================================================================================================
 * qc_globetemp() - Black globe temperature in deg C. Same as qc_temperature() with a higher maximum.
 *=======================================================================================================================
 */
float qc_globetemp(float t) {
  if (scv.qc == 0) {
    return (isnan(t) ? QC_ERR_T : t);
  }
  return ((isnan(t) || (t < QC_MIN_TG) || (t > QC_MAX_TG)) ? QC_ERR_T : t);
}

/*
 *=======================================================================================================================
 * qc_pressure() - Pressure in hPa
 *=======================================================================================================================
 */
float qc_pressure(float p) {
  if (scv.qc == 0) {
    return (isnan(p) ? QC_ERR_P : p);
  }
  return ((isnan(p) || (p < QC_MIN_P) || (p > QC_MAX_P)) ? QC_ERR_P : p);
}

/*
 *=======================================================================================================================
 * qc_humidity() - Relative Humidity in %
 *   QC disabled: raw sensor value (NaN -> QC_ERR_RH).
 *   QC enabled:  readings within QC_TOL_RH outside 0-100 are sensor tolerance (fog, dew, very dry air),
 *                clamped to 0 or 100. Anything further out is an error.
 *                Why over/under is allowed: humidity sensors are only accurate to about +/-2 to 3 %RH
 *                (HTU21DF and SHT31 about +/-2 %RH, worse near 0 and 100), so in saturated air a good
 *                sensor can read a little over 100, and in very dry air a little under 0. Those readings
 *                are valid, just past the limit by the sensor's tolerance. QC_TOL_RH (5 %RH) is about twice
 *                that tolerance, so a failing sensor drifting further out is still caught.
 *                (The HTU21DF conversion is not clamped and can read -6 to 119 %RH.)
 *=======================================================================================================================
 */
float qc_humidity(float h) {
  if (scv.qc == 0) {
    return (isnan(h) ? QC_ERR_RH : h);
  }
  if (isnan(h)) {
    return (QC_ERR_RH);
  }
  if ((h > QC_MAX_RH) && (h <= (QC_MAX_RH + QC_TOL_RH))) {
    return (QC_MAX_RH);
  }
  if ((h < QC_MIN_RH) && (h >= (QC_MIN_RH - QC_TOL_RH))) {
    return (QC_MIN_RH);
  }
  return (((h < QC_MIN_RH) || (h > QC_MAX_RH)) ? QC_ERR_RH : h);
}

/*
 *=======================================================================================================================
 * qc_heatindex() - Heat Index Temperature in deg C
 *=======================================================================================================================
 */
float qc_heatindex(float hi) {
  if (scv.qc == 0) {
    return (isnan(hi) ? QC_ERR_HI : hi);
  }
  return ((isnan(hi) || (hi < QC_MIN_HI) || (hi > QC_MAX_HI)) ? QC_ERR_HI : hi);
}

/*
 *=======================================================================================================================
 * qc_windspeed() - Wind Speed and Wind Gust in m/s
 *=======================================================================================================================
 */
float qc_windspeed(float ws) {
  if (scv.qc == 0) {
    return (isnan(ws) ? QC_ERR_WS : ws);
  }
  return ((isnan(ws) || (ws < QC_MIN_WS) || (ws > QC_MAX_WS)) ? QC_ERR_WS : ws);
}

/*
 *=======================================================================================================================
 * qc_winddirection() - Wind Direction and Wind Gust Direction in deg
 *=======================================================================================================================
 */
int qc_winddirection(int wd) {
  if (scv.qc == 0) {
    // -1 is the wind code's "no valid direction" (vane offline, no magnet, calm gust).
    // It is the int version of NaN, so it becomes the error value even with QC off.
    return ((wd < 0) ? QC_ERR_WD : wd);
  }
  return (((wd < QC_MIN_WD) || (wd > QC_MAX_WD)) ? QC_ERR_WD : wd);
}

/*
 *=======================================================================================================================
 * qc_light() - BH1750 Ambient Light in lx
 *=======================================================================================================================
 */
float qc_light(float lux) {
  if (scv.qc == 0) {
    return (isnan(lux) ? QC_ERR_BHLX : lux);
  }
  return ((isnan(lux) || (lux < QC_MIN_BHLX) || (lux > QC_MAX_BHLX)) ? QC_ERR_BHLX : lux);
}

/*
 *=======================================================================================================================
 * qc_rain() - Rain Gauge in mm
 *   seconds is the duration the rain was collected over. QC_MAX_RG is a 1 minute maximum, so the
 *   maximum allowed is scaled by (seconds / 60), the same as in sensor_rgop.cpp and eeprom.cpp.
 *   Callers round the time down to whole seconds, so a window under 1 s is treated as 1 s.
 *=======================================================================================================================
 */
float qc_rain(float rain, unsigned long seconds) {
  if (scv.qc == 0) {
    return (isnan(rain) ? QC_ERR_RG : rain);
  }
  if (seconds < 1) {
    seconds = 1;   // A sample under 1 s must not get a 0 mm limit and lose its tips
  }
  return ((isnan(rain) || (rain < QC_MIN_RG) || (rain > (((float)seconds / 60.0f) * QC_MAX_RG))) ? QC_ERR_RG : rain);
}

/*
 *=======================================================================================================================
 * qc_elevation() - Station Elevation in m
 *=======================================================================================================================
 */
int qc_elevation(int elev) {
  if (scv.qc == 0) {
    return (elev);
  }
  return (((elev < QC_MIN_ELEV) || (elev > QC_MAX_ELEV)) ? QC_ERR_ELEV : elev);
}
