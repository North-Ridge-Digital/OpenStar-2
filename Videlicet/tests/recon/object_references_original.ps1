param([Parameter(Mandatory=$true)][string]$Fixture,[string]$Binary='G:\viz\viz.exe')
$ErrorActionPreference='Stop'
if([IntPtr]::Size -ne 4){throw 'Use SysWOW64 WindowsPowerShell (32 bit).'}
# Original create_reference/get_reference leaf functions, and decrement/test
# instructions from delete_reference. The warning condition is captured from
# CPU flags; the diagnostic-printing and pool-close paths do not execute.
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
public static class ReferencesOriginal {
    [DllImport("kernel32")]static extern IntPtr VirtualAlloc(IntPtr p,UIntPtr n,uint t,uint f);
    [DllImport("kernel32")]static extern bool VirtualProtect(IntPtr p,UIntPtr n,uint f,out uint old);
    [DllImport("kernel32")]static extern bool VirtualFree(IntPtr p,UIntPtr n,uint t);
    [DllImport("kernel32")]static extern bool FlushInstructionCache(IntPtr process,IntPtr p,UIntPtr n);
    [UnmanagedFunctionPointer(CallingConvention.ThisCall)]delegate void Add(IntPtr self);
    [UnmanagedFunctionPointer(CallingConvention.ThisCall)]delegate int ReadOrDrop(IntPtr self);
    static int Offset(byte[] b,int rva,int length){
        int pe=BitConverter.ToInt32(b,0x3c),table=pe+24+BitConverter.ToUInt16(b,pe+20);
        for(int i=0;i<BitConverter.ToUInt16(b,pe+6);++i){int s=table+i*40,va=BitConverter.ToInt32(b,s+12),size=BitConverter.ToInt32(b,s+16);
            if(rva>=va && rva+length<=va+size)return BitConverter.ToInt32(b,s+20)+rva-va;}
        throw new Exception("Code outside section");
    }
    public static string Run(string binary,string fixture){
        byte[] file=File.ReadAllBytes(binary);
        using(SHA256 sha=SHA256.Create())if(BitConverter.ToString(sha.ComputeHash(file)).Replace("-","")!="1EDBE51D65A12A47556F64AFDD40A5CF4B2927B0BB145EE0CA28087A416E0D30")throw new Exception("Unexpected engine hash");
        IntPtr code=VirtualAlloc(IntPtr.Zero,(UIntPtr)64,0x3000,4),self=Marshal.AllocHGlobal(56);
        if(code==IntPtr.Zero){Marshal.FreeHGlobal(self);throw new Exception("Allocation failed");}
        int cases=0,failures=0;bool[] seen=new bool[65536];
        try{
            byte[] bytes=new byte[64];Array.Copy(file,Offset(file,0x1e1f80,6),bytes,0,6);Array.Copy(file,Offset(file,0x690d0,5),bytes,8,5);
            byte[] prefix={0x56,0x8b,0xf1};Array.Copy(prefix,0,bytes,16,3);
            Array.Copy(file,Offset(file,0x1e2227,12),bytes,19,12);
            byte[] suffix={0x0f,0x9c,0xc0,0x0f,0xb6,0xc0,0x5e,0xc3};Array.Copy(suffix,0,bytes,31,8);
            Marshal.Copy(bytes,0,code,64);uint old;if(!VirtualProtect(code,(UIntPtr)64,0x20,out old))throw new Exception("Protection failed");
            FlushInstructionCache(new IntPtr(-1),code,(UIntPtr)64);
            Add add=(Add)Marshal.GetDelegateForFunctionPointer(code,typeof(Add));
            ReadOrDrop read=(ReadOrDrop)Marshal.GetDelegateForFunctionPointer(IntPtr.Add(code,8),typeof(ReadOrDrop));
            ReadOrDrop drop=(ReadOrDrop)Marshal.GetDelegateForFunctionPointer(IntPtr.Add(code,16),typeof(ReadOrDrop));
            byte[] guard=new byte[56];for(int i=0;i<guard.Length;++i)guard[i]=0xa5;
            foreach(string line in File.ReadLines(fixture)){
                string[] f=line.Split('\t');if(f.Length!=4)throw new Exception("Bad fixture");
                short initial=Int16.Parse(f[0]);int index=unchecked((ushort)initial);if(seen[index])throw new Exception("Duplicate state");seen[index]=true;
                Marshal.Copy(guard,0,self,56);Marshal.WriteInt16(self,48,initial);
                add(self);int added=read(self),warning=drop(self),removed=read(self);
                if(added!=Int32.Parse(f[1]) || removed!=Int32.Parse(f[2]) || warning!=Int32.Parse(f[3]))++failures;
                for(int i=0;i<56;++i)if(i!=48 && i!=49 && Marshal.ReadByte(self,i)!=0xa5)throw new Exception("Counter touched neighboring fields");
                ++cases;
            }
            GC.KeepAlive(add);GC.KeepAlive(read);GC.KeepAlive(drop);
        }finally{VirtualFree(code,UIntPtr.Zero,0x8000);Marshal.FreeHGlobal(self);}
        string result="Original reference counter: states="+cases+" failures="+failures;
        if(cases!=65536 || failures!=0)throw new Exception(result);return result;
    }
}
'@
[ReferencesOriginal]::Run((Resolve-Path -LiteralPath $Binary).Path,(Resolve-Path -LiteralPath $Fixture).Path)
