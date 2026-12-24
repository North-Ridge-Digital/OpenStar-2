# Runs one end-to-end scenario of the real Artist UI (tools/artist-tcl/scenarios) against a unit's pool (read only) and prints the [drive] lines.
# usage: run_proof.ps1 -UnitViz <unit viz dir> -TclPrefix <prefix> -Scenario <name> [-SceneName domestic/.../Name] [-Container Msk_Text] [-Name run] [-Seconds 120] [-Verbose]
#                      [-VirtualScreen 1920x1080]
# The window is the size of the work area of the primary monitor by default (stubs.tcl, include/videlicet/window_clamp.hpp). A scenario that needs a bigger layout than the machine's
# screen (the Text editor's tabs, the Setup dialog's Virtual Set tab, the 1920x1080 render window of the viewport scenarios) asks for it explicitly with -VirtualScreen (or by setting
# ARTIST_VIRTUAL_SCREEN before the call, as run_editors.ps1 does): that window extends beyond the monitor, so such a run is made on an idle machine only.
param(
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [string]$Scenario = "open_edit",
    [string]$SceneName = "domestic/Enhanced/LDLLive/Main/SpecialMessage",
    [string]$Container = "Msk_Text",
    [string]$Name = "proof",
    [int]$Seconds = 120,
    [string]$VirtualScreen = "",
    [switch]$VerboseTraffic,
    [string]$Filter = "\[drive\]"
)
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$artistBuild = if ($env:ARTIST_BUILD) { $env:ARTIST_BUILD } else { Join-Path $repo "build" }   # this repository's build directory (videlicet-artist.exe, artist_scene_*.exe)
# the sessions send real input: only when nobody is using the machine (wait_idle.ps1; ARTIST_WAIT_MINUTES waits for it, ARTIST_SKIP_IDLE_CHECK=1 skips it)
$wait = if ($env:ARTIST_WAIT_MINUTES) { [int]$env:ARTIST_WAIT_MINUTES } else { 0 }
if (-not (& (Join-Path $PSScriptRoot "wait_idle.ps1") -WaitMinutes $wait)) { Write-Output "NOT RUN: the machine is in use"; return }
$scene_file = Join-Path $UnitViz ("data\scene\" + $SceneName.Replace("/", "\") + ".peak")
if ($env:ARTIST_SEED_FILE) { $scene_file = $env:ARTIST_SEED_FILE }   # a fixture scene in the save root instead of a pool scene
$env:ARTIST_SCENE_NAME = $SceneName
$env:ARTIST_SCENE_FILE = $scene_file
$env:ARTIST_EXPECT_EXE = Join-Path $artistBuild "artist_scene_expect.exe"
if ($VirtualScreen) { $env:ARTIST_VIRTUAL_SCREEN = $VirtualScreen }   # explicit opt in, see stubs.tcl; without it the UI keeps to the work area of the primary monitor
$env:ARTIST_DUMP_EXE = Join-Path $artistBuild "artist_scene_dump.exe"
$env:ARTIST_UNIT_CFG = Join-Path $UnitViz "VIZ.cfg"   # the unit's configuration (read only): the Setup scenarios compare the dialog's configuration values with it
# the configuration the engine runs on: the caller's ARTIST_CONFIG_DIR (e.g. the HD copy of an SD unit) when set, else the unit's; the A6b Configuration checks compare with it
$env:ARTIST_ENGINE_CFG = if ($env:ARTIST_CONFIG_DIR) { Join-Path $env:ARTIST_CONFIG_DIR "VIZ.cfg" } else { $env:ARTIST_UNIT_CFG }
$env:ARTIST_SAVE_ROOT = Join-Path $repo "renders\artist-ui\save"
$env:ARTIST_EDIT_CONTAINER = $Container
$env:ARTIST_OPEN_SCENE = "SCENE*$SceneName"
$status = & (Join-Path $PSScriptRoot "run_scene.ps1") -Repo $repo -UnitViz $UnitViz -TclPrefix $TclPrefix -Name $Name -Script (Join-Path $PSScriptRoot "drive.tcl") `
    -Scenario (Join-Path $PSScriptRoot "scenarios\$Scenario.tcl") -Scene "SCENE*$SceneName" -Seconds $Seconds -VerboseTraffic:$VerboseTraffic
$status
Get-Content (Join-Path $repo "renders\artist-ui\runs\$Name.err") | Where-Object { $_ -match $Filter } | ForEach-Object { if ($_.Length -gt 260) { $_.Substring(0, 260) } else { $_ } }
