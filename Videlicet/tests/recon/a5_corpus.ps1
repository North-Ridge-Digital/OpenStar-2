# Runs the A2 corpus builder (scene_edit_corpus) over the three units of the animation phase (A5) and prints the counts and the animation residue.
#
#   powershell -File tests\recon\a5_corpus.ps1 -Out renders\a5\run1
#
# Units are identified by their scene counts (VIZ.cfg output_system is the same on both HD units): i2HD 332 scenes (L:\Program Files\vizrt\viz), i2xD 542
# (D:\Program Files (x86)\vizrt\viz), SD 198 (G:\VizPeak_Azul_RE\scenes_all with G:\viz\VIZ.cfg). All inputs are read only.
param([string]$Out = "renders\a5\run")
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
New-Item -ItemType Directory -Force $Out | Out-Null
$units = @(
    @{ label = "hd"; root = "L:\Program Files\vizrt\viz\data\scene"; cfg = "L:\Program Files\vizrt\viz\VIZ.cfg"; count = 332; scratch = "IMAGE*domestic/interstate_clean_sign" },
    @{ label = "xd"; root = "D:\Program Files (x86)\vizrt\viz\data\scene"; cfg = "D:\Program Files (x86)\vizrt\viz\VIZ.cfg"; count = 542; scratch = "IMAGE*domestic/interstate_clean_sign" },
    @{ label = "sd"; root = "G:\VizPeak_Azul_RE\scenes_all"; cfg = "G:\viz\VIZ.cfg"; count = 198; scratch = "IMAGE*domesticSD/AdSys/Holidays/Backgrounds/ArborDay_001" }
)
foreach ($u in $units) {
    $n = (Get-ChildItem -Recurse -Filter *.peak $u.root | Measure-Object).Count
    if ($n -ne $u.count) { throw "unit $($u.label): $n scenes, expected $($u.count) (wrong drive mounted?)" }
    & .\build\scene_edit_corpus.exe $u.root --cfg $u.cfg --out $Out --label $u.label --scratch-image $u.scratch | Select-Object -Last 1
    Get-Content (Join-Path $Out "$($u.label).summary.txt") | Select-Object -First 1
    python -I tests\recon\anim_residue.py (Join-Path $Out "$($u.label).csv") | Select-Object -First 1
}
