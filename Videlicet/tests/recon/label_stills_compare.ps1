param(
    [string]$Before = "build\baseline\videlicet.exe",
    [string]$After = "build\videlicet.exe",
    [string]$Out = "renders\labelmanager\stills",
    [string]$Maps = "M:/TWC/I2/Maps",
    [string]$SdPool = "G:\viz\data",
    [string]$HdPool = "N:\Program Files\vizrt\viz\data"
)
# Renders the same scenes with two builds (maps on, so the label layout runs) and compares the stills byte for byte.
$scenes = @(
    @{ name = "sd_azul_forecastmetromap"; path = "G:\viz\data\scene\domesticSD\Azul\Main\ForecastMetroMap.peak"; pool = $SdPool; w = 720; h = 480; a = "1.333333" },
    @{ name = "sd_azul_nowmetromap"; path = "G:\viz\data\scene\domesticSD\Azul\Main\NowMetroMap.peak"; pool = $SdPool; w = 720; h = 480; a = "1.333333" },
    @{ name = "sd_pip_radar"; path = "G:\viz\data\scene\domesticSD\PiP\Bottom\Radar.peak"; pool = $SdPool; w = 720; h = 480; a = "1.333333" },
    @{ name = "hd_azul_forecastmetromap"; path = "N:\Program Files\vizrt\viz\data\scene\domestic\Azul\Main\ForecastMetroMap.peak"; pool = $HdPool; w = 1920; h = 1080; a = "1.777778" },
    @{ name = "hd_azul_nowmetromap"; path = "N:\Program Files\vizrt\viz\data\scene\domestic\Azul\Main\NowMetroMap.peak"; pool = $HdPool; w = 1920; h = 1080; a = "1.777778" },
    @{ name = "hd_azul_localdoppler"; path = "N:\Program Files\vizrt\viz\data\scene\domestic\Azul\Main\LocalDoppler.peak"; pool = $HdPool; w = 1920; h = 1080; a = "1.777778" }
)
New-Item -ItemType Directory -Force (Join-Path $Out "before") | Out-Null
New-Item -ItemType Directory -Force (Join-Path $Out "after") | Out-Null
$same = 0
foreach ($s in $scenes) {
    $b = Join-Path $Out "before\$($s.name).png"
    $a = Join-Path $Out "after\$($s.name).png"
    & $Before render $s.path $s.pool $b 1 --video $s.w $s.h $s.a 0 --maps $Maps 2>&1 | Out-Null
    & $After render $s.path $s.pool $a 1 --video $s.w $s.h $s.a 0 --maps $Maps 2>&1 | Out-Null
    $hb = (Get-FileHash $b -Algorithm SHA256).Hash
    $ha = (Get-FileHash $a -Algorithm SHA256).Hash
    $identical = $hb -eq $ha
    if ($identical) { $same++ }
    "{0,-28} identical={1} sha256={2}" -f $s.name, $identical, $hb.Substring(0, 16)
}
"stills identical: $same / $($scenes.Count)"
