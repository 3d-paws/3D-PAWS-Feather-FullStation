# LoRaWAN Station Information (INFO)
[←Top](../README.md)<BR>
> **Applies to:** LoRaWAN boards without a Notecard (`BOARD:M0 LoRaWAN`), `ENABLE_LORAWAN=1`. With a Notecard (`BOARD:M0 LoRaWAN w/NC`) see [INFO_Notecard.md](INFO_Notecard.md).

Station Information is generated, stored on the SD card and transmitted with every boot and then every 6 hours from boot.

LoRaWAN INFO messages are handled differently from WiFi and Notecard.

### LoRaWAN INFO
When using LoRaWAN option, observations and INFO messages are sent via LoRaWAN. To a LoRaWAN gateway tied to a Cloud Service provider. Then forwarded by the gateway to the Cloud Service provider. For example The Things Network (TTN). The provider receives the messages and then applies a webhook to forward the message to its logging destination.

#### TTN Web Hook
At TTN under Application->Your Application->Webhooks a webhook is defined to forward messages to a logging destination. The webhook is set with the following parameters. See [Add a Webhook to TTN](AddWebhookToTTN.md).
```
Webhook ID: lwmsg-to-website
Webhook format: JSON
Base URL: https://some.domain.com
Additional headers: x-api-key, YOUR_API_KEY_1234
Enabled event type: Uplink message, /ttn/relay.php
```
#### Website Message Processing
Here is example PHP code that runs on the website receiving LoRaWAN messages from the provider. If it is an INFO message it will log it to the INFO log file. If it is an observation it will log and forward the observation to a CHORDS site. The WiFi and Notecard loggers are in [INFO Receiver](InfoReceiver.md).
```php
# cat relay.php
<?php
  //
  // relay.php - Receive LoRaWAN messages from the provider.
  //             If it is an INFO message it will log it to the INFO log file.
  //             If it is an observation it will log and forward the observation to a CHORDS site
  //             Use file to lookup up lora_device_addr to obtain forwarding information to Chords
  //
  $top = '/usr/local/www/some.domain.com/ttn';
  $infolog = $top . '/info.log';
  $relaylog = $top . '/relay.log';
  $relaydb = $top . '/relay.db';

  // SEE API keygen at https://api-key.me/index
  if ( (!isset($_SERVER['HTTP_X_API_KEY'])) ||
       ($_SERVER['HTTP_X_API_KEY'] != 'YOUR_API_KEY_1234')) {
    exit;
  }
  if (! $entityBody = file_get_contents('php://input')) {
    exit;
  }

  $json = json_decode($entityBody);

  if (!isset($json->uplink_message->frm_payload)) {
    exit;
  }

  if (! $relay = file_get_contents($relaydb)) {
    exit;
  }

  // https://www.thethingsnetwork.org/docs/lorawan/rssi-and-snr/
  $payload          = $json->uplink_message->frm_payload;
  $rssi             = $json->uplink_message->rx_metadata[0]->rssi;
  $snr              = $json->uplink_message->rx_metadata[0]->snr;
  $gateway_eui      = $json->uplink_message->rx_metadata[0]->gateway_ids->eui;
  $lora_device_addr = $json->end_device_ids->dev_eui;
  $payload_decoded  = base64_decode($payload);

  // Is this an INFO "MT":"INFO" if so save in INFO file
  if (str_contains($payload_decoded, '"MT":"INFO"')) {
   // The payload is a JSON object. Insert it as-is (not in quotes) so the log line is valid JSON.
   $out = sprintf(
    "{\"tm\":\"%s\",\"gweui\":\"%s\",\"deveui\":\"%s\",\"rssi\":%s,\"snr\":%s,\"info\":%s}\n",
     gmdate('Y-m-d H:i:s \G\M\T', $_SERVER['REQUEST_TIME']),
     $gateway_eui,
     $lora_device_addr,
     $rssi,
     $snr,
     $payload_decoded);

    file_put_contents($infolog, $out, FILE_APPEND);
  }
  else {
    // Forward to Chords via database table lookup

    foreach(preg_split("/((\r?\n)|(\r\n?))/", $relay) as $line){
      $line = str_replace(' ', '', $line);

      list ($relay_device_id, $relay_device_url) = preg_split('/\,/', $line);
      if ($lora_device_addr == $relay_device_id) {
        if ($relay_device_url) {
          // Relay observation to Chords
          $url = sprintf("%s&%s&rssi=%s&snr=%s", $relay_device_url, $payload_decoded, $rssi, $snr);
          $result = file_get_contents($url);

          // Log the observation locally
          $out = sprintf("%s,%s,%s,%s,%s\n",
            gmdate('Y-m-d H:i:s \G\M\T', $_SERVER['REQUEST_TIME']),
            $gateway_eui,
            $relay_device_id,
            $url,
            $result);
          file_put_contents($relaylog, $out, FILE_APPEND);
        }
        else {
          $out = sprintf("%s,%s,NO PAYLOAD,%s\n",
            gmdate('Y-m-d H:i:s \G\M\T', $_SERVER['REQUEST_TIME']),
            $relay_device_id, $entityBody);
          file_put_contents($relaylog, $out, FILE_APPEND);
        }
        break;
      }
    }
  }
?>
```

