# Sensor Information
[←Top](../README.md)<BR>
> **Applies to:** All boards.

- [Sensors](#sensors)
- [Observation Tags](#observation-tags)
- [Quality Control Limits](#quality-control-limits)
- [Wind](#wind)
- [PM25AQI - I2C - Air Quality Sensor](#pm25aqi---i2c---air-quality-sensor)
- [MaxBotix Distance Sensors](#maxbotix-distance-sensors)
- [I2C Mux and Multiple Tinovi Soil Moisture/Temp Sensors](#i2c-mux-and-multiple-tinovi-soil-moisturetemp-sensors)
- [DS2482S-800 1-Wire Mux and Dallas Temperature Probes](#ds2482s-800-1-wire-mux-and-dallas-temperature-probes)
- [Derived Sensor Observations](#derived-sensor-observations)
- [Reading Voltaic Battery Voltage Breakout on the USB-C](#reading-voltaic-battery-voltage-breakout-on-the-usb-c)

## Sensors
| Sensor Model                  | Type                    | Description                                                                                              | Company URL                             |
|-------------------------------|-------------------------|----------------------------------------------------------------------------------------------------------|------------------------------------------|
| Adafruit HTU21DF              | Temp/Humidity           | Digital I2C sensor, ±2% RH, ±0.3°C, compact, low power.                                     | [Adafruit HTU21DF](https://www.adafruit.com/product/1899)   |
| Adafruit MCP9808              | Temperature             | High-precision digital temp sensor, ±0.25°C, 2.7-5.5V, I2C.                                 | [Adafruit MCP9808](https://www.adafruit.com/product/1782)   |
| Adafruit BMP390 (BMP3XX)      | Temp/Pressure           | Bosch BMP390 barometric, high-precision, I2C. The firmware checks for chip ID 0x60 (BMP390). | [Adafruit BMP390](https://www.adafruit.com/product/4816) |
| Adafruit_BMP5xx               | Temp/Pressure           | BMP5xx series (BMP581) is a high-precision barometric pressure sensors from Bosch Sensortec. The firmware checks for chip ID 0x50 (BMP581/BMP580). | [Adafruit BMP5xx](https://www.adafruit.com/product/6407) |
| Adafruit SHT31                | Temp/Humidity           | High accuracy, ±2% RH, ±0.3°C, I2C, fast response, 2.4–5.5V.                                | [Adafruit SHT31](https://www.adafruit.com/product/2857)     |
| Adafruit_SHT4x                | Temp/Humidity           | Adafruit Sensirion SHT45 Precision Temp & Humidity with PTFE                                | [Adafruit SHT45](https://www.adafruit.com/product/5665)     |
| Adafruit PM25AQI              | PM2.5 Air Quality       | Measures particulate (0.3–10um), I2C (fixed 0x12), 0-500μg/m³ range, 5V.                    | [PM25AQI](https://www.adafruit.com/product/4632)            |
| DFRobot SEN0562 - BH1750      | Ambient Light           | DFRobot claims a measurement range of 1 to 65,535 lx with 1.2 lx accuracy and IP68 waterproofing         | [DFRobot SEN0562](https://www.dfrobot.com/product-2664.html) |
| Adafruit LTR390   | UV Light Sensor          | UVA sensing with a peak spectral response between 300 and 350nm | [Adafruit LTR390](https://www.adafruit.com/product/4831) |
| Tinovi LeafSens               | Leaf Wetness/Temp       | Non-contact capacitive leaf wetness + temperature, digital.                                 | [Tinovi LeafSens](https://www.tinovi.com/leafsens)          |
| Tinovi i2cArduino             | Soil Moisture/Temp      | Capacitive soil moisture + temperature, I2C.                                                | [Tinovi i2cArduino](https://www.tinovi.com/i2carduino)      |
| AS5600                        | Magnetic Encoder        | Rotational angle/magnetic position sensor, I2C (address 0x36). Used for wind direction.     | [AS5600 Sensor](https://www.ams.com/as5600)                 |
| AS5600L                       | Magnetic Encoder        | Not supported. The firmware only looks for the AS5600 at 0x36; the AS5600L uses a different address. | [AS5600L Sensor](https://www.ams.com/as5600l)               |
| DS2482S-800 + DS18B20         | 1-Wire Mux / Temperature | 8-channel I2C to 1-Wire bridge (address 0x1F), one Dallas DS18B20 probe per channel. Library Adafruit_DS248x. | |
| SS451A (Rain Gauge)           | Hall Effect Switch      | Digital magnetic field sensor, rugged, used as rain gauge switch.                           | [SS451A Datasheet](https://sensing.honeywell.com)           |
| SS451A (Anemometer)           | Hall Effect Switch      | Used as wind anemometer sensor (rotation detection).                                        | [SS451A Datasheet](https://sensing.honeywell.com)           |
| MB7360, MB7369, MB7380, MB7389| 5m Distance             | Maxbotix Ultrasonic Distance Sensor                                                         | [Maxbotix](https://maxbotix.com/products)        |
| MB7363, MB7366, MB7383, MB7386| 10m Distance            | Maxbotix Ultrasonic Distance Sensor                                                         | [Maxbotix](https://maxbotix.com/products)        |

---
## Observation Tags
Float observations are sent with 1 decimal place, except vbv and ltruvi which are sent with 2 (`OBS_Decimals()` in obs.cpp).

| Tag Name | Description |
|----------|-------------|
| at       | Observation time (UTC), YYYY-MM-DDTHH:MM:SS |
| bv       | Feather LiPo Battery Voltage (2 decimals) |
| hth      | Health / system status bits |
| rg1      | Rain Gauge            |
| rgt1     | Rain Gauge Total (today). -999.9 if the EEPROM is missing or unreadable |
| rgp1     | Rain Gauge Total Prior (yesterday). -999.9 if the EEPROM is missing or unreadable |
| ws       | Wind Speed            |
| wd       | Wind Direction            |
| wg       | Wind Gust            |
| wgd      | Wind Gust Direction            |
| pm1s25   | PM25AQI Standard PM2.5 (µg/m³)           |
| pm1e10   | PM25AQI Environmental PM1.0 (µg/m³)           |
| pm1e25   | PM25AQI Environmental PM2.5 (µg/m³)           |
| pm1e100  | PM25AQI Environmental PM10.0 (µg/m³)           |
| bp1      | BMP3XX BMP5XX Pressure           |
| bt1      | BMP3XX BMP5XX Temperature           |
| bp2      | BMP3XX BMP5XX Pressure           |
| bt2      | BMP3XX BMP5XX Temperature           |
| st1      | SHT31 or SHT45 Temperature (0x44)    |
| sh1      | SHT31 or SHT45 Humidity (0x44)       |
| st2      | SHT31 Temperature (0x45)          |
| sh2      | SHT31 Humidity (0x45)           |
| ht1      | HTU21DF Temperature           |
| hh1      | HTU21DF Humidity           |
| mt1      | MCP9808 Temperature (0x18)          |
| mt2      | MCP9808 Temperature (0x19)          |
| gt1      | MCP9808 Globe Temperature (0x1A)           |
| gt2      | MCP9808 Globe Temperature (0x1B)           |
| dst0 - dst7 | DS18B20 Dallas Temperature on DS2482S-800 channel 0-7 |
| bhlx     | DFRobot SEN0562 - BH1750 |
| ltruvc   | LTR390 UV  |
| ltruvi   | LTR390 UV Index (2 decimals) |
| ds       | Option 1 Maxbotix Distance Gauge snow or stream (mm). If ds_baseline > 0, ds = ds_baseline - dsr |
| dsr      | Option 1 Maxbotix Distance Gauge raw distance (mm), median of the readings |
| op1r     | Option 1 analog pin raw reading           |
| rg2      | Option 1 2nd rain gauge            |
| rgt2     | Option 1 2nd rain total. -999.9 if the EEPROM is missing or unreadable |
| rgp2     | Option 1 2nd rain total prior. -999.9 if the EEPROM is missing or unreadable |
| op2r     | Option 2 analog pin raw reading            |
| vbv      | Option 2 Voltaic Battery Voltage (2 decimals) |
| vpc      | Option 2 Voltaic Percent Charge |
| hi       | SHT_1 (SHT31 or SHT45) Heat Index Temperature            |
| wbt      | SHT_1 (SHT31 or SHT45) Wet Bulb Temperature|
| wbgt     | SHT_1 (SHT31 or SHT45) Wet Bulb Globe Temperature (MCP9808 #3 globe optional) |
| mslp     | Mean Sea Level Pressure |
| tlww     | Tinovi LeafSens Wetness           |
| tlwt     | Tinovi LeafSens Temp            |
| tsmt     | Tinovi Soil Moisture Temperature |
| tsme25   | Tinovi Soil Moisture e25 |
| tsmec    | Tinovi Soil Moisture ec |
| tsmvwc   | Tinovi Soil Moisture vwc |
| tsmt-[1-8] | MUX Tinovi Soil Moisture Temperature (number is the sensor count, see I2C Mux below) |
| tsme25-[1-8] | MUX Tinovi Soil Moisture e25 |
| tsmec-[1-8] | MUX Tinovi Soil Moisture ec |
| tsmvwc-[1-8] | MUX Tinovi Soil Moisture vwc |

---
## Quality Control Limits
Limits are in include/qc.h and are applied by the qc_ functions in qc.cpp when the configuration setting `qc=1`.
When `qc=0`, values are reported as read, except NaN, which is still reported as the error value.

| Observation | Tags | QC range (qc=1) | Error value |
|-------------|------|-----------------|-------------|
| Temperature | bt1, bt2, st1, st2, ht1, mt1, mt2, tlwt, tsmt, dst0-7, wbt, wbgt | -40 to 60 °C | -999.9 |
| Globe Temperature | gt1, gt2 | -40 to 90 °C | -999.9 |
| Pressure | bp1, bp2, mslp | 300 to 1100 hPa | -999.9 |
| Relative Humidity | sh1, sh2, hh1 | 0 to 100 %. Readings up to 5 % outside (-5 to 0, 100 to 105) are clamped to 0 or 100 | -999.9 |
| Heat Index | hi | -50 to 85 °C | -999.9 |
| Light | bhlx | 0 to 65535 lx | -999.9 |
| Rain | rg1, rg2 | 0 to 30 mm per minute, scaled by the time the rain was collected over (seconds / 60 × 30 mm) | -999.9 |
| Wind Speed | ws, wg | 0 to 103 m/s | -999.9 |
| Wind Direction | wd, wgd | 0 to 360 ° | -999 |

---
## Wind

Wind is enabled with `wind=1` in the configuration, or with the `DOWIND` / `NOWIND` Notehub actions. It is not used in Air Quality Station mode (`aqs=1`).

| Tag | Observation         | Units | QC range (qc=1) | Error value |
|-----|---------------------|-------|-----------------|-------------|
| ws  | Wind Speed          | m/s   | 0 to 103        | -999.9      |
| wd  | Wind Direction      | deg   | 0 to 360        | -999        |
| wg  | Wind Gust           | m/s   | 0 to 103        | -999.9      |
| wgd | Wind Gust Direction | deg   | 0 to 360        | -999        |

### Hardware
- **Anemometer (wind speed)** – Honeywell SS451A omnipolar Hall effect switch on pin A2 (`ANEMOMETER_IRQ_PIN`, Grove A2). The cups carry 2 magnets, so one revolution gives 2 interrupts. Every falling edge runs `anemometer_interrupt_handler()`, which only adds 1 to `anemometer_interrupt_count`.
- **Wind vane (wind direction)** – AS5600 magnetic angle encoder on I²C at address 0x36. A magnet on the vane shaft sits over the chip, and the AS5600 reports the angle of the magnet as 12 bits (0–4095 per revolution).
- The firmware has no direction offset. 0° is wherever the vane magnet reads 0, so the vane must be aligned to north when it is installed.

### Sampling (every second)
`BackGroundWork()` runs about once a second from the main loop and calls **Wind_TakeReading()**. Each call fills one bucket of a 60-bucket circular buffer (`wind.bucket[]`) with:
- **direction** – from `Wind_SampleDirection()`
- **speed** – from `Wind_SampleSpeed()`
- **ms** – the length of this sample in milliseconds

At boot, `Wind_Distance_Air_Initialize()` runs `BackGroundWork()` 60 times to fill the buffer before the first observation.

**Wind_SampleSpeed()** reads and clears the interrupt count, with interrupts briefly turned off so no count is lost. It then measures the time since the previous sample and converts to m/s:

```
speed (m/s) = ( count × π × radius ) / ( ms / 1000 ) × calibration
radius = 0.079 m, calibration = 2.64 (from wind tunnel testing)
```

Each interrupt is half a revolution, so the distance per interrupt is π × radius (half of 2π × radius). The interrupt count keeps running while the main loop is busy, so no pulses are ever missed. The time between samples is passed back so the bucket knows how long it covers.

**Wind_SampleDirection()** reads the AS5600 STATUS and RAW ANGLE registers in one I²C transaction, so both come from the same sample:
- If the AS5600 does not answer on I²C, the sample is -1 (bad), and `WD Offline` is printed once.
- If the STATUS MD bit (magnet detected) is 0, there is no magnet field to measure. The angle is noise, so the sample is -1, and `WD NO MAGNET` is printed once.
- The ML (magnet too weak) and MH (magnet too strong) bits are not rejected. The chip's automatic gain usually still gives a usable angle.
- Otherwise, degrees = raw × 0.0879 (360 / 4096), which gives 0–359.

### Why samples are weighted by time
Samples are normally 1 second long, but while the main loop is busy, no samples are taken. That happens when sending an observation, during network waits (WiFi, LoRaWAN, Notecard), on SD writes, and on INFO, DFU or DoA checks. When sampling resumes, the next bucket covers the whole gap: a 10-second send makes one 10-second bucket.

The speed in that bucket is still correct, because the interrupt count covered the whole 10 seconds. But a plain average of the 60 buckets would count it as 1/60 of the minute, when it really is 10 of the 69 seconds the buffer now covers. So the wind during sends would be under-weighted.

To fix this, each bucket stores its length in ms. The speed average is weighted by the full ms. For wind speed this is total distance ÷ total time, the same as the classic "wind run" method. The direction vector is weighted by speed × ms, with ms capped at 1000, because a long bucket has a true average speed but only one direction reading, taken at its end. When every bucket is about 1000 ms, the results are identical to a plain average.

### Creating the Observations
These are computed from the 60-bucket buffer when an observation is taken (`OBS_Do()`).

**Wind Speed (ws)** – **Wind_SpeedAverage()**
```
ws = Σ( speed × ms ) / Σ( ms )
```
That is the time-weighted average speed (total distance ÷ total time) over the buffer.

**Wind Direction (wd)** – **Wind_DirectionVector()**
- Each bucket is turned into a vector, with its length set by speed × min(ms, 1000), and the north/south and east/west parts are summed:
  ```
  NS = Σ cos(direction) × speed × min(ms, 1000)
  EW = Σ sin(direction) × speed × min(ms, 1000)
  wd = atan2(EW, NS), converted to 0–359 degrees and rounded (359.6 rounds to 0)
  ```
- Vector averaging handles the 0/360 wrap: readings of 350° and 10° average to 0°, not 180°. Faster wind counts more than light wind. A long bucket counts as no more than one 1-second reading, because it holds only one direction reading.
- If **any** of the 60 directions is -1 (AS5600 offline or no magnet), wd is -1. It stays -1 until the buffer holds 60 good readings again, which is about a minute after the vane recovers.
- **Calm:** if all 60 speeds are 0, there is no vector to average, so wd is the vane's current direction (or -1 if that reading fails).

**Wind Gust (wg)** – **Wind_GustUpdate()**
- Looks at every run of 3 consecutive buckets, starting from the oldest. The gust is the highest 3-bucket sum ÷ 3, which with 1-second buckets is a 3-second gust.
- Ties go to the most recent run.
- The gust is **not** weighted by time. A long bucket is an average over a long time, so it can only lower a gust, never create a false one. A real gust during a blocked period cannot be seen.

**Wind Gust Direction (wgd)** – **Wind_GustUpdate()**
- The vector average of the directions in the 3 gust buckets, weighted by speed.
- -1 if any of the 3 directions is -1, or if all 3 speeds are 0 (calm, no gust).

`Wind_GustUpdate()` is called at the start of each observation. `Wind_Gust()` and `Wind_GustDirection()` return the values it calculated (`wind.gust` and `wind.gust_direction`).

### Quality Control
Each value goes through `qc_windspeed()` or `qc_winddirection()` (see include/qc.h).
- **QC enabled (`qc=1`):** values outside the range in the table above are replaced with the error value. A direction of -1 is reported as -999.
- **QC disabled (`qc=0`):** speeds and directions are reported as they are, but "no reading" still becomes the error value: a NaN speed becomes -999.9, and a direction of -1 becomes -999.

### INFO
The INFO message reports the wind setup as `WIND,WS(A2),AS5600`, or `,!AS5600` when the vane sensor is not found. It reports `!WIND` when wind is disabled.

---
## PM25AQI - I2C - Air Quality Sensor
### Concentration Units (standard)
- pm10_standard: Standard PM1.0 (µg/m³)  
- pm25_standard: Standard PM2.5 (µg/m³)  
- pm100_standard: Standard PM10.0 (µg/m³)
### Concentration Units (environmental)
- pm10_env: Environmental PM1.0 (µg/m³)  
- pm25_env: Environmental PM2.5 (µg/m³)  
- pm100_env: Environmental PM10.0 (µg/m³)  
### Particle Variables - Not Reporting
- 03um: ≥ 0.3 µm per 0.1 L of air  
- 05um: ≥ 0.5 µm per 0.1 L of air  
- 10um: ≥ 1.0 µm per 0.1 L of air  
- 25um: ≥ 2.5 µm per 0.1 L of air  
- 50um: ≥ 5.0 µm per 0.1 L of air  
- 100um: ≥ 10.0 µm per 0.1 L of air  

### Notes
- pms = Particulate Matter Standard  
- pme = Particulate Matter Environmental  

### Variable Tags
- pm1s25  
- pm1e10, pm1e25, pm1e100  

---
## MaxBotix Distance Sensors
### 5-Meter Sensors  
(MB7360, MB7369, MB7380, MB7389)  
Scale factor: (Vcc / 5120) per 1 mm  

- Configure with `op1=d5m` in CONFIG.TXT. The sensor is read on pin A4 (OP1).
- Feather ADC is set to 12-bit (0–4095) with `analogReadResolution(12)`: Range 0–5119 mm, resolution 1.25 mm per unit  

### 10-Meter Sensors  
(MB7363, MB7366, MB7383, MB7386)  
Scale factor: (Vcc / 10240) per 1 mm  

- Configure with `op1=d10m` in CONFIG.TXT. The sensor is read on pin A4 (OP1).
- Feather ADC is set to 12-bit (0–4095): Range 0–10239 mm, resolution 2.5 mm per unit  

### Distance Tags
- dsr is the median of the distance readings, in mm.
- If `ds_baseline` in CONFIG.TXT is greater than 0, ds = ds_baseline - dsr (for example, snow depth or stream level below a fixed mount). Otherwise ds is the same as dsr.

## I2C Mux and Multiple Tinovi Soil Moisture/Temp Sensors
- Tested with: [Adafruit PCA9548 8-Channel STEMMA QT / Qwiic I2C Multiplexer - TCA9548A](https://www.adafruit.com/product/5626) \
This I2C Multiplexer is set to I2C address 0x70. It is TCA9548A compatible.
- This [Grove - 8 Channel I2C Multiplexer/I2C Hub (TCA9548A)](https://www.seeedstudio.com/Grove-8-Channel-I2C-Hub-TCA9548A-p-4398.html) should also work.
<pre>
Below is output from the serial console at boot.
MUX:INIT
MUX OK
MUX:SCAN
  CH-0 TSM NF
  CH-1 TSM NF
  CH-2 TSM NF
  CH-3 TSM NF
  CH-4 TSM NF
  CH-5 TSM NF
  CH-6 TSM NF
  CH-7.0 TSM OK

Channels are numbered 0-7. The .0 on the "CH-7.0" above is representing the first occurrence of a discovered sensor on this channel.
In the future we may be supporting other sensors on the mux. 

 MUX sensors are reported with the below tag names. 
 [1-8] is a running count of the Tinovi sensors found, starting at 1, in channel order.
 It is not the channel number. In the example above, the sensor on CH-7 is the first one found, so its tags are tsmt-1, tsme25-1, ...
   tsmt-[1-8]    Tinovi Soil Moisture temperature
   tsme25-[1-8]  Tinovi Soil Moisture e25
   tsmec-[1-8]   Tinovi Soil Moisture ec
   tsmvwc-[1-8]  Tinovi Soil Moisture vwc
</pre>

## DS2482S-800 1-Wire Mux and Dallas Temperature Probes
- The DS2482S-800 is an 8-channel I2C to 1-Wire bridge. The firmware uses it at I2C address 0x1F (all address pins high) with the Adafruit_DS248x library.
- One Dallas DS18B20 temperature probe is supported per channel.
- Each probe found is reported as dst0 - dst7, where the number is the DS2482S-800 channel (0-7) the probe is on.
- Temperatures go through qc_temperature() (see Quality Control Limits).


## Derived Sensor Observations
Each derived calculation first checks its inputs with derived_bad(). If any input is an error value (-999.9 / -999), NaN or Inf,
the derived observation is reported as its error value. The result is then passed through the matching qc_ function (qc.cpp),
which applies the qc.h limits when the configuration setting qc=1.

```C
static bool derived_bad(double v) {
  return (isnan(v) || isinf(v) || (v < -998.0));
}
```

### Heat Index Temperature
- Heat Index (hi) is reported if sensor SHT_1 exists.
- heat_index = hi_calculate(sht1_temp, sht1_humid);
- Steadman's simple formula is worked out first. If it is 80°F (27°C) or more, the Rothfusz regression is used; below that, the simple value is the heat index.

<details><summary>hi_calculate() code</summary>

```C
/* 
 *=======================================================================================================================
 * hi_calculate() - Compute Heat Index Temperature Returns Celsius
 * 
 * SEE https://www.wpc.ncep.noaa.gov/html/heatindex_equation.shtml
 * 
 * The regression equation of Rothfusz is:
 * HI = -42.379 + 2.04901523*T + 10.14333127*RH - .22475541*T*RH - .00683783*T*T - .05481717*RH*RH + .00122874*T*T*RH + 
 *      .00085282*T*RH*RH - .00000199*T*T*RH*RH
 * 
 * The Rothfusz regression is not appropriate when conditions of temperature and humidity 
 * warrant a heat index value below about 80 degrees F. In those cases, a simpler formula 
 * is applied to calculate values consistent with Steadman's results:
 * HI = 0.5 * {T + 61.0 + [(T-68.0)*1.2] + (RH*0.094)} 
 *=======================================================================================================================
 */
float hi_calculate(float T, float RH) {
  float HI;
  float HI_f;

  if (derived_bad(T) || derived_bad(RH)) {
    return (QC_ERR_HI);
  }

  // Convert temperature from Celsius to Fahrenheit
  float T_f = T * 9.0 / 5.0 + 32.0;

  // Steadman's equation
  float HI_s = 0.5 * (T_f + 61.0 + ((T_f - 68.0)*1.2) + (RH * 0.094));

  // NWS: the simple formula above already averages with T (the 0.5 * {T + ...}).
  // If that value is 80F or more use Rothfusz, otherwise the simple value is the heat index.
  HI_f = HI_s;

  if (HI_s >= 80.0) {
    // Use Rothfusz's equation
    
    // Constants for the Heat Index formula
    float c1 = -42.379;
    float c2 = 2.04901523;
    float c3 = 10.14333127;
    float c4 = -0.22475541;
    float c5 = -0.00683783;
    float c6 = -0.05481717;
    float c7 = 0.00122874;
    float c8 = 0.00085282;
    float c9 = -0.00000199;
    
    // Heat Index calculation
    HI_f = c1 + (c2 * T_f) + (c3 * RH) + (c4 * T_f * RH) +
                (c5 * T_f * T_f) + (c6 * RH * RH) + 
                (c7 * T_f * T_f * RH) + (c8 * T_f * RH * RH) +
                (c9 * T_f * T_f * RH * RH);

    if ((RH < 13.0) && ((T_f > 80.0) && (T_f < 112.0)) ) {
      // If the RH is less than 13% and the temperature is between 80 and 112 degrees F, 
      // then the following adjustment is subtracted from HI: 
      // ADJUSTMENT = [(13-RH)/4]*SQRT{[17-ABS(T-95.)]/17}

      float Adjustment = ( (13 - RH) / 4 ) * sqrt( (17 - abs(T_f - 95.0) ) / 17 );

      HI_f = HI_f - Adjustment;

    }
    else if ((RH > 85.0) && ((T_f > 80.0) && (T_f < 87.0)) ) {
      // If the RH is greater than 85% and the temperature is between 80 and 87 degrees F, 
      // then the following adjustment is added to HI: 
      // ADJUSTMENT = [(RH-85)/10] * [(87-T)/5]

      float Adjustment = ( (RH - 85) / 10 ) * ( (87.0 - T_f) / 5 );

      HI_f = HI_f + Adjustment;
    }
  }

  // Convert Heat Index from Fahrenheit to Celsius
  HI = (HI_f - 32.0) * 5.0 / 9.0;

  // Quality Control Check
  HI = qc_heatindex(HI);

  return (HI);
}
```
</details>

### Wet Bulb Temperature
- Wet Bulb Temperature (wbt) is reported if sensor SHT_1 exists.
- wetbulb_temp = wbt_calculate(sht1_temp, sht1_humid);

<details><summary>wbt_calculate() code</summary>

```C
/* 
 *=======================================================================================================================
 * wbt_calculate() - Compute Web Bulb Temperature
 * 
 * By definition, wet-bulb temperature is the lowest temperature a portion of air can acquire by evaporative 
 * cooling only. When air is at its maximum (100 %) humidity, the wet-bulb temperature is equal to the normal 
 * air temperature (dry-bulb temperature). As the humidity decreases, the wet-bulb temperature becomes lower 
 * than the normal air temperature. Forecasters use wet-bulb temperature to predict rain, snow, or freezing rain.
 * 
 * SEE https://journals.ametsoc.org/view/journals/apme/50/11/jamc-d-11-0143.1.xml
 * SEE https://www.omnicalculator.com/physics/wet-bulb
 * 
 * Tw = T * atan[0.151977(RH + 8.313659)^1/2] + atan(T + RH%) - atan(RH - 1.676331)  + 0.00391838(RH)^3/2 * atan(0.023101 * RH%) - 4.686035
 * 
 * [ ] square bracket denote grouping for order of operations. 
 *     In Arduino code, square brackets are not used for mathematical operations. Instead, parentheses ( ).
 * sqrt(x) computes the square root of x, which is x to the 1/2.
 * pow(RH, 1.5) calculates RH to the 3/2, which is the relative humidity raised to the power of 1.5.
 *=======================================================================================================================
 */
double wbt_calculate(double T, double RH) {
  if (derived_bad(T) || derived_bad(RH)) {
    return (QC_ERR_T);
  }

  // Output("WBT:CALC");

  // Equation components
  double term1 = T * atan(0.151977 * sqrt(RH + 8.313659));
  double term2 = atan(T + RH);
  double term3 = atan(RH - 1.676331);
  double term4 = 0.00391838 * pow(RH, 1.5) * atan(0.023101 * RH);
  double constant = 4.686035;

  // Wet bulb temperature calculation
  double Tw = term1 + term2 - term3 + term4 - constant;

  Tw = qc_temperature(Tw);
  return (Tw);
}
```
</details>


### Wet Bulb Globe Temperature
- Wet Bulb Globe Temperature (wbgt) is reported if sensor SHT_1 exists.
- Two Methods of computing based on MCP_3 sensor existing (Black Globe sensor, gt1).
- if MCP_3 use wbgt = wbgt_using_wbt(sht1_temp, mcp3_temp, wetbulb_temp);
- Otherwise wbgt = wbgt_using_hi(heat_index); - requires SHT_1 exists 
- wbgt_using_hi() reports -999.9 when the heat index is below 0°C (the formula is a heat-stress fit).
- wbgt_using_hi() holds the heat index at 141.2°F (the peak of the fit) before working out WBGT, so higher heat index values give the same WBGT as 141.2°F.

<details><summary>wbgt_using_wbt() and wbgt_using_hi() code</summary>

```C
/* 
 *=======================================================================================================================
 * wbgt_using_wbt() - Compute Web Bulb Globe Temperature using web bulb temperature
 *=======================================================================================================================
 */
double wbgt_using_wbt(double Ta, double Tg, double Tw) {
  // Ta = sht1 temp (air)
  // Tg = mcp3 temp (globe)
  // Tw = wbt_calculate(Ta, RH)

  if (derived_bad(Ta) || derived_bad(Tg) || derived_bad(Tw)) {
    return (QC_ERR_T);
  }

  double wbgt = (0.7 * Tw) + (0.2 * Tg) + (0.1 * Ta);  // This will be Celsius

  wbgt = qc_temperature(wbgt);

  return (wbgt);
}
```
```C
/* 
 *=======================================================================================================================
 * wbgt_using_hi() - Compute Web Bulb Globe Temperature using Heat Index
 *=======================================================================================================================
 */
double wbgt_using_hi(double HIc) {

  if (derived_bad(HIc)) {
    return (QC_ERR_T);
  }

  // Formula is a heat-stress fit; not meaningful below freezing
  if (HIc < 0.0) {
    return (QC_ERR_T);
  }

  double HIf = HIc * 9.0 / 5.0 + 32.0;
  if (HIf > 141.2) HIf = 141.2;   // Fit peaks here and turns down above it; hold at the peak

  // Below produces Wet Bulb Globe Temperature in Celsius
  double TWc = -0.0034 * pow(HIf, 2) + 0.96 * HIf - 34;

  TWc = qc_temperature(TWc);
  return (TWc);
}
```
</details>

### Mean Sea Level Pressure
- Reported as "mslp" if station elevation is set (configuration setting elevation, not -999) and station is configured with SHT_1 and BMP_1 sensors. 
- Vapor pressure is computed from RH and air temperature (Magnus formula). Firmware before 2026-12-10 used an estimated dew point, which read MSLP up to about 1-2 hPa low at hot, dry, high stations.

<details><summary>mslp_calculate() code</summary>

```C
/* 
 *=======================================================================================================================
 * mslp_caculate() - mean sea level pressure caculate
 *  Inputs: 
 *    Surface air temperature Ts (deg C)  sht1_temp       Ts
 *    Relative humidity RH (%%)           sht1_humid      RH
 *    Station pressure ps (hPa)           bmp_1_pressure  ps
 *    Station height (m)                  elevation       station_height
 *
 *  Vapor pressure e = RH/100 x saturation vapor pressure at Ts (Magnus formula, 6.112 hPa, 17.67, 243.5 C).
 *  Before 2026-12-10, e was taken from an estimated dew point Td = Ts - (100 - RH)/5. That estimate is only
 *  good above about 50% RH. In drier air it set Td too high, so e and Tv were too high and MSLP read low,
 *  about 1.4 hPa at Ts 40 C, RH 10%, 1500 m. Humid stations see almost no change.
 *=======================================================================================================================
 */
double mslp_calculate(float Ts, float RH, float ps, int station_height) {
  double e, r, q;
  double L = 0.0065;   // Lapse rate (K/m)
  double T, Tv, P0;

  if (derived_bad(Ts) || derived_bad(RH) || derived_bad(ps) || (station_height == QC_ERR_ELEV) ) {
    return (QC_ERR_P);
  }

  // Step 1: Vapor pressure (hPa) = RH x saturation vapor pressure at Ts (Magnus formula)
  e = (RH / 100.0) * 6.112 * exp((17.67 * Ts) / (Ts + 243.5));

  // Step 2: Mixing ratio r (kg/kg)
  r = 0.622 * e / (ps - e);

  // Step 3: Specific humidity q (kg/kg)
  q = r / (1.0 + r);

  // Mean temperature in Kelvin
  T = (Ts + 273.15) + (L * station_height / 2.0);

  // Virtual temperature (K)
  Tv = T * (1.0 + 0.61 * q);

  // Calculate mean sea level pressure (hPa) using the exponential formula
  P0 = ps * exp((9.80665 * station_height) / (287.05 * Tv));

  // Quality Control Check
  P0 = qc_pressure(P0);

  return (P0);
}
```
</details>

## Reading Voltaic Battery Voltage Breakout on the USB-C
Newer Voltaic Battery V25/V50/V75 firmware (post-2023) moved this cell voltage signal to SBU pins (A8/B8) on USB-C for better USB compliance. Older units used D+. Which conflicted with data transfer.  The expected voltage range on Voltaic V25's monitor pins (D+ on older firmware, SBU1 (A8) and SBU2 (B8) on newer) is 1.6V to 2.1V

Wire the SBU signal to pin A5 (Option Pin 2, OP2).

In the configuration file CONFIG.TXT, configure "op2=voltaic".

This will report as "vbv" (Voltaic Battery Voltage, 2 decimals) and "vpc" (Voltaic Percent Charge). See [Voltaic Battery Voltage](VoltaicBatteryVoltage.md).

[Adafruit USB Type C Breakout Board - Downstream Connection](https://www.adafruit.com/product/4090)

<details><summary>VoltaicVoltage() code</summary>

```C
/* 
 *=======================================================================================================================
 * VoltaicVoltage() - Breakout the Voltaic Cell Voltage from the UCB-C 
 *=======================================================================================================================
 */
float VoltaicVoltage(int pin) {
  int numReadings = 5;
  int totalValue = 0;
  for (int i = 0; i < numReadings; i++) {
    totalValue += analogRead(pin);
    delay(10);  // Short delay between readings
  }
  float voltage = (3.3 * (totalValue / (float)numReadings)) / 4095.0; 
  return(voltage);
}
```
</details>

