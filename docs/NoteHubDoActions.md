# Sending Device Actions Through Notehub
[←Top](../README.md)<BR>
> **Applies to:** Boards with a Notecard (`BOARD:… w/NC`); `nc_doa` > 0.

## Contents
- [Overview](#overview)
- [Prerequisites](#prerequisites)
- [Create `doaction.qi` if it does not exist](#create-doactionqi-if-it-does-not-exist)
- [Send an action from the Notehub UI](#send-an-action-from-the-notehub-ui)
- [Send an action with the Notehub API](#send-an-action-with-the-notehub-api)
- [How the station checks for actions](#how-the-station-checks-for-actions)
- [Supported actions](#supported-actions)
- [Reboot after a configuration change](#reboot-after-a-configuration-change)
- [Parameter formatting rules](#parameter-formatting-rules)

## Overview

Send a device action by adding a JSON Note to the device's inbound queue, `doaction.qi`.

The required body format is `{"DO":"some action"}`. Replace `some action` with a supported action string below. Use uppercase `DO` and the exact action spelling and capitalization. Send one action per Note; do not combine commands into a comma-separated string or JSON array.

Notehub queues the Note, the Notecard downloads it during an inbound synchronization, and the station firmware reads the Note and processes the `DO` action.

## Prerequisites

- A device associated with the intended Notehub project.
- Access to add inbound Notes to that device.
- Do Actions enabled on the station: `nc_doa` in the configuration file must be `1`–`1440`. `nc_doa=0` turns Do Actions off (see [How the station checks for actions](#how-the-station-checks-for-actions)).
- For API requests: a valid Notehub access token, ProjectUID, and DeviceUID. Notehub API requests use bearer authentication.

## Create `doaction.qi` if it does not exist

### Option 1: Create it in Notehub

1. Open the intended project and select the target device.
2. Open the device's Notefile view.
3. Use `Create Notefile` to create the inbound queue named exactly `doaction.qi`.
4. Select that file when adding action Notes.

### Option 2: Create it automatically with the first action

The Notehub API's Add QI Note endpoint creates the Notefile if it does not already exist. A separate existence check or empty-file creation request is unnecessary. The first request both creates the queue if needed and enqueues a real action.

For example, use the API request in the next section with `INFO`. This is not a no-op: when processed, it requests system information and synchronization.

Do not create a local SD-card file named `doaction.qi`; this is a Notehub/Notecard Notefile, not a station filesystem configuration file.

## Send an action from the Notehub UI

1. Open the project's Devices dashboard.
2. Select the intended device and click `+ Note`.
3. Select `doaction.qi` instead of the default `data.qi`.
4. Enter the action object in the Note body editor:

   ```json
   {"DO":"INFO"}
   ```

5. Click `Add Note` to queue it.

The UI body editor takes the body object directly; do not wrap it in another `body` object. Notes are delivered on the next inbound sync, not necessarily when you click `Add Note`.

## Send an action with the Notehub API

Set these shell variables to your actual values. Keep the token private and do not commit it to source control.

```bash
export NOTEHUB_PROJECT_UID='<your-project-uid>'
export NOTEHUB_DEVICE_UID='<your-device-uid>'
export NOTEHUB_TOKEN='<your-access-token>'
```

Send an `INFO` action:

```bash
curl --fail-with-body --show-error --request POST \
  "https://api.notefile.net/v1/projects/${NOTEHUB_PROJECT_UID}/devices/${NOTEHUB_DEVICE_UID}/notes/doaction.qi" \
  --header "Authorization: Bearer ${NOTEHUB_TOKEN}" \
  --header 'Content-Type: application/json' \
  --data '{"body":{"DO":"INFO"}}'
```

Unlike the UI body editor, the HTTP request requires the action object inside the top-level `body` property. The queue name is in the URL. This endpoint creates `doaction.qi` if necessary.

To send another action, change only the `DO` value, for example:

```json
{"body":{"DO":"OBSI:15"}}
```

A successful HTTP request confirms acceptance by Notehub, not successful execution by the station. Delivery still depends on inbound synchronization.

## How the station checks for actions

- The first check is 5 minutes after boot. After that the station checks every `nc_doa` minutes.
- `nc_doa=0` disables Do Actions. Because the station no longer reads `doaction.qi`, Do Actions cannot be turned back on remotely (`NCDOAI` is itself a Do Action). Change `nc_doa` in the configuration file on the SD card instead.
- Each check reads up to 3 Notes from `doaction.qi`. If 3 Notes were read, the log shows `DOA: 3-Note limit reached; will check again next call` and any remaining Notes wait for the next check.
- Each Note is deleted from `doaction.qi` when it is read, before its action runs. A Note whose action fails or reboots the station is not retried.
- Actions that change the hardware setup do not reboot right away. The station reboots once, after all Notes in the current check have been processed (see [Reboot after a configuration change](#reboot-after-a-configuration-change)).

## Supported actions

These tables describe the station firmware, not built-in Notehub commands. JSON examples are Note bodies for the UI; wrap them in `{"body": ...}` for the API.

### System and maintenance

| Action | Note body | Behavior |
| --- | --- | --- |
| `INFO` | `{"DO":"INFO"}` | Calls `INFO_Do_NoteCard()` to generate and queue system information, then calls `notecard_hubsync()`. With an NTN method (`cn`, `wn`, `wcn`) no INFO note is built; the action only does the `hub.sync`. See [INFO_Notecard.md](INFO_Notecard.md). |
| `SEND` | `{"DO":"SEND"}` | Calls `notecard_hubsync()` so queued observations are sent now. It does not take a new observation. |
| `REBOOT` | `{"DO":"REBOOT"}` | Saves unreported rain using `EEPROM_SaveUnreportedRain()`, waits 1 second, then calls `DeviceReset()`. It does not wait for queued notes to sync, so observations still queued on the Notecard can be lost (they remain on the SD card). Send `SEND` first and allow time for the sync before sending `REBOOT`. |
| `CRT` | `{"DO":"CRT"}` | Clears rain totals through `EEPROM_ClearRainTotals()`, passing the current RTC Unix timestamp. |
| `CNV` | `{"DO":"CNV"}` | Calls `nv_deleteConfigIfCnvFileExists()`. Requires an SD card with the file `CNV.TXT` on it; without the SD card it logs `CNV:SD Not Available, config files retained`, and without `CNV.TXT` it logs `CNV:CNV.TXT NF, NV files retained` and does nothing. When `CNV.TXT` is found, the EEPROM configuration store is formatted, `CNV.TXT` is deleted, and the station logs `CNV: Entering loop - Powerdown device` and loops forever blinking the LED. Power down the device. If the format fails, `CNV.TXT` is kept and the station keeps running. |

### Wind and primary rain inputs

The wind, rain, OP1, OP2, elevation and station mode actions below save the configuration and then reboot the station (once, after the current batch of up to 3 actions) so the change takes effect. The interrupts, AS5600, OP1/OP2 pins, AQS power, MSLP and the NTN obs template are only set up at boot. The station reboots even if the save fails (logged as `NVSave:ERR, REBOOT RELOADS STORED CFG`). It then runs on whichever configuration was stored, so a change is never left half applied. On a station without an SD card the save is reported as failed even when the EEPROM copy saved, and the change still takes effect after the reboot. See [Reboot after a configuration change](#reboot-after-a-configuration-change).

| Action | Note body | Behavior |
| --- | --- | --- |
| `NOWIND` | `{"DO":"NOWIND"}` | Sets `wind = false`, saves configuration and reboots. |
| `DOWIND` | `{"DO":"DOWIND"}` | Sets `wind = true`, saves configuration and reboots. |
| `NORAIN` | `{"DO":"NORAIN"}` | Sets `rg1 = false`, saves configuration and reboots. |
| `DORAIN` | `{"DO":"DORAIN"}` | Sets `rg1 = true`, saves configuration and reboots. |

`NORAIN` and `DORAIN` change `rg1`; they do not configure the secondary rain input on OP1 or clear rain totals.

### OP1 configuration

All OP1 actions update the running configuration, then call `doa_save_reboot()`: the configuration is saved and the station reboots.

| Action | Note body | Behavior |
| --- | --- | --- |
| `OP1D5M` | `{"DO":"OP1D5M"}` | Selects the 5 m distance sensor mode: `op1 = "d5m"`; sets `dg_resolution_adjust = 1.25`. |
| `OP1D10M` | `{"DO":"OP1D10M"}` | Selects the 10 m distance sensor mode: `op1 = "d10m"`; sets `dg_resolution_adjust = 2.5` and configures `OP1_PIN` as `INPUT`. |
| `OP1RAIN` | `{"DO":"OP1RAIN"}` | Selects secondary rain input: `op1 = "rg2"`; sets `dg_resolution_adjust = 2.5`. |
| `OP1RAW` | `{"DO":"OP1RAW"}` | Selects raw mode: `op1 = "raw"`; sets `dg_resolution_adjust = 2.5` and configures `OP1_PIN` as `INPUT`. |
| `OP1CLR` | `{"DO":"OP1CLR"}` | Clears the OP1 selection: sets `op1` to the literal string `"null"`; sets `dg_resolution_adjust = 2.5`. |

### OP2 configuration

All OP2 actions update the running configuration, then call `doa_save_reboot()`: the configuration is saved and the station reboots.

| Action | Note body | Behavior |
| --- | --- | --- |
| `OP2RAW` | `{"DO":"OP2RAW"}` | Sets `op2 = "raw"` and configures `OP2_PIN` as `INPUT`. |
| `OP2VBV` | `{"DO":"OP2VBV"}` | Selects Voltaic battery-voltage mode: `op2 = "voltaic"`; configures `OP2_PIN` as `INPUT`. |
| `OP2CLR` | `{"DO":"OP2CLR"}` | Clears the OP2 selection by setting `op2` to the literal string `"null"`. |

### Station mode

| Action | Note body | Behavior |
| --- | --- | --- |
| `OPTAQS` | `{"DO":"OPTAQS"}` | Enables air-quality-station mode by setting `aqs = true`, saves configuration and reboots. |
| `OPTFS` | `{"DO":"OPTFS"}` | Selects full-station mode by setting `aqs = false`. Also clears rain totals. Saves configuration and reboots. |

### Parameterized actions

| Format | Example Note body | Behavior and validation |
| --- | --- | --- |
| `OBSI:<interval>` | `{"DO":"OBSI:15"}` | Sets `obsi` and saves configuration. Accepts integers from `1` through `60`, inclusive. |
| `SETELEV:<elevation>` | `{"DO":"SETELEV:1600"}` | Sets `elevation` (meters), saves configuration, and reboots the station so MSLP and the NTN obs template are set up again. Accepts integers from `-440` through `8849`, inclusive (`QC_MIN_ELEV`, `QC_MAX_ELEV`), or `-999` (`QC_ERR_ELEV`), which marks the elevation as not set. |
| `SETRTRO:<hour>` | `{"DO":"SETRTRO:6"}` | Sets `rtro_hour` to `6` and `rtro_minute` to `0`, then saves configuration. Hours are `0` through `23`. |
| `SETRTRO:<hour>:<minute>` | `{"DO":"SETRTRO:6:15"}` | Sets the RTRO hour and minute and saves configuration. Valid minutes are `0`, `15`, `30`, and `45`; valid hours are `0` through `23`. |
| `NCMODE:<mode>` | `{"DO":"NCMODE:pm"}` | Sets `nc_mode` in configuration file. Accepts `pm` Periodic Mode and `cm` Continuous Mode. Applied to the Notecard immediately with `notecard_hub_set()`. The configuration file also accepts `mm` (Minimum Mode), but it cannot be set by a Do Action. |
| `NCOBI:<interval>` | `{"DO":"NCOBI:10"}` | Sets `nc_outbound` in configuration file. Accepts integers from `1` through `1440`, inclusive. Schedule Notecard's sending of queued Notes (Minutes). Applied to the Notecard immediately with `notecard_hub_set()`. |
| `NCIBI:<interval>` | `{"DO":"NCIBI:10"}` | Sets `nc_inbound` in configuration file. Accepts integers from `1` through `1440`, inclusive. Schedule Notecard's periodic check for inbound commands & configurations (Minutes). Applied to the Notecard immediately with `notecard_hub_set()`. |
| `NCDFUI:<interval>` | `{"DO":"NCDFUI:60"}` | Sets `nc_dfu` in configuration file. Accepts integers from `1` through `1440`, inclusive. Schedule device to check notecard for a Device Firmware Update (Minutes). Recalculates `nc_dfu_check_time` with the new value. |
| `NCDOAI:<interval>` | `{"DO":"NCDOAI:60"}` | Sets `nc_doa` in configuration file. Accepts integers from `1` through `1440`, inclusive. Schedule device to check notecard for Do Action commands (Minutes). The new value is used when the next check is scheduled, at the end of the current check. |

RTRO is the Rain Total Rollover time (`rtro_hour`, `rtro_minute`): the time of day the daily rain total rolls over. It is compared against the station's RTC time, which is UTC.

## Reboot after a configuration change

When any action in the current check needs a reboot (wind, rain, OP1, OP2, station mode, `SETELEV`), the station does the following after all Notes in that check have been processed:

1. Logs `DOA:RBT CFG`.
2. With an NTN method (`cn`, `wn`, `wcn`) only: the reboot sets the compact templates on `obs.qo` and `info.qo` again, so notes still queued under the current templates are pushed to Notehub first. The station logs `DOA:SYNC`, sends `hub.sync`, then every 5 seconds asks the Notecard (`file.changes.pending`) whether `obs.qo` or `info.qo` still has notes waiting. Wind, rain and PM sampling keep running while it waits. It stops waiting when:
   - nothing is pending: `DOA:SYNC OK`
   - the sync reports an alert: `DOA:SYNC ALRT` (the notes stay queued on the Notecard)
   - 120 seconds pass: `DOA:SYNC TIMEOUT`
   - a request fails: `DOA:SYNC ERR` (`hub.sync` failed), `DOA:SYNC NEW ERR`, `DOA:SYNC RSP ERR` or `DOA:SYNC PEND ERR`

   While notes are still waiting it logs `DOA:SYNC PEND n`, where `n` is the number of pending changes.
3. Saves unreported rain, waits 1 second and reboots. The station always reboots, whatever the sync result.

## Parameter formatting rules

### Observation interval and elevation

`OBSI:` and `SETELEV:` compare the integer converted back to a string against the original suffix. Use plain integer text with no extra spaces, leading zeros, plus sign, or decimal point.

Examples:

```json
{"DO":"OBSI:1"}
{"DO":"OBSI:60"}
```

These are invalid:

```json
{"DO":"OBSI:0"}
{"DO":"OBSI:61"}
{"DO":"OBSI:05"}
{"DO":"OBSI:5.0"}
{"DO":"OBSI: 5"}
```

Negative elevations are accepted down to `-440`, and `-999` is accepted as "not set". For example `{"DO":"SETELEV:-20"}` is valid and `{"DO":"SETELEV:-500"}` is not.

### RTRO time

Use a clean 24-hour hour or quarter-hour time:

```json
{"DO":"SETRTRO:0"}
{"DO":"SETRTRO:6:15"}
{"DO":"SETRTRO:12:30"}
{"DO":"SETRTRO:23:45"}
```

`SETRTRO:6:00` (or `6:0`) is the same as `SETRTRO:6`. The hour follows the same rules as `OBSI:` (no spaces, leading zeros or plus sign). `SETRTRO:24:00`, `SETRTRO:6:10`, `SETRTRO:06`, and anything with trailing text such as `SETRTRO:7x` or `SETRTRO:7:30abc` fail validation and log `DOA:SETRTRO:<text> INVALID`.

