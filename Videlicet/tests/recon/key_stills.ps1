param(
    [string]$Before = (Join-Path $PSScriptRoot "..\..\build\videlicet_before.exe"),
    [string]$After = (Join-Path $PSScriptRoot "..\..\build\videlicet_after.exe"),
    [string]$Out = "renders\a2\keystills",
    [string]$Maps = "E:\TWC\I2\Maps",
    [string]$HdPool = "L:\Program Files\vizrt\viz\data",
    [string]$XdPool = "D:\Program Files (x86)\vizrt\viz\data"
)
# before/after stills of the scenes whose KEY render mode the chain fix changes (read-only inputs, output under $Out).
New-Item -ItemType Directory -Force $Out | Out-Null
$jobs = @(
    @{ unit = "i2hd"; pool = $HdPool; scene = "domesticAds\EnhancedTags\AchesPainsIndex_HD_2013" },
    @{ unit = "i2xd"; pool = $XdPool; scene = "domesticAds\EnhancedTags\AchesPainsIndex_HD_2013" },
    @{ unit = "i2xd"; pool = $XdPool; scene = "domestic\Nemo\LDL\Back\Back" },
    @{ unit = "i2xd"; pool = $XdPool; scene = "domestic\Nemo\LDL\BackSevere\Back" }
)
foreach ($j in $jobs) {
    $name = ($j.unit + "__" + ($j.scene -replace '[\\/]', '_'))
    foreach ($run in @(@("before1", $Before), @("before2", $Before), @("after1", $After), @("after2", $After))) {
        $png = Join-Path $Out "$name`_$($run[0]).png"
        $text = & $run[1] render (Join-Path $j.pool ("scene\" + $j.scene + ".peak")) $j.pool $png 1 --video 1920 1080 1.777778 0 --maps $Maps 2>&1 | Out-String
        Set-Content (Join-Path $Out "$name`_$($run[0]).txt") $text
    }
}
