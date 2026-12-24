param(
    [string]$Out = "renders\map-lines-identity",
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe")
)
# Map-line culling/display-list identity with the lines actually visible:
# hide the opaque Hop-0 basemap plane (diagnostic switch) and compare
# cached vs uncached renders of the map scenes.
$corpus = "G:\VizPeak_Azul_RE\scenes_all\domesticSD"
$scenes = "Azul\Main\ForecastMetroMap.peak", "Azul\Main\LocalDoppler.peak", "Azul\Main\NowMetroMap.peak"
$env:VIDELICET_DEBUG_HIDE_CONTAINER = "Hop-0"
foreach ($mode in "cached", "uncached") {
    if ($mode -eq "uncached") { $env:VIDELICET_DISABLE_FRAME_CACHES = "1" } else { Remove-Item Env:\VIDELICET_DISABLE_FRAME_CACHES -ErrorAction SilentlyContinue }
    foreach ($scene in $scenes) {
        $name = [IO.Path]::GetFileNameWithoutExtension($scene)
        $dir = Join-Path (Join-Path $Out $mode) $name
        if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
        & $Exe render-sequence (Join-Path $corpus $scene) "G:\viz\data" $dir 10 59.94 5 --video 720 480 1.333333 0 --samples 1 2>&1 | Out-Null
    }
}
Remove-Item Env:\VIDELICET_DISABLE_FRAME_CACHES, Env:\VIDELICET_DEBUG_HIDE_CONTAINER -ErrorAction SilentlyContinue
python (Join-Path $PSScriptRoot "png_diff.py") (Join-Path $Out "uncached") (Join-Path $Out "cached")
