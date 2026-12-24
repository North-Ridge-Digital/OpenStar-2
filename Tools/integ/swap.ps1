# swap.ps1 -- put our rebuilt binaries into a swap stage, keeping the stock files for revert.
#   swap.ps1 -Stage G:\OS2-stage\integ\swap -Dir 'C\Program Files (x86)\TWC\i2' -Files <repo-relative or absolute dll paths>
#   swap.ps1 -Stage ... -Dir ... -Revert            (puts every stock file back, removes -Add files)
#   -Add: also allow files the stock dir does not have (e.g. a MinGW runtime DLL next to a rebuilt exe);
#         each is marked by .stock\<name>.added so -Revert deletes it
# Stock originals go to <dir>\.stock\, the manifest (file, source, repo commit, hashes) to <stage>\swaps.tsv.
param([Parameter(Mandatory)][string]$Stage, [Parameter(Mandatory)][string]$Dir,
      [string[]]$Files, [string]$As, [switch]$Revert, [switch]$Add, [string]$Commit)
# -As <name>: the one file in -Files replaces <name> (for a build output named differently, e.g. new-jr615.exe -> I2jPipeline.exe)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$target = Join-Path $Stage $Dir
$keep = Join-Path $target '.stock'
$manifest = Join-Path $Stage 'swaps.tsv'
if ($Revert) {
  Get-ChildItem $keep -File -Filter '*.added' -ErrorAction SilentlyContinue | ForEach-Object {
    $n = $_.BaseName; Remove-Item (Join-Path $target $n) -ErrorAction SilentlyContinue; Remove-Item $_.FullName
    "{0}`t{1}`trevert (added file removed)`t-`t-`t-" -f (Get-Date -Format s), $n | Add-Content $manifest
    "removed added $n" }
  Get-ChildItem $keep -File -ErrorAction SilentlyContinue | Where-Object Extension -ne '.added' | ForEach-Object {
    Copy-Item $_.FullName (Join-Path $target $_.Name) -Force; Remove-Item $_.FullName
    "{0}`t{1}`trevert`t-`t-`t-" -f (Get-Date -Format s), $_.Name | Add-Content $manifest
    "reverted $($_.Name)" }
  return
}
New-Item -ItemType Directory -Force $keep | Out-Null
foreach ($f in $Files) {
  $src = if ([IO.Path]::IsPathRooted($f)) { $f } else { Join-Path 'G:\OS2' $f }
  $name = if ($As) { $As } else { Split-Path $src -Leaf }
  $dst = Join-Path $target $name
  $added = Test-Path (Join-Path $keep "$name.added")
  if (-not (Test-Path $dst)) {
    if (-not $Add) { throw "$name is not in the stock $Dir (only replace; use -Add for a new file)" }
    New-Item -ItemType File (Join-Path $keep "$name.added") -Force | Out-Null; $added = $true
  } elseif (-not $added -and -not (Test-Path (Join-Path $keep $name))) { Copy-Item $dst (Join-Path $keep $name) }
  $repo = $src.Substring(7).Split('\')[0]
  $commit = if ($Commit) { $Commit } else { (git -c safe.directory=* -C "G:\OS2\$repo" rev-parse --short HEAD 2>$null) }
  $dirty = if ($Commit) { '' } elseif (git -c safe.directory=* -C "G:\OS2\$repo" status --porcelain --untracked-files=no 2>$null) { '+dirty' } else { '' }
  Copy-Item $src $dst -Force
  $pdb = [IO.Path]::ChangeExtension($src, '.pdb')
  if (Test-Path $pdb) { Copy-Item $pdb (Join-Path $target (Split-Path $pdb -Leaf)) -Force }
  "{0}`t{1}`t{2}`t{3}{4}`t{5}`t{6}" -f (Get-Date -Format s), $name, $src, $commit, $dirty,
    $(if ($added) { 'added' } else { (Get-FileHash (Join-Path $keep $name)).Hash.Substring(0, 12) }), (Get-FileHash $dst).Hash.Substring(0, 12) | Add-Content $manifest
  "swapped {0,-28} <- {1} @{2}{3}" -f $name, $repo, $commit, $dirty
}
