param(
    [string]$Out = "renders\perf-baseline",
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [int]$Frames = 6,
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8
)
# Hash-identity baseline for renderer optimizations: several consecutive frames
# per scene so caching bugs across frames surface, not just the first frame.
$ErrorActionPreference = "Continue"
$corpus = "G:\VizPeak_Azul_RE\scenes_all\domesticSD"
$pool = "G:\viz\data"
$scenes = @(
    @("Azul\Main\7DayForecastHigh.peak", 1),
    @("Azul\Main\AirQualityForecast.peak", 1),
    @("Azul\Main\ForecastMetroMap.peak", 1),
    @("Azul\Main\LocalDoppler.peak", 1),
    @("Azul\Main\MarineForecast.peak", 3),
    @("Azul\Main\PrecipClimatology.peak", 3),
    @("Azul\Main\Sun-MoonAlmanac.peak", 2),
    @("Azul\Main\MultiAreaForecastLowHigh.peak", 1),
    @("Azul\Main\Detailed36hrTextForecast3.peak", 2),
    @("Azul\Main\36hrAnimatedForecast3.peak", 2),
    @("Azul\Back\Back.peak", 3),
    @("Enhanced\LDLLOT8\Main\HourlyForecast.peak", 1),
    @("Enhanced\LOT8\Main\7DayForecast.peak", 2),
    @("Enhanced\LOT8\Main\2AlertPageShort.peak", 2),
    @("Enhanced\LOT8\UpNext\UpNextBranded.peak", 1),
    @("PiP\Bottom\SunriseSunset.peak", 2)
)
New-Item -ItemType Directory -Force $Out | Out-Null
$lines = @()
foreach ($s in $scenes) {
    $name = ($s[0] -replace '[\\/]', '__') -replace '\.peak$', ''
    $dir = Join-Path $Out $name
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    $sw = [Diagnostics.Stopwatch]::StartNew()
    & $Exe render-sequence (Join-Path $corpus $s[0]) $pool $dir $Frames 59.94 $s[1] --video $Width $Height $Aspect 0 --samples $Samples 2>&1 | Out-Null
    $sw.Stop()
    $ms = [math]::Round($sw.Elapsed.TotalMilliseconds / $Frames)
    foreach ($f in Get-ChildItem $dir -Filter *.png | Sort-Object Name) {
        $lines += "$name/$($f.Name) $((Get-FileHash $f.FullName).Hash)"
    }
    "{0,-55} {1,6} ms/frame" -f $name, $ms
}
$lines | Set-Content (Join-Path $Out "hashes.txt") -Encoding ascii
