param(
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8,
    [string[]]$Scenes = @(
        "Azul\Main\7DayForecastHigh.peak", "Azul\Main\AirQualityForecast.peak", "Azul\Main\ForecastMetroMap.peak",
        "Azul\Main\LocalDoppler.peak", "Azul\Main\MarineForecast.peak", "Azul\Main\PrecipClimatology.peak",
        "Azul\Main\Sun-MoonAlmanac.peak", "Azul\Main\MultiAreaForecastLowHigh.peak",
        "Azul\Main\Detailed36hrTextForecast3.peak", "Azul\Main\36hrAnimatedForecast3.peak", "Azul\Back\Back.peak",
        "Enhanced\LDLLOT8\Main\HourlyForecast.peak", "Enhanced\LOT8\Main\7DayForecast.peak",
        "Enhanced\LOT8\Main\2AlertPageShort.peak", "Enhanced\LOT8\UpNext\UpNextBranded.peak", "PiP\Bottom\SunriseSunset.peak")
)
# Steady-state per-frame cost: (T(long) - T(short)) / extra frames, which
# removes process startup, scene load and first-frame asset decoding.
$corpus = "G:\VizPeak_Azul_RE\scenes_all\domesticSD"
$tmp = Join-Path ([IO.Path]::GetTempPath()) "videlicet-marginal"
foreach ($scene in $Scenes) {
    $times = foreach ($frames in 6, 30) {
        if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
        $sw = [Diagnostics.Stopwatch]::StartNew()
        & $Exe render-sequence (Join-Path $corpus $scene) "G:\viz\data" $tmp $frames 59.94 1 --video $Width $Height $Aspect 0 --samples $Samples 2>&1 | Out-Null
        $sw.Elapsed.TotalMilliseconds
    }
    "{0,-45} {1,7:N1} ms/frame" -f $scene, (($times[1] - $times[0]) / 24)
}
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
