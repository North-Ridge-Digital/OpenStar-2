param(
    [Parameter(Mandatory)][string]$ExeA,
    [Parameter(Mandatory)][string]$ExeB,
    [string]$Out = "renders\map-scene-identity",
    [Parameter(Mandatory)][string]$Maps,        # directory holding the CMR basemaps
    [int]$Frames = 6
)
# Byte identity (1 sample) of two builds on map scenes with real CMR basemaps,
# once as shipped and once with the opaque Hop-0 basemap plane hidden so the
# 3DBorder/3DRoads lines are visible. Reads G:\viz\data and the maps read-only.
$ErrorActionPreference = "Continue"
$corpus = "G:\VizPeak_Azul_RE\scenes_all\domesticSD"
$pool = "G:\viz\data"
$scenes = "Azul\Main\ForecastMetroMap.peak", "Azul\Main\LocalDoppler.peak", "Azul\Main\NowMetroMap.peak",
          "Enhanced\LOT8\Main\RegionalRadar.peak", "PiP\Bottom\Radar.peak"
$total = 0; $same = 0
foreach ($hide in $false, $true) {
    if ($hide) { $env:VIDELICET_DEBUG_HIDE_CONTAINER = "Hop-0" } else { Remove-Item Env:\VIDELICET_DEBUG_HIDE_CONTAINER -ErrorAction SilentlyContinue }
    foreach ($scene in $scenes) {
        $path = Join-Path $corpus $scene
        if (-not (Test-Path $path)) { "skip (absent): $scene"; continue }
        $hashes = @{}
        foreach ($side in @(@('A', $ExeA), @('B', $ExeB))) {
            $dir = Join-Path $Out ("{0}\{1}\{2}" -f $(if ($hide) { 'lines' } else { 'shipped' }), [IO.Path]::GetFileNameWithoutExtension($scene), $side[0])
            if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
            & $side[1] render-sequence $path $pool $dir $Frames 59.94 5 --video 720 480 1.333333 0 --samples 1 --maps $Maps 2>&1 | Out-Null
            $hashes[$side[0]] = @(Get-ChildItem $dir -Filter *.png -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object { (Get-FileHash $_.FullName).Hash })
        }
        $n = $hashes['A'].Count
        $equal = ($n -gt 0) -and (($hashes['A'] -join ',') -eq ($hashes['B'] -join ','))
        $total += $n; if ($equal) { $same += $n }
        "{0,-8} {1,-40} {2} frames  {3}" -f $(if ($hide) { 'lines' } else { 'shipped' }), $scene, $n, $(if ($equal) { 'identical' } else { 'DIFFERENT' })
    }
}
Remove-Item Env:\VIDELICET_DEBUG_HIDE_CONTAINER -ErrorAction SilentlyContinue
"identical frames: $same / $total"
