param(
    [Parameter(Mandatory=$true)][string]$Fixture,
    [string]$Binary = 'G:\viz\plugin\imageClip.evp'
)
$ErrorActionPreference = 'Stop'
if ([IntPtr]::Size -ne 4) { throw 'Run under SysWOW64 WindowsPowerShell (32 bit).' }
# Only two relocation-free leaf helpers are copied, byte-for-byte, from the
# original module. No DLL imports, engine process, plugins or licenses execute.
# Their full disassembly is retained in build/recon/imageclip-*-lookup*.txt and
# imageclip-bracket.asm.txt. Both use only arguments, local branches and RET.
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
public static class ImageClipOriginal {
    [DllImport("kernel32", SetLastError=true)] static extern IntPtr VirtualAlloc(IntPtr address, UIntPtr size, uint type, uint protect);
    [DllImport("kernel32", SetLastError=true)] static extern bool VirtualProtect(IntPtr address, UIntPtr size, uint protect, out uint previous);
    [DllImport("kernel32", SetLastError=true)] static extern bool VirtualFree(IntPtr address, UIntPtr size, uint type);
    [UnmanagedFunctionPointer(CallingConvention.ThisCall)] delegate IntPtr Find(IntPtr self, int time, int closest);
    [UnmanagedFunctionPointer(CallingConvention.ThisCall)] delegate void Bracket(IntPtr self, int time, out int left, out int right);
    static int Rva(byte[] file, int rva, int size) {
        int pe=BitConverter.ToInt32(file,0x3c),count=BitConverter.ToUInt16(file,pe+6);
        int table=pe+24+BitConverter.ToUInt16(file,pe+20);
        for(int i=0;i<count;++i) {
            int section=table+i*40,va=BitConverter.ToInt32(file,section+12),rawSize=BitConverter.ToInt32(file,section+16);
            if(rva>=va && rva+size<=va+rawSize) return BitConverter.ToInt32(file,section+20)+rva-va;
        }
        throw new Exception("Native helper outside file section");
    }
    static IntPtr Copy(byte[] file,int rva,int size) {
        int offset=Rva(file,rva,size);
        IntPtr memory=VirtualAlloc(IntPtr.Zero,(UIntPtr)size,0x3000,4);
        if(memory==IntPtr.Zero) throw new Exception("VirtualAlloc failed");
        Marshal.Copy(file,offset,memory,size);uint old;
        if(!VirtualProtect(memory,(UIntPtr)size,0x20,out old)) {
            VirtualFree(memory,UIntPtr.Zero,0x8000);throw new Exception("VirtualProtect failed");
        }
        return memory;
    }
    public static string Run(string binary,string fixture) {
        byte[] file=File.ReadAllBytes(binary);
        using(SHA256 sha=SHA256.Create()) {
            string hash=BitConverter.ToString(sha.ComputeHash(file)).Replace("-","");
            if(hash!="252A8B03F2D23C4B557E4638CDF9A1C7FDE790915BF6E324103F4A03E529CD88")
                throw new Exception("Unexpected imageClip binary: "+hash);
        }
        IntPtr findCode=IntPtr.Zero,bracketCode=IntPtr.Zero,self=IntPtr.Zero,entries=IntPtr.Zero;
        int samples=0,failures=0;string firstFailure="";
        try {
            findCode=Copy(file,0x5390,0xce);bracketCode=Copy(file,0x5580,0xe0);
            Find find=(Find)Marshal.GetDelegateForFunctionPointer(findCode,typeof(Find));
            Bracket bracket=(Bracket)Marshal.GetDelegateForFunctionPointer(bracketCode,typeof(Bracket));
            self=Marshal.AllocHGlobal(3676);Marshal.Copy(new byte[3676],0,self,3676);
            foreach(string line in File.ReadLines(fixture)) {
                if(line.Length==0) continue;
                string[] f=line.Split('\t');if(f.Length!=9) throw new Exception("Invalid fixture");
                int capacity=Int32.Parse(f[1]);if(capacity<1 || capacity>10000) throw new Exception("Unsafe fixture capacity");
                string[] times=f[2].Length==0?new string[0]:f[2].Split(',');
                if(times.Length>capacity) throw new Exception("Fixture exceeds allocated list");
                entries=Marshal.AllocHGlobal(264*capacity);Marshal.Copy(new byte[264*capacity],0,entries,264*capacity);
                for(int i=0;i<capacity;++i) Marshal.WriteInt32(entries,i*264+260,i<times.Length?Int32.Parse(times[i]):-1);
                Marshal.WriteInt32(self,3588,entries.ToInt32());Marshal.WriteInt32(self,3592,capacity);
                Marshal.WriteInt32(self,56,Int32.Parse(f[5]));
                int query=Int32.Parse(f[3]),closest=Int32.Parse(f[4]);
                IntPtr result=find(self,query,closest);
                int index=result==IntPtr.Zero?-1:(result.ToInt32()-entries.ToInt32())/264;
                int left,right;bracket(self,query,out left,out right);
                if(index!=Int32.Parse(f[6]) || left!=Int32.Parse(f[7]) || right!=Int32.Parse(f[8])) {
                    ++failures;
                    if(firstFailure.Length==0) firstFailure=" case="+f[0]+" query="+query+" closest="+closest+" on_time="+f[5]+
                        " native="+index+","+left+","+right+" expected="+f[6]+","+f[7]+","+f[8];
                }
                ++samples;Marshal.FreeHGlobal(entries);entries=IntPtr.Zero;
            }
            GC.KeepAlive(find);GC.KeepAlive(bracket);
        } finally {
            if(entries!=IntPtr.Zero) Marshal.FreeHGlobal(entries);
            if(self!=IntPtr.Zero) Marshal.FreeHGlobal(self);
            if(findCode!=IntPtr.Zero) VirtualFree(findCode,UIntPtr.Zero,0x8000);
            if(bracketCode!=IntPtr.Zero) VirtualFree(bracketCode,UIntPtr.Zero,0x8000);
        }
        if(samples==0 || failures!=0) throw new Exception("samples="+samples+" failures="+failures+firstFailure);
        return "Original imageClip lookup/bracket machine code: samples="+samples+" failures="+failures;
    }
}
'@
[ImageClipOriginal]::Run((Resolve-Path -LiteralPath $Binary).Path,(Resolve-Path -LiteralPath $Fixture).Path)
