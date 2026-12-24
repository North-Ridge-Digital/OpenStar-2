param(
    [Parameter(Mandatory)][string]$Corpus,   # original scene root (read-only)
    [Parameter(Mandatory)][string]$Saved,    # round-trip output root (renders\scene-roundtrip\<label>)
    [Parameter(Mandatory)][string]$Pool,     # unit data root (read-only)
    [Parameter(Mandatory)][string]$Scenes,   # semicolon separated, relative to $Corpus
    [Parameter(Mandatory)][string]$Out,
    [string]$Maps = "",
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [int]$Width = 720, [int]$Height = 480, [string]$Aspect = "1.333333"
)
# Renders every named scene from the original file and from the saved copy in the order orig, saved, orig, saved (so that
# warm-up and wall-clock effects hit both sides equally) and compares the PNGs. A scene is IDENTICAL when all four hashes agree;
# otherwise the pixel differences saved-vs-orig are listed next to the orig-vs-orig noise (the engine's renders of one file
# already differ run to run for animated and data-driven scenes).
Add-Type -AssemblyName System.Drawing
$mapArgs = if ($Maps) { @("--maps", $Maps) } else { @() }
New-Item -ItemType Directory -Force $Out | Out-Null
function PixelDiff($a, $b) {
    $ia = [System.Drawing.Bitmap]::FromFile((Resolve-Path $a))
    $ib = [System.Drawing.Bitmap]::FromFile((Resolve-Path $b))
    $count = 0; $max = 0
    for ($y = 0; $y -lt $ia.Height; $y++) {
        for ($x = 0; $x -lt $ia.Width; $x++) {
            $pa = $ia.GetPixel($x, $y); $pb = $ib.GetPixel($x, $y)
            $d = [Math]::Max([Math]::Abs($pa.R - $pb.R), [Math]::Max([Math]::Abs($pa.G - $pb.G), [Math]::Abs($pa.B - $pb.B)))
            if ($d -gt 0) { $count++; if ($d -gt $max) { $max = $d } }
        }
    }
    $ia.Dispose(); $ib.Dispose()
    return "$count px (max delta $max)"
}
foreach ($rel in ($Scenes -split ';')) {
    $name = ($rel -replace '[\\/]', '__') -replace '\.peak$', ''
    $orig = Join-Path $Corpus $rel
    $copy = Join-Path $Saved $rel
    $png = @{}
    $drawn = ""
    foreach ($run in @(@("orig1", $orig), @("saved1", $copy), @("orig2", $orig), @("saved2", $copy))) {
        $png[$run[0]] = Join-Path $Out "$name.$($run[0]).png"
        $text = & $Exe render $run[1] $Pool $png[$run[0]] 1 --video $Width $Height $Aspect 0 @mapArgs 2>&1 | Out-String
        if ($run[0] -eq "saved1" -and $text -match 'drawn=(\d+) skipped=(\d+)') { $drawn = "$($Matches[1])/$($Matches[2])" }
    }
    $h = @{}
    foreach ($k in $png.Keys) { $h[$k] = if (Test-Path $png[$k]) { (Get-FileHash $png[$k] -Algorithm SHA1).Hash.Substring(0, 8) } else { "none" } }
    $all = ($h.Values | Select-Object -Unique).Count -eq 1
    $verdict = if ($all) { "IDENTICAL" } else {
        "NOISE saved1-orig1 " + (PixelDiff $png.orig1 $png.saved1) + "; orig1-orig2 " + (PixelDiff $png.orig1 $png.orig2) +
        "; saved1-saved2 " + (PixelDiff $png.saved1 $png.saved2) + "; orig2-saved2 " + (PixelDiff $png.orig2 $png.saved2)
    }
    "{0,-56} drawn {1,-6} {2} {3} {4} {5} | {6}" -f $rel, $drawn, $h.orig1, $h.saved1, $h.orig2, $h.saved2, $verdict
}
