# WiFi Station Information (INFO)
[←Top](../README.md)<BR>
> **Applies to:** WiFi boards without a Notecard (`BOARD:M0 WiFi`), `ENABLE_WIFI=1`. With a Notecard (`BOARD:M0 WiFi w/NC`) see [INFO_Notecard.md](INFO_Notecard.md).

Station Information is generated, stored on the SD card and transmitted with every boot and then every 6 hours from boot.

WiFi INFO messages are handled differently from Notecard and LoRaWAN.

### WiFi INFO
CHORDS can not accept INFO messages.  An alternative site is used to log the messages.  Configuration for this site is setup in the CONFIG.TXT file. Here are those configuration settings.

```
# Information web server, Not Chords (optional)
is_fqdn=some.domain.com
# 443 = HTTPS (certificate must be loaded on the WiFi modem), any other port = HTTP
is_port=443
is_urlpath=/info/log.php
# Sent in the HTTP header X-API-Key
is_apikey=1234
```
The INFO server is optional. It is used only when `is_fqdn`, `is_urlpath` and `is_apikey` are set and `is_port` is greater than 0. Without it the INFO message is not sent (logged as `INFO:NO INFO SVR, NOT SENT`), but INFO.TXT on the SD card is still updated. The INFO message is sent with an HTTP POST; the JSON is the request body.

### HTTP Result Handling
The station reads the HTTP status code the server returns:

| Server reply | Result |
| --- | --- |
| Any 2xx | Sent. Logged `INFO->PUB WiFi OK`. |
| 400, 413, 414, 422 | Rejected. The message would be rejected again, so it is dropped. Logged `INFO->PUB WiFi ERR:n` (n is the HTTP code). |
| 500 | Could be a server fault or bad data. The message is saved to the Need to Send (N2S) file. Logged `INFO->PUB WiFi ERR:500 N2S`. |
| No reply, unreadable reply, or any other code (for example 401, 403, 404, 408, 429, 502-504) | Not sent. The message is saved to the N2S file. Logged `INFO->PUB WiFi FAILED`. |

A message saved to the N2S file is sent later, after a live observation succeeds. An INFO message of 1536 bytes or more is not saved, and an INFO line in the N2S file never holds up the observations behind it; live observations sent to CHORDS follow the same reply rules. See [Need to Send (N2S)](N2S.md) for the full rules.

### Example INFO Logger
Example PHP code for the website receiving INFO messages, and the log file permissions it needs, is in [INFO Receiver](InfoReceiver.md#wifi-info-logger-logphp).

#### WiFi INFO message
Example; values are illustrative. The station sends the message on one line; it is shown formatted here.
```JSON
{
  "MT": "INFO",
  "at": "2026-12-08T00:37:11",
  "devid": "73EEE600304D98C9",
  "board": "WF",
  "ver": "FFS-261208",
  "bv": 4.17,
  "hth": 1,
  "elev": 1550,
  "rtro": "0:0",
  "ls": "3d.chordsrt.com",
  "lsp": 80,
  "lsurl": "/measurements/url_create",
  "lsapi": "21DE6A8A",
  "lsid": 53,
  "ntp": "pool.ntp.org",
  "ssid": "-",
  "obsi": "1m",
  "t2nt": "59s",
  "drbt": "22h",
  "qc": 0,
  "n2s": "NF",
  "devs": "rtc,sd,eeprom,gps(lat:41.072108,lon:-102.034435,alt:1551.600000,sat:13)",
  "wifi": {
    "fw": "19.5.2",
    "ssid": "-",
    "auth": "WPA/2",
    "ip": "10.237.128.215",
    "rssi": -58
  },
  "sensors": "BMP581,SHT31(118DF311),MCP1,WIND,WS(A2),AS5600,RG1(A3),5MDIST(A4,0),VBV(A5)",
  "derived": "HI,WBT,WBGT WO/G,MSLP"
}
```

Field notes:
- `board` is `WF` (Feather M0 WiFi), or `WFNC` when a Notecard is present (INFO then goes through the Notecard, see [INFO_Notecard.md](INFO_Notecard.md)).
- `ver` is the firmware version, `FFS-` followed by the release date (YYMMDD).
- `rtro` is the Rain Total Rollover time, hour:minute.
- `lwr` (LoRaWAN region) follows `rtro` only when the firmware is built with LoRaWAN support.
- `n2s` is `"NF"` when there is no N2S file, otherwise the N2S file size in bytes (a number), or `-1` if the file could not be opened.
- `devs` lists the devices found: `rtc`, `sd`, `eeprom`, `mux`, `dsmux`, `oled(32)` or `oled(64)`, and `gps(...)`. GPS position is inside `gps(...)` as `lat:…,lon:…,alt:…,sat:…` and only when the GPS has a valid fix; otherwise it shows `gps()`. There are no top level `alt` or `sat` fields.
- `mux` (for example `"mux":"TSM:1(0.0)"`) and `dsmux` follow `devs` when those boards are present.
- `lat` and `lon` appear at the top level only when they are set in the configuration file.
- `sensors` uses `SHT31(serial)` or `SHT45`; wind is `WIND,WS(A2),AS5600` (`!AS5600` if the wind direction sensor was not found, `!WIND` when wind is disabled).
- `derived` lists the derived observations: `HI`, `WBT`, `WBGT W/G` (with globe temperature) or `WBGT WO/G` (without), and `MSLP`.
