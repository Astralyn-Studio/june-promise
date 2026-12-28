# Optional interactive performance test, local output only. Use -ObserveDesktop for an already running wallpaper.
param([ValidateRange(10,86400)][int]$Seconds=60,[switch]$GDI,[switch]$ObserveDesktop)
$ErrorActionPreference = "Stop"
$existing = @(Get-Process -Name JunePromise -ErrorAction SilentlyContinue)
if ($ObserveDesktop) {
    if ($existing.Count -ne 1 -or $GDI) {throw "Start one wallpaper instance first. Omit -GDI when observing."}
    $task = $existing[0]
} elseif ($existing.Count -or $Seconds -gt 600) {
    throw "Exit JunePromise before benchmarking. Use -ObserveDesktop for longer sessions."
}
$dest = Join-Path $env:LOCALAPPDATA ("JunePromise-Pudong\Checks\" + (Get-Date -Format "yyyyMMdd-HHmmss"))
New-Item -ItemType Directory -Path $dest -Force | Out-Null
$exe = Join-Path $PSScriptRoot "JunePromise.exe"
if ($ObserveDesktop) {$exe = $task.Path}
$opts = @("--fullscreen","--bench=$Seconds")
if ($GDI) {$opts += "--gdi"}
Get-FileHash -Path $exe -Algorithm SHA256 | Select-Object Hash | Export-Csv -Path (Join-Path $dest "version.csv") -NoTypeInformation
Get-CimInstance Win32_OperatingSystem | Select-Object Caption,Version,BuildNumber | Export-Csv -Path (Join-Path $dest "windows.csv") -NoTypeInformation
Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,CurrentHorizontalResolution,CurrentVerticalResolution | Export-Csv -Path (Join-Path $dest "adapter.csv") -NoTypeInformation
if (!$ObserveDesktop) {
    $task = Start-Process -FilePath $exe -ArgumentList $opts -WorkingDirectory $dest -PassThru
}
$watch = [Diagnostics.Stopwatch]::StartNew()
while (!$task.HasExited) {
    if ($ObserveDesktop -and $watch.Elapsed.TotalSeconds -ge $Seconds) {break}
    $task.Refresh()
    if ($task.HasExited) {break}
    $gpu=$null
    try {
      $engines = @(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter "Name LIKE 'pid_$($task.Id)_%'" -ErrorAction Stop | Where-Object { $_.Name.StartsWith("pid_$($task.Id)_") })
      if ($engines.Count -gt 0) {$gpu=($engines | Measure-Object -Property UtilizationPercentage -Maximum).Maximum}
    } catch { $gpu=$null }
    if (!$task.HasExited) {
      [PSCustomObject]@{UTC=[DateTime]::UtcNow.ToString('o');CpuSeconds=$task.TotalProcessorTime.TotalSeconds;WorkingSet=$task.WorkingSet64;PrivateBytes=$task.PrivateMemorySize64;Handles=$task.HandleCount;BusiestGpuEnginePercent=$gpu} | Export-Csv -Path (Join-Path $dest "samples.csv") -Append -NoTypeInformation
    }
    if ($ObserveDesktop) {Start-Sleep -Seconds ([Math]::Min(30, $Seconds))} else {Start-Sleep -Seconds 2}
}
if ($ObserveDesktop) {
    if ($task.HasExited -and $watch.Elapsed.TotalSeconds -lt $Seconds) {throw "Wallpaper exited early. See $dest"}
    Write-Output $dest
    return
}
if (!(Test-Path (Join-Path $dest "metrics.csv"))) {throw "Measurement incomplete. See $dest"}
Write-Output $dest
