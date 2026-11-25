# 3D-PAWS-Feather-FullStation

Full-station firmware for 3D-PAWS weather stations built around Adafruit Feather M0 & M4 boards, with connectivity through Blues Notecard, LoRaWAN, or WiFi.

This project aims to provide functionality comparable to the [3D-PAWS Particle Full Station](https://github.com/3d-paws/3D-PAWS-Particle-FullStation), adapted for Feather M0 & M4 hardware.

## Supported Hardware and Connectivity

| Connectivity | Hardware |
| --- | --- |
| Blues Notecard | Adafruit Feather M0 & M4 with a [Blues Notecard](https://blues.com/products/notecard/) |
| LoRaWAN | [Adafruit Feather M0 with RFM95 LoRa Radio](https://www.adafruit.com/product/3178) |
| WiFi | [Adafruit Feather M0 WiFi](https://www.adafruit.com/product/3010) |

Choose the hardware and connectivity option that matches your station, then follow the corresponding setup documentation below.

## Getting Started

1. Review the [Arduino Compile Notes](docs/CompileNotes.md) to prepare your development environment.
2. Check the [Pin Mappings](docs/PinMappings.md) and [Sensor Information](docs/Sensors.md) for your station hardware.
3. Review the [SD Card Information](docs/SD.md) and prepare your [Configuration File](docs/Configuration.md).
4. Complete the setup for your connectivity option:
   - Notecard: review [Station Information — Notecard](docs/INFO_Notecard.md).
   - LoRaWAN: follow [Connecting a Device to The Things Network](docs/ConnectToTTN.md).
   - WiFi: follow [WiFi Board Preparation](docs/WiFiBoardPrep.md).
5. Use the [Serial Monitor](docs/SerialMonitor.md) and [System Health Bits](docs/SystemHealthBits.md) documentation to check station operation.

## Documentation

### Build and Configuration

- [Arduino Compile Notes](docs/CompileNotes.md)
- [Configuration File Example](docs/Configuration.md)
- [Pin Mappings](docs/PinMappings.md)
- [SD Card Information](docs/SD.md)

### Station Operation and Maintenance

- [Code Operation Notes](docs/CodeOperation.md)
- [Daily Reboot](docs/DailyReboot.md)
- [Firmware Updates — Notehub and SD Card (SDUBoot)](docs/FirmwareUpdate.md)
- [Serial Monitor](docs/SerialMonitor.md)
- [System Health Bits (`hth`)](docs/SystemHealthBits.md)

### Sensors, Modules, and Power

- [Sensor Information](docs/Sensors.md)
- [EEPROM Module](docs/EEPROM_Module.md)
- [GPS Module](docs/GPSModule.md)
- [Voltaic Battery Voltage](docs/VoltaicBatteryVoltage.md)
- [Watchdog Board](docs/WatchDog.md)

### Blues Notecard and Notehub

- [Station Information (`INFO`) — Notecard](docs/INFO_Notecard.md)
- [Device Actions (`DoActions`) — Sending Commands Through Notehub](docs/NoteHubDoActions.md)
- [Firmware Updates — Notehub and SD Card (SDUBoot)](docs/FirmwareUpdate.md)

### LoRaWAN and The Things Network (TTN)

#### Device Setup

- [Connecting a Device to The Things Network](docs/ConnectToTTN.md)
- [LoRa Antenna Options](docs/LoRaAntennaOptions.md)
- [Station Information (`INFO`) — LoRaWAN](docs/INFO_LoRa.md)

#### Network Setup and Integration

- [Adding a Gateway to The Things Network](docs/AddGatewayToTTN.md)
- [Adding a Webhook to The Things Network](docs/AddWebhookToTTN.md)
- [LoRaWAN Private Network Direction](docs/LoRaWANPrivateNetworkDirection.md)

### WiFi

- [WiFi Board Preparation](docs/WiFiBoardPrep.md)
- [Station Information (`INFO`) — WiFi](docs/INFO_WiFi.md)

## Firmware Updates

For devices equipped with the project's custom SDUBoot support, firmware can be provided in either of two ways:

- Through Notehub: upload and assign the firmware remotely. The device downloads the image, verifies it on the SD card, and restarts to install it.
- Using the SD card: manually copy the compatible firmware to the card as `UPDATE.BIN`, then restart the device to install it.

See [Firmware Updates — Notehub and SD Card (SDUBoot)](docs/FirmwareUpdate.md) for requirements, step-by-step instructions, and post-update checks.

## Related Project

- [3D-PAWS Particle Full Station](https://github.com/3d-paws/3D-PAWS-Particle-FullStation)


