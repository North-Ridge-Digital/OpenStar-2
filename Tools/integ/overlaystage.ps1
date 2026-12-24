# overlaystage.ps1 -- a stage that shares a base stage's binaries but has its own writable copy of
# selected pool folders (e.g. for the Artist agent to edit and save a scene the stack then plays).
#   overlaystage.ps1 -Base G:\OS2-stage\integ\swap -Stage G:\OS2-stage\integ\art `
#                    -Writable 'scene\domestic\Nemo\LDL\Back'
# Layout of <Stage>:
#   C\Program Files (x86)\TWC      junction -> base (same binaries, same i2 logs: never run both at once)
#   C\Program Files (x86)\vizrt\*  junction -> base, except vizrt\viz: a real folder whose sub-folders are
#                                  junctions and files hard links to the base, except VIZ.cfg (a copy)
#                                  and data (below)
#   ...\viz\data                   real folders along each -Writable path, junctions for every other
#                                  folder and copies of the files at those levels (the base pool is
#                                  usually the stock pool); the -Writable folder itself is a full copy
#   C\temp                         a copy (I2Service writes it at start);  D  junction -> base
# Nothing writable in <Stage> resolves into the base or stock stages.
param([Parameter(Mandatory)][string]$Base, [Parameter(Mandatory)][string]$Stage, [string[]]$Writable = @())
$ErrorActionPreference = 'Stop'
if (Test-Path $Stage) { throw "$Stage exists; remove it first (cmd /c rmdir for junctions, never Remove-Item -Recurse through them)" }
function J([string]$link, [string]$target) { New-Item -ItemType Junction -Path $link -Target (Get-Item $target).FullName | Out-Null }
function Real([string]$p) { New-Item -ItemType Directory -Force $p | Out-Null }
$pf = 'C\Program Files (x86)'
Real "$Stage\$pf\vizrt"
J "$Stage\D" "$Base\D"
J "$Stage\$pf\TWC" "$Base\$pf\TWC"
Copy-Item "$Base\C\temp" "$Stage\C\temp" -Recurse
Get-ChildItem "$Base\$pf\vizrt" | Where-Object Name -ne 'viz' | ForEach-Object { J "$Stage\$pf\vizrt\$($_.Name)" $_.FullName }
$bv = "$Base\$pf\vizrt\viz"; $sv = "$Stage\$pf\vizrt\viz"
Real $sv
foreach ($e in Get-ChildItem $bv -Force) {
  $dst = Join-Path $sv $e.Name
  if ($e.Name -eq 'data') { continue }
  if ($e.PSIsContainer) { J $dst $e.FullName }
  elseif ($e.Name -ieq 'VIZ.cfg') { Copy-Item $e.FullName $dst }
  else { New-Item -ItemType HardLink -Path $dst -Target $e.FullName | Out-Null }
}
# data: walk each writable path; real folders on the way, junctions for siblings, copy at the end
$poolBase = (Get-Item "$bv\data").FullName
if ((Get-Item "$bv\data").LinkType -eq 'Junction') { $poolBase = (Get-Item "$bv\data").Target | Select-Object -First 1 }
function Expand([string]$srcDir, [string]$dstDir, [string[]]$parts) {
  if (-not (Test-Path $dstDir)) { Real $dstDir }
  foreach ($e in Get-ChildItem $srcDir -Force) {
    $d = Join-Path $dstDir $e.Name
    if (Test-Path $d) { continue }
    if ($parts.Count -gt 0 -and $e.Name -ieq $parts[0]) { continue }
    # files beside the writable path are copied, not hard-linked: a save through a hard link would
    # change the base pool
    if ($e.PSIsContainer) { J $d $e.FullName } else { Copy-Item $e.FullName $d }
  }
  if ($parts.Count -eq 0) { return }
  $next = Join-Path $srcDir $parts[0]; $nd = Join-Path $dstDir $parts[0]
  if ($parts.Count -eq 1) {
    if (Test-Path $nd) { if ((Get-Item $nd).LinkType) { cmd /c rmdir "$nd" } else { return } }
    Copy-Item $next $nd -Recurse
    Get-ChildItem $nd -Recurse -File | ForEach-Object { $_.IsReadOnly = $false }
    "writable copy: $nd"
  } else {
    if ((Test-Path $nd) -and (Get-Item $nd).LinkType) { cmd /c rmdir "$nd" }
    Expand $next $nd $parts[1..($parts.Count - 1)]
  }
}
foreach ($w in $Writable) { Expand $poolBase "$sv\data" ($w -split '[\\/]') }
if (-not $Writable) { J "$sv\data" $poolBase }
"stage $Stage ready (base $Base)"
