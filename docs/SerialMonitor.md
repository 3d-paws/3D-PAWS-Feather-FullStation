# Serial Monitor
[←Top](../README.md)<BR>
> **Applies to:** All boards.

The station writes status and diagnostic messages to the USB serial port. This page explains how to turn the serial console on, what you will see during boot, and how to set the clock from the console.

## Contents
- [Enabling the Serial Console](#enabling-the-serial-console)
- [Connecting a Serial Monitor](#connecting-a-serial-monitor)
- [Boot Sequence](#boot-sequence)
- [Setting the Clock from the Console](#setting-the-clock-from-the-console)

## Enabling the Serial Console
Adding a jumper wire between pin D12 and ground will enable serial text output on the USB port at boot time. The jumper is read once, at boot.

Upon boot with the jumper wire connected, the software will wait up to 60 seconds for you to connect the serial monitor, flashing the board LED. After 60 seconds the software will continue the boot process.

Without the jumper the station runs silently, except when the clock is not valid (see [Setting the Clock from the Console](#setting-the-clock-from-the-console)).

## Connecting a Serial Monitor
The serial port runs at 9600 baud. The Serial Monitor in the Arduino IDE can be used, or any serial terminal program set to 9600 baud.

TIP: With the Arduino Serial Monitor, select "Newline", "Carriage return" or "Both NL & CR" on the pull down menu at the bottom (not "No line ending"). A line ending is needed when you type the time in to set the clock.

## Boot Sequence
As the software initializes it reports each step and the devices it discovers. The main messages, in order, are:

1. `SC:Enabled` and `SER:OK` - the serial console is on.
2. The copyright line, then the firmware version, for example `FFS-261208` (Feather Full Station - release date).
3. `DevID:` - the 16 hex character device ID built from the board's serial number.
4. SD card messages, such as `SD Found on Pin #4` or `SD Found on Pin #10`, then `SD:Online`. `SD:NF` means no SD card was found.
5. EEPROM messages, `EEPROM OK` or `EEPROM NF`, and the `EPFS:` configuration storage summary.
6. Configuration file messages:
   - `SDLC:/CONFIG.TXT Found` - the configuration file was read from the SD card. `SDLC:/CONFIG.TXT NF, Using Defaults` means there is no file.
   - `SDLC:/CONFIG.TXT NO CFG KEYS` - the file had no recognized settings and is not used; the configuration saved in EEPROM is used instead.
   - `CFG:Unknown key ..., ignored` and `CFG:Bad line, no key=value: ...` - lines in the file that were not understood.
   - `EPUpdate:OK` - the configuration was copied to EEPROM.
7. `NV Settings:` followed by one `key=value` line for every setting the station is running with, ending with `NV Settings:End`. Passwords, keys and other secrets are masked: an empty secret prints as `key=`, a secret of 8 characters or fewer prints as `key=****`, and a longer secret prints as `****` plus its last 4 characters.
8. The clock: the RTC time followed by `R`, then `RTC:VALID` or `RTC:NOT VALID`. `ERR:RTC-I2C NOTFOUND` means no clock was found.
9. GPS, rain gauge, wind and sensor discovery messages.
10. `BOARD:` - the board and network detected, for example `BOARD:M0 WiFi`, `BOARD:M0 LoRaWAN`, `BOARD:M0 Logger`, `BOARD:M4 w/NC`.
11. `FreeRam:` and finally `Loop()`, which marks the end of setup and the start of normal operation.

Abridged example; values are illustrative.
```
SC:Enabled
SER:OK
Copyright [2026] [University Corporation for Atmospheric Research]
FFS-261208
DevID:0123456789ABCDEF
HEARTBEAT SET
SD:INIT
SD Found on Pin #10
SD:Online
SD:OBS DIR Exists
EEPROM OK
SDLC:/CONFIG.TXT Found
SCV Check
EPUpdate:OK
NV Settings:
wifi_ssid=MyNetwork
wifi_pw=****5678
obsi=1
NV Settings:End
2026-12-10T17:35:58R
RTC:VALID
BOARD:M0 WiFi
FreeRam:12000
Loop()
```

## Setting the Clock from the Console
If the clock is not valid after boot, the station does not take observations. Each pass it tries to get the time from the network or GPS, and it prompts on the serial console:
```
SET RTC w/GMT, ENTER:
YYYY:MM:DD:HH:MM:SS
```
Enter the current UTC (GMT) time in that format, for example `2026:12:10:17:35:00`, followed by a line ending. The station reports `RTC: Set` and `RTC:VALID` on success, `RTC:SET FAILED` if the clock did not take the time, or `Invalid Year:` / `Invalid Month:` / ... if a field is out of range. The year must be 2026 through 2035.

When the clock becomes valid, by your entry or from the network / GPS, the station reports `RTC:VALID, RESUMING` and continues normal operation without a reboot.

If the D12 jumper is not installed, the console is turned on automatically for this prompt, so you can connect a serial monitor and set the time. Once the clock is valid the console is turned back off and the station reports `SCE:OFF`.
