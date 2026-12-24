# Measures the Artist preview (scene editor render window) frame rate: opens a scene, plays its stage for -PlayMs, stops, and reads the host's
# ARTIST_FRAME_LOG=1 lines (docs/ARTIST_TCL_HOST.md section 13). The driver is scenarios/preview_pacing.tcl.
# usage: measure_preview.ps1 -Exe <videlicet-artist.exe> -VizPath <scratch viz dir with main\ and library\> -Pool <unit data directory (read only)>
#          -ConfigDir <dir with VIZ.cfg and *.dp> -TclPrefix <Tcl/Tk prefix> -Compat <tix_compat.tcl> -Scene "SCENE*domestic/Azul/Main/7DayForecastHigh"
#          [-SaveRoot <writable scratch>] [-PluginCatalog <file>] [-PlayMs 12000] [-OutDir <dir>] [-Name preview] [-MinFps 27]
#          [-HiddenLauncher <artisthidw.exe>] [-TimerLog]
# Without -SaveRoot a fresh directory below the output directory is used. -HiddenLauncher runs the host on a separate invisible desktop
# (scratch/artist-hidden/artisthidw.exe <timeout s> <program> [args...]); without it the UI window opens on this desktop. Exit code 0 = PASS.
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [Parameter(Mandatory = $true)][string]$VizPath,
    [Parameter(Mandatory = $true)][string]$Pool,
    [Parameter(Mandatory = $true)][string]$ConfigDir,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [Parameter(Mandatory = $true)][string]$Compat,
    [string]$Scene = "SCENE*domestic/Azul/Main/7DayForecastHigh",
    [string]$SaveRoot = "",
    [string]$PluginCatalog = "",
    [int]$PlayMs = 12000,
    [string]$OutDir = "",
    [string]$Name = "preview",
    [double]$MinFps = 27,
    [string]$HiddenLauncher = "",
    [switch]$TimerLog
)
$here = $PSScriptRoot
$script = Join-Path $here "scenarios\preview_pacing.tcl"
if (-not $OutDir) { $OutDir = Join-Path (Split-Path -Parent (Split-Path -Parent $here)) "renders\artist-ui\runs" }
New-Item -ItemType Directory -Force $OutDir | Out-Null
if (-not $SaveRoot) { $SaveRoot = Join-Path $OutDir "$Name.save" }
New-Item -ItemType Directory -Force $SaveRoot | Out-Null
$errFile = Join-Path $OutDir "$Name.err"
$outFile = Join-Path $OutDir "$Name.out"
$q = { param($s) '"' + $s + '"' }
$hostArgs = @("--viz-path", (& $q $VizPath), "--pool", (& $q $Pool), "--config-dir", (& $q $ConfigDir), "--save-root", (& $q $SaveRoot),
    "--tcl-prefix", (& $q $TclPrefix), "--compat", (& $q $Compat), "--exit-after-ms", [string]($PlayMs + 120000), "--eval-file", (& $q $script))
