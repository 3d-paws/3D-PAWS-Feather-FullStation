# Pin Mappings
[←Top](../README.md)<BR>
> **Applies to:** All boards (Feather M0 and M4).

For a drawing of what connects to each pin, see [Wiring](Wiring.md).

## Pin Definitions Table

Pins for the Feather M0 / M4. The Particle column is the Particle board pin in the same header position, used when moving wiring from the Particle station.

| Board Label | Particle | Arduino | Info & Usage                          | Grove Shield Connector | eInk Feather Friend |
|-------------|----------|---------|---------------------------------------|------------------------|---------------------|
| RST         |          |         |                                       |                        | eInk RESET          |
| 3V          |          | 3v3     | Power                                 |                        | eInk 3.3V           |
| ARef        |          |         |                                       |                        |                     |
| GND         |          |         |                                       |                        | eInk GND            |
| A0          |          | A0      | WatchDog Trigger                      | Grove A0               |                     |
| A1          |          | A1      | WatchDog Heartbeat                    | Grove A0               |                     |
| A2          |          | A2      | Interrupt for Anemometer              | Grove A2               |                     |
| A3          |          | A3      | Interrupt for Rain Gauge 1            | Grove A2               |                     |
| A4          |          | A4      | Option Pin 1 (op1)                    | Grove A4               |                     |
| A5          |          | A5      | Option Pin 2 (op2)                    | Grove A4               |                     |
| SCK         |          | SCK     | SPI0 Clock                            | Not on Grove           | eInk SCK            |
| MOS         |          | MOSI    | SPI0, used by FeatherWing SD          | Not on Grove           | eInk MOSI           |
| MIS         |          | MISO    | SPI0, used by FeatherWing SD          | Not on Grove           | eInk MISO           |
| RX0         | D10      | D0      | GPS RST pin (`GPS_RST_PIN`), wired to the PA1010D RST. Pulsed LOW to reset the GPS, which wakes it from standby and clears a hung GPS | Grove UART |                     |
| TX1         | D9       | D1      | LoRaWAN DIO1 (`LORA_DIO1`), wire to io1 | Grove UART           |                     |
| io1         | NC       | DIO1    | LoRaWAN radio DIO1, wire to D1        | Not on Grove           |                     |
| BAT         |          | VBAT    | Power                                 |                        |                     |
| En          |          |         | Connect to GND to disable 3.3V regulator |                     |                     |
| USB         |          | VBUS    | Power                                 |                        |                     |
| 13          | D8       | D13     | LED                                   | Not on Grove           |                     |
| 12          | D7       | D12     | Serial Console Enable (`SCE_PIN`), LOW = enabled | Not on Grove |                    |
| 11          | D6       | D11     |                                       | Not on Grove           |                     |
| 10          | D5       | D10     | FeatherWing SD CS (`SD_FEATHERWING_CS`) | Grove D4             | eInk DC, cut, see eInk note |
| 9           | D4       | D9/A7   | eInk CS (`EPD_CS`) and M0 Battery Voltage (`VBATPIN`) | Grove D4 | eInk FINK_CS     |
| 6           | D3       | D6      | eInk SRAM CS (`SRAM_CS`)              | Grove D2               | eInk SRAM_CS        |
| 5           | D2       | D5      | eInk DC (`EPD_DC`), moved from D10    | Grove D2               | eInk SD_CS, see eInk note |
| SCL         |          | SCL     | I2C Clock                             | Grove I2C_1            |                     |
| SDA         |          | SDA     | I2C Data                              | Grove I2C_1            |                     |

## Additional Pin Notes

**Battery voltage:**
- M0: `VBATPIN` is A7, which is also D9, the eInk CS. `vbat_get()` reads it as analog, then sets D9 back to a HIGH digital output so the eInk stays deselected.
- M4: `VBATPIN` is D20/A6, not shared with another pin.

