param(
    [Parameter(Mandatory)][string]$Base,
    [Parameter(Mandatory)][string]$New,
    [Parameter(Mandatory)][string]$Out,
    [Parameter(Mandatory)][string]$Corpus,
    [Parameter(Mandatory)][string]$Pool,
    [Parameter(Mandatory)][string]$Scenes,   # semicolon separated, relative to $Corpus
    [string]$Order = "BNNBBNNBBNNB",           # B = base, N = new, one render each, in this order
    [string]$Maps = "",
    [int]$Width = 720, [int]$Height = 480, [string]$Aspect = "1.333333"
)
# Renders each scene repeatedly with the binaries in a chosen order, so that a difference that follows the
# binary can be told from one that follows the wall clock. Prints the PNG hash of every render in order.
$mapArgs = if ($Maps) { @("--maps", $Maps) } else { @() }
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($rel in ($Scenes -split ';')) {
    $scene = Join-Path $Corpus $rel
    $name = ($rel -replace '[\\/]', '__') -replace '\.peak$', ''
    $hashes = @()
    for ($i = 0; $i -lt $Order.Length; ++$i) {
        $exe = if ($Order[$i] -eq 'B') { $Base } else { $New }
        $png = Join-Path $Out "$name.$i.$($Order[$i]).png"
        & $exe render $scene $Pool $png 1 --video $Width $Height $Aspect 0 @mapArgs *> $null
        $hashes += "$($Order[$i]):" + $(if (Test-Path $png) { (Get-FileHash $png -Algorithm SHA1).Hash.Substring(0, 6) } else { "none" })
    }
    "{0,-48} {1}" -f $rel, ($hashes -join " ")
}
