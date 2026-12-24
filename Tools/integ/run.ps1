# run.ps1 -- one integration run inside the os2integ sandbox, with the tripwires.
#
#   powershell -NoProfile -File run.ps1 -Stage <stage root> -Name <run name> -Seconds <n> -Cmd <program>,<arg>,...
#
# <stage root> holds the unit's drives as folders: C\Program Files (x86)\TWC, ...\vizrt, D\TWC, C\temp.
# Writes G:\OS2-stage\integ\runs\<name>\: base.conf, run.conf, launch.log, shim.log, root.out,
# watch.log, refusals.log, refusals-summary.txt.
# The program path may use the unit's form (C:\Program Files\TWC\...): it is mapped here too.
# Tripwires (any hit terminates the whole job): the launcher's socket-table poll (1 s), and
# watch_windows.ps1 -Abort (windows on the user's desktop, Windows Firewall rule events/count, 2 s).
param(
  [Parameter(Mandatory)][string]$Stage,
  [Parameter(Mandatory)][string[]]$Cmd,
  [Parameter(Mandatory)][string]$Name,
  [int]$Seconds = 120,
  [int]$CpuCap = 25,      # hard job cap, % of the machine; the job then runs at NORMAL priority (lead, 2026-12-19)
  [string]$Cwd = '',
  [switch]$VerboseShim,
  [string]$ObjTrace = '',         # viz.exe only: OBJECTBASE ctor/dtor trace file (sandbox\objtrace.c)
  [string]$ShmSuffix = ''         # opt-in: isolate TwcShm section names + TwcLibTsiiPipeline pipe (e.g. _iso)
)
$ErrorActionPreference = 'Stop'
if ($ShmSuffix -and $ShmSuffix -notmatch '^[A-Za-z0-9_]{1,32}$') { throw "ShmSuffix must match ^[A-Za-z0-9_]{1,32}$" }
$bin = 'G:\OS2-stage\integ\bin'
$runs = 'G:\OS2-stage\integ\runs'
$dir = Join-Path $runs $Name
if (Test-Path $dir) { throw "run dir $dir exists" }
New-Item -ItemType Directory -Force $dir | Out-Null
$pf = Join-Path $Stage 'C\Program Files (x86)'
$conf = @"
log=$dir\shim.log
desktop=WinSta0\os2integ
shim=$bin\os2integ_shim.dll
redirect=C:\Program Files\TWC|$pf\TWC
redirect=C:\Program Files (x86)\TWC|$pf\TWC
redirect=C:\Program Files\vizrt|$pf\vizrt
redirect=C:\Program Files (x86)\vizrt|$pf\vizrt
redirect=D:\TWC\I2\Maps|K:\TWC\I2\Maps
redirect=D:\TWC|$Stage\D\TWC
redirect=C:\temp|$Stage\C\temp
protect=I:\
protect=E:\
protect=F:\
protect=J:\
protect=K:\
protect=G:\i2cards
protect=G:\OS2
exec=G:\OS2-stage\integ\
cpu_cap=$CpuCap
priority=$(if ($CpuCap -gt 0) { 'normal' } else { 'below' })
verbose=$([int][bool]$VerboseShim)
$(if ($ObjTrace) { "objtrace=$ObjTrace" })
$(if ($ShmSuffix) { "shm_suffix=$ShmSuffix" })
"@
Set-Content -Encoding ascii (Join-Path $dir 'base.conf') $conf
$prog = $Cmd[0]
foreach ($m in @(@('C:\Program Files\TWC', "$pf\TWC"), @('C:\Program Files (x86)\TWC', "$pf\TWC"),
                 @('C:\Program Files\vizrt', "$pf\vizrt"), @('C:\Program Files (x86)\vizrt', "$pf\vizrt"))) {
  if ($prog.StartsWith($m[0], [StringComparison]::OrdinalIgnoreCase)) { $prog = $m[1] + $prog.Substring($m[0].Length) }
}
# Viz map caches: a run that ends while VizMapsManager writes a cache leaves <item>.file_lock and
# empty .cache.item files behind (seen after a stack run). Precaution: clear them when no staged viz runs.
if (-not (Get-Process viz -ErrorAction SilentlyContinue | Where-Object { $_.Path -like 'G:\OS2-stage\integ\*' })) {
  $vdata = Join-Path $pf 'vizrt\viz\data'
  Get-ChildItem $vdata -Recurse -File -Include *.file_lock, *.cache.item -ErrorAction SilentlyContinue |
    Where-Object { $_.Length -eq 0 } | ForEach-Object {
      Remove-Item -LiteralPath $_.FullName -Force
      "removed stale viz cache file $($_.FullName.Substring($vdata.Length))" | Add-Content (Join-Path $dir 'cleanup.log') }
}
$env:TEMP = 'G:\OS2-stage\integ\tmp'; $env:TMP = $env:TEMP
$watch = Start-Process powershell -ArgumentList '-NoProfile', '-File', "$PSScriptRoot\watch_windows.ps1", '-Seconds', ($Seconds + 40),
  '-Out', "$dir\watch.log", '-Abort', "$dir\ABORT", '-RunDir', $dir -WindowStyle Hidden -PassThru
Start-Sleep -Seconds 3
$largs = @("$dir\base.conf", $dir, $Seconds, $prog) + @($Cmd | Select-Object -Skip 1)
if (-not $Cwd) { $Cwd = Split-Path $prog }
Push-Location $Cwd
try { & "$bin\os2integ_launch.exe" @largs | Out-Null } finally { Pop-Location }
$watch.WaitForExit()
"watch exit $($watch.ExitCode)" | Add-Content "$dir\launch.log"
& "$PSScriptRoot\summarize.ps1" -Run $dir | Out-Null
"== $Name"
Get-Content "$dir\launch.log" | Select-String 'TRIPWIRE|root exit|watch exit|failed'
Get-Content "$dir\watch.log" | Select-Object -Last 1




