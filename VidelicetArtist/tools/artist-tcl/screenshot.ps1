# Saves a PNG of every visible top-level window of a process (PrintWindow) and one of the whole screen (CopyFromScreen).
# usage: screenshot.ps1 -ProcessId <pid> -OutDir <dir> [-Name shot]
# Writes <OutDir>\<Name>_screen.png and <OutDir>\<Name>_win<N>.png (+ a line per window: handle, title, rectangle).
param(
    [Parameter(Mandatory = $true)][int]$ProcessId,
    [Parameter(Mandatory = $true)][string]$OutDir,
    [string]$Name = "shot",
    [switch]$ScreenOnly   # only the screen copy: PrintWindow sends WM_PRINT to the process, which a busy UI answers late
)
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class ArtistWin {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc p, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll", CharSet = CharSet.Auto)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    public static List<IntPtr> Windows(uint pid) {
        var list = new List<IntPtr>();
        EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid && IsWindowVisible(h)) list.Add(h); return true; }, IntPtr.Zero);
        return list;
    }
    public static string Title(IntPtr h) { var sb = new StringBuilder(256); GetWindowText(h, sb, 256); return sb.ToString(); }
}
"@
New-Item -ItemType Directory -Force $OutDir | Out-Null
$n = 0
foreach ($h in $(if ($ScreenOnly) { @() } else { [ArtistWin]::Windows([uint32]$ProcessId) })) {
    $r = New-Object ArtistWin+RECT
    [void][ArtistWin]::GetWindowRect($h, [ref]$r)
    $w = $r.Right - $r.Left; $hgt = $r.Bottom - $r.Top
    "window 0x{0:X} '{1}' {2}x{3} at {4},{5}" -f $h.ToInt64(), [ArtistWin]::Title($h), $w, $hgt, $r.Left, $r.Top
    if ($w -lt 2 -or $hgt -lt 2) { continue }
    $bmp = New-Object System.Drawing.Bitmap $w, $hgt
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $dc = $g.GetHdc()
    [void][ArtistWin]::PrintWindow($h, $dc, 2)
    $g.ReleaseHdc($dc); $g.Dispose()
    $bmp.Save((Join-Path $OutDir ("{0}_win{1}.png" -f $Name, $n)), [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    $n++
}
$sw = [ArtistWin]::GetSystemMetrics(0); $sh = [ArtistWin]::GetSystemMetrics(1)
$bmp = New-Object System.Drawing.Bitmap $sw, $sh
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen(0, 0, 0, 0, $bmp.Size)
$g.Dispose()
$bmp.Save((Join-Path $OutDir ("{0}_screen.png" -f $Name)), [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
"saved $n window image(s) and the screen ($sw x $sh)"
