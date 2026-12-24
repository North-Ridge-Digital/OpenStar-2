# Original vs built renders of the A2 proof scenes (tests/scene_edit/proofs.tsv): every scene is rendered twice from the original file and twice from the file the editor
# built (same header, built payload), back to back, so that the difference original/built can be told from the run to run noise of wall-clock content.
# Inputs (unit drives) are read-only; output goes to renders\a2\proof_renders (gitignored). Needs renders\a2\proof\<label>.built.peak from scene_edit_proofs.ps1.
#   powershell -File tests\recon\scene_edit_renders.ps1 ; python -I tests\recon\scene_edit_render_report.py renders\a2\proof_renders
param(
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [string]$Out = "renders\a2\proof_renders",
    [string]$Maps = "E:\TWC\I2\Maps"
)
$ErrorActionPreference = "Continue"  # the renderer reports missing pool files on stderr (the original file shows the same warnings)
Set-Location (Join-Path $PSScriptRoot "..\..")
New-Item -ItemType Directory -Force $Out | Out-Null
$units = @{
    hd = @{ root = "L:\Program Files\vizrt\viz\data\scene"; pool = "L:\Program Files\vizrt\viz\data"; w = 1920; h = 1080; asp = "1.777778" }
    sd = @{ root = "G:\VizPeak_Azul_RE\scenes_all"; pool = "G:\viz\data"; w = 720; h = 480; asp = "1.333333" }
}
Set-Content "$Out\drawn.txt" -Value @()
foreach ($row in Get-Content "tests\scene_edit\proofs.tsv") {
    $f = $row -split "`t"
    $label = $f[0]; $u = $units[$f[1]]; $path = $f[2]
    $orig = Join-Path $u.root (($path -replace "/", "\") + ".peak")
    $built = "renders\a2\proof\$label.built.peak"
    foreach ($run in @(@("o1", $orig), @("b1", $built), @("o2", $orig), @("b2", $built))) {
        $png = Join-Path $Out "$label`_$($run[0]).png"
        $text = & $Exe render $run[1] $u.pool $png 1 --video $u.w $u.h $u.asp 0 --maps $Maps 2>&1 | Out-String
        $drawn = ($text -split "`n" | Where-Object { $_ -match '^drawn=' } | Select-Object -First 1)
        Add-Content "$Out\drawn.txt" ("{0}`t{1}`t{2}" -f $label, $run[0], "$drawn".Trim())
    }
}
