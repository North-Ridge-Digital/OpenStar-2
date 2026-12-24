# Starts a fresh REPL host on a scene, runs the scenario procs given as Tcl text (after sourcing editors_lib.tcl and the named ed_*.tcl files), prints the pass / fail line and
# the failing checks, and stops the host. Bring-up aid; the finished scenarios run through run_proof.ps1 (editors_*.tcl).
# usage: repl_run.ps1 -SceneName <domestic/.../Name> -Files ed_text,ed_key -Call 'scenario_text "1/1/1/2"' [-Keep]
param(
    [Parameter(Mandatory = $true)][string]$SceneName,
    [Parameter(Mandatory = $true)][string[]]$Files,
    [Parameter(Mandatory = $true)][string]$Call,
    [string]$UnitViz = "D:\Program Files (x86)\vizrt\viz",
    [string]$TclPrefix = "G:\Videlicet\.claude\worktrees\agent-aeef7c75294249c31\renders\third_party\prefix",
    [string]$Catalog = "",
    [switch]$Keep,
    [int]$TimeoutSeconds = 600
)
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$artistBuild = if ($env:ARTIST_BUILD) { $env:ARTIST_BUILD } else { Join-Path $repo "build" }   # this repository's build directory (videlicet-artist.exe, artist_scene_*.exe)
if (-not $Catalog) { $Catalog = Join-Path $repo "renders\a4a\catalog.txt" }
& (Join-Path $PSScriptRoot "repl_start.ps1") -UnitViz $UnitViz -TclPrefix $TclPrefix -SceneName $SceneName -Catalog $Catalog | Out-Null
$dir = (Join-Path $repo "renders\artist-ui\repl")
$scen = (Join-Path $repo "tools\artist-tcl\scenarios").Replace("\", "/")
$src = "set d `"$scen`"`nset env(ARTIST_DUMP_EXE) `"$((Join-Path $artistBuild 'artist_scene_dump.exe').Replace('\','/'))`"`nsource `$d/editors_lib.tcl`n"
foreach ($f in $Files) { $src += "source `$d/$f.tcl`n" }
$src += "set ::drv_pass 0; set ::drv_fail 0`n$Call`nreturn `"pass=`$::drv_pass fail=`$::drv_fail scene=[`$::objects(SCENE_EDIT) get_object]`"`n"
& (Join-Path $PSScriptRoot "repl.ps1") -Dir $dir -Script $src -TimeoutSeconds $TimeoutSeconds
$log = Join-Path $repo "renders\artist-ui\runs\repl.err"
Select-String -Path $log -Pattern "^\[drive\] (FAIL|OBSERVED)|differences against" | ForEach-Object { $_.Line.Substring(0, [Math]::Min(500, $_.Line.Length)) }
if (-not $Keep) { & (Join-Path $PSScriptRoot "repl.ps1") -Dir $dir -Quit; Start-Sleep -Seconds 6 }
