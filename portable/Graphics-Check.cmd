@echo off
setlocal
set "exe=%~dp0JunePromise.exe"
set "dest=%LOCALAPPDATA%\JunePromise-Pudong\Checks\Graphics-%RANDOM%-%RANDOM%"
mkdir "%dest%" || exit /b 1
pushd "%dest%" || exit /b 1
echo Close JunePromise first. Testing automatic rendering, then GDI. Local output only.
for %%G in (auto gdi) do (
    mkdir %%G
    pushd %%G
    if "%%G"=="auto" (
        start "" /wait "%exe%" --offline --fullscreen --preview=20270621 --hour=17.5 --weather=1 --bench=20 --trace
    ) else (
        start "" /wait "%exe%" --offline --gdi --fullscreen --preview=20270621 --hour=17.5 --weather=1 --bench=20 --trace
    )
    if not exist metrics.csv goto failed
    popd
)
ver > system.txt
powershell.exe -NoProfile -Command "Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,CurrentHorizontalResolution,CurrentVerticalResolution | Export-Csv -NoTypeInformation -Encoding UTF8 adapter.csv"
explorer "%dest%"
popd
exit /b 0
:failed
echo Close any running copy first. Test incomplete. See %dest%
pause
exit /b 1
