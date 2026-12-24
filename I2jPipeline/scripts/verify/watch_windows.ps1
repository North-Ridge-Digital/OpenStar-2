# watch_windows.ps1 -- fail if a test run shows a window on the user's desktop.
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
param([double]$Seconds = 30, [string]$Out = "watch_windows.log")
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
$testProc = '^(I2JPipeline|I2jPipeline|hiddesk|python|pythonw|gst-.*|Test.*|UdpMcTester|I2jPipelineUtil|drmingw)$'
$testTitle = 'Security Alert|shared Memory|run as administrator|I2JPipeline|I2jPipeline|hiddesk'
"watch start $(Get-Date -Format o), $($base.Count) windows already visible" | Out-File -Encoding utf8 $Out
$end = (Get-Date).AddSeconds($Seconds)
while ((Get-Date) -lt $end) {
  foreach ($w in [I2jWin]::Visible()) {
    $f = $w -split "`t"
    if ($base.ContainsKey($f[0]) -or $seen.ContainsKey($f[0])) { continue }
    $seen[$f[0]] = 1
    $pn = try { (Get-Process -Id ([int]$f[1]) -ErrorAction Stop).ProcessName } catch { '?' }
    $hit = ($pn -match $testProc) -or ($f[3] -match $testTitle)
    if ($hit) { $bad++ }
    "{0} new window pid={1} proc={2} class={3} title='{4}'{5}" -f (Get-Date -Format 'HH:mm:ss.fff'), $f[1], $pn, $f[2], $f[3], $(if ($hit) { '  <-- TEST WINDOW' } else { '' }) | Out-File -Encoding utf8 -Append $Out
  }
  Start-Sleep -Milliseconds 200
}
$res = if ($bad) { "FAIL: $bad test window(s) on the user's desktop" } else { "PASS: no test window on the user's desktop ($($seen.Count) other new windows)" }
$res | Out-File -Encoding utf8 -Append $Out
$res
if ($bad) { exit 1 } else { exit 0 }
