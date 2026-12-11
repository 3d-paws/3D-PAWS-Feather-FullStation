# Set up a new station
[←Top](../../README.md)

> **Applies to:** Feather M0 (LoRaWAN, WiFi, Adalogger/Basic) and Feather M4, with or without a Blues Notecard. Compile flags `ENABLE_WIFI`, `ENABLE_LORAWAN`, `ENABLE_NOTECARD`, `ENABLE_EPD`.

Take a new station from bare board to its first logged and sent observation.

## What you need
- The Feather board and network option for the station. See [hardware table](../../README.md#supported-hardware-and-connectivity).
- An SD card, 32 GB or smaller, formatted FAT32. See [SD Card Information](../SD.md).
- A USB cable and a computer with a serial terminal (Arduino IDE Serial Monitor or similar, 9600 baud).
- A jumper wire for pin D12 to ground (serial console).
- Network details for the station's link:
  - LoRaWAN: OTAA or ABP keys from The Things Network. See [Connecting a Device to TTN](../ConnectToTTN.md).
  - WiFi: SSID, password, log server and time server. See [WiFi Board Preparation](../WiFiBoardPrep.md).
  - Notecard: the Notehub Product UID. See [Station Information — Notecard](../INFO_Notecard.md).

## Steps
1. Pick the board and network option from the [hardware table](../../README.md#supported-hardware-and-connectivity).
2. Choose how to get firmware:
   - **Prebuilt:** use a binary from `Install/` and skip to step 6: `FullStation_LWUS.bin` (M0, LoRaWAN US915), `FullStation_LWEU.bin` (M0, LoRaWAN EU868), `FullStation_WIFI.bin` (M0, WiFi), `FullStation_M0NC.bin` (M0, Notecard) or `FullStation_M4NC.bin` (M4, Notecard). See [Compile Notes](../CompileNotes.md#prebuilt-firmware). The prebuilt binaries report version `FFS-261208`.
   - **Compile:** continue with step 3.
3. Install the Adafruit SAMD Boards package and copy the `libraries/` folder into your Arduino libraries directory. See [Compile Notes](../CompileNotes.md).
4. Set the feature flags in `FullStation/include/features.h` (defaults: `ENABLE_WIFI 0`, `ENABLE_LORAWAN 1`, `ENABLE_NOTECARD 1`, `ENABLE_EPD 1`). WiFi, LoRaWAN and Notecard all enabled does not fit on the Feather M0. See [Compile Notes](../CompileNotes.md#compile-macro-features).
5. LoRaWAN only: set the region in `MCCI_LoRaWAN_LMIC_library/project_config/lmic_project_config.h`. The shipped file is set to `CFG_eu868` (EU). For US, copy `lmic_project_config.h-us` over `lmic_project_config.h`. See [Compile Notes](../CompileNotes.md#setting-lorawan-country-frequencies).
6. Press the Feather reset button twice quickly to enter firmware download mode. If you use `Install/install.bat`, wait until it asks you to do this.
7. Flash the firmware: upload from the Arduino IDE, or on Windows run `Install/install.bat`, pick the build from the menu, and press Enter to accept the detected COM port. See `Install/README.txt`. Use the M4 build only on a Feather M4 and the M0 builds only on a Feather M0.
8. Format the SD card FAT32. See [SD Card Information](../SD.md).
9. Create `CONFIG.TXT` in the root of the SD card: one lower-case `key=value` per line, `#` or `//` for comments. Include only the keys for your board, network and instruments. See [Configuration](../Configuration.md) for every key, its range and the [example file](../Configuration.md#example-configtxt).
10. Make sure `CONFIG.TXT` has at least one recognized key. A file with no recognized keys is not used (`SDLC:/CONFIG.TXT NO CFG KEYS`), and the configuration stored in EEPROM, or the defaults, is used instead.
11. Insert the SD card into the station.
12. Fit a jumper wire between pin D12 and ground to turn on the serial console. See [Serial Monitor](../SerialMonitor.md).
13. Power the station and open the serial terminal at 9600 baud within 60 seconds (the LED flashes while it waits).
14. Read the boot messages and check `NV Settings:` against your CONFIG.TXT.
15. If the clock is not valid, type the current UTC time as `YYYY:MM:DD:HH:MM:SS` (for example `2026:12:10:17:35:00`) followed by Enter. Year must be 2026 through 2035. See [Setting the Clock](../SerialMonitor.md#setting-the-clock-from-the-console).
16. Wait for the first observation, about 1 minute after `Loop()`, and confirm it is logged and sent (see below).
17. Check `hth` in the observation. The first observation after power on reports `1` (PWRON); later observations should report `0`. Decode other values with [System Health Bits](../SystemHealthBits.md).
18. Remove the D12 jumper for normal (silent) operation. It is read only at boot.

## Related
- [Compile Notes](../CompileNotes.md)
- [Configuration](../Configuration.md)
- [SD Card Information](../SD.md)
- [Serial Monitor](../SerialMonitor.md)
- [System Health Bits](../SystemHealthBits.md)
- [Need to Send (N2S)](../N2S.md)
- [INFO Receiver](../InfoReceiver.md)
- [Update station firmware](UpdateFirmware.md)
