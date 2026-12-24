param(
    [Parameter(Mandatory)][string]$Unit,      # sd | hd
    [Parameter(Mandatory)][string]$Names,     # text file: one sweep png name per line (e.g. domesticSD__Azul__Back__Back.png)
    [string]$Before = (Join-Path $PSScriptRoot "..\..\build\videlicet_before.exe"),
    [string]$After = (Join-Path $PSScriptRoot "..\..\build\videlicet_after.exe"),
    [string]$Out = "renders\a2\noise",
    [string]$Maps = "E:\TWC\I2\Maps",
    [string]$SdCorpus = "G:\VizPeak_Azul_RE\scenes_all",
    [string]$SdPool = "G:\viz\data",
    [string]$HdPool = "L:\Program Files\vizrt\viz\data"
)
# For every named scene: render twice with the old binary and twice with the new one (back to back, same minute), so that a difference
# between old and new can be told from the run to run noise of wall-clock content. Inputs are read-only, output under $Out.
New-Item -ItemType Directory -Force "$Out\$Unit" | Out-Null
if ($Unit -eq "sd") { $corpus = $SdCorpus; $pool = $SdPool; $w = 720; $h = 480; $asp = "1.333333" }
else { $pool = $HdPool; $corpus = "$HdPool\scene"; $w = 1920; $h = 1080; $asp = "1.777778" }
foreach ($name in Get-Content $Names) {
    $rel = ($name -replace '\.png$', '') -replace '__', '\'
    $scene = Join-Path $corpus ($rel + ".peak")
    $stem = $name -replace '\.png$', ''
    foreach ($run in @(@("b1", $Before), @("a1", $After), @("b2", $Before), @("a2", $After))) {
        $png = Join-Path "$Out\$Unit" "$stem`_$($run[0]).png"
        $text = & $run[1] render $scene $pool $png 1 --video $w $h $asp 0 --maps $Maps 2>&1 | Out-String
        $drawn = ($text -split "`n" | Where-Object { $_ -match '^drawn=' } | Select-Object -First 1)
        Add-Content "$Out\$Unit\drawn.txt" ("{0}`t{1}`t{2}" -f $stem, $run[0], $drawn.Trim())
    }
}
