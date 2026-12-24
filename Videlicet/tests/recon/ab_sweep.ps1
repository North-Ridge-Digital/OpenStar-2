param(
    [Parameter(Mandatory)][string]$Corpus,
    [Parameter(Mandatory)][string]$Pool,
    [Parameter(Mandatory)][string]$Out,        # creates <Out>\base and <Out>\new (corpus_sweep.ps1 layout: summary.csv, warnings.csv, PNGs)
    [Parameter(Mandatory)][string]$BaseExe,
    [Parameter(Mandatory)][string]$NewExe,
    [double]$Seconds = 1,
    [string]$Maps = "",
    [int]$Width = 720,
    [int]$Height = 480,
    [string]$Aspect = "1.333333",
    [int]$Workers = 3,
    [string[]]$Only = @()                       # optional: relative scene paths (with .peak) to restrict to
)
# Engine fidelity A/B sweep: for every scene the base binary and the new binary render back to back (so clock noise is shared), in $Jobs parallel workers.
$ErrorActionPreference = "Continue"
New-Item -ItemType Directory -Force (Join-Path $Out "base"), (Join-Path $Out "new") | Out-Null
$scenes = Get-ChildItem $Corpus -Filter *.peak -Recurse | ForEach-Object { $_.FullName.Substring($Corpus.Length + 1) }
if ($Only.Count) { $scenes = $scenes | Where-Object { $Only -contains $_ } }
$scenes = @($scenes)
$chunks = @(for ($i = 0; $i -lt $Workers; $i++) { , @(for ($k = $i; $k -lt $scenes.Count; $k += $Workers) { $scenes[$k] }) })
$work = {
    param($list, $Corpus, $Pool, $Out, $BaseExe, $NewExe, $Seconds, $Maps, $Width, $Height, $Aspect)
    $mapArgs = if ($Maps) { @("--maps", $Maps) } else { @() }
    $rows = @(); $warnings = @()
    foreach ($rel in $list) {
        foreach ($side in @(@("base", $BaseExe), @("new", $NewExe))) {
            $png = Join-Path (Join-Path $Out $side[0]) (($rel -replace '[\\/]', '__') -replace '\.peak$', '.png')
            $lines = & $side[1] render (Join-Path $Corpus $rel) $Pool $png $Seconds --video $Width $Height $Aspect 0 @mapArgs 2>&1 | ForEach-Object { "$_" }
            $code = $LASTEXITCODE
            $drawn = ""; $skipped = ""
            $summary = $lines | Where-Object { $_ -match '^drawn=(\d+) skipped=(\d+)' } | Select-Object -First 1
            if ($summary -match '^drawn=(\d+) skipped=(\d+)') { $drawn = $Matches[1]; $skipped = $Matches[2] }
            $fatal = if ($code -ne 0) { ($lines | Select-Object -Last 1) } else { "" }
            $hash = if (Test-Path $png) { (Get-FileHash $png -Algorithm SHA256).Hash } else { "" }
            $rows += [pscustomobject]@{ side = $side[0]; scene = $rel; exit = $code; drawn = $drawn; skipped = $skipped; fatal = $fatal; sha256 = $hash }
            foreach ($l in $lines) { if ($l -notmatch '^drawn=') { $warnings += [pscustomobject]@{ side = $side[0]; scene = $rel; line = $l } } }
        }
    }
    [pscustomobject]@{ rows = $rows; warnings = $warnings }
}
$handles = foreach ($c in $chunks) { Start-Job -ScriptBlock $work -ArgumentList $c, $Corpus, $Pool, $Out, $BaseExe, $NewExe, $Seconds, $Maps, $Width, $Height, $Aspect }
$results = $handles | Wait-Job | Receive-Job
$handles | Remove-Job
$rows = $results | ForEach-Object { $_.rows } | Sort-Object scene, side
$warnings = $results | ForEach-Object { $_.warnings }
foreach ($side in "base", "new") {
    $rows | Where-Object { $_.side -eq $side } | Select-Object scene, exit, drawn, skipped, fatal | Export-Csv (Join-Path (Join-Path $Out $side) "summary.csv") -NoTypeInformation -Encoding ascii
    $warnings | Where-Object { $_.side -eq $side } | Select-Object scene, line | Export-Csv (Join-Path (Join-Path $Out $side) "warnings.csv") -NoTypeInformation -Encoding ascii
}
$rows | Export-Csv (Join-Path $Out "hashes.csv") -NoTypeInformation -Encoding ascii
$byScene = $rows | Group-Object scene
$diff = $byScene | Where-Object { ($_.Group | Select-Object -ExpandProperty sha256 -Unique).Count -gt 1 }
"scenes: $($byScene.Count); base exit!=0: $(@($rows | Where-Object { $_.side -eq 'base' -and $_.exit -ne 0 }).Count); new exit!=0: $(@($rows | Where-Object { $_.side -eq 'new' -and $_.exit -ne 0 }).Count); differing PNG (byte): $(@($diff).Count)"
$diff | ForEach-Object { $_.Name } | Set-Content (Join-Path $Out "differing.txt")
