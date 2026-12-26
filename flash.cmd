@echo off
setlocal
pushd "%~dp0"
if not exist ".venv\Scripts\pio.exe" (
    echo PlatformIO missing. See README.md
    pause
    exit /b 1
)
".venv\Scripts\python.exe" tools\bench.py
set result=%errorlevel%
popd
pause
exit /b %result%
