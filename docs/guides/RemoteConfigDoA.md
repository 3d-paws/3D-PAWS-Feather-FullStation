# Change a station's settings remotely (DoA)
[←Top](../../README.md)

> **Applies to:** Stations with a Blues Notecard (`ENABLE_NOTECARD=1`, `BOARD:... w/NC`) and `nc_doa` = `1`–`1440`.

Send a Do Action (DoA) from Notehub to change a station setting, request INFO, or reboot, without visiting the station.

## What you need
- A Notecard station connected to your Notehub project.
- `nc_doa` set to `1`–`1440` minutes (default `10`). With `nc_doa=0` the station never reads `doaction.qi`, and this cannot be undone remotely; change `nc_doa` on the SD card instead.
- Access to add Notes to the device in Notehub (UI), or a Notehub API token, ProjectUID and DeviceUID. See [Device Actions](../NoteHubDoActions.md#send-an-action-with-the-notehub-api).
- The exact action string. See [Supported actions](../NoteHubDoActions.md#supported-actions).

## Steps
1. In Notehub, open the project's **Devices** page and select the station.
2. Click **+ Note**.
3. Select the Notefile `doaction.qi` (not `data.qi`). It is created by the first API Note if it does not exist. See [Create doaction.qi](../NoteHubDoActions.md#create-doactionqi-if-it-does-not-exist).
4. Enter the body with one action, for example `{"DO":"OBSI:5"}`. Uppercase `DO`, exact spelling, one action per Note.
5. Click **Add Note**.
6. Wait. The Notecard gets the Note on its next inbound sync (`nc_inbound`). The station first checks 5 minutes after boot, then every `nc_doa` minutes, and reads up to 3 Notes per check.
7. If the action reboots the station (table below), wait for the reboot, then check the result (new observations, or the `NV Settings:` list on the serial console).
8. To send several actions, add one Note per action. More than 3 are handled at the following checks.

Each Note is deleted from `doaction.qi` before its action runs, so a failed action is not retried. Send it again.

### Which actions reboot
| Action | Reboots? |
| --- | --- |
| `NOWIND`, `DOWIND`, `NORAIN`, `DORAIN` | Yes, after the current check |
| `OP1D5M`, `OP1D10M`, `OP1RAIN`, `OP1RAW`, `OP1CLR` | Yes, after the current check |
| `OP2RAW`, `OP2VBV`, `OP2CLR` | Yes, after the current check |
| `OPTAQS`, `OPTFS` | Yes, after the current check |
| `SETELEV:<m>` | Yes, after the current check |
| `REBOOT` | Yes, immediately, with no sync-and-wait |
| `OBSI:`, `SETRTRO:`, `NCMODE:`, `NCOBI:`, `NCIBI:`, `NCDFUI:`, `NCDOAI:`, `INFO`, `SEND`, `CRT` | No |
| `CNV` | Stops the station (LED blinks) if `CNV.TXT` is on the SD card; power cycle it |

Reboot sequence for a configuration change: the setting is saved, all Notes in the check are processed, the station logs `DOA:RBT CFG`, and then reboots once. With an NTN method (`cn`, `wn`, `wcn`) it first sends `hub.sync` and waits up to 120 seconds for `obs.qo` and `info.qo` to empty. The station always reboots, whatever the sync result.

`REBOOT` does not wait for queued Notes. Send `{"DO":"SEND"}` first and allow time for the sync before sending `{"DO":"REBOOT"}`.

### Worked examples

**Example 1: change the observation interval to 5 minutes (no reboot)**

Note body: `{"DO":"OBSI:5"}`

Values `1`–`60` are accepted. Write plain integers: `OBSI:05`, `OBSI: 5` and `OBSI:5.0` are rejected (`DOA:OBSI, INVALID INTERVAL`).

**Example 2: switch OP1 to raw analog (reboots)**

Note body: `{"DO":"OP1RAW"}`

After the reboot, `NV Settings:` shows `op1=raw`. With NTN, the obs template changes, so the boot after the reboot needs cellular or WiFi. See [Switch to NTN](SwitchToNTN.md).

**Example 3: set the station elevation to 1600 m (reboots)**

Note body: `{"DO":"SETELEV:1600"}`

Accepted values are `-440` to `8849`, or `-999` for "not set". Anything else logs `DOA:SETELEV, INVALID ELEV#` and changes nothing. The reboot sets up MSLP (and the NTN obs template) again.

## Related
- [Device Actions — Sending Commands Through Notehub](../NoteHubDoActions.md)
- [Configuration](../Configuration.md)
- [Switch a Notecard station to satellite (NTN)](SwitchToNTN.md)
- [Update station firmware](UpdateFirmware.md)
