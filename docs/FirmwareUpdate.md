# Updating Feather Firmware via SDUBoot and Notehub DFU
[←Top](../README.md)<BR>
> **Applies to:** All boards with the SDUBoot installer. SD card method: all boards. Notehub method: boards with a Notecard (`BOARD:… w/NC`), `nc_dfu` > 0.

## Contents
- [Overview](#overview)
- [Before you begin](#before-you-begin)
- [How the update works](#how-the-update-works)
- [Method 1: Update remotely through Notehub](#method-1-update-remotely-through-notehub)
- [Method 2: Update locally using the SD card](#method-2-update-locally-using-the-sd-card)
- [What the automatic checks do—and do not do](#what-the-automatic-checks-doand-do-not-do)
- [Troubleshooting](#troubleshooting)

## Overview

There are two ways to provide a firmware update to this device:

1. Remote update through Notehub: upload and assign the firmware in Notehub. The device downloads it, checks it, saves it to its SD card, and restarts to install it.
2. Local update using the SD card: place the correct firmware file on the SD card yourself, then restart the device to install it.

Both methods use the device's custom SDUBoot installer. The device must already have that update support installed. Copying a file onto an SD card does not add update support to a device that lacks it.

This process updates the Feather application (Feather M0 or Feather M4), not the Notecard's own firmware.

DFU = Device Firmware Update

## Before you begin

For either update method:

- Obtain the correct firmware binary for this exact device (M0 or M4 build) and its custom SDUBoot installer.
- Use the binary supplied for installation, normally a `.bin` file. Renaming a source-code file or a different build artifact does not convert it into compatible firmware.
- Have a working SD card installed in the device.
- Use a reliable power source and keep power connected throughout installation.
- Record the current firmware version and the version you expect to install.
- Retain a copy of the previous firmware and the project's recovery instructions.

The replacement firmware must retain the device's update support if future updates are required.

> Important: Do not use firmware for another board (an M0 image on an M4, or the reverse), a Notecard firmware image, or an unverified binary. The automatic file checks confirm transfer integrity; they do not establish that the selected firmware is appropriate for the device.

## How the update works

### Remote update

```text
Upload firmware to Notehub
          |
Assign it to the device
          |
Notecard downloads the firmware
          |
Device copies it to the SD card
          |
Device checks the saved file
          |
Device restarts and installs the firmware
```

Notehub distributes the image; it does not directly program the Feather. The station retrieves and validates the downloaded image, then restarts to complete installation. This is Blues' host-managed IAP update approach.

At every boot the station enables host DFU on the Notecard by sending `dfu.status` with `name:"user"` and `on:true` (logged `NC:UE ON`).

The station treats an image as ready when `dfu.status` reports mode `ready` with a valid length and CRC32, and a zero-length `dfu.get` request succeeds. The station does not switch the Notecard into a separate DFU hub mode to read the image.

### Local SD-card update

```text
Copy compatible firmware to the SD card as UPDATE.BIN
          |
Put the SD card back into the powered-off device
          |
Power on the device
          |
The custom SDUBoot installer installs the firmware
```

This local method bypasses Notehub and the Notecard download. It also bypasses the application's automatic download-verification process described below. Use a trusted file and verify the copy before putting the card back into service.

## Method 1: Update remotely through Notehub

### 1. Check that the device is ready

Confirm that:

- The device is powered and communicating with the intended Notehub project.
- Its SD card is installed and working.
- Remote firmware checking is enabled: `nc_dfu` in the device configuration is `1`–`1440` minutes. `nc_dfu=0` disables the check.
- `nc_mode` is `pm` or `cm`. With `nc_mode=mm` (minimum mode) the Notecard does not perform host DFU, even when the station requests a sync.
- You have the correct host firmware binary.

The device checks for a downloaded update at startup, then every `nc_dfu` minutes (default 10). An update may therefore not begin immediately after you assign it in Notehub.

The startup check asks the Notecard (`dfu.status`) whether it already holds a firmware image; it needs no network connection. This is the recovery path for a bad release: if new firmware crashes or hangs and the watchdog restarts it before the first scheduled check, a corrected image assigned in Notehub is still installed on the next restart, once the Notecard has downloaded it.

### 2. Upload the firmware

1. Open the Notehub project containing your device.
2. Go to **Settings > Firmware**.
3. Click **Upload Firmware**.
4. Upload the compatible Feather firmware binary (M0 or M4 build, matching the device).
5. Complete the information requested by Notehub. Use a recognizable version or description so you can identify the release later.

Uploading makes the firmware available in the project. It does not, by itself, apply the update to a device.

### 3. Assign the firmware to the device

1. Open **Devices** in the same Notehub project.
2. Find the intended device in the **Host Firmware** tab.
3. Select the device and click **Update**.
4. Choose the firmware you uploaded.
5. Click **Apply**.

Use Host Firmware for the Feather application, not Notecard Firmware. These are the documented Notehub IAP deployment controls.

### 4. Allow the automatic update to finish

Leave the device powered on with its SD card installed.

The device will:

1. Wait until the Notecard has downloaded the assigned firmware and can provide it.
2. Copy the firmware in 512-byte chunks to a temporary SD file named `UPDATE.TMP` (each chunk is tried up to 3 times).
3. Reopen the file and check its size and CRC32 checksum against the download information.
4. Rename the verified file to `UPDATE.BIN`, replacing any older `UPDATE.BIN`.
5. End the Notecard DFU session by sending `dfu.status` with `stop:true` and status `Pending Reboot`.
6. Restart so the custom SDUBoot installer can install the image.

If the Notecard does not accept the `dfu.status` stop in step 5, the station does not restart. It logs `DFU:CLR ERR, RETRY` and, at the next check, retries only the stop; it does not download the image again. Restarting without the stop would leave the Notecard reporting `ready`, and the same image would be downloaded and installed again on every boot.

`UPDATE.TMP` is a working file. `UPDATE.BIN` is the file handed to the installer. Do not manually rename a failed or incomplete temporary file to force installation.

Timing depends on connectivity, Notecard synchronization, image download, and the device's update-check interval. The update check does not force an immediate Notehub synchronization.

### 5. Confirm success

After the restart:

- Confirm that the device returns to normal operation.
- Check that it reports the expected firmware version or build identifier.
- The INFO message reports the running version in `ver`; wait for a fresh INFO report in Notehub and confirm that version there too.

> Do not rely only on a Notehub “completed” indication. The station ends the DFU session (status `Pending Reboot`) after saving and verifying the image, before the installer runs. It is not proof that the Feather successfully booted the new firmware.

## Method 2: Update locally using the SD card

Use this method when you have physical access to the device and want to provide the firmware without a Notehub download.

### 1. Prepare the firmware

1. Obtain the correct binary for this device and its custom SDUBoot installer.
2. Keep a copy of the original file on your computer.
3. Rename the installation copy to exactly:

```text
UPDATE.BIN
```

Check that your computer has not added a second extension, such as `UPDATE.BIN.bin`.

### 2. Copy it to the SD card

1. Power off the device.
2. Remove the SD card and connect it to your computer.
3. Copy `UPDATE.BIN` to the root of the card, not inside a folder. This is where the remote update writes it.
4. Replace any older `UPDATE.BIN` in that location with the intended update.
5. Verify that the copied file matches the original. Comparing file hashes is preferable; at minimum, confirm the filename and byte count.
6. Safely eject the card from your computer.

Do not format the card unless the project's maintenance instructions require it; it may contain configuration or logged data.

### 3. Install the update

1. With the device still powered off, reinstall the SD card.
2. Turn the device on.
3. Keep power connected and leave the SD card in place while installation runs.
4. Wait for the device to start its normal application.
5. Confirm that it reports the intended firmware version and operates normally.

No Notehub upload, assignment, or Apply action is required for this local method. A manually copied file does not create or complete a Notehub DFU job. A subsequent INFO report will still identify the new firmware remotely.

### 4. Check what happens to the update file

The SDUBoot installer is compiled into the firmware from `FullStation/boot/SDU.h`, which includes the prebuilt installer images `FullStation/boot/featherm0.h` (M0) and `FullStation/boot/featherm4.h` (M4). The build notes are in `SDU.h`. The SDUBoot source itself is not in this repository, so its behavior after installation—deleting, renaming, or leaving `UPDATE.BIN`—must be confirmed for this device.

Before routine use, establish whether a remaining file could trigger installation again at the next startup. If the installer leaves it in place and the project's procedure requires removal, power off the device and remove the file only after confirming successful installation.

## What the automatic checks do—and do not do

For a Notehub update, the application checks the firmware after reading it back from SD. It compares both file size and CRC32 before making the file available to the installer.

If transfer or verification fails, the new temporary file is not promoted to `UPDATE.BIN`, any existing `UPDATE.BIN` is left in place, and the station does not restart for that failed attempt. The next check tries again.

These checks do not:

- Confirm that the binary targets the correct device.
- Authenticate the firmware with a digital signature.
- Guarantee recovery after power loss during flash programming.
- Guarantee rollback to the previous firmware.

For a manually copied `UPDATE.BIN`, the application's Notehub download checks are bypassed. Any additional installer-side validation depends on the custom SDUBoot implementation.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Nothing happens after uploading to Notehub | Uploading is not deployment. Select the device, choose the firmware under Host Firmware, and click Apply. |
| Nothing happens immediately after Apply | Allow time for connectivity, synchronization, download, and the next device update check. Confirm `nc_dfu` is not `0` and `nc_mode` is not `mm`. |
| Firmware downloads but does not install | Check SD availability, write access, free space, and any size/checksum errors in device logs. |
| Notehub shows completion but the version is unchanged | Confirm the version after reboot. Completion indicates that the image was staged, not successfully installed. |
| Local SD update is ignored | Check the exact filename, file location, compatible image format (M0 or M4), SD readability, and whether custom SDUBoot support is already installed. |
| Device does not start normally after installation | Follow the project's wired recovery/reprogramming procedure. The station has no automatic rollback. |
| The same firmware appears to install on every startup | Confirm whether the custom installer consumes `UPDATE.BIN` or requires manual cleanup. |
