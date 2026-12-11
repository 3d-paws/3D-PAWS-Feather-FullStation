# 3D-PAWS-Feather-FullStation

Full-station firmware for 3D-PAWS weather stations built around Adafruit Feather M0 & M4 boards, with connectivity through Blues Notecard, LoRaWAN, or WiFi.

This project aims to provide functionality comparable to the [3D-PAWS Particle Full Station](https://github.com/3d-paws/3D-PAWS-Particle-FullStation), adapted for Feather M0 & M4 hardware.

## Supported Hardware and Connectivity

The firmware detects the board at startup and reports it on the console as `BOARD:...`.

| Board | Without Notecard | With a [Blues Notecard](https://blues.com/products/notecard/) |
| --- | --- | --- |
| [Adafruit Feather M0 WiFi](https://www.adafruit.com/product/3010) | WiFi (`BOARD:M0 WiFi`) | Notecard; WiFi radio powered down (`BOARD:M0 WiFi w/NC`) |
| [Adafruit Feather M0 with RFM95 LoRa Radio](https://www.adafruit.com/product/3178) | LoRaWAN (`BOARD:M0 LoRaWAN`) | Notecard (`BOARD:M0 LoRaWAN w/NC`) |
| [Adafruit Feather M0 Adalogger](https://www.adafruit.com/product/2796) | Logger only, SD card (`BOARD:M0 Logger`) | Notecard (`BOARD:M0 Logger w/NC`) |
| [Adafruit Feather M0 Basic Proto](https://www.adafruit.com/product/2772) | Logger only, SD card (`BOARD:M0`) | Notecard (`BOARD:M0 w/NC`) |
| [Adafruit Feather M4 Express](https://www.adafruit.com/product/3857) | Logger only, SD card (`BOARD:M4`) | Notecard (`BOARD:M4 w/NC`) |

The SD card is on the [Adalogger FeatherWing (RTC + SD)](https://www.adafruit.com/product/2922), except on the M0 Adalogger, which has SD on board. When a Notecard is present it is the station's network connection.

Choose the hardware and connectivity option that matches your station, then start with a task guide below.

## Task Guides

- [Set Up a New Station](docs/guides/NewStation.md) — from parts to first observation.
- [Switch a Notecard Station to NTN (Satellite)](docs/guides/SwitchToNTN.md) — change the Notecard transport to include satellite.
- [Change Configuration Remotely with Do Actions](docs/guides/RemoteConfigDoA.md) — send configuration changes through Notehub.
- [Update Firmware](docs/guides/UpdateFirmware.md) — install new firmware from Notehub or the SD card.

## Install and Operate

### Hardware

- [Wiring Diagram](docs/Wiring.md)
- [Pin Mappings](docs/PinMappings.md)
- [Watchdog Board](docs/WatchDog.md)
- [GPS Module](docs/GPSModule.md)
- [EEPROM Module (hardware and memory layout)](docs/EEPROM_Module.md)
- [Voltaic Battery Voltage](docs/VoltaicBatteryVoltage.md)

### Configuration and Storage

- [Configuration File](docs/Configuration.md)
- [SD Card Information](docs/SD.md)

### Operation and Troubleshooting

- [Code Operation Notes](docs/CodeOperation.md)
- [Serial Monitor](docs/SerialMonitor.md)
- [System Health Bits (`hth`)](docs/SystemHealthBits.md)
- [Daily Reboot](docs/DailyReboot.md)
- [Data Flow — Observations, N2S and INFO](docs/DataFlow.md)
- [Need to Send (N2S) — Unsent Message Handling](docs/N2S.md)

## Receive the Data

### Observations and Station Information

- [Sensor Information and Observation Tags](docs/Sensors.md)
- [Station Information (`INFO`) — WiFi](docs/INFO_WiFi.md)
- [Station Information (`INFO`) — LoRaWAN](docs/INFO_LoRa.md)
- [Station Information (`INFO`) — Notecard](docs/INFO_Notecard.md)
- [INFO Receiver — Example PHP Logger](docs/InfoReceiver.md)

### LoRaWAN and The Things Network (TTN)

- [Connecting a Device to The Things Network](docs/ConnectToTTN.md)
- [Adding a Gateway to The Things Network](docs/AddGatewayToTTN.md)
- [Adding a Webhook to The Things Network](docs/AddWebhookToTTN.md)
- [LoRaWAN Private Network Direction](docs/LoRaWANPrivateNetworkDirection.md)

### Blues Notecard and Notehub

- [Device Actions (`DoActions`) — Sending Commands Through Notehub](docs/NoteHubDoActions.md)

## Develop and Build

- [Arduino Compile Notes](docs/CompileNotes.md)
- [WiFi Board Preparation](docs/WiFiBoardPrep.md)
- [Firmware Updates — Notehub and SD Card (SDUBoot)](docs/FirmwareUpdate.md)
- [LoRa Antenna Options](docs/LoRaAntennaOptions.md)
- [Version History](docs/VersionHistory.md)

## Related Project

- [3D-PAWS Particle Full Station](https://github.com/3d-paws/3D-PAWS-Particle-FullStation)
