param(
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8, [int]$Frames = 30, [double]$Start = 1,
    [string[]]$Scenes = @(
        "Azul\Main\7DayForecastHigh.peak", "Azul\Main\AirQualityForecast.peak", "Azul\Main\ForecastMetroMap.peak",
        "Azul\Main\LocalDoppler.peak", "Azul\Main\MarineForecast.peak", "Azul\Main\PrecipClimatology.peak",
        "Azul\Main\Sun-MoonAlmanac.peak", "Azul\Main\MultiAreaForecastLowHigh.peak",
        "Azul\Main\Detailed36hrTextForecast3.peak", "Azul\Main\36hrAnimatedForecast3.peak", "Azul\Back\Back.peak",
        "Enhanced\LDLLOT8\Main\HourlyForecast.peak", "Enhanced\LOT8\Main\7DayForecast.peak",
        "Enhanced\LOT8\Main\2AlertPageShort.peak", "Enhanced\LOT8\UpNext\UpNextBranded.peak", "PiP\Bottom\SunriseSunset.peak")
)
# Steady-state per-frame phase costs from render-sequence's own timers
# (VIDELICET_PERF_DEBUG), excluding the first frame.
$corpus = "G:\VizPeak_Azul_RE\scenes_all\domesticSD"
$tmp = Join-Path ([IO.Path]::GetTempPath()) "videlicet-phases"
$env:VIDELICET_PERF_DEBUG = "1"
foreach ($scene in $Scenes) {
    if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
    $line = & $Exe render-sequence (Join-Path $corpus $scene) "G:\viz\data" $tmp $Frames 59.94 $Start --video $Width $Height $Aspect 0 --samples $Samples 2>&1 |
        ForEach-Object { "$_" } | Where-Object { $_ -match 'per-frame average' } | Select-Object -Last 1
    "{0,-45} {1}" -f $scene, ($line -replace '^\[perf\] per-frame average after the first: ', '')
}
Remove-Item Env:\VIDELICET_PERF_DEBUG
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
