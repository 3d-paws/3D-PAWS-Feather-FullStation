# LoRa Antenna Options
[←Top](../README.md)<BR>
> **Applies to:** LoRaWAN boards (`BOARD:M0 LoRaWAN`, Feather M0 with RFM95 LoRa radio).


A wire antenna, aka "quarter wave whip antenna" is low cost and works very well! You just have to cut the wire to the right length.

The lengths below are the free-space quarter wavelength, λ/4 = 7495 / f(MHz) cm, rounded to 1 decimal.
| Band       | Region / Country notes                                                  | Antenna length (¼‑wave)      |
|------------|---------------------------------------------------------------------------|-------------------------------|
| EU868      | Europe (EU region, e.g., Germany, France, Italy, Spain, etc.)           | 8.6 cm ≈ 3.4 in              |
| US915      | United States (and other countries using 902–928 MHz)                     | 8.2 cm ≈ 3.2 in              |
| AU915      | Australia (and some Pacific neighbors using 915–928 MHz)                  | 8.2 cm ≈ 3.2 in              |
| AS923      | Asia (including Japan, Singapore, Taiwan, Indonesia, etc.)               | 8.1 cm ≈ 3.2 in              |
| KR920      | South Korea (using 920–923 MHz)                                          | 8.1 cm ≈ 3.2 in              |
| IN866      | India (866 MHz band)                                                     | 8.7 cm ≈ 3.4 in              |

Note: The antenna only helps if the firmware is compiled for the same band. The LoRaWAN frequency plan is set in lmic_project_config.h before compiling, see [Compile Notes](CompileNotes.md).

Additional information on antenna options can be found at [Adafruit](https://learn.adafruit.com/adafruit-feather-m0-radio-with-lora-radio-module/antenna-options).
