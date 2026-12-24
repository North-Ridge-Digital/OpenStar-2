# Runs the A4a editor scenarios (tools/artist-tcl/scenarios/editors_*.tcl) against a unit's pool (read only) in the real UI, one host session per scene, and prints the
# [drive] result lines. Optional, needs the Tcl host (-DVIDELICET_ARTIST_HOST=ON), build\artist_scene_dump.exe, a scratch copy of the unit's main\ and library\ in
# renders\artist-ui\viz (see docs/ARTIST_TCL_HOST.md) and the plugin catalog (generated, not committed: docs/ARTIST_SCENE_OPEN.md section 4).
# usage: run_editors.ps1 -UnitViz <unit viz dir> -TclPrefix <prefix> -Catalog <catalog.txt> [-Sessions back,special,expert,track,scene,a4b_azul] [-Only "light camera"]
# (-Only restricts the scenarios of the A4b sessions, a bring-up aid)
param(
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [Parameter(Mandatory = $true)][string]$Catalog,
    [string[]]$Sessions = @("back", "special", "expert", "track", "scene", "a4b_azul", "a5_stage", "a5b_keyframe", "a5b_update", "a5b_segments", "a6b", "plugin_fn", "plugin_fn2"),
    [string]$Only = "",
    # the scene folder of the domestic scenes: "domestic" on the i2xD unit the sessions were written for, "domesticSD" on an i2 SD unit (same scene names)
    [string]$DomesticFolder = "domestic",
    [int]$Seconds = 900
)
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$videlicet = if ($env:VIDELICET_DIR) { $env:VIDELICET_DIR } else { (Resolve-Path (Join-Path $repo "..\Videlicet")).Path }   # the engine repository (docs/SPLIT.md): its tools and test data
$env:VIDELICET_DIR = $videlicet   # the scenarios read the engine's own source for what it reconstructs (ed_plugin_function.tcl engine_button_handlers)
$videlicetBuild = if ($env:VIDELICET_BUILD) { $env:VIDELICET_BUILD } else { Join-Path $videlicet "build" }   # where viewport_fixture.exe was built (Videlicet's ctest build)
$map = @{
    back    = @{ steps = "editors_back.tcl";    scene = "domestic/Nemo/LDL/Back/Back" }
    special = @{ steps = "editors_special.tcl"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage" }
    expert  = @{ steps = "editors_expert.tcl";  scene = "domestic/AzulLDL/Main/TextForecast" }
    track   = @{ steps = "editors_track.tcl";   scene = "domestic/Enhanced/LDLLOT8/Main/1DayForecast" }
    # i2 SD unit equivalents (scene paths of the SD pool, docs/ARTIST_EDITORS.md "SD unit sessions")
    back_sd   = @{ steps = "editors_back_sd.tcl";   scene = "domesticSD/Nemo/LDL/Back/Back" }
    expert_sd = @{ steps = "editors_expert_sd.tcl"; scene = "domesticSD/AzulLDL/Back/Back" }
    track_sd  = @{ steps = "editors_track_sd.tcl";  scene = "domesticSD/Enhanced/LDLLOT8/Main/1DayForecast" }
    scene   = @{ steps = "editors_scene.tcl";   scene = "domestic/Nemo/LDL/Back/Back" }
    a4b_azul = @{ steps = "editors_a4b_azul.tcl"; scene = "domestic/Azul/Main/7DayForecastHigh"; screen = "1920x1400" }
    a5_stage = @{ steps = "editors_a5_stage.tcl"; scene = "domestic/Enhanced/LOT8/Main/LOT8Intro"; screen = "none" }   # the Stage editor: at the real work area of the monitor, no virtual screen
    hidden_tools = @{ steps = "editors_hidden_tools.tcl"; scene = "domestic/Azul/Back/Back"; screen = "none" }   # DEBUG_CONTROL, MAGIC_TOOLS (Exit button chords)
    scene_tools = @{ steps = "editors_scene_tools.tcl"; scene = "domestic/Azul/Back/Back"; screen = "none" }   # search, grid, camera selector, control channels
    polygon = @{ steps = "editors_polygon.tcl"; scene = "domestic/Azul/Main/7DayForecastHigh"; screen = "none" }   # POLYGON_EDIT and the spline editor
    clock = @{ steps = "editors_clock.tcl"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage"; screen = "none" }   # CLOCK_SETUP (Text editor Clock page), CLOCK_EDIT
    onair_edit = @{ steps = "editors_onair_edit.tcl"; scene = "domestic/Nemo/LDL/Back/Back"; screen = "none" }   # the on-air proof's edit: the LDL clock box made red, saved
    clip = @{ steps = "editors_clip.tcl"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage"; screen = "none" }   # CLIP_EDIT in the Post application without a device (never Record)
    onair = @{ steps = "editors_onair.tcl"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage"; screen = "none" }   # ON_AIR (On Air application), POST_PROD (Post application; never Record / device controls)
    georef = @{ steps = "editors_georef.tcl"; scene = "domestic/Azul/Main/7DayForecastHigh"; screen = "none" }   # GEOM_REFERENCE_EDIT (a container that references a pool geometry; Update is never pressed)
    devmgr = @{ steps = "editors_devmgr.tcl"; scene = "domestic/Azul/Back/Back"; screen = "none" }   # DEVICE_MANAGER (Device Control toggle) and its TIMECODE control; no device is played
    dyna = @{ steps = "editors_dyna.tcl"; scene = "domestic/Azul/Main/7DayForecastHigh"; screen = "none" }   # DYNA_TEXTURE_EDITOR (the pool subscene picture IMAGE*dynamic/layer1, read only; Dereference never pressed)
    a5_objects = @{ steps = "editors_a5_objects.tcl"; scene = "domestic/Enhanced/LOT8/Main/LOT8Intro"; screen = "none" }   # the Stage editor's object editor on each row kind
    a5_reverse = @{ steps = "editors_a5_reverse.tcl"; scene = "domestic/Enhanced/LOT8/Main/LOT8Intro"; screen = "1920x1080" }   # REVERSE from the timeline and director editors; the timeline bar with its R toggle needs 1920 pixels
    # A5b: the keyframe editor on the fixture scene vptest/AnimKeys (made by build\viewport_fixture.exe from tests/scene_edit/anim_keys.edit); the `seed` entry makes the fixture and lays it into the save root
    a5b_keyframe = @{ steps = "editors_a5b_keyframe.tcl"; scene = "vptest/AnimKeys"; screen = "none"; seed = "anim_keys" }
    a5b_update = @{ steps = "editors_a5b_update.tcl"; scene = "vptest/AnimKeys"; screen = "none"; seed = "anim_keys" }
    a5b_segments = @{ steps = "editors_a5b_segments.tcl"; scene = "vptest/AnimKeys"; screen = "none"; seed = "anim_keys" }
    # viewport click-pick and move-drag, then a scene switch and a click in the new scene's preview (the scene editor's viewport Interactor followed the document)
    viewport_switch = @{ steps = "editors_viewport_switch.tcl"; scene = "vptest/Boxes"; screen = "none"; seed = "viewport_boxes" }
    # A6b: the Config, Archive and Import views (a6b_all.tcl is a scenario of its own, not a step file of open_edit); ARTIST_A6B_PARTS selects "config archive import". The scene is only what the host opens at startup.
    a6b = @{ scenario = "a6b_all"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage"; screen = "none" }
    # artist-gl (docs/ARTIST_GL.md): the OpenGL drawn windows of the object editors; ARTIST_CONFIG_DIR = a scratch copy of the unit's VIZ.cfg with AutoLoadObjects 1 (renders\artist-ui\cfg-autoload)
    gl = @{ steps = "gl_editors_steps.tcl"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage"; screen = "none"; config = "renders\artist-ui\cfg-autoload"; autoload = $true }
    # plugin-gui: the generated function editors (DataText with its GUI status rules, a function added from the plugin list); needs the catalog built with the GUI rules
    plugin_fn = @{ steps = "editors_plugin_fn.tcl"; scene = "domestic/Azul/AdCrawl/AdCrawl"; screen = "none" }
    plugin_fn2 = @{ steps = "editors_plugin_fn2.tcl"; scene = "domestic/Azul/Main/36hrAnimatedForecast2"; screen = "none" }
    # plugins with a hand-written editor (RFXSMOKE_EDIT, TFXPLUSPLUS_EDIT): docs/ARTIST_PLUGIN_EDITORS.md "Hand-written editors"
    bandcurve = @{ steps = "editors_band_curve.tcl"; scene = "domestic/Azul/Back/Back"; screen = "none" }   # COLOR_BAND_EDIT / INTERPOLATION_EDIT in the TFXPlusPlus editor
    plugin_custom = @{ steps = "editors_plugin_custom.tcl"; scene = "domestic/Azul/Back/Back"; screen = "none" }
    # update_color_selector (tix4180.dll, reconstructed 2026-12-18): the colour editor of the Material editor, its photos and the screen picker
    color = @{ steps = "editors_color.tcl"; scene = "domestic/Enhanced/LDLLive/Main/SpecialMessage"; screen = "none" }
    # IntelliStar 2 HD unit (G:\i2cards\intellistar2hd, read only) equivalents of the sessions on scenes it lacks (no Nemo, no SpecialMessage): docs/ARTIST_EDITORS.md "HD unit sessions".
    # Its Enhanced/LDLLive/Back/Back has the KEY / texture / mask layout of the i2xD Nemo Back (same paths); Enhanced/LDLLive/Main/1DayForecast stands in for SpecialMessage.
    back_hd    = @{ steps = "editors_back.tcl";       scene = "domestic/Enhanced/LDLLive/Back/Back" }
    scene_hd   = @{ steps = "editors_scene.tcl";      scene = "domestic/Enhanced/LDLLive/Back/Back" }
    special_hd = @{ steps = "editors_special_hd.tcl"; scene = "domestic/Enhanced/LDLLive/Main/1DayForecast" }
    gl_hd      = @{ steps = "gl_editors_steps.tcl"; scene = "domestic/Enhanced/LDLLive/Main/1DayForecast"; screen = "none"; config = "renders\artist-ui\cfg-autoload"; autoload = $true
                    env = @{ ARTIST_GL_MATERIAL = "1/2/1"; ARTIST_GL_STATS = "{1/2/2/1/1} Noggi {1/2/1/1} Text {1/2/1} Container" } }
    color_hd   = @{ steps = "editors_color.tcl"; scene = "domestic/Enhanced/LDLLive/Main/1DayForecast"; screen = "none"; env = @{ ARTIST_COLOR_PATH = "1/2/1" } }
    a6b_hd     = @{ scenario = "a6b_all"; scene = "domestic/Enhanced/LDLLive/Main/1DayForecast"; screen = "none" }
}
$screen0 = $env:ARTIST_VIRTUAL_SCREEN
$config0 = $env:ARTIST_CONFIG_DIR   # a caller's configuration directory (e.g. a scratch copy of the unit's VIZ.cfg.HD on an SD unit) for the sessions without their own
$env:ARTIST_PLUGIN_CATALOG = $Catalog
if ($Only) { $env:ARTIST_A4B_ONLY = $Only } else { Remove-Item Env:\ARTIST_A4B_ONLY -ErrorAction SilentlyContinue }
foreach ($s in $Sessions) {
    $m = $map[$s]
    if ($m.steps) { $env:ARTIST_STEPS = $m.steps } else { Remove-Item Env:\ARTIST_STEPS -ErrorAction SilentlyContinue }
    $scenario = if ($m.scenario) { $m.scenario } else { "open_edit" }
    # the A4 sessions are laid out for a 1920x1080 screen (1920x1400 for a4b_azul): an explicit opt in of this harness, not the host's default
    if ($m.screen -eq "none") { Remove-Item Env:\ARTIST_VIRTUAL_SCREEN -ErrorAction SilentlyContinue }
    elseif ($m.screen) { $env:ARTIST_VIRTUAL_SCREEN = $m.screen } elseif ($screen0) { $env:ARTIST_VIRTUAL_SCREEN = $screen0 } else { $env:ARTIST_VIRTUAL_SCREEN = "1920x1080" }
    if ($m.seed) {   # a fixture scene (not a Vizrt file) made from tests/scene_edit/<seed>.edit, laid into the save root by run_scene.ps1
        $fixture = Join-Path $repo ("renders\a5b\" + $m.seed + ".peak")
        New-Item -ItemType Directory -Force (Split-Path $fixture) | Out-Null
        $vcache = Join-Path $videlicetBuild "CMakeCache.txt"
        if ($env:ARTIST_NO_REBUILD -ne "1" -and (Test-Path $vcache)) {   # never a stale fixture maker (ARTIST_NO_REBUILD=1 skips this)
            $vcmake = (Select-String -Path $vcache -Pattern "^CMAKE_COMMAND:\w+=(.+)$" | Select-Object -First 1).Matches[0].Groups[1].Value
            & $vcmake --build $videlicetBuild --target viewport_fixture *> (Join-Path $repo "renders\a5b\viewport_fixture.rebuild.log")
            if ($LASTEXITCODE -ne 0) { throw "viewport_fixture did not build in $videlicetBuild" }
        }
        & (Join-Path $videlicetBuild "viewport_fixture.exe") (Join-Path $videlicet "tests\scene_edit\viz_cfg_hd.txt") (Join-Path $videlicet "tests\scene_edit\hd_domesticAds_EnhancedTags_EnhancedTags.catalog.txt") (Join-Path $videlicet ("tests\scene_edit\" + $m.seed + ".edit")) $m.scene $fixture
        $env:ARTIST_SEED_FILE = $fixture; $env:ARTIST_SEED_LOCATION = $m.scene
    } else { $env:ARTIST_SEED_FILE = $null; $env:ARTIST_SEED_LOCATION = $null }
    if ($m.config -and $m.autoload) {
        # the scratch configuration of the gl session (docs/ARTIST_GL.md): the caller's configuration (else the unit's) with AutoLoadObjects 1, made again for every run
        # (a copy made for another unit or configuration must not be reused); renders\ is not committed
        $from = if ($config0) { $config0 } else { $UnitViz }
        $to = Join-Path $repo $m.config
        if (Test-Path $to) { Remove-Item -Recurse -Force $to }
        New-Item -ItemType Directory -Force $to | Out-Null
        Get-ChildItem $from -File | Where-Object { $_.Name -eq "VIZ.cfg" -or $_.Extension -eq ".dp" } | Copy-Item -Destination $to
        $cfg = Join-Path $to "VIZ.cfg"
        $text = [System.IO.File]::ReadAllText($cfg)
        if ($text -notmatch "(?m)^AutoLoadObjects\s*=") { throw "no AutoLoadObjects line in $cfg" }
        [System.IO.File]::WriteAllText($cfg, ($text -replace "(?m)^AutoLoadObjects(\s*)=(\s*)\d+", 'AutoLoadObjects$1=${2}1'), [System.Text.Encoding]::GetEncoding(28591))
        "made $to from $from (AutoLoadObjects 1)"
    }
    if ($m.config) { $env:ARTIST_CONFIG_DIR = (Join-Path $repo $m.config) } elseif ($config0) { $env:ARTIST_CONFIG_DIR = $config0 } else { Remove-Item Env:\ARTIST_CONFIG_DIR -ErrorAction SilentlyContinue }
    foreach ($k in @("ARTIST_GL_MATERIAL", "ARTIST_GL_STATS", "ARTIST_COLOR_PATH")) { Remove-Item "Env:\$k" -ErrorAction SilentlyContinue }
    if ($m.env) { foreach ($k in $m.env.Keys) { Set-Item "Env:\$k" $m.env[$k] } }
    $scene = if ($m.scene.StartsWith("domestic/")) { $DomesticFolder + $m.scene.Substring(8) } else { $m.scene }
    "=== session $s : $scene"
    & (Join-Path $PSScriptRoot "run_proof.ps1") -UnitViz $UnitViz -TclPrefix $TclPrefix -Scenario $scenario -SceneName $scene -Name "a4_$s" -Seconds $Seconds -VerboseTraffic -Filter "^\[drive\] (PASS|FAIL|OBSERVED|SUMMARY)"
}

