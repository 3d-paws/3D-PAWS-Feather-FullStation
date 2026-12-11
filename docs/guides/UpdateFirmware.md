# Update station firmware
[←Top](../../README.md)

> **Applies to:** Feather M0 and Feather M4 stations already running 3D-PAWS firmware (SDUBoot support built in). Path B also needs a Blues Notecard, `nc_dfu` = `1`–`1440` and `nc_mode` = `pm` or `cm`.

Install new Feather firmware either from the SD card (on site) or through Notehub (remote), then confirm the new version is running.

> **Warning:** Use the binary built for this board. Never install an M0 image on an M4, or an M4 image on an M0. The automatic checks only confirm the file was copied correctly; they do not check that it is for the right board.

## What you need
- The firmware `.bin` for this board (M0 or M4), built from this repository or taken from `Install/` (`FullStation_LWUS.bin`, `FullStation_LWEU.bin`, `FullStation_WIFI.bin` or `FullStation_M0NC.bin` for M0, `FullStation_M4NC.bin` for M4). Whether the `Install/` binaries can be used directly as `UPDATE.BIN` (to be confirmed).
- The version string you expect after the update, for example `FFS-261208`.
- A working SD card in the station, and steady power during the update.
- Path A: physical access to the station and a computer to copy the file.
- Path B: access to the station's Notehub project.

## Steps

### Path A: SD card (SDUBoot)
1. Rename a copy of the firmware file to exactly `UPDATE.BIN`. Check your computer did not add a second extension (`UPDATE.BIN.bin`).
2. Power off the station and remove the SD card.
3. Copy `UPDATE.BIN` to the root of the card, not into a folder.
4. Check the copied file's size (or hash) matches the original, then eject the card.
5. Put the card back in the powered-off station.
6. Power on and leave it alone while SDUBoot installs the image.
7. Confirm the new version (see [Confirm the new version](#confirm-the-new-version)).
8. Check whether `UPDATE.BIN` is still on the card. Whether SDUBoot deletes it after installing is not established for this device (to be confirmed); if it remains, remove it so it is not installed again.

### Path B: Notecard DFU through Notehub
1. Check `nc_dfu` is `1`–`1440` (default `10`) and `nc_mode` is `pm` or `cm`. With `nc_mode=mm` the Notecard does not do host DFU.
2. In Notehub, open the project and go to **Settings > Firmware**.
3. Click **Upload Firmware** and upload the Feather `.bin` for this board. Give it a recognizable version or description.
4. Go to **Devices**, open the **Host Firmware** tab, and select the station.
5. Click **Update**, choose the uploaded firmware, and click **Apply**. Use Host Firmware, not Notecard Firmware.
6. Wait. The Notecard downloads the image on its own schedule; the station checks at boot and then every `nc_dfu` minutes. When the image is ready the station copies it to `UPDATE.TMP`, checks size and CRC32, renames it to `UPDATE.BIN`, tells the Notecard the update is staged, and reboots.
7. Confirm the new version (see below). Do not rely on Notehub showing the update as complete; that only means the image was staged on the SD card.

### Confirm the new version
1. With the D12 jumper fitted, read the version line printed at boot (for example `FFS-261208`). See [Serial Monitor](../SerialMonitor.md).
2. Or check the `ver` field of the next INFO message (sent at boot and every 6 hours), or `/INFO.TXT` on the SD card. With a Notecard NTN method (`cn`, `wn`, `wcn`) INFO is not sent and INFO.TXT is not updated, so use the serial console.

## Related
- [Firmware Updates — Notehub and SD Card (SDUBoot)](../FirmwareUpdate.md)
- [Compile Notes](../CompileNotes.md)
- [SD Card Information](../SD.md)
- [INFO — Notecard](../INFO_Notecard.md)
- [Set up a new station](NewStation.md)
