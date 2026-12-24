# watch_windows.ps1 -- fail if a test run shows a window on the user's desktop.
# (copy of I2jPipeline/scripts/verify/watch_windows.ps1 with the i2 stack's process names added)
#
# usage: powershell -NoProfile -File watch_windows.ps1 -Seconds <n> -Out <log>
#
# Polls the visible top-level windows of the desktop this script runs on
# (the user's WinSta0\Default when started from the user's session) every
# 200 ms for <n> seconds.  Windows present at the start are ignored.  Every new
# visible window is logged (pid, process, class, title); the result is FAIL
# (exit 1) if a new window belongs to a test process (I2JPipeline, hiddesk,
# python, gst-*, Test*, UdpMcTester, ...) or is a system prompt a test can
# cause (Windows Security Alert from Windows Defender Firewall, "shared
# Memory" boxes), else PASS (exit 0).  Read-only: it only enumerates windows.
# With -Abort <file>: any hit (test window, Security Alert, or a Windows Firewall rule
# added/changed/deleted since the start: events 2004/2005/2006/2097/2099/2052/2071 of the
# Firewall log, or a change in the rule count) creates <file> at once; os2integ_launch then
# terminates the run's job.
# With -RunDir: only windows of this run trip (pids listed as "+ pid N" in <RunDir>\launch.log, or
# programs under G:\OS2-stage\integ\); other test-named windows (other agents' runs) are only logged.
# A new WindowsTerminal/OpenConsole window within 5 s of a run process starting also trips (console handoff).
param([double]$Seconds = 30, [string]$Out = "watch_windows.log", [string]$Abort = "", [string]$RunDir = "")
function Get-RunPids {
  if (-not $RunDir) { return $null }
  $p = @{}
  Get-Content (Join-Path $RunDir 'launch.log') -ErrorAction SilentlyContinue | ForEach-Object { if ($_ -match '\+ pid (\d+)') { $p[[int]$Matches[1]] = 1 } }
  $p
}
# Did this run start a process in the last $sec seconds? (a console handed to the default terminal shows up
# as a window of the user's WindowsTerminal/OpenConsole, not of the run's process)
function Test-RecentStart([double]$sec = 5) {
  if (-not $RunDir) { return $true }
  $now = Get-Date
  foreach ($l in Get-Content (Join-Path $RunDir 'launch.log') -ErrorAction SilentlyContinue) {
    if ($l -match '^(\d\d:\d\d:\d\d\.\d+) \+ pid') {
      $t = $now.Date + [timespan]::Parse($Matches[1])
      if (($now - $t).TotalSeconds -le $sec -and ($now - $t).TotalSeconds -ge -1) { return $true }
    }
  }
  $false
}
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class I2jWin {
  delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc f, IntPtr l);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  public static List<string> Visible() {
    var r = new List<string>();
    EnumWindows((h, l) => {
      if (IsWindowVisible(h)) {
        var t = new StringBuilder(256); var c = new StringBuilder(256); uint pid;
        GetWindowText(h, t, 256); GetClassName(h, c, 256); GetWindowThreadProcessId(h, out pid);
        r.Add(h.ToInt64() + "\t" + pid + "\t" + c + "\t" + t);
      }
      return true;
    }, IntPtr.Zero);
    return r;
  }
}
'@
$base = @{}
foreach ($w in [I2jWin]::Visible()) { $base[($w -split "`t")[0]] = 1 }
$seen = @{}
$bad = 0
$testProc = '^(I2JPipeline|I2jPipeline|hiddesk|python|pythonw|gst-.*|Test.*|UdpMcTester|I2jPipelineUtil|drmingw|viz|TWC\..*|exec|prov|rseval|psftp|KillViz|os2integ_.*|conhost|WerFault|videlicet.*)$'
$testTitle = 'Security Alert|shared Memory|run as administrator|I2JPipeline|I2jPipeline|hiddesk'
"watch start $(Get-Date -Format o), $($base.Count) windows already visible" | Out-File -Encoding utf8 $Out
$end = (Get-Date).AddSeconds($Seconds)
$fwStart = Get-Date
$fwLog = 'Microsoft-Windows-Windows Firewall With Advanced Security/Firewall'
$fwRules = try { (Get-NetFirewallRule -ErrorAction Stop | Measure-Object).Count } catch { -1 }
"firewall rules at start: $fwRules" | Out-File -Encoding utf8 -Append $Out
$nextFw = Get-Date
$fwTick = 0
function Trip([string]$why) {
  "{0} TRIPWIRE {1}" -f (Get-Date -Format 'HH:mm:ss.fff'), $why | Out-File -Encoding utf8 -Append $Out
  if ($Abort) { New-Item -ItemType File -Force $Abort | Out-Null }
}
while ((Get-Date) -lt $end) {
  foreach ($w in [I2jWin]::Visible()) {
    $f = $w -split "`t"
    if ($base.ContainsKey($f[0]) -or $seen.ContainsKey($f[0])) { continue }
    $seen[$f[0]] = 1
    $pn = try { (Get-Process -Id ([int]$f[1]) -ErrorAction Stop).ProcessName } catch { '?' }
    $hit = ($pn -match $testProc) -or ($f[3] -match $testTitle)
    if ($hit -and $RunDir -and $pn -notmatch 'Security Alert' -and $f[3] -notmatch 'Security Alert') {
      $rp = Get-RunPids
      $path = try { (Get-Process -Id ([int]$f[1]) -ErrorAction Stop).Path } catch { '' }
      $hit = $rp.ContainsKey([int]$f[1]) -or ($path -like 'G:\OS2-stage\integ\*')
    }
    if (-not $hit -and $pn -match '^(WindowsTerminal|OpenConsole)$' -and (Test-RecentStart)) { $hit = $true }
    if ($hit) { $bad++; Trip "window pid=$($f[1]) proc=$pn title='$($f[3])'" }
    "{0} new window pid={1} proc={2} class={3} title='{4}'{5}" -f (Get-Date -Format 'HH:mm:ss.fff'), $f[1], $pn, $f[2], $f[3], $(if ($hit) { '  <-- TEST WINDOW' } else { '' }) | Out-File -Encoding utf8 -Append $Out
  }
  if ((Get-Date) -ge $nextFw) {
    $nextFw = (Get-Date).AddSeconds(2)
    $ev = try { Get-WinEvent -FilterHashtable @{ LogName = $fwLog; StartTime = $fwStart; Id = 2004, 2005, 2006, 2097, 2099, 2052, 2071 } -ErrorAction Stop } catch { @() }
    foreach ($e in $ev) { $bad++; Trip ("firewall event {0} at {1}: {2}" -f $e.Id, $e.TimeCreated, ($e.Message -split "`n")[0]) }
    if ($ev) { $fwStart = (Get-Date) }
    $fwTick++
    $n = if ($fwTick % 5) { $fwRules } else { try { (Get-NetFirewallRule -ErrorAction Stop | Measure-Object).Count } catch { -1 } }
    if ($fwRules -ge 0 -and $n -ge 0 -and $n -ne $fwRules) { $bad++; Trip "firewall rule count $fwRules -> $n"; $fwRules = $n }
  }
  Start-Sleep -Milliseconds 200
}
$res = if ($bad) { "FAIL: $bad test window(s) on the user's desktop" } else { "PASS: no test window on the user's desktop ($($seen.Count) other new windows)" }
$res | Out-File -Encoding utf8 -Append $Out
$res
if ($bad) { exit 1 } else { exit 0 }




