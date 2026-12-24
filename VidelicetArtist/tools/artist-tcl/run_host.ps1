# Runs videlicet-artist against a scratch copy of a unit's main\ and library\ and collects its logs.
# usage: run_host.ps1 -Exe <videlicet-artist.exe> -VizPath <scratch dir> -UnitViz <unit viz dir (read only)> -TclPrefix <prefix> -OutDir <dir> [-ExitAfterMs 40000] [-Eval <tcl>] [-Verbose]
# Nothing is written into the unit: the engine only reads <UnitViz>\data and <UnitViz>\VIZ.cfg / *.dp.
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [Parameter(Mandatory = $true)][string]$VizPath,
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [Parameter(Mandatory = $true)][string]$OutDir,
    [int]$ExitAfterMs = 40000,
    [string]$Eval = "",
    [string]$EvalFile = "",
    [string]$Name = "run",
    [switch]$VerboseTraffic
)
New-Item -ItemType Directory -Force $OutDir | Out-Null
$q = { param($s) '"' + $s + '"' }
$arguments = @("--viz-path", (& $q $VizPath), "--pool", (& $q "$UnitViz\data"), "--config-dir", (& $q $UnitViz), "--tcl-prefix", (& $q $TclPrefix), "--exit-after-ms", $ExitAfterMs)
if ($Eval) { $arguments += @("--eval", (& $q $Eval)) }
if ($EvalFile) { $arguments += @("--eval-file", (& $q $EvalFile)) }
if ($VerboseTraffic) { $arguments += "--verbose" }
$p = Start-Process -FilePath $Exe -ArgumentList $arguments -RedirectStandardError "$OutDir\$Name.err" -RedirectStandardOutput "$OutDir\$Name.out" -PassThru -NoNewWindow
Write-Output $p.Id
