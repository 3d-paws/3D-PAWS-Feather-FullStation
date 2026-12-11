#pragma once
/*
 * ======================================================================================================================
 *  Quality Control - Min and Max Sensor Values on Surface of the Earth
 * ======================================================================================================================
 */

// Temperature
#define QC_MIN_T       -40.0     // deg C - Min Recorded -89.2°C (-128.6°F), -40.0 is sensor limit
#define QC_MAX_T       60.0      // deg C - Max Recorded 56.7°C (134°F)
#define QC_ERR_T       -999.9    // deg C Error

// Globe Temperature - black globe in full sun runs 15-25 deg C above air temperature
#define QC_MIN_TG      -40.0     // deg C - same as air, sensor limit
#define QC_MAX_TG      90.0      // deg C - air record 56.7 + ~30 for solar load. MCP9808 reads to 125.

// Preasure - We are not adjusting for altitude, record min/max values are adjusted.
#define QC_MIN_P       300.0     // hPa - Min Recorded 652.5 mmHg 869.93hPa
#define QC_MAX_P       1100.0    // hPa - Max Recorded 1083.8mb aka 1083.8hPa
#define QC_ERR_P       -999.9    // hPa Error

// Relative Humidity
#define QC_MIN_RH      0.0       // %
#define QC_MAX_RH      100.0     // %
#define QC_TOL_RH      5.0       // % - QC enabled: readings within this of 0/100 are sensor tolerance, clamped to 0/100
#define QC_ERR_RH      -999.9    // Relative Humidity Error

// Heat Index Temperature
// SEE https://www.weather.gov/ffc/hichart
#define QC_MIN_HI       -50.0    // deg C - NWS = Min 27°C (80.0°F). Below that hi_calculate() uses Steadman's
                                 //         simple formula, which tracks air temp. At T=-40°C (sensor limit)
                                 //         it gives about -48°C (RH 0%), so -50 keeps every valid reading.
#define QC_MAX_HI       85.0     // deg C - NWS chart ends at 54°C (130°F), but that is not a limit.
                                 //         Highest recorded about 81°C (178°F, Dhahran 2003).
#define QC_ERR_HI       -999.9   // deg C Error

// Wind Speed  - world-record surface wind speed measured on Mt. Washington on April 12, 1934 (231 mph or 103 mps)
#define QC_MIN_WS      0.0       // m/s
#define QC_MAX_WS      103.0     // m/s
#define QC_ERR_WS      -999.9    // Relative Humidity Error

// Wind Direction
#define QC_MIN_WD      0         // deg
#define QC_MAX_WD      360       // deg
#define QC_ERR_WD      -999      // deg Error

// Sensor BH1750 - DFRobot SEN0562 Ambient Light Sensor
#define QC_MIN_BHLX    0.0       // lx - 0 is a valid reading at night
#define QC_MAX_BHLX    65535.0   // lx - based on sensor spec
#define QC_ERR_BHLX    -999.9    // Ambient Light Error

// Rain Gauge 1 minute measurement 
#define QC_MIN_RG      0         // mm
#define QC_MAX_RG      30.0      // mm based on the world-record 1-minute rainfall in Maryland in 1956 (31.24 mm or 1.23")
#define QC_ERR_RG      -999.9    // Rain Gauge Error

// Elevation - Mount Everest measured from sea level 8,848.86
#define QC_MIN_ELEV    -440      // m - Dead Sea, is currently about -439.78 meters (below sea level)
#define QC_MAX_ELEV    8849      // m - Mount Everest measured from sea level 8,848.86
#define QC_ERR_ELEV    -999      // m default to sea level

// Function prototypes
float qc_temperature(float t);
float qc_globetemp(float t);
float qc_pressure(float p);
float qc_humidity(float h);
float qc_heatindex(float hi);
float qc_windspeed(float ws);
int   qc_winddirection(int wd);
float qc_light(float lux);
float qc_rain(float rain, unsigned long seconds);
int   qc_elevation(int elev);