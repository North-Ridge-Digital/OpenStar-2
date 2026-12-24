param(
    [string]$Before = (Join-Path $PSScriptRoot "..\..\build\videlicet_before.exe"),
    [string]$After = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [string]$Out = "renders\a2\sweeps",
    [string]$Maps = "E:\TWC\I2\Maps",
    [string]$SdCorpus = "G:\VizPeak_Azul_RE\scenes_all",
    [string]$SdPool = "G:\viz\data",
    [string]$HdPool = "L:\Program Files\vizrt\viz\data"
)
# Before/after corpus sweeps of a loader change (all inputs read-only, everything written under $Out).
$sweep = Join-Path $PSScriptRoot "corpus_sweep.ps1"
& $sweep -Corpus $SdCorpus -Pool $SdPool -Out "$Out\sd-before" -Exe $Before -Maps $Maps
& $sweep -Corpus $SdCorpus -Pool $SdPool -Out "$Out\sd-after" -Exe $After -Maps $Maps
& $sweep -Corpus "$HdPool\scene" -Pool $HdPool -Out "$Out\hd-before" -Exe $Before -Maps $Maps -Width 1920 -Height 1080 -Aspect 1.777778
& $sweep -Corpus "$HdPool\scene" -Pool $HdPool -Out "$Out\hd-after" -Exe $After -Maps $Maps -Width 1920 -Height 1080 -Aspect 1.777778
"done" | Set-Content "$Out\done.txt"
