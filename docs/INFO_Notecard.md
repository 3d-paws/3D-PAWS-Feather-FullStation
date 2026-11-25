# Notecard Station Information (INFO)
[←Top](../README.md)<BR>

Station Information is generated, stored on the SD card and transmitted with every boot and then every 6 hours from boot.

Notecard INFO messages are handle differently from WiFi and LoRaWAN.

### Notecard INFO
INFO and Observations messages (called Notes) are sent to Notecard from the Feather device and placed in a outbound queue. Based on Notecard's configuration the queued Note(s) will be sent to Notehub, Notecard's cloud service. At Notehub a Route is used to move the Note data to an external service.

Here is example PHP code that runs on the website receiving INFO and Observation messages from Notehub's Route and appending them in a log file.
```php
<?php
//
// nclog.php - This is to log notecard observations and info
//

// Log file path
$logFile = '/usr/local/www/some.domain.com/nc/nc.log';

// Expected API key
$expectedApiKey = 'YOUR_API_KEY_1234';

// Check for the HTTP_X_API_KEY header
if (!isset($_SERVER['HTTP_X_API_KEY']) || $_SERVER['HTTP_X_API_KEY'] !== $expectedApiKey) {
    // If the API key is missing or incorrect, return a 403 Forbidden error
    http_response_code(403);
    echo "Error: Forbidden. Invalid API key.";
    exit;
}

// Check if there is POST data
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    // Get the POST data
    $postData = file_get_contents("php://input");

    // Check if data is successfully retrieved
    if ($postData) {
        // Decode the base64-encoded data
        /*
        $decodedData = base64_decode($postData, true);

        // Check if decoding was successful
        if ($decodedData === false) {
            http_response_code(400);
            echo "Error: Invalid base64 data.";
            exit;
        }
        // Add a timestamp to each entry
        $logEntry = "[" . date("Y-m-d H:i:s") . "] " . $decodedData . "\n";
        */

        $logEntry = "[" . date("Y-m-d H:i:s") . "] " . $postData . "\n";

        // Try to write the log entry to the file
        if (file_put_contents($logFile, $logEntry, FILE_APPEND | LOCK_EX) === false) {
            // If there was an error writing to the file, return a 500 error
            http_response_code(500);
            echo "Error: Unable to write to log file.";
        } else {
            // Success
            echo "Log entry saved.";
        }
    } else {
        // If there was no data in the POST request, return a 400 error
        http_response_code(400);
        echo "Error: No data received.";
    }
} else {
    // If not a POST request, return a 405 Method Not Allowed error
    http_response_code(405);
    echo "Error: Only POST requests are allowed.";
}
?>
```

The INFO logfile on the webserver host will need permission set so the webserver can write to the file. For example, notice the group bits are read-write and the group is apache. The web server runs with group apache.
```
-rw-rw-r-- 1 root apache 0 Nov 10 12:17 /usr/local/www/some.domain.com/nc/nc.log
```
#### Notecard INFO message Data
```JSON

Below is what is actually being sent by Nothub and logged. The body section is the INFO message sent to notecard.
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
    "devs": "rtc,sd,eeprom,gps(lat:40.562023,lon:-105.084567,alt:1545.600,sat:6)",
    
    "drbt": "22m",
    "elev": 0,
    "hth": 1,
    "lat": 40.045685,
    "lon": -105.081656,
    "nc": {
      "v": 4.25,
      "ps": "usb",
      "bcs": 0,
      "t": "25.88",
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
    "rtro": "0:0",
    "sensors": "BMP581,SHT45,SHT31(118DF311),MCP1,!WIND,RG1(A3),5MDIST(A4,0)",
    "t2nt": "4294067s",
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