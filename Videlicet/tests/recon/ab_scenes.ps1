param(
    [Parameter(Mandatory)][string]$Base,
    [Parameter(Mandatory)][string]$New,
    [Parameter(Mandatory)][string]$Out,
    [Parameter(Mandatory)][string]$Corpus,
    [Parameter(Mandatory)][string]$Pool,
    [Parameter(Mandatory)][string]$Scenes,   # semicolon separated, relative to $Corpus
    [string]$Maps = "",
    [int]$Width = 720, [int]$Height = 480, [string]$Aspect = "1.333333"
)
# Back-to-back renders of named scenes with two binaries (base, new, base again, new again) so that wall-clock
# differences show up as base-vs-base differences. Prints the drawn count and the PNG hash of each run.
$mapArgs = if ($Maps) { @("--maps", $Maps) } else { @() }
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($rel in ($Scenes -split ';')) {
    $scene = Join-Path $Corpus $rel
    $name = ($rel -replace '[\\/]', '__') -replace '\.peak$', ''
    $line = @()
    $runs = @(
        [pscustomobject]@{ Tag = "base1"; Exe = $Base }, [pscustomobject]@{ Tag = "new1"; Exe = $New },
        [pscustomobject]@{ Tag = "base2"; Exe = $Base }, [pscustomobject]@{ Tag = "new2"; Exe = $New })
    foreach ($run in $runs) {
        $png = Join-Path $Out "$name.$($run.Tag).png"
        $text = & $run.Exe render $scene $Pool $png 1 --video $Width $Height $Aspect 0 @mapArgs 2>&1 | Out-String
        $drawn = if ($text -match 'drawn=(\d+)') { $Matches[1] } else { "?" }
        $hash = if (Test-Path $png) { (Get-FileHash $png -Algorithm SHA1).Hash.Substring(0, 8) } else { "none" }
        $line += "$($run.Tag) drawn=$drawn $hash"
    }
    "{0,-60} {1}" -f $rel, ($line -join " | ")
}
