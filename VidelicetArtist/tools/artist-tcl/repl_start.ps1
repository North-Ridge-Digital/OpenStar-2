# Starts a host that opens a scene and serves tools/artist-tcl/repl.ps1 (bring-up aid, see scenarios/repl_steps.tcl).
# usage: repl_start.ps1 -UnitViz <unit viz dir> -TclPrefix <prefix> -SceneName <domestic/.../Name> [-Catalog <catalog.txt>] [-ReplDir <dir>] [-Name repl]
param(
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [Parameter(Mandatory = $true)][string]$SceneName,
    [string]$Catalog = "",
    [string]$ReplDir = "",
    [string]$Name = "repl"
)
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
if (-not $ReplDir) { $ReplDir = Join-Path $repo "renders\artist-ui\repl" }
if (Test-Path $ReplDir) { Remove-Item -Recurse -Force $ReplDir }
if ($Catalog) { $env:ARTIST_PLUGIN_CATALOG = $Catalog }
$env:ARTIST_STEPS = "repl_steps.tcl"
$env:ARTIST_REPL = $ReplDir
$a = "-NoProfile -ExecutionPolicy Bypass -File `"$PSScriptRoot\run_proof.ps1`" -UnitViz `"$UnitViz`" -TclPrefix `"$TclPrefix`" -Scenario open_edit -SceneName `"$SceneName`" -Name $Name -Seconds 3000 -VerboseTraffic -Filter FAIL"
Start-Process powershell -ArgumentList $a -RedirectStandardOutput (Join-Path $repo "renders\artist-ui\$Name.out.log") -RedirectStandardError (Join-Path $repo "renders\artist-ui\$Name.err.log") -NoNewWindow
& (Join-Path $PSScriptRoot "repl.ps1") -Dir $ReplDir -WaitReady -TimeoutSeconds 300
