param(
    [string]$Out = "renders\cache-identity",
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [int]$Frames = 40,
    [double]$Start = 20
)
# Byte identity of the cross-frame caches: long sequences deep into each scene
# (RFxSmoke continuation, reused textures, map-line meshes), rendered with and
# without VIDELICET_DISABLE_FRAME_CACHES using the same binary, single-sampled.
$corpus = "G:\VizPeak_Azul_RE\scenes_all\domesticSD"
$scenes = "Azul\Main\PrecipClimatology.peak", "Azul\Main\Sun-MoonAlmanac.peak", "Azul\Main\MarineForecast.peak",
          "Azul\Back\Back.peak", "PiP\Bottom\SunriseSunset.peak", "Azul\Main\ForecastMetroMap.peak",
          "Enhanced\LOT8\Main\2AlertPageShort.peak", "Azul\Main\7DayForecastHigh.peak"
foreach ($mode in "cached", "uncached") {
    if ($mode -eq "uncached") { $env:VIDELICET_DISABLE_FRAME_CACHES = "1" } else { Remove-Item Env:\VIDELICET_DISABLE_FRAME_CACHES -ErrorAction SilentlyContinue }
    foreach ($scene in $scenes) {
        $dir = Join-Path (Join-Path $Out $mode) (($scene -replace '[\\/]', '__') -replace '\.peak$', '')
        if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
        & $Exe render-sequence (Join-Path $corpus $scene) "G:\viz\data" $dir $Frames 59.94 $Start --video 720 480 1.333333 0 --samples 1 2>&1 | Out-Null
    }
}
Remove-Item Env:\VIDELICET_DISABLE_FRAME_CACHES -ErrorAction SilentlyContinue
python (Join-Path $PSScriptRoot "png_diff.py") (Join-Path $Out "uncached") (Join-Path $Out "cached")
