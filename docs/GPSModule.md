# GPS Module
[←Top](../README.md)<BR>
> **Applies to:** All boards with the optional PA1010D GPS module (I2C `0x10`).

A GPS module can be added but is not necessary. On every board, if a GPS is found at power on it is used to set the RTC clock. Which means you do not need to enter a date and time on the serial console to set the RTC.

When the clock is refreshed, the network is tried before the GPS:
- Notecard boards: time is first requested from the Notecard. If that fails, the GPS is tried.
- Feather M0 WiFi: time is first requested from the network time server. If that fails, the GPS is tried.
- Feather M0 LoRa and logger-only boards: the GPS is the only time source.

After a successful update the RTC clock is refreshed again in 4 hours. If the update fails, it is tried again in 5 minutes.

Use the below GPS module
- [Adafruit Mini GPS PA1010D - UART and I2C - STEMMA QT](https://www.adafruit.com/product/4415)

## Time Fix
Each time fix waits up to 30 seconds for the GPS. A fix is accepted only when it has:
- At least 4 satellites.
- HDOP less than 2.5.
- A year from 2026 through 2035, and a valid date and time.

On success the RTC is set (`GPS:AQUIRED`, `GPS->RTC Set`) and the GPS is put in standby. The latitude, longitude, altitude and satellite count from the fix are reported in the station's INFO message.

If no fix is obtained (`GPS:NOT AQUIRED`), the GPS is left running and the fix is tried again at the next refresh, 5 minutes later. If the time was obtained from the network instead, a GPS left running is given one more fix attempt and then put in standby either way.

## Wiring
The GPS module connects to the i2c bus at address `0x10`. After each time fix a command puts the GPS in standby (under 1 mA instead of about 38 mA). In standby the GPS does not answer on i2c, so it is woken by a LOW pulse on its RST (reset) pin (`GPS:RESET`). A reset also clears a GPS that has hung, for example one holding the i2c bus. The GPS is reset each time it is woken, when it stops answering, and at startup. If a GPS that should be in standby answers on i2c, it is put back in standby (`GPS KEEPOFF()`).
- Connect the GPS **RST** pin to the Feather D0 pin (`GPS_RST_PIN`). D0 is held HIGH so the GPS runs, and pulsed LOW to reset it.
- Leave the GPS RX and WAKE pins unconnected.
- Earlier firmware wired D0 to the GPS RX pin. Move that wire to RST when installing this firmware.
- If the station hangs inside an i2c transfer, the code cannot pulse the reset; the [watchdog board](WatchDog.md) reboots the station.
- Do not use the GPS backup mode: it can not be woken this way.