Here is the format of the relay.db file that is read by the above program. The relay.db file is used to map a LoRaWAN device ID to a Chords site and instrument_id.
```
70B3D522D0FFFBCB,http://3d.some_chords_site.com/measurements/url_create?key=CHORDSAPIKEY&instrument_id=1
```

The INFO and RELAY logfiles on the webserver host will need permission set so the webserver can write to the file. For example, notice the group bits are read-write and the group is apache. The web server runs with group apache.
```
-rw-rw-r-- 1 root apache 0 Feb 10 12:17 /usr/local/www/some.domain.com/ttn/info.log
-rw-rw-r-- 1 root apache 0 Feb 10 12:17 /usr/local/www/some.domain.com/ttn/relay.log
-rw-r----- 1 root apache 0 Feb  5 14:00 /usr/local/www/some.domain.com/ttn/relay.db
```

#### LoRaWAN INFO message
The INFO message is sent as separate LoRaWAN messages, because there is a LoRa transmission message length limit. Each message is a complete JSON object that starts with `{"MT":"INFO"` and holds whole fields; a field is never split across messages.

- Message size: up to 222 bytes, or 125 bytes when the spreading factor is 8 (`lw_sf=8`) in the US915, AS923 and AU915 regions. In EU868 SF8 is also 222 bytes.
- The INFO is built in 3 groups: (1) the station fields `at` … `n2s`, (2) `LW`, `devs`, `mux`, `dsmux`, `lat`, `lon`, (3) `sensors` and `derived`. Each group is sent in as many messages as the size allows, so with 222 bytes there are usually 3 messages, and with 125 bytes there are more.
- A field too big to fit in a message on its own is not sent and is logged as `INFO->FIELD TOO BIG n`. It is still written to INFO.TXT.
- For LoRa fair use there are at least 30 seconds between LoRaWAN transmissions. Before and after each INFO message the station also waits up to 60 seconds (`INFO_LW_WAIT_BUF_CLR`) for the previous transmission and its receive windows to finish.
- If the station is joined but LoRaWAN is busy when the INFO is due, it logs `INFO:LW BUSY` and tries again in 1 minute.
- If the station is not joined, or a send fails, the INFO messages are saved to the Need to Send (N2S) file and sent later. See [Need to Send (N2S)](N2S.md).
- INFO.TXT on the SD card holds the complete INFO message as one JSON object.

Here is what the relay.php above writes to the INFO log, one line per LoRaWAN message.

Example; values are illustrative. Shown formatted; each is one line in the log.
```json
{
  "tm": "2026-12-08 17:29:33 GMT",
  "gweui": "B827EBFFFED358D4",
  "deveui": "70B3D57ED0075295",
  "rssi": -51,
  "snr": 7.5,
  "info": {
    "MT": "INFO",
    "at": "2026-12-08T17:29:48",
    "devid": "548FA41EF43EE791",
    "board": "LW",
    "ver": "FFS-261208",
    "bv": 4.27,
    "hth": 1,
    "elev": 1550,
    "rtro": "0:0",
    "obsi": "1m",
    "t2nt": "59s",
    "drbt": "22h",
    "qc": 0,
    "n2s": "NF"
  }
}
{
  "tm": "2026-12-08 17:30:08 GMT",
  "gweui": "B827EBFFFED358D4",
  "deveui": "70B3D57ED0075295",
  "rssi": -54,
  "snr": 10,
  "info": {
    "MT": "INFO",
    "LW": "EU868,OTAA,7,14",
    "devs": "rtc,sd,eeprom,gps(lat:40.042145,lon:-105.064532,alt:1545.600000,sat:6)",
    "lat": 40.042385,
    "lon": -105.041656
  }
}
{
  "tm": "2026-12-08 17:30:43 GMT",
  "gweui": "B827EBFFFED358D4",
  "deveui": "70B3D57ED0075295",
  "rssi": -54,
  "snr": 10.2,
  "info": {
    "MT": "INFO",
    "sensors": "BMP581,SHT31(118DF311),MCP1,WIND,WS(A2),AS5600,RG1(A3),5MDIST(A4,0),VBV(A5)",
    "derived": "HI,WBT,WBGT WO/G,MSLP"
  }
}
```

Field notes:
- `board` is `LW` (Feather M0 LoRaWAN), or `LWNC` when a Notecard is present (INFO then goes through the Notecard, see [INFO_Notecard.md](INFO_Notecard.md)).
- `ver` is the firmware version, `FFS-` followed by the release date (YYMMDD).
- `rtro` is the Rain Total Rollover time, hour:minute.
- `LW` is region, activation mode (`OTAA`, `ABP`, or `ERR`), spreading factor, and transmit power.
- `devs` lists the devices found: `rtc`, `sd`, `eeprom`, `mux`, `dsmux`, `oled(32)` or `oled(64)`, and `gps(...)`. GPS position is inside `gps(...)` and only when the GPS has a valid fix.
- `mux` (for example `"mux":"TSM:1(0.0)"`) and `dsmux` are in the second group when those boards are present. `lat` and `lon` are there only when set in the configuration file.
- `sensors` uses `SHT31(serial)` or `SHT45`; wind is `WIND,WS(A2),AS5600` (`!AS5600` if the wind direction sensor was not found, `!WIND` when wind is disabled).
- `derived` lists the derived observations: `HI`, `WBT`, `WBGT W/G` (with globe temperature) or `WBGT WO/G` (without), and `MSLP`.

