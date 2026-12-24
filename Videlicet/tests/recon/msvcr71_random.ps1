# Run with 32-bit PowerShell. This probe loads only the installed CRT, not Viz.
if ([IntPtr]::Size -ne 4) { throw 'Use SysWOW64/WindowsPowerShell/v1.0/powershell.exe' }
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class OriginalRandom {
    [DllImport("G:/viz/Tools/msvcr71.dll", CallingConvention=CallingConvention.Cdecl)]
    public static extern void srand(uint seed);
    [DllImport("G:/viz/Tools/msvcr71.dll", CallingConvention=CallingConvention.Cdecl)]
    public static extern int rand();
    public static void Check(uint seed) {
        srand(seed);
        uint state=seed;
        for(int i=0;i<10000;i++) {
            state=unchecked(state*0x343fdu+0x269ec3u);
            int expected=(int)((state>>16)&0x7fff);
            int actual=rand();
            if(actual!=expected) throw new Exception("CRT mismatch at seed="+seed+" index="+i);
        }
        Console.WriteLine("seed="+seed+" matched=10000 final_state="+state);
    }
}
'@
[OriginalRandom]::Check(0)
[OriginalRandom]::Check(1)
[OriginalRandom]::Check(10000)
[OriginalRandom]::Check([uint32]::MaxValue)
