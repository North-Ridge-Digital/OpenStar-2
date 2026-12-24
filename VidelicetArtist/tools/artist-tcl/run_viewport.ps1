# Runs the A4c viewport scenario (scenarios/ed_viewport.tcl) in the real UI against the fixture scene vptest/Boxes. Optional, needs the Tcl host and build\viewport_fixture.exe.
# usage: run_viewport.ps1 -UnitViz <unit viz dir> -TclPrefix <prefix> [-Name a4c_viewport] [-Seconds 400]
# The screen copies and the run log go to renders\artist-ui\runs (not committed). The fixture is made from tests\scene_edit\viewport_boxes.edit and laid into the save root.
param(
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [string]$Name = "a4c_viewport",
    [int]$Seconds = 400
)
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$videlicet = if ($env:VIDELICET_DIR) { $env:VIDELICET_DIR } else { (Resolve-Path (Join-Path $repo "..\Videlicet")).Path }   # the engine repository (docs/SPLIT.md): its tools and test data
$videlicetBuild = if ($env:VIDELICET_BUILD) { $env:VIDELICET_BUILD } else { Join-Path $videlicet "build" }   # where viewport_fixture.exe was built (Videlicet's ctest build)
$fixtures = Join-Path $repo "renders\artist-ui\fixtures"
New-Item -ItemType Directory -Force $fixtures | Out-Null
$seed = Join-Path $fixtures "Boxes.peak"
& (Join-Path $videlicetBuild "viewport_fixture.exe") (Join-Path $videlicet "tests\scene_edit\viz_cfg_hd.txt") (Join-Path $videlicet "tests\scene_edit\hd_domesticAds_EnhancedTags_EnhancedTags.catalog.txt") `
    (Join-Path $videlicet "tests\scene_edit\viewport_boxes.edit") "vptest/Boxes" $seed
$env:ARTIST_SEED_FILE = $seed
$env:ARTIST_SEED_LOCATION = "vptest/Boxes"
$env:ARTIST_STEPS = "editors_viewport.tcl"
# the scenario's pixel arithmetic is written for the 1920x1080 render window of the output size: an explicit virtual screen (the window extends beyond the monitor)
& (Join-Path $PSScriptRoot "run_proof.ps1") -UnitViz $UnitViz -TclPrefix $TclPrefix -VirtualScreen "1920x1080" -Scenario open_edit -SceneName "vptest/Boxes" -Name $Name -Seconds $Seconds -VerboseTraffic -Filter "^\[drive\] (PASS|FAIL|OBSERVED|SUMMARY)|^\[drive\] (render|expected|scenario|errorInfo)"
Remove-Item Env:\ARTIST_SEED_FILE, Env:\ARTIST_SEED_LOCATION -ErrorAction SilentlyContinue
