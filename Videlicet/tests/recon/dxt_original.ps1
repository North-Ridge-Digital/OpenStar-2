param([Parameter(Mandatory=$true)][string]$Fixture,[string]$Binary='G:\viz\viz.exe')
$ErrorActionPreference='Stop'
if ([IntPtr]::Size -ne 4) { throw 'Use SysWOW64 WindowsPowerShell (32 bit).' }
# Copy the audited call closure without running the engine entry point.
# Audited compressor call closure: GetMinMaxColors, EmitColorIndices,
# EmitAlphaIndices, and the successful security-cookie check. No GPU/API calls.
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
public static class DxtOriginal {
    [DllImport("kernel32",SetLastError=true)] static extern IntPtr VirtualAlloc(IntPtr address,UIntPtr size,uint type,uint protect);
    [DllImport("kernel32")] static extern bool VirtualProtect(IntPtr address,UIntPtr size,uint protect,out uint old);
    [DllImport("kernel32")] static extern bool VirtualFree(IntPtr address,UIntPtr size,uint type);
    static int Offset(byte[] file,int address,int size) {
        int pe=BitConverter.ToInt32(file,0x3c),count=BitConverter.ToUInt16(file,pe+6);
        int table=pe+24+BitConverter.ToUInt16(file,pe+20),rva=address-0x400000;
        for(int i=0;i<count;++i){int s=table+40*i,va=BitConverter.ToInt32(file,s+12),length=BitConverter.ToInt32(file,s+16);
            if(rva>=va && rva+size<=va+length)return BitConverter.ToInt32(file,s+20)+rva-va;}
        throw new Exception("Code outside section");
    }
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Compress(IntPtr input,IntPtr output,int width,int height,out int bytes);
    static byte[] Hex(string s) {
        if(s.Length%2!=0) throw new Exception("Odd hex extent");
        byte[] b=new byte[s.Length/2];for(int i=0;i<b.Length;++i)b[i]=Convert.ToByte(s.Substring(i*2,2),16);return b;
    }
    public static string Run(string binary,string fixture) {
        byte[] file=File.ReadAllBytes(binary);
        using(SHA256 sha=SHA256.Create()) {
            string hash=BitConverter.ToString(sha.ComputeHash(file)).Replace("-","");
            if(hash!="1EDBE51D65A12A47556F64AFDD40A5CF4B2927B0BB145EE0CA28087A416E0D30") throw new Exception("Unexpected engine hash: "+hash);
        }
        const int start=0x5be080,end=0x7ad0eb;
        IntPtr module=VirtualAlloc(IntPtr.Zero,(UIntPtr)(end-start),0x3000,4);
        if(module==IntPtr.Zero)throw new Exception("Allocation failed");
        IntPtr globals=Marshal.AllocHGlobal(8);
        int cases=0,failures=0;long bytes=0;string first="";
        try {
            // Relative call displacements stay unchanged. Only the two absolute
            // global addresses are relocated; arithmetic/instructions are intact.
            Marshal.WriteInt32(globals,0,unchecked((int)0xbb40e64e));Marshal.WriteInt32(globals,4,0);
            byte[] code=new byte[end-start];for(int i=0;i<code.Length;++i)code[i]=0xcc;
            int[,] ranges={{0x5be080,0x5be950},{0x5be950,0x5bebcb},{0x5bff60,0x5c0155},{0x5c0160,0x5c038b},{0x7ad0dc,0x7ad0eb}};
            for(int r=0;r<ranges.GetLength(0);++r){int a=ranges[r,0],size=ranges[r,1]-a;Array.Copy(file,Offset(file,a,size),code,a-start,size);}
            int cookieRefs=0,cursorRefs=0;
            for(int i=0;i+4<=code.Length;++i){int old=BitConverter.ToInt32(code,i);
                if(old==0xb494d8 || old==0xf99868){byte[] replacement=BitConverter.GetBytes(IntPtr.Add(globals,old==0xb494d8?0:4).ToInt32());
                    Array.Copy(replacement,0,code,i,4);if(old==0xb494d8)++cookieRefs;else ++cursorRefs;i+=3;}}
            if(cookieRefs!=4 || cursorRefs!=37)throw new Exception("Unexpected relocation counts: "+cookieRefs+","+cursorRefs);
            Marshal.Copy(code,0,module,code.Length);uint previous;
            if(!VirtualProtect(module,(UIntPtr)code.Length,0x20,out previous))throw new Exception("Executable protection failed");
            Compress dxt1=(Compress)Marshal.GetDelegateForFunctionPointer(IntPtr.Add(module,0x5bff60-start),typeof(Compress));
            Compress dxt5=(Compress)Marshal.GetDelegateForFunctionPointer(IntPtr.Add(module,0x5c0160-start),typeof(Compress));
            foreach(string line in File.ReadLines(fixture)) {
                string[] f=line.Split('\t');if(f.Length!=5)throw new Exception("Bad fixture");
                int w=Int32.Parse(f[0]),h=Int32.Parse(f[1]),mode=Int32.Parse(f[2]);
                if(w<4 || h<4 || w>4096 || h>4096 || w%4!=0 || h%4!=0 || (mode!=1 && mode!=3))throw new Exception("Unsafe fixture");
                byte[] input=Hex(f[3]),expected=Hex(f[4]);int extent=w*h/(mode==1?2:1);
                if(input.Length!=w*h*4 || expected.Length!=extent)throw new Exception("Wrong extent");
                IntPtr src=Marshal.AllocHGlobal(input.Length),dst=Marshal.AllocHGlobal(extent+16);
                try {
                    Marshal.Copy(input,0,src,input.Length);byte[] guarded=new byte[extent+16];
                    for(int i=0;i<guarded.Length;++i)guarded[i]=0xcd;Marshal.Copy(guarded,0,dst,guarded.Length);
                    int count;(mode==1?dxt1:dxt5)(src,dst,w,h,out count);
                    Marshal.Copy(dst,guarded,0,guarded.Length);bool mismatch=count!=extent;
                    for(int i=0;i<extent;++i)mismatch|=guarded[i]!=expected[i];
                    for(int i=extent;i<guarded.Length;++i)if(guarded[i]!=0xcd)throw new Exception("Native output overrun");
                    if(mismatch){++failures;if(first.Length==0)first=" first case="+cases+" mode="+mode;}
                    ++cases;bytes+=extent;
                }finally{Marshal.FreeHGlobal(src);Marshal.FreeHGlobal(dst);}
            }
            GC.KeepAlive(dxt1);GC.KeepAlive(dxt5);
        }finally{Marshal.FreeHGlobal(globals);VirtualFree(module,UIntPtr.Zero,0x8000);}
        string result="Original CPU DXT: cases="+cases+" bytes="+bytes+" failures="+failures+first;
        if(cases==0 || failures!=0)throw new Exception(result);return result;
    }
}
'@
[DxtOriginal]::Run((Resolve-Path -LiteralPath $Binary).Path,(Resolve-Path -LiteralPath $Fixture).Path)
