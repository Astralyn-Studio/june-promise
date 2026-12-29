@echo off
setlocal
echo Local report includes Windows build, desktop window IDs, events, display and performance data.
echo No account, school settings, location, or uploads. Review before sharing.
choice /C YN /N /M "Create report in TEMP? [Y/N] "
if errorlevel 2 exit /b 0
set "base=%LOCALAPPDATA%\JunePromise-Pudong"
set "report=%TEMP%\JunePromise-Desktop-%RANDOM%-%RANDOM%.txt"
(
 echo June Promise v0.6.5-preview - local desktop diagnostics only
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
 if exist "%base%\last-performance.txt" type "%base%\last-performance.txt"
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
