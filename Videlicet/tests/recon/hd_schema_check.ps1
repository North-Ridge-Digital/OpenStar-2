# Render HD Azul scenes with the unit's installed DataPool schema, with the Azul-era schema
# (ref\i2\datapool) and with the overlay (installed set + the members the saved scenes need,
# tests\recon\make_dp_overlay.py), for side-by-side comparison with the engine's ScenePreview.jpg.
# Read-only on the unit and on the schema directories; writes only to $Out.
param(
    [string]$Unit = "N:\Program Files\vizrt\viz",
    [string]$Out = "G:\Videlicet\renders\azul-hd\schema-check",
    [string]$Maps = "M:\TWC\I2\Maps",
    [string]$Schema = "G:\VizPeak_Azul_RE\ref\i2\datapool",
    [string]$Overlay = "G:\Videlicet\renders\azul-hd\datapool-overlay",
    [string[]]$Scenes = @("Main\36hrAnimatedForecast2", "Main\36hrAnimatedForecast3", "Main\36hrAnimatedForecast4",
                          "SideBar_top\SideBar_top_rotate"),
    [double]$Seconds = 9
)
$exe = Join-Path (Split-Path $PSScriptRoot -Parent | Split-Path -Parent) "build\videlicet.exe"
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($s in $Scenes) {
    $name = Split-Path $s -Leaf
    $scene = "$Unit\data\scene\domestic\Azul\$s.peak"
    foreach ($v in @(@("installed", $null), @("azulera", $Schema), @("overlay", $Overlay))) {
        $extra = @()
        if ($v[1]) { $extra = @("--datapool-config", $v[1]) }
        & $exe render $scene "$Unit\data" "$Out\$name-$($v[0]).png" $Seconds --maps $Maps @extra --video 1920 1080 1.777778 0 | Select-Object -Last 1
    }
}
