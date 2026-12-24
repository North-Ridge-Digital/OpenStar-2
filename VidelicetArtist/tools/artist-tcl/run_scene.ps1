# Runs videlicet-artist against a scratch copy of a unit's main\ and library\, runs a Tcl driver script after startup.itk, takes screenshots and collects the logs.
# usage: run_scene.ps1 -Repo <worktree> -UnitViz <unit viz dir (read only)> -TclPrefix <prefix> -Name <run> -Script <tcl driver> [-Scene SCENE*x] [-Scenario <scenario .tcl>] [-Seconds 60] [-ShotAt 30,50]
# The driver finds its scene in $env:ARTIST_OPEN_SCENE. Nothing is written into the unit; saved scenes go to <Repo>\renders\artist-ui\save.
param(
    [Parameter(Mandatory = $true)][string]$Repo,
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [string]$Name = "run",
    [Parameter(Mandatory = $true)][string]$Script,
    [string]$Scene = "",
    [string]$Scenario = "",
    [int]$Seconds = 60,
    [int[]]$ShotAt = @(),
    [switch]$VerboseTraffic
)
$out = Join-Path $Repo "renders\artist-ui\runs"
$artistBuild = if ($env:ARTIST_BUILD) { $env:ARTIST_BUILD } else { Join-Path $Repo "build" }   # this repository's build directory (videlicet-artist.exe, artist_scene_*.exe)
New-Item -ItemType Directory -Force $out | Out-Null
$save = Join-Path $Repo "renders\artist-ui\save"
# every run starts with an empty save root: a scene saved by an earlier run would shadow the pool's copy (the engine reads the save root first), and its scene files are
# what the scenarios compare. Only the directory below this worktree's renders\ is ever emptied.
if ((Test-Path $save) -and ((Resolve-Path $save).Path.StartsWith((Resolve-Path (Join-Path $Repo "renders")).Path + "\"))) { Remove-Item -Recurse -Force $save }
New-Item -ItemType Directory -Force $save | Out-Null
# a fixture scene (made by build\viewport_fixture.exe, not a Vizrt file) is laid into the save root: the engine lays the save root over the pool, so the scene shows in the database
if ($env:ARTIST_SEED_FILE -and $env:ARTIST_SEED_LOCATION) {
    $seed = Join-Path $save ("scene\" + $env:ARTIST_SEED_LOCATION.Replace("/", "\") + ".peak")
    New-Item -ItemType Directory -Force (Split-Path $seed) | Out-Null
    Copy-Item $env:ARTIST_SEED_FILE $seed
}
if ($Scene) { $env:ARTIST_OPEN_SCENE = $Scene }
if ($Scenario) { $env:ARTIST_SCENARIO_FILE = $Scenario } else { Remove-Item Env:\ARTIST_SCENARIO_FILE -ErrorAction SilentlyContinue }
$env:ARTIST_RUN_DIR = $out
$env:ARTIST_TOOLS_DIR = Join-Path (Join-Path $Repo "tools") "artist-tcl"
$q = { param($s) '"' + $s + '"' }
$config_dir = if ($env:ARTIST_CONFIG_DIR) { $env:ARTIST_CONFIG_DIR } else { $UnitViz }   # a scratch copy of the unit's VIZ.cfg and *.dp (docs/ARTIST_GL.md: AutoLoadObjects 1 for the image editor)
$arguments = @("--viz-path", (& $q (Join-Path $Repo "renders\artist-ui\viz")), "--pool", (& $q "$UnitViz\data"), "--config-dir", (& $q $config_dir),
    "--tcl-prefix", (& $q $TclPrefix), "--save-root", (& $q $save), "--exit-after-ms", ($Seconds * 1000), "--eval-file", (& $q $Script))
if ($env:ARTIST_PLUGIN_CATALOG) { $arguments += @("--plugin-catalog", (& $q $env:ARTIST_PLUGIN_CATALOG)) }
if ($VerboseTraffic) { $arguments += "--verbose" }
# the host's DLLs: the Tcl/Tk prefix and the compiler's runtime (libstdc++ of the MinGW toolchain named in the build's CMakeCache.txt); without them the process ends at once
# with STATUS_DLL_NOT_FOUND and writes nothing
$dllDirs = @((Join-Path $TclPrefix "bin"))
$cache = Join-Path $artistBuild "CMakeCache.txt"
if (Test-Path $cache) {
    $cxx = (Select-String -Path $cache -Pattern "^CMAKE_CXX_COMPILER:\w+=(.+)$" | Select-Object -First 1)
    if ($cxx) { $dllDirs += (Split-Path ($cxx.Matches[0].Groups[1].Value -replace "/", "\")) }
}
$env:PATH = (($dllDirs | Where-Object { Test-Path $_ }) -join ";") + ";" + $env:PATH
# The engine is compiled into this build from VIDELICET_DIR's sources: bring the build up to date before every run (ninja: a no-op when nothing changed), so an
# engine whose catalog parser changed is never run stale (an older exe rejects a newer catalog). ARTIST_NO_REBUILD=1 skips this.
if ((Test-Path $cache) -and $env:ARTIST_NO_REBUILD -ne "1") {
    $cmake = (Select-String -Path $cache -Pattern "^CMAKE_COMMAND:\w+=(.+)$" | Select-Object -First 1).Matches[0].Groups[1].Value
    $buildLog = Join-Path $out "$Name.rebuild.log"
    & $cmake --build $artistBuild *> $buildLog
    if ($LASTEXITCODE -ne 0) { "STATUS: FAIL the Artist build $artistBuild did not build (see $buildLog)"; exit 3 }
}
# -NoNewWindow: the host shares this script's console. A new console (Start-Process's default) is handed by Windows 11 to the default terminal, which opens it on
# the user's desktop whatever desktop this process runs on (artisthid's hidden one)
$p = Start-Process -FilePath (Join-Path $artistBuild "videlicet-artist.exe") -ArgumentList $arguments -RedirectStandardError "$out\$Name.err" -RedirectStandardOutput "$out\$Name.out" -PassThru -NoNewWindow
$null = $p.Handle   # keep the process handle: without it ExitCode is empty after the process ended
$started = Get-Date
# A catalog the engine rejects is logged as "[videlicet] plugin catalog <file>: <error>" and the engine would go on without one: the run is stopped and fails instead.
$catalogError = $null
function Wait-Run([double]$untilSeconds) {
    while (-not $p.HasExited -and ((Get-Date) - $started).TotalSeconds -lt $untilSeconds) {
        if ($env:ARTIST_PLUGIN_CATALOG -and -not $script:catalogError) {
            $line = Get-Content "$out\$Name.err" -ErrorAction SilentlyContinue | Where-Object { $_ -match '^\[videlicet\] plugin catalog .+: ' } | Select-Object -First 1
            if ($line) { $script:catalogError = $line; Stop-Process -Id $p.Id -Force; return }
        }
        $null = $p.WaitForExit(500)
    }
}
foreach ($t in $ShotAt) {
    Wait-Run $t
    if (-not $p.HasExited) { & (Join-Path $Repo "tools\artist-tcl\screenshot.ps1") -ProcessId $p.Id -OutDir $out -Name "${Name}_t$t" | Out-Null }
}
Wait-Run ($Seconds + 15)
if ($catalogError) {
    "[drive] FAIL the plugin catalog was rejected, the run was stopped: $catalogError" | Add-Content "$out\$Name.err"
    "STATUS: FAIL plugin catalog rejected: $catalogError"; exit 3
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; "STATUS: killed" } else { "STATUS: exited with code 0x{0:X}" -f $p.ExitCode }
