# managed_smoke.ps1 - load the rebuilt SmoothInterface.dll in a 32-bit CLR 4 process and drive
# the managed surface the way GDIRadarFullSteps / ImageCutter do.
#
#   C:\Windows\SysWOW64\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File tests\managed_smoke.ps1
param([string]$Dll = "$PSScriptRoot\..\src\SmoothInterface\bin\Release\SmoothInterface.dll")
$ErrorActionPreference = "Stop"
if ([IntPtr]::Size -ne 4) { throw "run with the 32-bit PowerShell (SysWOW64)" }
$asm = [Reflection.Assembly]::LoadFrom((Resolve-Path $Dll))
"loaded $($asm.FullName), runtime $($asm.ImageRuntimeVersion)"

# Static reload check: on a machine without c:\Program Files\TWC the file is missing -> -4.
"loadColorValuesIfChanged = $([imagesmooth2.SmoothImage]::loadColorValuesIfChanged())"

# 64x48 image: a 20x16 block of rain colour index 2 of the built-in input palette
# (r=85, g=204, b=64), stored as int = R<<16 | G<<8 | B (bytes B,G,R,X in memory).
$w = 64; $h = 48
$pixels = New-Object int[] ($w * $h)
$rain = (85 -shl 16) -bor (204 -shl 8) -bor 64
for ($y = 16; $y -lt 32; $y++) { for ($x = 20; $x -lt 40; $x++) { $pixels[$y * $w + $x] = $rain } }

# Pointer-returning ProcessImage cannot be late-bound from PowerShell: call it from C#,
# copying the result like GDIRadarFullSteps.DoSmoothing (Marshal.Copy into the int[]).
$cp = New-Object CodeDom.Compiler.CompilerParameters
$cp.CompilerOptions = "/unsafe"
$null = $cp.ReferencedAssemblies.Add($asm.Location)
Add-Type -CompilerParameters $cp -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
using imagesmooth2;
public static class Smoke
{
    public static unsafe string Run(int[] scanlines, short w, short h, short radius, short scale, float round)
    {
        string s = "";
        using (SmoothImage img = new SmoothImage(scanlines, w, h, radius, scale, round, 0, 0, true))
        {
            byte* p = img.ProcessImage();
            for (int i = 0; i < 5; i++)
                s += string.Format("{0,-5} score {1,6} density {2,4}\n", (PrecipitationTypes)i,
                    img.GetPrecipitationScore((PrecipitationTypes)i), img.GetPrecipitationDensity((PrecipitationTypes)i));
            Marshal.Copy((IntPtr)p, scanlines, 0, w * h);
        }
        int opaque = 0;
        foreach (int v in scanlines) if ((v & unchecked((int)0xFF000000)) != 0) opaque++;
        return s + "opaque output pixels " + opaque;
    }
    public static unsafe int Empty(short w, short h)
    {
        byte[] bytes = new byte[w * h * 4];
        SmoothImage img = new SmoothImage(bytes, w, h, 0, 8, 0.5f, 0, 0, false);
        img.ProcessImage();
        int total = (int)img.GetPrecipitationScore(PrecipitationTypes.Total);
        img.Dispose();
        return total;
    }
}
"@
[Smoke]::Run($pixels, [int16]$w, [int16]$h, [int16]4, [int16]8, [single]0.5)
"empty image (byte[] ctor) total score $([Smoke]::Empty([int16]$w, [int16]$h))"
