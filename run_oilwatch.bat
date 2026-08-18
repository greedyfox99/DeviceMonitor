@echo off
set "QT_BIN=C:\Qt\6.11.1\mingw_64\bin"
if not exist "%~dp0debug\OilWatchMonitor.exe" (
  echo OilWatchMonitor.exe was not built. Open DeviceMonitor.pro in Qt Creator first.
  pause
  exit /b 1
)
set "PATH=%QT_BIN%;%PATH%"
start "OilWatch" "%~dp0debug\OilWatchMonitor.exe"
