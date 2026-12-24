param(
    [string]$Corpus = "G:\VizPeak_Azul_RE\scenes_all",
    [string]$Pool = "G:\viz\data",
    [string]$Out = "renders\corpus-sweep",
    [double]$Seconds = 1,
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [string]$Maps = "",
    [string]$KeyOutput = "",
    [int]$Width = 720,
    [int]$Height = 480,
    [string]$Aspect = "1.333333"
)
$ErrorActionPreference = "Continue"
$exe = $Exe
$mapArgs = if ($Maps) { @("--maps", $Maps) } else { @() }
if ($KeyOutput) { $mapArgs += @("--key-output", $KeyOutput) }
New-Item -ItemType Directory -Force $Out | Out-Null
$rows = @()
$warnings = @()
foreach ($scene in Get-ChildItem $Corpus -Filter *.peak -Recurse) {
    $rel = $scene.FullName.Substring($Corpus.Length + 1)
    $png = Join-Path $Out (($rel -replace '[\\/]', '__') -replace '\.peak$', '.png')
    $lines = & $exe render $scene.FullName $Pool $png $Seconds --video $Width $Height $Aspect 0 @mapArgs 2>&1 | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    $summary = $lines | Where-Object { $_ -match '^drawn=(\d+) skipped=(\d+)' } | Select-Object -First 1
    $drawn = ""; $skipped = ""
    if ($summary -match '^drawn=(\d+) skipped=(\d+)') { $drawn = $Matches[1]; $skipped = $Matches[2] }
    $fatal = if ($code -ne 0) { ($lines | Select-Object -Last 1) } else { "" }
    $rows += [pscustomobject]@{ scene = $rel; exit = $code; drawn = $drawn; skipped = $skipped; fatal = $fatal }
    foreach ($l in $lines) {
        if ($l -notmatch '^drawn=') { $warnings += [pscustomobject]@{ scene = $rel; line = $l } }
    }
}
$rows | Export-Csv (Join-Path $Out "summary.csv") -NoTypeInformation -Encoding ascii
$warnings | Export-Csv (Join-Path $Out "warnings.csv") -NoTypeInformation -Encoding ascii