**Not exposed on headers (M0 LoRaWAN):**
- D8 = LoRa NSS (Chip Select CS)
- D4 = LoRa Reset
- D3 = LoRa DIO0
- LoRa DIO1 is on the io1 pad and must be wired to D1 (TX).

**Not exposed on headers (M0 WiFi, ATWINC1500):**
- D8 = WiFi CS
- D7 = WiFi IRQ
- D4 = WiFi Reset
- D2 = WiFi Enable

These are set with `WiFi.setPins(8, 7, 4, 2)`.

**SPI chip selects:**

At the start of `setup()`, before anything uses the SPI bus, the chip selects are set HIGH (deselected):
- D4: SD CS on the M0 Adalogger. On the M0 LoRa / WiFi it is the radio reset (HIGH = out of reset). Always set.
- D10: SD CS on the Adalogger FeatherWing. Always set.
- D8: radio CS on the M0 LoRa / WiFi. This is the green LED on the Adalogger and the NeoPixel on the M4, so it is only set when the firmware is compiled with `ENABLE_LORAWAN` or `ENABLE_WIFI`.
- D9: eInk CS. Only set when compiled with `ENABLE_EPD`.
- D6: eInk SRAM CS. Only set when compiled with `ENABLE_EPD`.

## I2C Addresses

| Device | I2C Address | Notes |
|--------|-------------|-------|
| BMP390 | 0x77, 0x76 | bp1/bt1 and bp2/bt2 |
| BMP581 | 0x47, 0x46 | bp1/bt1 and bp2/bt2 |
| SHT31 / SHT45 | 0x44 | st1/sh1. SHT45 is only at 0x44 |
| SHT31 | 0x45 | st2/sh2 |
| HTU21DF | 0x40 | ht1/hh1 |
| MCP9808 | 0x18, 0x19 | mt1, mt2 |
| MCP9808 (globe) | 0x1A, 0x1B | gt1, gt2 |
| DS2482S-800 1-Wire Mux | 0x1F | dst0 - dst7 |
| AS5600 Wind Vane | 0x36 | wd, wgd |
| TCA9548A / PCA9548 I2C Mux | 0x70 | Tinovi Soil Moisture sensors behind the mux |
| Tinovi Soil Moisture | 0x63 | tsm tags |
| Tinovi Leaf Wetness | 0x61 | tlww, tlwt |
| LTR390 UV | 0x53 | ltruvc, ltruvi |
| BH1750 (DFRobot SEN0562) | 0x23 | bhlx |
| PM25AQI | 0x12 | pm tags |
| RTC PCF8523 (Adalogger FeatherWing) | 0x68 | |
| EEPROM | 0x50 | Rain totals and configuration storage |
| GPS (PA1010D) | 0x10 | |
| Notecard | 0x17 | |
| OLED 128x32 / 128x64 | 0x3C / 0x3D | |

## eInk Note

We use the SD card on the Adalogger FeatherWing (RTC + SD) board, not the SD option on the eInk Feather Friend board. The eInk DC pin is on D10, which is the FeatherWing SD CS. To fix the conflict, move the eInk DC from D10 to D5 (the unused eInk SD_CS pin) on the Adafruit eInk Feather Friend board:
- Cut the trace on D10 (eInk DC) and on D5 (eInk SD_CS).
- Solder a jumper wire from the internal side of D10 (eInk DC) to the pin side of D5 (eInk SD_CS).

## Future Ideas

### RFM95 LoRa on a Feather M0 WiFi
If we were to add a RFM95 LoRa module to a Feather M0 WiFi board, we would need to configure SPI1 in `variant.h`. Perhaps the pin assignments would be:

```
// Feather M0 SPI1 variant.h
#define PIN_SPI1_MOSI (5u)   // D5
#define PIN_SPI1_SCK  (6u)   // D6
#define PIN_SPI1_MISO (14u)  // A4
#define PERIPH_SPI1   sercom1
```

Also need to map the rest of the RFM95 pins to see if we can make it work.
