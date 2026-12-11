# Notecard Station Information (INFO)
[←Top](../README.md)<BR>
> **Applies to:** Boards with a Notecard (`BOARD:… w/NC`), `ENABLE_NOTECARD=1`.

Station Information is generated, stored on the SD card (INFO.TXT) and transmitted with every boot and then every 6 hours from boot. This applies to the terrestrial Notecard methods (`c`, `w`, `wc`). With an NTN method (`cn`, `wn`, `wcn`) no INFO note is sent and INFO.TXT is not updated; see [NTN (Satellite) Methods](#ntn-satellite-methods).

Notecard INFO messages are handled differently from WiFi and LoRaWAN.

### Notecard INFO
INFO and Observations messages (called Notes) are sent to Notecard from the Feather device and placed in an outbound queue. INFO Notes go to `info.qo` and observation Notes go to `obs.qo`. Based on Notecard's configuration the queued Note(s) will be sent to Notehub, Notecard's cloud service. At Notehub a Route is used to move the Note data to an external service.

### When Notes are Sent
- INFO Notes are added with `sync:true`, so the Notecard starts a sync with Notehub right away, whatever the mode (`nc_mode`) and outbound interval (`nc_outbound`).
- Observation Notes are added with `sync:true` only when `nc_mode` is `mm` (minimum mode) or `nc_outbound` is `0`. Otherwise they wait in `obs.qo` and the Notecard sends them on its `nc_outbound` schedule.
- The Notecard keeps queued Notes in its own flash while there is no network and sends them when the connection returns. The station does not use an N2S file with a Notecard.

### NTN (Satellite) Methods
The Notecard methods `cn` (cell-ntn), `wn` (wifi-ntn) and `wcn` (wifi-cell-ntn) add the Non-Terrestrial Network (satellite). NTN-only (`n`) is not supported.

At boot, before `card.transport` is set, the station puts a compact template on each outbound queue:
- `obs.qo`: compact format, port 10. The template body is built from the sensors that are enabled, so a change to wind, rain, OP1, OP2, or elevation needs a reboot (the Do Actions that change these reboot the station).
- `info.qo`: compact format, port 11, body `{"info":"1"}`.

Every Note added to a templated queue must match the template, whichever transport the Notecard is using at the time.

If either template fails, the station logs `NC:NTN OFF TEMPLATE ERR`, clears both templates, and uses the method without NTN for this boot: `cn` becomes `cell`, `wn` becomes `wifi`, and `wcn` becomes `wifi-cell`. INFO is then sent as with a terrestrial method. When the method has no NTN, the station clears any templates left on the queues (for example after changing from `wcn` to `wc`).

Blues rule: Notehub must receive a new or changed template over a non-NTN connection (cellular or WiFi) before it can decode Notes sent over satellite. The station sends a `hub.sync` at the end of Notecard setup for this. A station that can only reach satellite will not deliver Notes from a new or changed template.

With NTN enabled:
- No INFO Note is sent and INFO.TXT is not updated, at boot, every 6 hours, or for the `INFO` Do Action (which then only does a `hub.sync`).
- Before a Do Action reboot, the station syncs and waits for the queued Notes to go out. See [NoteHubDoActions.md](NoteHubDoActions.md#reboot-after-a-configuration-change).

Example PHP code for the website receiving INFO and Observation messages from Notehub's Route, and the log file permissions it needs, is in [INFO Receiver](InfoReceiver.md#notecard-info-and-observation-logger-nclogphp).

#### Notecard INFO message Data
Below is what is sent by Notehub and logged. The body section is the INFO message sent to Notecard. Notehub lists the body fields in alphabetical order; the station builds them in a different order.

Example; values are illustrative.
```JSON
{
  "event": "ed5fb241-83bd-8594-84de-16aaaa9476ea",
  "when": 1794420034,
  "file": "info.qo",
  "body": {
    "MT": "INFO",
    "at": "2026-11-11T18:00:34",
    "board": "LWNC",
    "bv": 4.27,
    "derived": "HI,WBT,WBGT WO/G,MSLP",
    "devid": "548FA41AAA3EE791",
    "devs": "rtc,sd,eeprom,gps(lat:40.562023,lon:-105.084567,alt:1545.600000,sat:6)",
    "drbt": "22h",
    "elev": 0,
    "hth": 1,
    "lat": 40.045685,
    "lon": -105.081656,
    "nc": {
      "v": 4.25,
      "ps": "usb",
      "bcs": 0,
      "t": 25.88,
      "prod": "some.domain.account:product_name",
      "mode": "pm",
      "obi": 10,
      "ibi": 10,
      "dfu": 10,
      "doa": 10,
      "meth": "w",
      "esa": "",
      "esm": "p"
    },
    "lwr": "EU868",
    "obsi": "15m",
    "qc": 0,
    "rtro": "0:0",
    "sensors": "BMP581,SHT45,SHT31(118DF311),MCP1,!WIND,RG1(A3),5MDIST(A4,0)",
    "t2nt": "59s",
    "ver": "FFS-261109"
  },
  "session": "79619099-b7cd-47a3-9a82-60fdb53b360a",
  "transport": "wifi",
  "best_id": "dev:868531111198830",
  "device": "dev:868531111198830",
  "product": "product:some.domain.account:product_name",
  "app": "app:6a24d87f-37e8-4ce7-b2f2-81f865534ebe",
  "received": 1794420049.55575,
  "req": "note.add",
  "wire_length": 391,
  "best_location_type": "triangulated",
  "best_location_when": 1794254795,
  "best_lat": 40.045998,
  "best_lon": -105.084516,
  "best_location": "Erie Colorado",
  "best_country": "US",
  "best_timezone": "America/Denver",
  "tri_when": 1794254795,
  "tri_lat": 40.041998,
  "tri_lon": -105.064516,
  "tri_location": "Erie Colorado",
  "tri_country": "US",
  "tri_timezone": "America/Denver",
  "fleets": [
    "fleet:5c401b16-f726-4637-bb6a-f995aaaae80b"
  ]
}
```
In "nc", v and ps, bcs, and t are each left out when that Notecard reading fails.

#### The `nc` fields
| Field | Meaning |
| --- | --- |
| `v` | Notecard supply voltage (`card.voltage`), volts. |
| `ps` | Notecard power state from `card.voltage`: `usb`, `high`, `normal`, `low` or `dead`. These are supply-voltage ranges, not battery charge percentages. |
| `bcs` | Battery charging state from `card.carrier`: `1` charging, `0` not charging. |
| `t` | Notecard temperature, °C. This is not the battery temperature. |
| `prod` | Notehub ProductUID (`nc_product`). |
| `mode` | Notecard connection mode (`nc_mode`): `pm` periodic, `cm` continuous, or `mm` minimum. |
| `obi` | Outbound sync interval in minutes (`nc_outbound`). |
| `ibi` | Inbound sync interval in minutes (`nc_inbound`). |
| `dfu` | Minutes between firmware update checks (`nc_dfu`); `0` = off. |
| `doa` | Minutes between Do Action checks (`nc_doa`); `0` = off. |
| `meth` | Notecard transport method (`nc_method`): `c`, `w`, `wc`, `cn`, `wn` or `wcn`. |
| `esa` | External SIM APN (`nc_esim_apn`); empty when not set. |
| `esm` | SIM method (`nc_esim_method`): `p` internal Blues SIM, `s` external SIM, `dps` internal then external, `dsp` external then internal. |

`lwr` (LoRaWAN region) is only in the message when the firmware is built with LoRaWAN support. It shows the region the firmware was built for, even on a Notecard station.
