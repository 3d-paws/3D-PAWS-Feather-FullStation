# Station Configuration File
[←Top](../README.md)<BR>
> **Applies to:** All boards. Configure only the sections for your board and connectivity.

This document describes configuration settings for station communications,
instruments, and system operation. Configurations are stored on the SD card in a file named CONFIG.TXT.

Settings are grouped by hardware interface and function. Configure the sections
that apply to your station.

## Contents

- [Configuration File Format](#configuration-file-format)
- [How the Configuration Is Loaded](#how-the-configuration-is-loaded)
- [Feather M0 LoRaWAN Board](#feather-m0-lorawan-board)
- [Feather M0 WiFi Board](#feather-m0-wifi-board)
- [Feather M0 Board with Notecard](#feather-m0-board-with-notecard)
- [Instruments](#instruments)
- [System Configuration](#system-configuration)
- [Example CONFIG.TXT](#example-configtxt)

## Configuration File Format

The tables below document configuration key names, types, defaults, and accepted
values.

CONFIG.TXT is a plain text file with one `key=value` setting per line:

- Spaces and tabs around the key and the value are removed.
- Blank lines are ignored. Lines starting with `#` or `//` are comments.
- A UTF-8 byte order mark (BOM) at the start of the file, added by some editors, is skipped.
- A line longer than 128 characters is skipped (`SDLC:Skipping line exceeding 128 bytes`).
- An unrecognized key is reported (`CFG:Unknown key ..., ignored`) and ignored. A line with no `=` is reported as `CFG:Bad line, no key=value: ...`.
- Keys are case sensitive and must be lower case, as shown in the tables.

Defaults shown here are the initial values declared in the firmware. A dash
(`—`) means the default is empty (not set).

Settings marked as firmware-only are documented separately. They are fixed in
the firmware and cannot be set in the configuration file.

## How the Configuration Is Loaded

At boot the configuration is read from the SD card and kept in a copy on the EEPROM module
(see [EEPROM Module](EEPROM_Module.md)):

- CONFIG.TXT found and read: its settings are checked and used, and copied to the EEPROM (`EPUpdate:OK`).
- No CONFIG.TXT on the card: the configuration saved in the EEPROM is used, and a new CONFIG.TXT is written from it (`SDSaveNew:OK`). If there is no EEPROM configuration either, the defaults are used and saved to both.
- CONFIG.TXT has no recognized keys (empty, only comments or unknown keys): it is not used (`SDLC:/CONFIG.TXT NO CFG KEYS`). The EEPROM configuration is used, or the defaults if there is none. Nothing is saved.
- CONFIG.TXT could not be read (`SDLC:/CONFIG.TXT OPEN ERR` or `READ ERR`): the file is left alone and the EEPROM configuration (or the defaults) is used. Nothing is saved.
- No SD card: the EEPROM configuration is used, or the defaults if there is none.

When the firmware writes CONFIG.TXT it writes CONFIG.TMP first, then renames the old
CONFIG.TXT to CONFIG.BAK and CONFIG.TMP to CONFIG.TXT. CONFIG.BAK is kept as a backup.

The configuration saved in EEPROM can be at most 1760 bytes. A larger configuration is
not saved and is reported as `EPFS Save:CONFIG > 1760 bytes`.

To erase the configuration saved in EEPROM, put a file named CNV.TXT on the SD card and
boot. The EEPROM configuration storage is formatted, CNV.TXT is deleted, and the station
stops and blinks the LED (`CNV: Entering loop - Powerdown device`). Power cycle the station.
Remove CONFIG.TXT from the card first if you do not want it loaded again.

The settings the station is running with are printed on the serial console at boot, see
[Serial Monitor](SerialMonitor.md).

## Feather M0 LoRaWAN Board

### General Settings

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `lw_mode` | String | — | Activation mode: `OTAA` or `ABP`. |
| `lw_sf` | Integer | `7` | Spreading factor. Supported values: `7`, `8`. Any other value is reset to `7`. |
| `lw_txpwr` | Integer | `14` | Transmit power in dBm, `2`–`17`. Any other value is reset to `14`. |

### OTAA Settings

Use these settings when `lw_mode` is `OTAA`.

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `otaa_joineui` | String | — | JoinEUI, formerly called AppEUI. Enter in little-endian byte order. |
| `otaa_deveui` | String | — | Device EUI. Enter in little-endian byte order. |
| `otaa_appkey` | String | — | Application key. Enter in big-endian byte order. |

#### EUI Byte Order

The JoinEUI and DevEUI must be entered in
little-endian byte order.

Reverse the order of the byte pairs, not the individual hexadecimal digits.

Example:

```text
Original:       01 23 45 67 89 AB CD EF
Little-endian:  EF CD AB 89 67 45 23 01

Configuration value: EFCDAB8967452301
```

Do not apply this byte reversal to `otaa_appkey`; it is entered in
big-endian (most significant byte first) order.

### ABP Settings

Use these settings when `lw_mode` is `ABP`.

All ABP values must contain hexadecimal characters and match the required lengths.

| Key | Type | Default | Required Length | Description |
| --- | --- | --- | --- | --- |
| `abp_devaddr` | String | — | 8 hexadecimal characters | Device address. |
| `abp_nwkskey` | String | — | 32 hexadecimal characters / 16 bytes | Network session key. |
| `abp_appskey` | String | — | 32 hexadecimal characters / 16 bytes | Application session key. |

## Feather M0 WiFi Board

### WiFi Connection

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `wifi_ssid` | String | — | WiFi network name. |
| `wifi_pw` | String | — | WiFi network password. |
| `wifi_wepkey` | String | — | WEP key, when applicable. 10 or 26 hexadecimal characters. Uses the router's first key (Key 1). When set, WEP is used and `wifi_pw` is ignored. |

### Log Server

These settings identify the observation-data destination, such as a CHORDS server.

On a WiFi station, `wifi_ssid`, all Log Server settings, and `ts_fqdn` are required. If any
are missing, the station prints `WiFi:INVALID CFG - LOGGER MODE`, powers down the WiFi radio,
and runs as a logger: observations are still saved to the SD card, but nothing is sent over
WiFi. Fix CONFIG.TXT and reboot to return to WiFi operation.

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `ls_fqdn` | String | — | Log server fully qualified domain name. |
| `ls_port` | Integer | `80` | Log server port. |
| `ls_urlpath` | String | — | Log server URL path. |
| `ls_apikey` | String | — | Log server API key. |
| `ls_instr_id` | Integer | `0` | Instrument identifier used by the log server. |

### Info Server

The Info Server is optional; all four keys must be set for it to be used. It is checked when
WiFi starts, printing `WiFi:INFO SVR OK` or `WiFi:INFO SVR NOT SET`. When it is not set, INFO
messages are not sent over WiFi (`INFO:NO INFO SVR, NOT SENT`) but INFO.TXT is still written,
and observations still go to the Log Server.

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `is_fqdn` | String | — | Info server fully qualified domain name. |
| `is_port` | Integer | `80` | Info server port. |
| `is_urlpath` | String | — | Info server URL path. |
| `is_apikey` | String | — | Info server API key. |

### Time Server

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `ts_fqdn` | String | — | Time server fully qualified domain name. |

### HTTPS Preparation

The port selects the protocol for both the Log Server (`ls_port`) and the Info Server
(`is_port`): port `443` uses HTTPS, and any other port (`80`, `8080`, ...) uses plain HTTP.

For HTTPS connections on port `443`, upload the destination website's certificate
to the WiFi modem.

See [WiFi Board Preparation](WiFiBoardPrep.md) for instructions.

## Feather M0 Board with Notecard

### Product and Connection Mode

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `nc_debug` | Integer | 0 | Echo Notecard request/response traffic to Feather serial console. `0` disables & `1` enables |
| `nc_product` | String | — | Notehub Product UID associated with the Notecard. Example: `edu.ucar.wnicewonger:test_3dpaws`. |
| `nc_mode` | String | — | Notecard cloud connection mode. Must be `cm`, `pm` or `mm`. See the mode table below. |

If `nc_product` is not set, or `nc_mode`, `nc_method` or `nc_esim_method` has a value not
listed in this section, the station reports the problem (`NC:CFG ...`) and does not use the Notecard.

`nc_mode` accepts these values:

| Mode | Name | Description |
| --- | --- | --- |
| `pm` | Periodic | Synchronize according to the configured schedule. |
| `cm` | Continuous | Maintain a continuous cloud connection. |
| `mm` | Minimum | Synchronize when explicitly requested by the host using `hub.sync`. |

Minimum mode does not maintain an always-on cellular connection and does not
connect on a periodic schedule.

Only the abbreviations are accepted; full names such as `continuous` or `periodic` are rejected.

### Synchronization Intervals

| Key | Type | Default | Valid Values | Description |
| --- | --- | --- | --- | --- |
| `nc_outbound` | Integer | `10` | `0`–`43200` minutes | Schedule interval for sending queued outbound `.qo` Notes. |
| `nc_inbound` | Integer | `60` | `0`–`43200` minutes | Schedule interval for checking inbound commands and configuration changes. |
| `nc_dfu` | Integer | `10` | `0`–`1440` minutes | Scheduled interval for asking notecard if a Device Firmware Update is ready. |
| `nc_doa` | Integer | `10` | `0`–`1440` minutes | Schedule interval for asking notecard if a Do Action command exists. |

#### Outbound Synchronization

- `0`: Disable scheduled outbound synchronization. The host is responsible for
  requesting synchronization using `hub.sync`.
- `1`–`43200`: Schedule outbound synchronization at the specified interval,
  from 1 minute to 30 days.

Using periodic mode with `nc_outbound=0` causes the Notecard to disconnect and
reconnect to the cell/WiFi network on each observation.

#### Inbound Synchronization

- `0`: Disable scheduled inbound polling.
- `1`–`43200`: Schedule inbound polling at the specified interval, from 1 minute
  to 30 days.

With scheduled inbound polling disabled, the Notecard does not periodically check
Notehub for:

- Inbound Notes.
- Environment-variable changes.
- Configuration changes.
- Pending device or host firmware-update work.

Inbound content can still arrive when the device establishes an outbound
synchronization.

### Transport Selection

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `nc_method` | String | `c` | Communication transport selection and order. |

| Value | Transport Order |
| --- | --- |
| `c` | Cellular |
| `w` | WiFi |
| `n` | Non-terrestrial network (NTN) only; not supported by this firmware configuration |
| `cn` | Cellular, then NTN |
| `wc` | WiFi, then cellular |
| `wn` | WiFi, then NTN |
| `wcn` | WiFi, then cellular, then NTN |

NTN-only operation (`n`) is not accepted, because a template must first be
established with Notehub over cellular or WiFi.

A method that uses WiFi (`w`, `wc`, `wn` or `wcn`) requires `nc_wifi_ssid` to be set
(`NC:CFG wifi_ssid not set`).

When an NTN method (`cn`, `wn` or `wcn`) is set, the observation queue gets a
compact template at boot, and every observation is sent in compact form, whichever
transport the Notecard uses. A compact observation has these differences from the
JSON sent with `c`, `w` or `wc`:

- `ts` (Unix time) replaces the `devid` and `at` text fields. Notehub already knows the device.
- Mux sensors (`tsm*-N` and `dstN`) are left out, because their tag names depend on the channel.
- INFO messages are not yet sent with NTN methods.

### SIM Selection

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `nc_esim_apn` | String | — | External SIM access point name (APN). Example: `your.carrier.apn`. |
| `nc_esim_method` | String | `p` | SIM selection method. See the table below. |

| Value | Method | Behavior |
| --- | --- | --- |
| `p` | Primary | Use only the internal embedded Blues SIM. This is the default. |
| `s` | Secondary | Use only the external SIM, provided an external SIM is physically detected. |
| `dps` | Dual, primary then secondary | Try the internal SIM first. Switch to the external SIM after cellular registration failures. |
| `dsp` | Dual, secondary then primary | Try the external SIM first. Switch to the internal Blues SIM after cellular registration failures. |

An empty `nc_esim_method` is treated as `p`. Any method other than `p` can use the
external SIM and requires `nc_esim_apn` to be set (`NC:CFG esim_apn not set`).

### Notecard WiFi Credentials

These settings are separate from the Feather M0 WiFi board's `wifi_ssid` and
`wifi_pw` settings.

| Key | Type | Default | Description |
| --- | --- | --- | --- |
| `nc_wifi_ssid` | String | — | WiFi network name used by the Notecard. |
| `nc_wifi_pw` | String | — | WiFi network password used by the Notecard. |

### Firmware-Only Notecard Settings

The following values are fixed in the firmware. They are not configuration-file
settings and cannot be changed: if added to CONFIG.TXT they are reported as
`CFG:Unknown key ..., ignored`. They do appear in the `NV Settings:` list printed at boot.

| Firmware Variable | Type | Value | Description |
| --- | --- | --- | --- |
| `nc_qo_obs` | String | `obs.qo` | Outbound observation queue filename. |
| `nc_qo_info` | String | `info.qo` | Outbound information-message queue filename. |
| `nc_qi_doa` | String | `doaction.qi` | Inbound DoAction-message queue filename. |
| `nc_qo_port_obs` | Integer | `10` | Template port for observation messages. |
| `nc_qo_port_info` | Integer | `11` | Template port for information messages. |
| `nc_rr` | Integer | `5` | Seconds the firmware keeps retrying a request to the Notecard over I2C (`sendRequestWithRetry()`). |

Observation and information messages use separate outbound queues because each
queue has its own template.

In Notehub, these queues are associated with routes. A route, also called a
webhook, forwards the data to the ingest service.

## Instruments

| Key | Type | Default | Valid Values | Description |
| --- | --- | --- | --- | --- |
| `aqs` | Integer | `0` | `0`, `1` | Station type: `0` = full station; `1` = air-quality station. Any other value is reset to `0`. |
| `wind` | Integer | `1` | `0`, `1` | Wind instrumentation: `0` = disabled; `1` = enabled. Any other value is reset to `1`. |
| `rg1` | Integer | `1` | `0`, `1` | Rain gauge 1: `0` = disabled; `1` = enabled. Any other value is reset to `1`. |
| `op1` | String | — | `null`, `raw`, `d5m`, `d10m`, `rg2` | OP1 operating mode or attached instrument. See below. |
| `op2` | String | — | `null`, `raw`, `voltaic` | OP2 operating mode or attached instrument. See below. |
| `ds_baseline` | Integer | `0` | — | OP1 distance-sensor baseline, in millimeters from the sensor to the observation surface. |
| `qc` | Integer | `0` | `0` = Disabled, `1` = Enabled | Quality control of observations. When enabled, values outside the limits in `qc.h` are reported as the error value (for example `-999.9`). When disabled, values are reported as read. In both modes a failed sensor read (NaN) is reported as the error value. Any other value is reset to `0`. |

### Optional Port Values

| Port | Value | Meaning |
| --- | --- | --- |
| OP1 | `raw` | Raw analog reading. |
| OP1 | `d5m` | 5 meter distance sensor. |
| OP1 | `d10m` | 10 meter distance sensor. |
| OP1 | `rg2` | Second rain gauge. |
| OP2 | `raw` | Raw analog reading. |
| OP2 | `voltaic` | Voltaic battery voltage, see [Voltaic Battery Voltage](VoltaicBatteryVoltage.md). |

Values are lower case, written without quotes (for example `op1=d5m`). Any other value,
including an empty value or the word `null`, means the port is not used.

## System Configuration

| Key | Type | Default | Valid Values / Units | Description |
| --- | --- | --- | --- | --- |
| `daily_reboot` | Integer | 22 | `0`–`24` hours | Hours between reboots, counted from boot (an interval, not a time of day). `0` disables. Any other value is reset to `22`. For behavior see [Daily Reboot](DailyReboot.md). |
| `obsi` | Integer | 1 | `1`–`60` minutes | Time between observations. Any other value is reset to `1`. |
| `rtro_hour` | Integer | `0` | `0`–`23` | Hour at which the rain total rolls over. An invalid `rtro_hour` or `rtro_minute` resets both to `0`. |
| `rtro_minute` | Integer | `0` | `0`, `15`, `30`, `45` | Minute at which the rain total rolls over. |
| `elevation` | Integer | `-999` | `-440`–`8849` meters | Station elevation. Required for mean sea level pressure (MSLP). `-999` = not set. A value outside the valid range is reset to `-999`. |
| `lat_deg` | Float | `0.0` | Degrees | Station latitude. Reported in INFO when no GPS is attached. |
| `lon_deg` | Float | `0.0` | Degrees | Station longitude. Reported in INFO when no GPS is attached. |

## Example CONFIG.TXT

This example shows every key. A real station only needs the keys for its own board and
instruments. Note that this example sets `wind=0` and `elevation=0`, which differ from the
defaults (`wind=1`, `elevation=-999`); set them to match your station.
```
lw_mode=OTAA
lw_sf=7
lw_txpwr=14
otaa_joineui=0100000000000000
otaa_deveui=9552F0897674B370
otaa_appkey=A29FC7D4542BF675409D272A83C43971
abp_devaddr=260F0F01
abp_nwkskey=5F5B8DA76FF0456277B38210ED4B1AE3
abp_appskey=AF0B95941140C24ABAF089741BFF15C4
wifi_ssid=YourSSID
wifi_pw=SetPassword
wifi_wepkey=
ls_fqdn=3d.my.chords.site.com
ls_port=80
ls_urlpath=/measurements/url_create
ls_apikey=Set_Chords_api_key
ls_instr_id=53
is_fqdn=infosvr.somedomain.com
is_port=80
is_urlpath=/info/log.php
is_apikey=Set_your-x_api_key
ts_fqdn=pool.ntp.org
nc_debug=0
nc_product=edu.ucar.username:test_3dpaws
nc_mode=pm
nc_outbound=10
nc_inbound=60
nc_dfu=10
nc_doa=10
nc_method=c
nc_esim_apn=
nc_esim_method=
nc_wifi_ssid=YourSSID
nc_wifi_pw=SetPassword
aqs=0
wind=0
rg1=1
op1=d5m
op2=voltaic
ds_baseline=0
qc=0
daily_reboot=22
obsi=1
rtro_hour=0
rtro_minute=0
elevation=0
lat_deg=41.042385
lon_deg=-115.041656
```
