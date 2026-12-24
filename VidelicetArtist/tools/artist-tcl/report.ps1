# Summarise a videlicet-artist log: what stopped startup.itk, which engine commands were answered "not reconstructed", which Tcl commands were missing.
# usage: report.ps1 -Log <run.err> [-Context 14]
param([Parameter(Mandatory = $true)][string]$Log, [int]$Context = 14)
$e = Get-Content $Log
function cut($s, $n = 200) { if ($s.Length -gt $n) { $s.Substring(0, $n) } else { $s } }
"--- engine commands answered 'not reconstructed' (unique, first sighting order):"
$e | Select-String "^\[videlicet\] pending: " | ForEach-Object { $_.Line -replace '^\[videlicet\] pending: ', '' } | ForEach-Object { cut $_ } | Select-Object -Unique
"--- missing Tcl commands:"
$e | Select-String "MISSING COMMAND" | ForEach-Object { cut $_.Line 160 } | Select-Object -Unique
"--- compat/stub/tix messages:"
$e | Select-String "tix_compat|compat layer|stubs:|packages:|prologue:" | ForEach-Object { cut $_.Line }
"--- end:"
$i = ($e | Select-String "startup.itk stopped|startup.itk finished|time limit reached" | Select-Object -First 1).LineNumber
if ($i) { $e[($i - 1)..([Math]::Min($i + $Context, $e.Count - 1))] | ForEach-Object { cut $_ } } else { "(no end marker)"; $e | Select-Object -Last 5 | ForEach-Object { cut $_ } }
