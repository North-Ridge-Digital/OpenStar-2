# vizcmd.ps1 -- send Viz commands to a sandboxed viz (loopback only) and print the answers with times.
#   powershell -NoProfile -File vizcmd.ps1 [-Port 6100] [-Repeat n -IntervalMs ms] "<command>" ...
# Protocol: "<id> <command>\0" -> "<id> <answer>\0". Stock viz (-C) answers only after a client has sent
# MAIN SWITCH_EXTERNAL once (per viz process). Each line: wall-clock ms, id, command, answer.
[CmdletBinding(PositionalBinding = $false)]
param([int]$Port = 6100, [int]$Repeat = 1, [int]$IntervalMs = 0, [int]$TimeoutMs = 5000,
      [Parameter(ValueFromRemainingArguments)][string[]]$Commands)
$c = New-Object Net.Sockets.TcpClient
$c.Connect([Net.IPAddress]::Loopback, $Port)
$c.NoDelay = $true
$s = $c.GetStream()
$s.ReadTimeout = $TimeoutMs
$enc = [Text.Encoding]::GetEncoding(1252)
$buf = New-Object byte[] 1048576
$pending = New-Object Collections.Generic.List[byte]
function Read-Answer {
  while ($true) {
    $i = $pending.IndexOf([byte]0)
    if ($i -ge 0) {
      $a = $enc.GetString($pending.GetRange(0, $i).ToArray())
      $pending.RemoveRange(0, $i + 1)
      return $a
    }
    $n = $s.Read($buf, 0, $buf.Length)
    if ($n -le 0) { return '<closed>' }
    $pending.AddRange([byte[]]$buf[0..($n - 1)])
  }
}
$id = 0
$sw = [Diagnostics.Stopwatch]::StartNew()
for ($r = 0; $r -lt $Repeat; $r++) {
  foreach ($cmd in $Commands) {
    $id++
    $b = $enc.GetBytes("$id $cmd`0")
    $t0 = $sw.Elapsed.TotalMilliseconds
    $s.Write($b, 0, $b.Length)
    try { $a = Read-Answer } catch { $a = "<error: $($_.Exception.InnerException.Message) $($_.Exception.Message)>" }
    $t1 = $sw.Elapsed.TotalMilliseconds
    "{0}`t{1:F1}`t{2:F1}`t{3}`t{4}" -f (Get-Date -Format 'HH:mm:ss.fff'), $t0, $t1, $cmd, $a
  }
  if ($IntervalMs -gt 0 -and $r -lt $Repeat - 1) { Start-Sleep -Milliseconds $IntervalMs }
}
$c.Close()


