@echo off
setlocal
set "base=%LOCALAPPDATA%\JunePromise-Pudong"
set "report=%TEMP%\JunePromise-Desktop-%RANDOM%-%RANDOM%.txt"
(
 echo June Promise v0.6.3.2-hotfix - local desktop diagnostics only
 ver
 reg query "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion" /v DisplayVersion
 reg query "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion" /v CurrentBuild
 reg query "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion" /v UBR
 echo ---- desktop events, Unix timestamp, stage, code, Win32 result ----
 if exist "%base%\desktop-531.log" (
   type "%base%\desktop-531.log"
 ) else (
   echo No events. Try Wallpaper.cmd first, then run this diagnostic again.
 )
 echo ---- latest optional performance sample ----
 if exist "%base%\metrics.csv" type "%base%\metrics.csv"
) > "%report%"
if not exist "%report%" (
 echo Cannot write report. Check TEMP permissions.
 pause
 exit /b 1
)
echo %report%
start "" notepad.exe "%report%"
