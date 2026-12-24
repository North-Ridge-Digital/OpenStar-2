param(
    [Parameter(Mandatory)][string]$Base,
    [Parameter(Mandatory)][string]$New,
    [Parameter(Mandatory)][string]$Out,
    [string]$Maps = ""
)
# A/B stills: renders a fixed list of scenes with two videlicet binaries (and the base twice, for clock noise) and
# compares the PNG hashes. Pools are read-only inputs; outputs go under $Out only.
$ErrorActionPreference = "Continue"
$sd = @{ Pool = "G:\viz\data"; Corpus = "G:\viz\data\scene"; W = 720; H = 480; A = "1.333333"; Scenes = @(
    "domesticSD\Azul\Main\7DayForecastHigh.peak", "domesticSD\Azul\Main\NowMetroMap.peak", "domesticSD\Azul\Main\RadSat.peak",
    "domesticSD\BulletinCrawl\BulletinCrawl.peak", "domesticSD\PiP\LAS_Crawl\LAS_crawl.peak") }
$hd = @{ Pool = "L:\Program Files\vizrt\viz\data"; Corpus = "L:\Program Files\vizrt\viz\data\scene"; W = 1920; H = 1080; A = "1.777778"; Scenes = @(
    "domestic\Azul\Main\VideoFrame16x9.peak", "domestic\Azul\Main\VideoFrame4x3.peak", "domestic\Azul\Main\NowMetroMap.peak",
    "domestic\Azul\Main\7DayForecastHigh.peak") }
$mapArgs = if ($Maps) { @("--maps", $Maps) } else { @() }
New-Item -ItemType Directory -Force $Out | Out-Null
$rows = @()
foreach ($set in @($sd, $hd)) {
    foreach ($rel in $set.Scenes) {
        $scene = Join-Path $set.Corpus $rel
        if (-not (Test-Path $scene)) { Write-Output "missing $scene"; continue }
        $name = ($rel -replace '[\\/]', '__') -replace '\.peak$', ''
        $hashes = @{}
        foreach ($run in @(@("base", $Base), @("base2", $Base), @("new", $New))) {
            $png = Join-Path $Out "$name.$($run[0]).png"
            & $run[1] render $scene $set.Pool $png 1 --video $set.W $set.H $set.A 0 @mapArgs *> $null
            $hashes[$run[0]] = if (Test-Path $png) { (Get-FileHash $png -Algorithm SHA1).Hash.Substring(0, 12) } else { "none" }
        }
        $rows += [pscustomobject]@{ scene = $rel; base = $hashes.base; base2 = $hashes.base2; new = $hashes.new
            new_equals_base = ($hashes.new -eq $hashes.base); base_equals_base2 = ($hashes.base -eq $hashes.base2) }
    }
}
$rows | Format-Table -AutoSize | Out-String -Width 250
$rows | Export-Csv (Join-Path $Out "ab.csv") -NoTypeInformation
