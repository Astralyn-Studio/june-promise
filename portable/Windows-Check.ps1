# Optional interactive performance test, local output only. Run after exiting JunePromise.
param([ValidateRange(10,600)][int]$Seconds=60,[switch]$GDI)
$ErrorActionPreference = "Stop"
if (Get-Process -Name JunePromise -ErrorAction SilentlyContinue) {throw "Exit JunePromise before measuring."}
$dest = Join-Path $env:LOCALAPPDATA ("JunePromise-Windbell\Checks\" + (Get-Date -Format "yyyyMMdd-HHmmss"))
New-Item -ItemType Directory -Path $dest -Force | Out-Null
$exe = Join-Path $PSScriptRoot "JunePromise.exe"
$opts = @("--fullscreen","--bench=$Seconds")
if ($GDI) {$opts += "--gdi"}
Get-FileHash -Path $exe -Algorithm SHA256 | Select-Object Hash | Export-Csv -Path (Join-Path $dest "version.csv") -NoTypeInformation
Get-CimInstance Win32_OperatingSystem | Select-Object Caption,Version,BuildNumber | Export-Csv -Path (Join-Path $dest "windows.csv") -NoTypeInformation
Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,CurrentHorizontalResolution,CurrentVerticalResolution | Export-Csv -Path (Join-Path $dest "adapter.csv") -NoTypeInformation
$task = Start-Process -FilePath $exe -ArgumentList $opts -WorkingDirectory $dest -PassThru
while (!$task.HasExited) {
    $task.Refresh()
    if ($task.HasExited) {break}
    $gpu=$null
    try {
      $engines = @(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter "Name LIKE 'pid_$($task.Id)_%'" -ErrorAction Stop | Where-Object { $_.Name.StartsWith("pid_$($task.Id)_") })
      if ($engines.Count -gt 0) {$gpu=($engines | Measure-Object -Property UtilizationPercentage -Maximum).Maximum}
    } catch { $gpu=$null }
    if (!$task.HasExited) {
      [PSCustomObject]@{UTC=[DateTime]::UtcNow.ToString('o');CpuSeconds=$task.TotalProcessorTime.TotalSeconds;WorkingSet=$task.WorkingSet64;PrivateBytes=$task.PrivateMemorySize64;BusiestGpuEnginePercent=$gpu} | Export-Csv -Path (Join-Path $dest "samples.csv") -Append -NoTypeInformation
    }
    Start-Sleep -Seconds 2
}
if (!(Test-Path (Join-Path $dest "metrics.csv"))) {throw "Measurement incomplete. See $dest"}
Write-Output $dest
