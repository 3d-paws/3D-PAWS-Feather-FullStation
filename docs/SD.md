# SD Card Information
[←Top](../README.md)<BR>
> **Applies to:** All boards. The N2S file is used on WiFi and LoRaWAN boards only.

The SD card holds the daily observation logs, the station configuration, unsent messages and firmware updates. This page covers the supported cards and the files the firmware uses.

## Supported Card Sizes
- **Size:** 32 GB or smaller  
  *Note: Larger SD cards will not be detected.*

---

## Formatting Tool
- **Recommended Tool:** SD Memory Card Formatter by Tuxera [https://www.sdcard.org/downloads/formatter/](https://www.sdcard.org/downloads/formatter/)  
- **Format Type:** MS-DOS (FAT32)

## File and Directory Overview

| File/Directory    | Purpose                                                                                 |
|-------------------|-----------------------------------------------------------------------------------------|
| `/OBS/`           | Directory containing observation files. Created at boot if missing.                     |
| `/OBS/YYYYMMDD.log` | Daily observation file in JSON format (one file per day, for example `/OBS/20261024.log`). |
| `/N2SOBS.TXT`     | "Need to Send" file storing unsent observations and INFO messages (WiFi and LoRaWAN boards). Deleted and started over when larger than 1,474,560 bytes (a little over 1 day). See [Need to Send (N2S)](N2S.md). |
| `/CONFIG.TXT`     | [Configuration file.](Configuration.md)                                                 |
| `/CONFIG.BAK`     | Backup Configuration file. The previous CONFIG.TXT, kept when the firmware writes a new one. |
| `/CONFIG.TMP`     | Temporary file used while the firmware writes a new CONFIG.TXT. Renamed to CONFIG.TXT when complete. |
| `/CNV.TXT`        | Erase the configuration saved in EEPROM at boot. The file is then deleted and the station stops and blinks the LED until power cycled. See [Configuration](Configuration.md#how-the-configuration-is-loaded). |
| `/INFO.TXT`       | Station info file ([WiFi](INFO_WiFi.md), [LoRaWAN](INFO_LoRa.md), [Notecard](INFO_Notecard.md)). Created / overwritten with every boot and rewritten every 6 hours from boot.|
| `/CRT.TXT`        | Clear rain totals from EEPROM. Acted on once the EEPROM is validated with a valid clock, then the file is deleted from the SD card. If the clock is not valid (`CRT:ERR-CLK`) or there is no EEPROM (`CRT:ERR-NOEP`), the file is left on the card. |
| `/UPDATE.BIN`     | Once board is running 3D-PAWS code, update by placing a UPDATE.BIN on SD card and rebooting. See [Firmware Updates](FirmwareUpdate.md). |
| `/UPDATE.TMP`     | Notecard firmware update download in progress. Renamed to UPDATE.BIN after its size and CRC are verified. |
