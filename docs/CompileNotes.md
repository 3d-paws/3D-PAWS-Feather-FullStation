# Compile Notes
[←Top](../README.md)<BR>
> **Applies to:** All boards, when building firmware. The LoRaWAN frequency section applies when `ENABLE_LORAWAN=1`.

The code is provided at [Github - https://github.com/3d-paws/3D-PAWS-Feather-FullStation](https://github.com/3d-paws/3D-PAWS-Feather-FullStation)

### Board Package and Libraries
- In the Arduino IDE Boards Manager, install the Adafruit SAMD Boards package (Feather M0 / M4).
- Libraries are provided in the repository's libraries/ folder and need to be copied to your Arduino's library directory.

### Prebuilt Firmware
The Install/ folder has prebuilt firmware and a Windows installer, `install.bat`, which shows a menu of the builds and sets the correct flash offset for the board. Use these if you do not need to compile. See Install/README.txt.

| File | Board | Network |
|------|-------|---------|
| FullStation_LWUS.bin | Feather M0 | LoRaWAN US915 |
| FullStation_LWEU.bin | Feather M0 | LoRaWAN EU868 |
| FullStation_WIFI.bin | Feather M0 | WiFi |
| FullStation_M0NC.bin | Feather M0 | Notecard |
| FullStation_M4NC.bin | Feather M4 | Notecard |

### Compile Macro Features
In file include/features.h there is a set of macro flags that control what features are to be compiled.

| Flag | Feature | Default |
|------|---------|---------|
| ENABLE_WIFI | WiFi (Feather M0 WiFi, ATWINC1500) | 0 |
| ENABLE_LORAWAN | LoRaWAN (Feather M0 LoRa, RFM95) | 1 |
| ENABLE_NOTECARD | Blues Notecard | 1 |
| ENABLE_EPD | eInk display (EPD) | 1 |

Each flag can be overridden from the build without editing features.h, for example `-DENABLE_WIFI=1`.

All of these can be enabled at the same time. It will compile all the features in and the firmware will figure it out. If WiFi, LoRaWAN and Notecard are all enabled the code will not fit on the Feather M0. Best advice is to leave Notecard enabled. Notecard being an external add on, it can be used with all Feather board types.

### Setting LoRaWAN Country Frequencies
You will need to modify library MCCI_LoRaWAN_LMIC_library/project_config/lmic_project_config.h and configure for LoRa frequency plan for the country you are deploying in. This needs to be done prior to compiling.

**Note:** The lmic_project_config.h shipped in the libraries/ folder is set to `CFG_eu868` (EU). Set it for your region before compiling.

US and EU options have been set in country specific config files. You just need to copy these files to the actual config file.
```
Compile for EU Frequencies 
cd MCCI_LoRaWAN_LMIC_library/project_config
cp lmic_project_config.h-eu lmic_project_config.h

Compile for US Frequencies 
cd MCCI_LoRaWAN_LMIC_library/project_config
cp lmic_project_config.h-us lmic_project_config.h
```
Below is an example of lmic_project_config.h for US Frequencies.
```C 
// project-specific definitions
//#define CFG_eu868 1
#define CFG_us915 1
//#define CFG_au915 1
//#define CFG_as923 1
//#define LMIC_COUNTRY_CODE LMIC_COUNTRY_CODE_JP      /* for as923-JP; also define CFG_as923 */
//#define CFG_kr920 1
//#define CFG_in866 1
#define CFG_sx1276_radio 1
//#define CFG_sx1261_radio 1
//#define CFG_sx1262_radio 1
//#define ARDUINO_heltec_wifi_lora_32_V3
//#define LMIC_USE_INTERRUPTS
 ```

Notes:
- The software will determine if you are using a Adafruit Feather WiFi or LoRa board. A WiFi board is only detected when compiled with ENABLE_WIFI=1 (default is 0), and a LoRa board only when compiled with ENABLE_LORAWAN=1.
- To put the Feather in firmware down load mode, press the button on the board twice quickly.
- Once board is running 3D-PAWS code, there after you can place the firmware file in a file called UPDATE.BIN on the SD card. Then reboot. After update, the UPDATE.BIN will be removed from the SD card.
