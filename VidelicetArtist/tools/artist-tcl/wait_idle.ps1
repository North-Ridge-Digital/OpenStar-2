# The Artist test sessions send REAL mouse and keyboard input (SendInput) and move the pointer. They must not run while somebody is working on the machine: this waits until the
# keyboard and the mouse have been idle for -IdleSeconds (a user's input resets the clock; the sessions' own input only starts afterwards), up to -WaitMinutes, and returns $true
# when it is safe to start, $false when the machine stayed busy. ARTIST_SKIP_IDLE_CHECK=1 skips the check (an unattended machine).
param([int]$IdleSeconds = 120, [int]$WaitMinutes = 0)
if ($env:ARTIST_SKIP_IDLE_CHECK -eq "1") { return $true }
Add-Type -ErrorAction SilentlyContinue @"
using System;
using System.Runtime.InteropServices;
public class ArtistIdleProbe {
  [StructLayout(LayoutKind.Sequential)] struct LASTINPUTINFO { public uint cbSize; public uint dwTime; }
  [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LASTINPUTINFO p);
  public static double IdleSeconds() { var i = new LASTINPUTINFO(); i.cbSize = (uint)Marshal.SizeOf(i); GetLastInputInfo(ref i); return (Environment.TickCount - (int)i.dwTime) / 1000.0; }
}
"@
$deadline = (Get-Date).AddMinutes($WaitMinutes)
while ($true) {
    $idle = [ArtistIdleProbe]::IdleSeconds()
    if ($idle -ge $IdleSeconds) { return $true }
    if ((Get-Date) -ge $deadline) {
        Write-Output ("the machine is in use (last keyboard or mouse input {0:N0} s ago, {1} s needed): not starting a session that sends real input" -f $idle, $IdleSeconds)
        return $false
    }
    Start-Sleep -Seconds 5
}
