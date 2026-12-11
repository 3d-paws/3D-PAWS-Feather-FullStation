3D-PAWS FullStation - Windows Firmware Install

Files
  install.bat            Installer (run this)
  bossac.exe             Flash tool used by install.bat
  FullStation_LWUS.bin   Feather M0  LoRaWAN US915
  FullStation_LWEU.bin   Feather M0  LoRaWAN EU868
  FullStation_WIFI.bin   Feather M0  WiFi
  FullStation_M0NC.bin   Feather M0  Notecard
  FullStation_M4NC.bin   Feather M4  Notecard

Steps
  1. Connect the Feather by USB. Close the Arduino Serial Monitor.
  2. Double-click install.bat.
       If Windows blocks it: right-click > Properties > tick "Unblock" > OK.
       If SmartScreen appears: More info > Run anyway.
  3. Pick the firmware for your board from the menu.
       Use M0 builds only on a Feather M0, the M4 build only on a Feather M4.
  4. When asked, double-click the RESET button on the Feather.
       The red LED by the battery connector pulses (bootloader mode).
       The COM port changes in this mode; the installer detects the new port.
  5. Press Enter to accept the detected port, or type one (see Device Manager >
     Ports (COM & LPT)).
  6. Wait for the progress bar to finish and "INSTALL OK".
     The board resets and starts the new firmware.

If it fails
  Double-click RESET again and rerun; check the cable is a data cable;
  check nothing else has the COM port open.
