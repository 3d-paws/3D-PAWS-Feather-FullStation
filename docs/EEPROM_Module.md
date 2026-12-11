# EEPROM Module

[← Top](../README.md)<br>
> **Applies to:** All boards with the optional 24LC32 EEPROM module (I2C `0x50`).

The station uses an external EEPROM module to preserve rainfall totals and the position in the SD card's Need to Send file across station reboots. On a LoRaWAN station using ABP, it also preserves the uplink frame counter. The EEPROM also provides storage for `CONFIG.TXT` and `CONFIG.TMP` using two file-data slots and primary/backup directory blocks.

## Hardware

Use the [Adafruit 24LC32 I2C EEPROM Breakout — 32Kbit / 4 KB — STEMMA QT](https://www.adafruit.com/product/5146).

The module provides 4,096 bytes of nonvolatile storage and a 32-byte page-write buffer. Data remains stored without power. The firmware uses the module's default I2C address, `0x50`; leave the address jumpers unchanged.

## Wiring

Connect the module to the station's I2C bus using a STEMMA QT cable or the corresponding power, ground, SDA, and SCL connections. The breakout supports STEMMA QT / Qwiic connections.

Use power and I2C logic levels compatible with the station controller. See the linked product documentation for electrical requirements.

## Memory Organization

The memory map below uses 32-byte blocks. Block numbers are zero-based, and address ranges include both endpoints. These blocks correspond to the device's 32-byte page size.

- Block 0 contains the 28-byte `EEPROM_NVM` structure.
- Block 1 starts with the 16-byte `EEPROM_LWFC` structure, the LoRaWAN ABP uplink frame counter.
- The remaining space in blocks 0 and 1, and blocks 2–15, remain reserved.
- Blocks 16 and 17 contain the primary and backup directories.
- The remaining memory is divided into two 1,760-byte file-data slots.

```C
/*
 * ======================================================================================================================
 *  EEPROM Memory Layout - 24LC32, 4096 bytes, 32-byte blocks.
 *
 *  Area                    Blocks       Address Range       Size
 *  ----------------------  -----------  ------------------  ----------
 *  EEPROM_NVM              0 (partial)  0x0000-0x001B         28 bytes
 *  Reserved, block 0       0 (partial)  0x001C-0x001F          4 bytes
 *  EEPROM_LWFC             1 (partial)  0x0020-0x002F         16 bytes
 *  Reserved, block 1       1 (partial)  0x0030-0x003F         16 bytes
 *  Reserved                2-15         0x0040-0x01FF        448 bytes
 *  Directory primary       16           0x0200-0x021F         32 bytes
 *  Directory backup        17           0x0220-0x023F         32 bytes
 *  Slot 0 file data        18-72        0x0240-0x091F       1760 bytes
 *  Slot 1 file data        73-127       0x0920-0x0FFF       1760 bytes
 *
 *  The directory identifies which slot currently belongs to CONFIG.TXT and
 *  CONFIG.TMP. A rename changes only the directory, not the file data.
 * ======================================================================================================================
 */
```

The firmware places slot data at `0x0240 + slot × 1760`, so each slot occupies 55 blocks: slot 0 is blocks 18–72 and slot 1 is blocks 73–127. A configuration larger than 1,760 bytes is not saved (`EPFS Save:CONFIG > 1760 bytes`).

## Persistent Station State — Block 0

`EEPROM_NVM` stores rainfall totals for both rain gauges, the timestamp of the last rain-state modification, the Need to Send file position, and a checksum.

```C
/*
 * ======================================================================================================================
 *  EEPROM_NVM - Persistent Rainfall and SD Transmission State, 28 bytes.
 *  Stored in EEPROM block 0, starting at address 0x0000.
 *
 *  Field       Type             Address Range      Size       Description
 *  ----------  ---------------  -----------------  ---------  ------------------------------------------------
 *  rgt1        float            0x0000-0x0003      4 bytes    Rain gauge 1 total today
 *  rgp1        float            0x0004-0x0007      4 bytes    Rain gauge 1 total prior
 *  rgt2        float            0x0008-0x000B      4 bytes    Rain gauge 2 total today
 *  rgp2        float            0x000C-0x000F      4 bytes    Rain gauge 2 total prior
 *  rgts        uint32_t         0x0010-0x0013      4 bytes    Rain gauge timestamp of last modification
 *  n2sfp       unsigned long    0x0014-0x0017      4 bytes    SD "need to send" file position
 *  checksum    unsigned long    0x0018-0x001B      4 bytes    Stored checksum
 *  Reserved    --               0x001C-0x001F      4 bytes    Remaining space in block 0
 *
 *  Block 0 spans addresses 0x0000-0x001F (32 bytes).
 *  This layout assumes 4-byte float and unsigned long fields, with no padding.
 * ======================================================================================================================
 */
```

### Validation

Block 0 is validated once the clock is valid, at boot or when the clock is set later.

- If the read fails, the station reports `EEPROM READ ERR` and leaves the EEPROM data alone. Rain totals and the N2S position are not updated until a good read; the read is retried once a minute.
- If the checksum is bad, the rain totals and N2S file position are reset to zero (`EEPROM CLEARED:CSE`).
- If the SD card is present but has no N2S file, a saved N2S file position is reset to zero.
- Rain totals are moved to the prior day or cleared based on the rain total rollover time (`rtro_hour`, `rtro_minute`) and the age of the saved totals.
- On an air-quality station (`aqs=1`) the rain totals are cleared.
- If `CRT.TXT` is on the SD card, the rain totals are cleared and the file is deleted. See [SD Card Information](SD.md).

## LoRaWAN Frame Counter — Block 1

`EEPROM_LWFC` is used only by LoRaWAN stations in ABP mode. The network server drops uplinks whose frame counter is not higher than the last one it received, so the counter must survive a reboot.

```C
/*
 * ======================================================================================================================
 *  EEPROM_LWFC - LoRaWAN ABP uplink frame counter, 16 bytes.
 *  Stored in EEPROM block 1, starting at address 0x0020.
 *
 *  Field       Type       Address Range      Size       Description
 *  ----------  ---------  -----------------  ---------  ------------------------------------------------
 *  magic       uint32_t   0x0020-0x0023      4 bytes    Marks that the record has been written ("LWFC")
 *  devaddr     uint32_t   0x0024-0x0027      4 bytes    ABP device address the counter belongs to
 *  seqnoUp     uint32_t   0x0028-0x002B      4 bytes    Uplink frame counter
 *  checksum    uint32_t   0x002C-0x002F      4 bytes    magic + devaddr + seqnoUp
 * ======================================================================================================================
 */
```

The counter is saved every 16 uplinks and at boot. At boot the saved counter plus 16 is used, skipping any uplinks sent after the last save. If there is no saved record, or it belongs to a different device address (new ABP keys), the counter starts at 0 (`LW:FCNT NEW`).
