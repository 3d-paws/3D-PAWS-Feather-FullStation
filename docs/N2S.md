# Need to Send (N2S)
[←Top](../README.md)<BR>
> **Applies to:** WiFi and LoRaWAN boards without a Notecard (`BOARD:M0 WiFi`, `BOARD:M0 LoRaWAN`). Boards with a Notecard (`BOARD:… w/NC`) have no N2S; the Notecard holds messages until it can deliver them.

## Contents
- [What N2S Is](#what-n2s-is)
- [The N2S File](#the-n2s-file)
- [What Is Saved to N2S](#what-is-saved-to-n2s)
- [Sending N2S Messages](#sending-n2s-messages)
- [Server Replies (WiFi)](#server-replies-wifi)
- [INFO Lines in the N2S File](#info-lines-in-the-n2s-file)
- [LoRaWAN Rules](#lorawan-rules)
- [Bad Data in the File](#bad-data-in-the-file)

## What N2S Is
If it is detected that there was a transmission failure, the failed message is appended to the Need to Send (N2S) file on the SD card. These information and observation messages will later be transmitted.

The observation is still in the daily SD log (`/OBS/YYYYMMDD.log`) either way. See [SD Card Information](SD.md).

## The N2S File
- The file is located on the SD card at the top level and called `N2SOBS.TXT`. If the file does not exist, it is created then appended to.
- At the time of appending a message to the N2S file, if the file is greater than 1,474,560 bytes (512 * 60 * 48, a little over 1 day of observations), the file is deleted, recreated and the message is appended (`N2S:Full`).
- A line in the N2S file can be at most 1536 bytes (`MAX_OBS_SIZE`).
- If the EEPROM is connected to the i2c bus, the position in the N2S file of what has been transmitted is maintained in EEPROM. So rebooting does not cause the retransmission of N2S observations. If the EEPROM does not exist, rebooting will cause the N2S observations to be resent. See [EEPROM Module](EEPROM_Module.md).
- The `N2S` system health bit is set while N2S entries exist, and `FROM_N2S` is set on observations sent from the N2S file. See [System Health Bits](SystemHealthBits.md).
- The INFO message's `n2s` field is `"NF"` when there is no N2S file, otherwise the N2S file size in bytes (a number), or `-1` if the file could not be opened.

## What Is Saved to N2S
- **WiFi observations:** live observations sent to CHORDS that get a 500, no reply, or any other code not listed as rejected are saved to the N2S file (`FS->PUB ERR:500 N2S` or `FS->PUB FAILED`); 400, 413, 414 and 422 drop it (`FS->PUB ERR:n`).
- **WiFi INFO:** handled the same way; see [HTTP Result Handling](INFO_WiFi.md#http-result-handling). An INFO message is only saved to the N2S file if it is shorter than 1536 bytes. A longer message is not saved and is logged as `INFO->N2S SKIP LEN n`.
- **LoRaWAN INFO:** if the station is not joined, or a send fails, the INFO messages are saved to the N2S file and sent later. See [LoRaWAN Station Information](INFO_LoRa.md#lorawan-info-message).

## Sending N2S Messages
After successful completion of transmitting the current observation, if the N2S file exists, entries are read from the file and transmitted.

- On a N2S transmit failure, N2S processing stops until the next observation window, and the same entry is retried on the next pass (`N2S[n]->PUB:ERR`).
- While sending N2S entries, 1 second tasks and 1 minute observations still occur.
- We stop sending N2S entries 45 seconds before the next observation is due (`N2S->TIME2EXIT`), except on LoRaWAN with an observation interval under 10 minutes (see [LoRaWAN Rules](#lorawan-rules)).
- When every entry has been sent, the N2S file is deleted.

## Server Replies (WiFi)
- The first HTTP 500 on an entry stops the pass and the entry is retried on the next pass (`N2S[n]->500 RETRY`). A second HTTP 500 on the same entry skips it.
- Any other server rejection (for example HTTP 400) skips the entry (`N2S[n]->ERR:code`).

## INFO Lines in the N2S File
On a WiFi board, an INFO entry is sent to the information server, not to CHORDS. An INFO line never holds up the observations behind it:
- No INFO server configured: the line is skipped (`N2S:INFO NO SVR, SKIP`).
- The INFO server did not answer: the line is skipped (`N2S:INFO NOT SENT, SKIP`).
- HTTP 500: N2S sending stops and the line is tried once more on the next N2S pass (`N2S[n]->500 RETRY`). If it gets a 500 again it is skipped.
- Other rejections (400, 413, 414, 422): the line is skipped (`N2S[n]->ERR:code`).

The next INFO replaces a skipped one, and INFO.TXT always has the latest.

## LoRaWAN Rules
- When a Feather LoRa board is in use and the observation interval (`obsi`) is less than 10 minutes, we have to delay 30 seconds between LoRaWAN transmissions. So we forget about stopping before the next observation period and just send N2S entries for 5 minutes.
- An entry too long for the current payload size is dropped (`N2S:SKIP LEN n`).

## Bad Data in the File
If an entry of 1536 bytes or more is found (`N2S[n]->BOR:ERR`), the file holds bad data and the whole N2S file is deleted.

