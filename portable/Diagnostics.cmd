@echo off
set "report=%TEMP%\JunePromise-Diagnostics.txt"
set "base=%LOCALAPPDATA%\JunePromise-Pudong"
(
 ver
 reg query "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion" /v DisplayVersion
 reg query "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion" /v CurrentBuild
 if exist "%base%\desktop.log" type "%base%\desktop.log"
 if exist "%base%\metrics.csv" type "%base%\metrics.csv"
) > "%report%"
notepad "%report%"
