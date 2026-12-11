# Switch a Notecard station to satellite (NTN)
[←Top](../../README.md)

> **Applies to:** Stations with a Blues Notecard (`ENABLE_NOTECARD=1`, `BOARD:... w/NC`). Setting `nc_method` = `cn`, `wn` or `wcn`.

Add the Non-Terrestrial Network (satellite) to a working Notecard station, so observations can still reach Notehub when cellular or WiFi is not available.

> **Blues rule:** satellite does not work until the Notecard has connected to Notehub over a non-NTN link (cellular or WiFi) first. A new or changed template must also reach Notehub over a non-NTN link before Notes sent over satellite can be decoded. Plan every NTN change so the station can reach cellular or WiFi on the next boot.

## What you need
- A station already sending observations to Notehub with a terrestrial method (`nc_method` = `c`, `w` or `wc`). See [Set up a new station](NewStation.md).
- Notecard hardware that supports NTN (for example a Blues Starnote paired with the Notecard) (to be confirmed).
- A cellular or WiFi connection available at the station for the boot after the change.
- For `wn` or `wcn`: `nc_wifi_ssid` and `nc_wifi_pw` set.
- A Notehub route that decodes the compact templated Notes on `obs.qo` (port 10) and `info.qo` (port 11) (to be confirmed by your route setup).
- Physical access to the SD card. `nc_method` cannot be changed by a Do Action.

## Steps
1. Confirm the station is reporting over its terrestrial link: observations arrive in Notehub and the boot log shows `NC:CT OK`.
2. Choose the NTN method. Each one falls back to the terrestrial method shown if the templates cannot be set:

   | `nc_method` | Notecard transport | Terrestrial fallback |
   | --- | --- | --- |
   | `cn` | `cell-ntn` | `cell` |
   | `wn` | `wifi-ntn` | `wifi` |
   | `wcn` | `wifi-cell-ntn` | `wifi-cell` |

   NTN-only (`n`) is not supported.
3. Power off the station and remove the SD card.
4. In `CONFIG.TXT`, set `nc_method=cn` (or `wn` / `wcn`). See [Configuration](../Configuration.md#transport-selection).
5. Put the SD card back.
6. Fit the D12 jumper if you want to watch the serial console. See [Serial Monitor](../SerialMonitor.md).
7. Power on with cellular or WiFi coverage available, so the templates reach Notehub over a non-NTN link.
8. Check the boot messages for `NC:STI OK`, `NC:STO OK` and `NC:CT OK` (see below).
9. Wait for the first observation and check for `OBS->NC NTN`.
10. Confirm in Notehub that the observation arrived and your route decoded it. Compact observations carry `ts` (Unix time) instead of `devid` and `at`, and leave out mux sensors (`tsm*-N`, `dstN`). See [INFO — Notecard, NTN](../INFO_Notecard.md#ntn-satellite-methods).
11. Expect no INFO Notes while NTN is on. INFO.TXT is not updated either. Record the firmware version from the serial console (or from INFO before the switch) if you need it.
12. Whenever you change sensors (wind, rain, OP1, OP2, elevation, AQS), make sure the next boot has a land connection. The obs template is built from the sensors found at boot, so it changes and must reach Notehub over cellular or WiFi.

### Changing settings remotely while NTN is on
Do Actions that change the sensor setup (`NOWIND`, `DOWIND`, `NORAIN`, `DORAIN`, `OP1*`, `OP2*`, `OPTAQS`, `OPTFS`, `SETELEV:`) reboot the station. With NTN on, the station first syncs and waits for queued Notes to leave `obs.qo` and `info.qo`, so Notes made with the old template are not lost (`DOA:SYNC` messages). The new template after the reboot still needs a non-NTN link. See [Change a station's settings remotely](RemoteConfigDoA.md).

### Switching back to terrestrial
1. Set `nc_method` to `c`, `w` or `wc` in CONFIG.TXT.
2. Reboot. The station clears the templates on `obs.qo` and `info.qo` (`NC:CTI OK`, `NC:CTO OK`) and sends plain JSON again.

## Related
- [INFO — Notecard, NTN (Satellite) Methods](../INFO_Notecard.md#ntn-satellite-methods)
- [Configuration — Transport Selection](../Configuration.md#transport-selection)
- [Device Actions — Reboot after a configuration change](../NoteHubDoActions.md#reboot-after-a-configuration-change)
- [Change a station's settings remotely (DoA)](RemoteConfigDoA.md)
- [INFO Receiver](../InfoReceiver.md)
