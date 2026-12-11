# Wiring
[←Top](../README.md)<BR>
> **Applies to:** All boards (Feather M0 and M4). Only wire the parts your station has.

This page shows what connects to each Feather header pin. Every pin's use, the I2C addresses and the eInk board change are in [Pin Mappings](PinMappings.md).

![FullStation Feather wiring](images/Wiring.svg)

## Connections

| Feather pin | Connects to | Code name | Notes |
|-------------|-------------|-----------|-------|
| A0 | Watchdog trigger | `REBOOT_PIN` | See [Watchdog Board](WatchDog.md) |
| A1 | Watchdog heartbeat | `HEARTBEAT_PIN` | |
| A2 | Anemometer | `ANEMOMETER_IRQ_PIN` | Interrupt |
| A3 | Rain gauge 1 | `RAINGAUGE1_IRQ_PIN` | Interrupt |
| A4 | Option pin 1: rain gauge 2 or distance gauge | `OP1_PIN` | Its use is set in [Configuration](Configuration.md) |
| A5 | Option pin 2: Voltaic battery voltage | `OP2_PIN` | See [Voltaic Battery Voltage](VoltaicBatteryVoltage.md) |
| SCK, MOSI, MISO | SPI bus: Adalogger FeatherWing SD, eInk, on-board radio | | |
| RX (D0) | GPS PA1010D RST pin | `GPS_RST_PIN` | Pulsed LOW to reset the GPS, which wakes it from standby and clears a hung GPS. See [GPS Module](GPSModule.md) |
| TX (D1) | Wire to the io1 pad (LoRa DIO1) | `LORA_DIO1` | M0 LoRaWAN boards only |
| D12 | Jumper to GND to turn on the serial console | `SCE_PIN` | See [Serial Monitor](SerialMonitor.md) |
| D10 | Adalogger FeatherWing SD CS | `SD_FEATHERWING_CS` | |
| D9 | eInk CS | `EPD_CS` | On the M0 this is also the battery voltage pin (A7) |
| D6 | eInk SRAM CS | `SRAM_CS` | |
| D5 | eInk DC | `EPD_DC` | Moved from D10. See [eInk Note](PinMappings.md#eink-note) |
| SCL, SDA | I2C bus: all I2C sensors, RTC, EEPROM, GPS, Notecard, OLED | | Addresses in [Pin Mappings](PinMappings.md#i2c-addresses) |

## Notes

- The radio pins (D2, D3, D4, D7, D8) are wired on the Feather board itself. They are not on the headers. See [Pin Mappings](PinMappings.md#additional-pin-notes).
- D13 is the on-board LED.
- Power (3V, GND, BAT, USB) to each board is not shown.
