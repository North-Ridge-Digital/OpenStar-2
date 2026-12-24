# summarize.ps1 -- what the sandbox refused or rewrote in one run, per component.
#   powershell -NoProfile -File summarize.ps1 -Run <run dir>
# Reads <run>\shim.log, writes <run>\refusals.log (every refused/rewritten operation, raw)
# and <run>\refusals-summary.txt (per process image: category, distinct target, count).
param([Parameter(Mandatory)][string]$Run)
$log = Join-Path $Run 'shim.log'
if (-not (Test-Path $log)) { "no shim.log"; exit 1 }
$lines = Get-Content $log
$rx = 'DENY|STRIP|^\S+\s+\d+\s+\S+\s+bind .* -> |MESSAGE BOX|global section|event log|FATAL|warn hook'
$ref = $lines | Where-Object { $_ -match $rx }
$ref | Set-Content -Encoding utf8 (Join-Path $Run 'refusals.log')
$rows = foreach ($l in $ref) {
  if ($l -notmatch '^\S+\s+(\d+)\s+(\S+)\s+(.*)$') { continue }
  $proc = $Matches[2]; $msg = $Matches[3]
  $cat = switch -regex ($msg) {
    '^bind ' { 'bind rewritten to loopback'; break }
    '^DENY (connect|WSAConnect|ConnectEx|sendto|WSASendTo|WSASendMsg)' { 'network send/connect refused'; break }
    '^DENY name lookup|^DENY reverse' { 'name lookup refused'; break }
    '^DENY (WinHttp|Internet|proxy)' { 'http refused'; break }
    '^DENY write|^DENY delete|^DENY rename' { 'write to protected path refused'; break }
    '^DENY network path' { 'UNC/SMB path refused'; break }
    '^DENY registry' { 'registry write refused'; break }
    '^DENY audio' { 'audio device refused'; break }
    '^DENY start|^DENY CreateProcessAsUser|^DENY ShellExecute|^DENY NtCreateUserProcess' { 'process start refused'; break }
    'Shutdown|Power|ExitWindows|LockWorkStation|SuspendState' { 'reboot/shutdown refused'; break }
    'system time|NtSetSystemInformation' { 'clock/time zone/system setting refused'; break }
    'Service' { 'service control refused'; break }
    '^STRIP' { 'kill/inject rights stripped (process outside the run)'; break }
    '^MESSAGE BOX' { 'message box (hidden desktop)'; break }
    'global section' { 'Global\ section made session-local'; break }
    '^event log' { 'event log write (not written)'; break }
    default { 'other' }
  }
  # target without volatile numbers (pids, ephemeral ports stay; they are informative)
  [pscustomobject]@{ Proc = $proc; Cat = $cat; Msg = ($msg -replace '\s+$', '') }
}
$out = foreach ($g in ($rows | Group-Object Proc | Sort-Object Name)) {
  "== $($g.Name)"
  foreach ($c in ($g.Group | Group-Object Cat | Sort-Object Name)) {
    "  $($c.Name): $($c.Count)"
    foreach ($m in ($c.Group | Group-Object Msg | Sort-Object Count -Descending | Select-Object -First 25)) {
      "      {0,5}  {1}" -f $m.Count, $m.Name
    }
  }
}
$out | Set-Content -Encoding utf8 (Join-Path $Run 'refusals-summary.txt')
$out
