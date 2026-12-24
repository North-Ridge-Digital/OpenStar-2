# Diagnostic only. Original isolated vizGeo TIFF wrapper, not Viz Engine.
param([Parameter(Mandatory=$true)][string]$Fixture)
$ErrorActionPreference='Stop'
if([IntPtr]::Size -ne 4) { throw 'Use SysWOW64/WindowsPowerShell/v1.0/powershell.exe' }
if((Get-FileHash 'G:/viz/vizGeo.dll' -Algorithm SHA256).Hash -ne '6F67F297FFB83D22067F3001C8503FB1AF7245FFFC422E06C9E70A8DD76D6A9E') {
    throw 'Unexpected original DLL hash'
}
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
public static class OriginalTiffImage {
    [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Unicode)]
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
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl,CharSet=CharSet.Ansi)]
    static extern IntPtr vizGeoTiffOpen(string path);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    static extern void vizGeoTiffGetSize(IntPtr image,out int width,out int height);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    static extern int vizGeoTIFFReadRGBAImage(IntPtr image,int width,int height,IntPtr raster);
    [DllImport("G:/viz/vizGeo.dll",CallingConvention=CallingConvention.Cdecl)]
    static extern void vizGeoTIFFClose(ref IntPtr image);
    public static void Run(string fixture) {
        ACTCTX context=new ACTCTX();context.size=(uint)Marshal.SizeOf(typeof(ACTCTX));
        context.source="G:/viz/viz.exe.manifest";
        IntPtr activation=CreateActCtx(ref context);
        if(activation==new IntPtr(-1)) throw new Exception("CreateActCtx failed");
        UIntPtr cookie;
        if(!ActivateActCtx(activation,out cookie)) {ReleaseActCtx(activation);throw new Exception("ActivateActCtx failed");}
        try {Compare(fixture);} finally {DeactivateActCtx(0,cookie);ReleaseActCtx(activation);}
    }
    [System.Runtime.CompilerServices.MethodImpl(System.Runtime.CompilerServices.MethodImplOptions.NoInlining)]
    static void Compare(string fixture) {
        int cases=0,failures=0;long bytes=0,differing=0;
        foreach(string line in File.ReadLines(fixture)) {
            string[] fields=line.Split('\t');
            if(fields.Length!=4) throw new Exception("Invalid fixture row");
            IntPtr image=vizGeoTiffOpen(fields[0]),raster=IntPtr.Zero;
            if(image==IntPtr.Zero) throw new Exception("Original open failed: "+fields[0]);
            try {
                int width,height;vizGeoTiffGetSize(image,out width,out height);
                if(width!=int.Parse(fields[1]) || height!=int.Parse(fields[2])) throw new Exception("Dimension mismatch");
                int count=checked(width*height*4);
                byte[] expected=File.ReadAllBytes(fields[3]),actual=new byte[count];
                if(expected.Length!=count) throw new Exception("Fixture size mismatch");
                raster=Marshal.AllocHGlobal(count);
                Marshal.Copy(actual,0,raster,count);
                if(vizGeoTIFFReadRGBAImage(image,width,height,raster)==0) throw new Exception("Original read failed: "+fields[0]);
                Marshal.Copy(raster,actual,0,count);
                int errors=0,maxDelta=0;
                for(int i=0;i<count;++i) if(actual[i]!=expected[i]) {++errors;maxDelta=Math.Max(maxDelta,Math.Abs((int)actual[i]-expected[i]));}
                if(errors!=0) {
                    ++failures;Console.WriteLine("MISMATCH "+fields[0]+" bytes="+errors+" max_delta="+maxDelta);
                    Console.WriteLine("  original="+BitConverter.ToString(actual,0,Math.Min(count,32)));
                    Console.WriteLine("  expected="+BitConverter.ToString(expected,0,Math.Min(count,32)));
                }
                ++cases;bytes+=count;differing+=errors;
            } finally {
                if(raster!=IntPtr.Zero) Marshal.FreeHGlobal(raster);
                vizGeoTIFFClose(ref image);
                if(image!=IntPtr.Zero) throw new Exception("Original close did not clear handle");
            }
        }
        Console.WriteLine("cases="+cases+" bytes="+bytes+" failures="+failures+" differing_bytes="+differing);
        if(failures!=0) throw new Exception("TIFF original comparison failed");
    }
}
'@
[OriginalTiffImage]::Run((Resolve-Path -LiteralPath $Fixture).Path)