if ($PluginCatalog) { $hostArgs += @("--plugin-catalog", (& $q $PluginCatalog)) }
# the host's DLLs: the Tcl/Tk prefix and the MinGW runtime of the build that made the exe (here the ucrt64 toolchain)
$env:PATH = "$TclPrefix\bin;S:\msys64\ucrt64\bin;" + $env:PATH
$env:ARTIST_OPEN_SCENE = $Scene
$env:ARTIST_PLAY_MS = [string]$PlayMs
$env:ARTIST_FRAME_LOG = "1"
if ($TimerLog) { $env:ARTIST_TIMER_LOG = "1" } else { Remove-Item Env:\ARTIST_TIMER_LOG -ErrorAction SilentlyContinue }
$sw = [Diagnostics.Stopwatch]::StartNew()
if ($HiddenLauncher) {
    $timeoutS = [string]([int](($PlayMs + 150000) / 1000))
    $launchArgs = @($timeoutS, (& $q $Exe)) + $hostArgs
    $p = Start-Process -FilePath $HiddenLauncher -ArgumentList ($launchArgs -join ' ') -RedirectStandardError $errFile -RedirectStandardOutput $outFile -NoNewWindow -PassThru
} else {
    $p = Start-Process -FilePath $Exe -ArgumentList ($hostArgs -join ' ') -RedirectStandardError $errFile -RedirectStandardOutput $outFile -NoNewWindow -PassThru
}
# wait until the driver has flushed the host trace (or the process ended / the limit passed)
$limitS = 60 + ($PlayMs + 120000) / 1000
while (-not $p.HasExited -and $sw.Elapsed.TotalSeconds -lt $limitS) {
    Start-Sleep -Milliseconds 300
    if ((Test-Path $errFile) -and (Select-String -Path $errFile -Pattern '\] flushed' -Quiet)) { break }
}
Start-Sleep -Milliseconds 1200
# stop only the process this script started (the host is the hidden launcher's child in that mode); Tcl `exit` spends seconds in widget teardown
if (-not $p.HasExited) {
    if ($HiddenLauncher) {
        $kids = Get-CimInstance Win32_Process -Filter "Name='videlicet-artist.exe'" | Where-Object { $_.ParentProcessId -eq $p.Id }
        foreach ($k in $kids) { Stop-Process -Id $k.ProcessId -Force -ErrorAction SilentlyContinue }
        if ($kids) { Start-Sleep -Milliseconds 300 }
    } else { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
}
$lines = @(Get-Content $errFile -ErrorAction SilentlyContinue)
$frames = @()
foreach ($line in $lines) {
    if ($line -match '^\[artist\] frame=(\d+) editor=(\d+) t=([\d.]+) dt=([\d.]+) render=([\d.]+) paint=([\d.]+) size=(\d+)x(\d+)') {
        $frames += [pscustomobject]@{ t = [double]$Matches[3]; dt = [double]$Matches[4]; render = [double]$Matches[5]; paint = [double]$Matches[6]; size = "$($Matches[7])x$($Matches[8])" }
    }
}
$median = { param($values) if (-not $values -or $values.Count -eq 0) { return 0.0 }; $s = @($values | Sort-Object); $n = $s.Count
    if ($n % 2) { return [double]$s[[int]($n / 2)] } else { return ([double]$s[$n / 2 - 1] + [double]$s[$n / 2]) / 2.0 } }
# the longest continuous playback run: frames painted back to back (a gap > 200 ms separates runs: the first frame, an edit, post-stop)
$best = @()
$run = @()
foreach ($f in $frames) {
    if ($run.Count -eq 0 -or $f.dt -lt 200) { $run += $f } else { if ($run.Count -gt $best.Count) { $best = $run }; $run = @($f) }
}
if ($run.Count -gt $best.Count) { $best = $run }
$perf = @($lines | Where-Object { $_ -match '^\[perf\]' })
foreach ($l in $perf) { Write-Output $l }
if ($best.Count -lt 2) {
    Write-Output "[measure] scene=$Scene frames=$($best.Count) no continuous playback run (see $errFile)"
    exit 2
}
$span = ($best[-1].t - $best[0].t) / 1000.0
$fps = if ($span -gt 0) { ($best.Count - 1) / $span } else { 0 }
$dts = @($best | Select-Object -Skip 1 | ForEach-Object { $_.dt })
$ok = $fps -ge $MinFps
Write-Output ("[measure] scene={0} size={1} frames={2} span={3:N3}s fps={4:N2} median_dt_ms={5:N1} render_ms={6:N1} paint_ms={7:N1} -> {8} (min {9})" -f `
    $Scene, $best[0].size, $best.Count, $span, $fps, (& $median $dts), (& $median @($best | ForEach-Object { $_.render })), (& $median @($best | ForEach-Object { $_.paint })), `
    $(if ($ok) { "PASS" } else { "FAIL" }), $MinFps)
Write-Output "[measure] log $errFile"
exit $(if ($ok) { 0 } else { 1 })
