# Diagnostic only: run in 32-bit PowerShell. Loads vizGeo.dll, not Viz Engine.
param([Parameter(Mandatory=$true)][string]$Fixture)
$ErrorActionPreference='Stop'
if([IntPtr]::Size -ne 4) { throw 'Use SysWOW64/WindowsPowerShell/v1.0/powershell.exe' }
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Globalization;
using System.Runtime.InteropServices;
public static class OriginalGeoTiff {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct ACTCTX {
        public uint size, flags;
        public string source;
        public ushort architecture, language;
        public string assemblyDirectory, resource, application;
        public IntPtr module;
    }
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern IntPtr CreateActCtx(ref ACTCTX context);
    [DllImport("kernel32",SetLastError=true)]
    static extern bool ActivateActCtx(IntPtr context,out UIntPtr cookie);
    [DllImport("kernel32")] static extern bool DeactivateActCtx(uint flags,UIntPtr cookie);
    [DllImport("kernel32")] static extern void ReleaseActCtx(IntPtr context);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    static extern IntPtr openGTiffData(IntPtr data,string root);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    static extern void freeGTiffHandle(IntPtr handle);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    [return:MarshalAs(UnmanagedType.I1)]
    static extern bool llz2rsGTiff(IntPtr handle,IntPtr data,int width,int height,
        double lon,double lat,double z,ref float x,ref float y,ref float h);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    [return:MarshalAs(UnmanagedType.I1)]
    static extern bool rs2llzGTiff(IntPtr handle,IntPtr data,int width,int height,
        float x,float y,float z,ref double lon,ref double lat,ref double h);
    static double Number(string s) {return double.Parse(s,CultureInfo.InvariantCulture);}
    public static void Run(string path) {
        ACTCTX context=new ACTCTX();context.size=(uint)Marshal.SizeOf(typeof(ACTCTX));
        context.source="G:/viz/viz.exe.manifest";
        IntPtr activation=CreateActCtx(ref context);
        if(activation==new IntPtr(-1)) throw new Exception("CreateActCtx: "+Marshal.GetLastWin32Error());
        UIntPtr cookie;
        if(!ActivateActCtx(activation,out cookie)) throw new Exception("ActivateActCtx failed");
        try { Compare(path); }
        finally {DeactivateActCtx(0,cookie);ReleaseActCtx(activation);}
    }
    // Separate method ensures the CRT activation context exists before imports resolve.
    [System.Runtime.CompilerServices.MethodImpl(System.Runtime.CompilerServices.MethodImplOptions.NoInlining)]
    static void Compare(string path) {
        IntPtr data=Marshal.AllocHGlobal(488),handle=IntPtr.Zero;
        int cases=0,samples=0,failures=0;string name="";double maxForward=0,maxInverse=0;
        try {
            foreach(string line in File.ReadLines(path)) {
                string[] p=line.Split('\t');
                if(p[0]=="CASE") {
                    if(handle!=IntPtr.Zero) {freeGTiffHandle(handle);handle=IntPtr.Zero;}
                    name=p[1];byte[] bytes=new byte[488];
                    for(int i=0;i<488;i++) bytes[i]=Convert.ToByte(p[2].Substring(i*2,2),16);
                    // CachedGeotiff keys by pointer and changeID; same allocation
                    // across cases must invalidate the original projection cache.
                    Array.Copy(BitConverter.GetBytes(++cases),0,bytes,4,4);
                    Marshal.Copy(bytes,0,data,488);
                    handle=openGTiffData(data,"G:/viz/plugin/data");
                    if(handle==IntPtr.Zero) throw new Exception("openGTiffData failed: "+name);
                    // copyGTiffToDefn itself may replace changeID; invalidate
                    // AFTER opening as well, including defnValid-zero cases.
                    Marshal.WriteInt32(data,4,1000000+cases);
                    continue;
                }
                int width=int.Parse(p[1]),height=int.Parse(p[2]);
                double a=Number(p[3]),b=Number(p[4]),x=0,y=0,z=0;bool actual;
                // GeoRef's normalized API clears outputs before the DLL call.
                // C# out locals alone do not reproduce that on each iteration.
                if(p[0]=="F") {
                    float fx=0,fy=0,fz=0;actual=llz2rsGTiff(handle,data,width,height,a,b,1000,ref fx,ref fy,ref fz);
                    x=fx;y=fy;z=fz;
                } else {
                    actual=rs2llzGTiff(handle,data,width,height,(float)a,(float)b,1000,ref x,ref y,ref z);
                }
                bool expected=p[5]=="1";
                double error=Math.Max(Math.Abs(x-Number(p[6])),Math.Abs(y-Number(p[7])));
                if(p[0]=="F") maxForward=Math.Max(maxForward,error);else maxInverse=Math.Max(maxInverse,error);
                double tolerance=p[0]=="F" ? 0.000002 : 0.0000002;
                if(actual!=expected || double.IsNaN(error) || error>tolerance || z!=0) {
                    if(failures++<20) Console.WriteLine("MISMATCH "+name+" "+line+" actual="+actual+" x="+x.ToString("R",CultureInfo.InvariantCulture)+" y="+y.ToString("R",CultureInfo.InvariantCulture));
                }
                ++samples;
            }
        } finally {
            if(handle!=IntPtr.Zero) freeGTiffHandle(handle);
            Marshal.FreeHGlobal(data);
        }
        Console.WriteLine("cases="+cases+" samples="+samples+" failures="+failures+
            " max_forward="+maxForward.ToString("R",CultureInfo.InvariantCulture)+
            " max_inverse="+maxInverse.ToString("R",CultureInfo.InvariantCulture));
        if(failures!=0) throw new Exception("Original vizGeo mismatches: "+failures);
    }
}
'@
[OriginalGeoTiff]::Run((Resolve-Path -LiteralPath $Fixture).Path)
