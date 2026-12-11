@echo off
setlocal enabledelayedexpansion
title 3D-PAWS FullStation Firmware Installer
cd /d "%~dp0"

if not exist "bossac.exe" (
    echo ERROR: bossac.exe not found in "%~dp0"
    goto :done
)

:menu
cls
set "BIN="
set "OFFSET="
set "CPU="
set "SEL="
echo ==============================================
echo   3D-PAWS FullStation Firmware Installer
echo ==============================================
echo.
echo   Feather M0 (SAMD21)
echo     1  LoRaWAN US915        FullStation_LWUS.bin
echo     2  LoRaWAN EU868        FullStation_LWEU.bin
echo     3  WiFi                 FullStation_WIFI.bin
echo     4  Notecard             FullStation_M0NC.bin
echo.
echo   Feather M4 (SAMD51)
echo     5  Notecard             FullStation_M4NC.bin
echo.
echo     Q  Quit
echo.
set /p SEL=Select firmware [1-5, Q]:
if /i "%SEL%"=="Q" goto :done
if "%SEL%"=="1" (set "BIN=FullStation_LWUS.bin" & set "OFFSET=0x2000" & set "CPU=M0")
if "%SEL%"=="2" (set "BIN=FullStation_LWEU.bin" & set "OFFSET=0x2000" & set "CPU=M0")
if "%SEL%"=="3" (set "BIN=FullStation_WIFI.bin" & set "OFFSET=0x2000" & set "CPU=M0")
if "%SEL%"=="4" (set "BIN=FullStation_M0NC.bin" & set "OFFSET=0x2000" & set "CPU=M0")
if "%SEL%"=="5" (set "BIN=FullStation_M4NC.bin" & set "OFFSET=0x4000" & set "CPU=M4")
if not defined BIN (
    echo Invalid selection.
    pause
    goto :menu
)
if not exist "%BIN%" (
    echo ERROR: %BIN% not found in "%~dp0"
    pause
    goto :menu
)

echo.
echo Selected: %BIN%   (Feather %CPU%, offset %OFFSET%)
echo.
echo Close the Arduino Serial Monitor or any program using the board.
pause
call :getports
set "BEFORE=!PORTS!"

echo.
echo Now double-click the RESET button on the Feather.
echo The red LED by the battery connector will pulse.
pause
timeout /t 3 /nobreak >nul
call :getports
set "AFTER=!PORTS!"

rem Find the port that appeared after the double-click (bootloader port)
set "NEWPORT="
for %%p in (!AFTER!) do (
    if "!BEFORE: %%p =!"=="!BEFORE!" set "NEWPORT=%%p"
)

echo.
if "!AFTER!"==" " (
    echo No COM ports found. Check the USB cable and Device Manager.
) else (
    echo COM ports found:!AFTER!
)
if defined NEWPORT echo Bootloader port detected: !NEWPORT!
echo.
set "COM_PORT="
if defined NEWPORT (
    set /p COM_PORT=Enter COM port [!NEWPORT!]:
    if "!COM_PORT!"=="" set "COM_PORT=!NEWPORT!"
) else (
    set /p COM_PORT=Enter COM port ^(e.g. COM5^):
)
if "%COM_PORT%"=="" goto :menu

rem Warn if the port typed is not one that was found
set "CHK=!AFTER: %COM_PORT% =!"
if "!CHK!"=="!AFTER!" (
    echo WARNING: %COM_PORT% is not in the list of ports found.
    choice /m "Continue anyway"
    if errorlevel 2 goto :menu
)

echo.
echo Flashing %BIN% to %COM_PORT% ...
echo.
bossac.exe -i --port=%COM_PORT% -U --offset=%OFFSET% -w -v "%BIN%" -R
if errorlevel 1 (
    echo.
    echo *** INSTALL FAILED ***
    echo  - Double-click RESET again and retry; the port may change.
    echo  - Make sure the Serial Monitor is closed.
    echo  - Check you picked the right board type: M0 or M4.
) else (
    echo.
    echo *** INSTALL OK *** The board has been reset and is running %BIN%.
)

echo.
choice /m "Install another board"
if errorlevel 2 goto :done
goto :menu

:getports
rem Builds " COM3 COM5 " (padded with spaces for exact matching)
set "PORTS= "
for /f "tokens=3" %%a in ('reg query HKLM\HARDWARE\DEVICEMAP\SERIALCOMM 2^>nul ^| findstr /r "COM[0-9]"') do set "PORTS=!PORTS!%%a "
exit /b

:done
echo.
pause
endlocal
