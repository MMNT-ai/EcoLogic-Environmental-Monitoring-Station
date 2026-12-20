@echo off
setlocal
cd /d "%~dp0"
set PORT=8080

where python >nul 2>&1
if %errorlevel%==0 (
    set "PYTHON_CMD=python"
) else (
    where py >nul 2>&1
    if %errorlevel%==0 (
        set "PYTHON_CMD=py -3"
    ) else (
        echo [ERROR] Python 3 was not found on this computer.
        echo Please install Python 3 from https://www.python.org/downloads/
        echo Remember to check "Add Python to PATH" during installation.
        pause
        exit /b 1
    )
)

netstat -ano | findstr /R ":8080[ ].*LISTENING" >nul 2>&1
if %errorlevel%==0 set PORT=8081

for /f "delims=" %%i in ('%PYTHON_CMD% -c "import socket; s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM); s.connect(('10.255.255.255',1)); print(s.getsockname()[0]); s.close()" 2^>nul') do set "LAN_IP=%%i"

echo ========================================================
echo   ESP32 Solar Tracker Dashboard - Local Web Server
echo ========================================================
echo   Serving folder: %~dp0
echo   PC Browser URL: http://localhost:%PORT%
if defined LAN_IP (
    echo   Phone Wi-Fi URL: http://%LAN_IP%:%PORT%
)
echo.
echo   Note: You can also open http://^<ESP32_IP^> directly on
echo   your phone without needing this laptop server running!
echo.
echo   Keep this window open while using this PC server.
echo   Press Ctrl+C or close this window to stop the server.
echo ========================================================

start "" /min cmd /c "timeout /t 2 /nobreak >nul & start http://localhost:%PORT%"
%PYTHON_CMD% -m http.server %PORT% --bind 0.0.0.0
if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Could not start the local web server on port %PORT%.
    pause
)
