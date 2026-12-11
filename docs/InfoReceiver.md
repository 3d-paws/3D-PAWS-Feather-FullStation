# INFO Receiver (Example PHP Logger)
[←Top](../README.md)<BR>
> **Applies to:** WiFi boards (`BOARD:M0 WiFi`) with an INFO server set (`is_fqdn`, `is_port`, `is_urlpath`, `is_apikey`), and boards with a Notecard (`BOARD:… w/NC`) with a Notehub Route to your website.

This page has example PHP code that runs on the website receiving station messages and appends them to a log file. Both scripts check the `X-API-Key` HTTP header against an expected key.

LoRaWAN stations use a different script, `relay.php`, which logs INFO messages and forwards observations to CHORDS. See [Website Message Processing](INFO_LoRa.md#website-message-processing).

## Contents
- [WiFi INFO Logger (log.php)](#wifi-info-logger-logphp)
- [Notecard INFO and Observation Logger (nclog.php)](#notecard-info-and-observation-logger-nclogphp)
- [Log File Permissions](#log-file-permissions)

## WiFi INFO Logger (log.php)
Here is example PHP code that runs on the website receiving INFO messages and appending them in a log file. Set the station's INFO server (`is_fqdn`, `is_port`, `is_urlpath`, `is_apikey`) to point at it; see [WiFi Station Information](INFO_WiFi.md#wifi-info).
```php
<?php
//
// log.php - log validated info messages to info log file
//

// Log file path
$logFile = '/usr/local/www/some.domain.com/info/info.log';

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

## Notecard INFO and Observation Logger (nclog.php)
Here is example PHP code that runs on the website receiving INFO and Observation messages from Notehub's Route and appending them in a log file. See [Notecard Station Information](INFO_Notecard.md).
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

## Log File Permissions
The log file on the webserver host will need permission set so the webserver can write to the file. For example, notice the group bits are read-write and the group is apache. The web server runs with group apache.
```
-rw-rw-r-- 1 root apache 0 Feb 10 12:17 /usr/local/www/some.domain.com/info/info.log
-rw-rw-r-- 1 root apache 0 Nov 10 12:17 /usr/local/www/some.domain.com/nc/nc.log
```

The WiFi station treats the HTTP status code the server returns as described in [HTTP Result Handling](INFO_WiFi.md#http-result-handling); for example, the `500` this script returns when it cannot write the log file causes the message to be saved to the [N2S](N2S.md) file.
