# Regenerates the committed edit-proof scripts of phase A2 (tests/scene_edit/): for every proof scene, the script generated from the scene document, the plugin catalog it
# needs and the golden hash of the payload it builds, and the measurement against the original file. Inputs (unit drives) are read-only; everything is written to
# tests\scene_edit and renders\a2\proof (gitignored).
#
#   powershell -File tests\recon\scene_edit_proofs.ps1
#
# Units (identified by VIZ.cfg output_system, never by drive letter alone): HD scenes from the i2HD unit, SD scenes from the SD reconstruction pool.
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$units = @{
    hd = @{ root = "L:\Program Files\vizrt\viz\data\scene"; cfg = "L:\Program Files\vizrt\viz\VIZ.cfg"; expect = "1080P_2997_SMPTE274"; scratch = "IMAGE*domestic/interstate_clean_sign" }
    sd = @{ root = "G:\VizPeak_Azul_RE\scenes_all"; cfg = "G:\viz\VIZ.cfg"; expect = "USER_DEFINED 720 480"; scratch = "IMAGE*domesticSD/AdSys/Holidays/Backgrounds/ArborDay_001" }
}
$scenes = @(
    @{ unit = "hd"; path = "I2TimeCodeScene"; kind = "text only (clock text, scene function plugins)" },
    @{ unit = "hd"; path = "domesticAds/NullProduct"; kind = "empty scene with scene function plugin parameters" },
    @{ unit = "hd"; path = "domesticAds/RadioTag/RadioTag"; kind = "textured picture (IMAGE SET, picture geometry, scaling)" },
    @{ unit = "hd"; path = "domesticAds/SponsorLogoTag/SponsorLogo"; kind = "textured picture whose image resolves in the pool (drawn=1)" },
    @{ unit = "hd"; path = "domesticAds/EnhancedTags/EnhancedTags"; kind = "text, inline materials, texture, director event key" },
    @{ unit = "hd"; path = "domesticAds/ChannelIdTag/ChannelIdTag"; kind = "nine containers, text, 19 function plugin parameter sets" },
    @{ unit = "sd"; path = "domesticSD/Azul/Back/Back"; kind = "animated: two directors, container animation groups, window mask float keys" }
)
New-Item -ItemType Directory -Force tests\scene_edit | Out-Null
New-Item -ItemType Directory -Force renders\a2\proof | Out-Null

# reduced VIZ.cfg: only the sections SceneConfig::from_viz_cfg reads
foreach ($u in $units.Keys) {
    $cfg = Get-Content $units[$u].cfg
    if (-not ($cfg | Select-String -SimpleMatch "output_system = $($units[$u].expect)")) { throw "unit ${u}: VIZ.cfg output_system is not $($units[$u].expect)" }
    $keep = @()
    foreach ($name in "SCENE_DEFAULTS", "RENDER_OPTIONS", "CLOCK_FORMATS") {
        $start = ($cfg | Select-String -Pattern "^SECTION $name\b" | Select-Object -First 1).LineNumber - 1
        $next = $cfg | Select-String -Pattern "^SECTION " | Where-Object { $_.LineNumber - 1 -gt $start } | Select-Object -First 1
        $end = if ($next) { $next.LineNumber - 3 } else { $cfg.Count - 1 }
        $keep += $cfg[$start..$end] | Where-Object { $_ -notmatch "^#" -and $_.Trim() -ne "" }
    }
    $keep | Set-Content -Encoding ascii "tests\scene_edit\viz_cfg_$u.txt"
}

$manifest = @()
foreach ($s in $scenes) {
    $u = $units[$s.unit]
    $file = Join-Path $u.root (($s.path -replace "/", "\") + ".peak")
    $label = "$($s.unit)_" + ($s.path -replace "/", "_")
    $out = & .\build\scene_edit_build.exe $file --cfg "tests\scene_edit\viz_cfg_$($s.unit).txt" --location $s.path --out renders\a2\proof --label $label --corpus $u.root --scratch-image $u.scratch
    $out | ForEach-Object { "  $_" }
    Copy-Item "renders\a2\proof\$label.edit" "tests\scene_edit\$label.edit"
    Copy-Item "renders\a2\proof\$label.catalog.txt" "tests\scene_edit\$label.catalog.txt"
    $origHash = (Get-FileHash -Algorithm SHA256 $file).Hash.ToLower()
    $payloadHash = ($out | Select-String "payload sha256 (\w+)" | Select-Object -First 1).Matches[0].Groups[1].Value
    $manifest += "$label`t$($s.unit)`t$($s.path)`t$origHash`t$payloadHash`t$($s.kind)"
}
$manifest | Set-Content -Encoding ascii "tests\scene_edit\proofs.tsv"
"wrote tests\scene_edit\proofs.tsv ($($manifest.Count) scenes)"
