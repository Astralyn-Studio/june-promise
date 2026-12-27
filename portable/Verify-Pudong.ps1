# Read-only manual check for the public representative point. No precise location lookup.
$ErrorActionPreference = 'Stop'
$p = (Invoke-RestMethod -TimeoutSec 12 -Uri 'https://geocoding-api.open-meteo.com/v1/search?name=Pudong&count=10&language=zh&countryCode=CN').results | Where-Object { $_.id -eq 1798524 -and $_.admin1_id -eq 1796231 }
if (!$p -or $p.latitude -ne 31.23995 -or $p.longitude -ne 121.50094) {throw 'Pudong location changed. Check provider before comparing.'}
$w = Invoke-RestMethod -TimeoutSec 12 -Uri 'https://api.open-meteo.com/v1/forecast?latitude=31.23995&longitude=121.50094&current=temperature_2m,relative_humidity_2m,precipitation,rain,snowfall,weather_code,cloud_cover,wind_speed_10m,wind_direction_10m,wind_gusts_10m,visibility&wind_speed_unit=ms&timeformat=unixtime&timezone=Asia%2FShanghai&forecast_days=1'
$t = [DateTimeOffset]::UtcNow
$c = $w.current
$age = $t.ToUnixTimeSeconds() - $c.time
$cache = Join-Path $env:LOCALAPPDATA 'JunePromise-Pudong\grid-3123995_12150094.json'
$r = [ordered]@{
  Source='Open-Meteo model, not a station observation'
  Place=$p.name
  Requested='31.23995,121.50094'
  Grid="$($w.latitude),$($w.longitude)"
  FetchedUTC=$t.ToString('o')
  ValidUTC=[DateTimeOffset]::FromUnixTimeSeconds($c.time).ToString('o')
  AgeSeconds=$age
  Fresh=($age -ge -120 -and $age -le 2700)
  IntervalSeconds=$c.interval
  TotalMm=$c.precipitation
  SnowCm=$c.snowfall
  CloudPercent=$c.cloud_cover
  WindMS=$c.wind_speed_10m
}
if(Test-Path -LiteralPath $cache){
 $saved=Get-Content -LiteralPath $cache -Encoding UTF8
 $r.AppCacheAgeSeconds=$t.ToUnixTimeSeconds()-[long]$saved[0]
 $r.SameModelTime=(($saved[1] | ConvertFrom-Json).current.time -eq $c.time)
}
[pscustomobject]$r | Format-List
