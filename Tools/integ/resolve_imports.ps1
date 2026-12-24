# resolve_imports.ps1 -- static imports of the stage's native programs that this PC lacks
# but the unit has in its system folder; copies them next to the program (stage only).
#   powershell -NoProfile -File resolve_imports.ps1 -Stage <stage> -UnitSys I:\Windows\SysWOW64 [-Copy]
param([Parameter(Mandatory)][string]$Stage, [string]$UnitSys = 'I:\Windows\SysWOW64', [switch]$Copy)
$ErrorActionPreference = 'Stop'
$pf = Join-Path $Stage 'C\Program Files (x86)'
$dirs = @("$pf\vizrt\viz", "$pf\TWC\I2JrPipeline", "$pf\TWC\TwcGstSdk\bin", "$pf\TWC\i2")
$db = Get-ChildItem G:\VisualStudio -Recurse -Filter dumpbin.exe | Where-Object FullName -match 'Hostx86\\x86' | Select-Object -First 1 -ExpandProperty FullName
function Get-Deps([string]$f) {
  $o = & $db /nologo /dependents $f 2>$null
  $o | Where-Object { $_ -match '^\s+(\S+\.(dll|DLL|drv|ocx))\s*$' } | ForEach-Object { $Matches[1] }
}
$sys = 'C:\Windows\SysWOW64'
$seen = @{}; $missing = @{}
foreach ($d in $dirs) {
  $queue = New-Object System.Collections.Queue
  Get-ChildItem $d -Filter *.exe -File | ForEach-Object { $queue.Enqueue($_.FullName) }
  if ($d -like '*\i2') { Get-ChildItem $d -Filter *.dll -File | ForEach-Object { $queue.Enqueue($_.FullName) } }
  if ($d -like '*\viz') { Get-ChildItem "$d\plugin" -Recurse -File -Include *.vip, *.evp, *.dll -EA 0 | ForEach-Object { $queue.Enqueue($_.FullName) } }
  while ($queue.Count) {
    $f = $queue.Dequeue()
    if ($seen[$f]) { continue }; $seen[$f] = 1
    foreach ($n in Get-Deps $f) {
      if ($n -match '^(api|ext)-ms-') { continue }
      if ($n -match '^(msvc[rpm](80|90)|atl(80|90)|mfc[a-z]*(80|90)[a-z]*)\.dll$') { continue }   # side-by-side (WinSxS), present here
      $here = @("$d\$n", "$sys\$n", "$pf\TWC\TwcGstSdk\bin\$n") | Where-Object { Test-Path $_ } | Select-Object -First 1
      if ($here) { if ($here -notlike "$sys*") { $queue.Enqueue($here) }; continue }
      $u = Join-Path $UnitSys $n
      if (Test-Path $u) {
        $missing["$d|$n"] = $u
        if ($Copy) { Copy-Item $u "$d\$n"; $queue.Enqueue("$d\$n") } else { $queue.Enqueue($u) }
        "{0}: {1} <- {2} (needed by {3})" -f (Split-Path $d -Leaf), $n, $u, (Split-Path $f -Leaf)
      } else {
        "{0}: {1} NOT FOUND (needed by {2})" -f (Split-Path $d -Leaf), $n, (Split-Path $f -Leaf)
      }
    }
  }
}




