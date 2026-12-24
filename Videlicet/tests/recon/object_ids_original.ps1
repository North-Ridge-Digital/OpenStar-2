param([Parameter(Mandatory=$true)][string]$Fixture,[string]$Binary='G:\viz\viz.exe')
$ErrorActionPreference='Stop'
if([IntPtr]::Size -ne 4){throw 'Use SysWOW64 WindowsPowerShell (32 bit).'}
# Execute only OBJECTBASE constructor's ID-search state machine, 5E234C..5E23D3.
# The fragment has no calls. An ABI wrapper supplies preserved registers; only
# absolute global addresses are relocated. Allocation/mutex/constructor imports
# do not execute. This does not independently validate those surrounding paths.
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
public static class ObjectIdsOriginal {
    [DllImport("kernel32")]static extern IntPtr VirtualAlloc(IntPtr p,UIntPtr n,uint t,uint f);
    [DllImport("kernel32")]static extern bool VirtualProtect(IntPtr p,UIntPtr n,uint f,out uint old);
    [DllImport("kernel32")]static extern bool VirtualFree(IntPtr p,UIntPtr n,uint t);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int SelectId(IntPtr self);
    static int Offset(byte[] b,int rva,int length){
        int pe=BitConverter.ToInt32(b,0x3c),table=pe+24+BitConverter.ToUInt16(b,pe+20);
        for(int i=0;i<BitConverter.ToUInt16(b,pe+6);++i){int s=table+i*40,va=BitConverter.ToInt32(b,s+12),size=BitConverter.ToInt32(b,s+16);
            if(rva>=va && rva+length<=va+size)return BitConverter.ToInt32(b,s+20)+rva-va;}
        throw new Exception("Fragment outside section");
    }
    public static string Run(string binary,string fixture){
        byte[] file=File.ReadAllBytes(binary);
        using(SHA256 sha=SHA256.Create())if(BitConverter.ToString(sha.ComputeHash(file)).Replace("-","")!="1EDBE51D65A12A47556F64AFDD40A5CF4B2927B0BB145EE0CA28087A416E0D30")throw new Exception("Unexpected engine hash");
        IntPtr code=IntPtr.Zero,globals=Marshal.AllocHGlobal(20),self=Marshal.AllocHGlobal(48);
        int cases=0,failures=0;string first="";
        try {
            byte[] prefix={0x53,0x55,0x56,0x57,0x8b,0x74,0x24,0x14,0x31,0xdb};
            byte[] suffix={0x8b,0x46,0x28,0x5f,0x5e,0x5d,0x5b,0xc3};
            const int size=0x5e23d3-0x5e234c;
            byte[] native=new byte[size];Array.Copy(file,Offset(file,0x1e234c,size),native,0,size);
            int[] addresses={0xf96490,0xf96494,0xf96484,0xf96488,0xabe4bc};int[] counts=new int[5];
            for(int i=0;i+4<=size;++i){int address=BitConverter.ToInt32(native,i),index=Array.IndexOf(addresses,address);
                if(index>=0){Array.Copy(BitConverter.GetBytes(IntPtr.Add(globals,index*4).ToInt32()),0,native,i,4);++counts[index];i+=3;}}
            if(String.Join(",",counts)!="1,2,6,3,3")throw new Exception("Unexpected relocation counts: "+String.Join(",",counts));
            byte[] bytes=new byte[prefix.Length+size+suffix.Length];Array.Copy(prefix,bytes,prefix.Length);Array.Copy(native,0,bytes,prefix.Length,size);Array.Copy(suffix,0,bytes,prefix.Length+size,suffix.Length);
            code=VirtualAlloc(IntPtr.Zero,(UIntPtr)bytes.Length,0x3000,4);if(code==IntPtr.Zero)throw new Exception("Allocation failed");
            Marshal.Copy(bytes,0,code,bytes.Length);uint old;if(!VirtualProtect(code,(UIntPtr)bytes.Length,0x20,out old))throw new Exception("Protection failed");
            SelectId select=(SelectId)Marshal.GetDelegateForFunctionPointer(code,typeof(SelectId));
            foreach(string line in File.ReadLines(fixture)){
                string[] f=line.Split('\t');if(f.Length!=9)throw new Exception("Bad fixture");
                int cap=Int32.Parse(f[0]),maximum=Int32.Parse(f[1]),seek=Int32.Parse(f[2]),last=Int32.Parse(f[3]);
                if(cap<2 || cap>10000 || f[4].Length!=cap || maximum<1 || maximum>1000000 || seek<0 || seek>1000000 || last<0 || last>1000000)throw new Exception("Unsafe fixture");
                bool terminates=false;int probe=seek;
                for(int i=0;i<=cap;++i){probe%=cap;if(probe==0)probe=1;if(f[4][probe]=='0' || probe+1==last){terminates=true;break;}++probe;}
                if(!terminates)throw new Exception("Native scan would not terminate");
                IntPtr slots=Marshal.AllocHGlobal(cap*4);
                try{
                    for(int i=0;i<cap;++i){if(f[4][i]!='0' && f[4][i]!='1')throw new Exception("Bad occupancy");Marshal.WriteInt32(slots,i*4,f[4][i]=='0'?0:1);}
                    Marshal.WriteInt32(globals,0,slots.ToInt32());Marshal.WriteInt32(globals,4,cap);Marshal.WriteInt32(globals,8,seek);Marshal.WriteInt32(globals,12,last);Marshal.WriteInt32(globals,16,maximum);
                    int id=select(self),newMax=Marshal.ReadInt32(globals,16),newSeek=Marshal.ReadInt32(globals,8),newLast=Marshal.ReadInt32(globals,12);
                    if(id!=Int32.Parse(f[5]) || newMax!=Int32.Parse(f[6]) || newSeek!=Int32.Parse(f[7]) || newLast!=Int32.Parse(f[8])){++failures;if(first.Length==0)first=" first="+cases;}
                    ++cases;
                }finally{Marshal.FreeHGlobal(slots);}
            }
            GC.KeepAlive(select);
        }finally{if(code!=IntPtr.Zero)VirtualFree(code,UIntPtr.Zero,0x8000);Marshal.FreeHGlobal(globals);Marshal.FreeHGlobal(self);}
        string result="Original object-ID selection: cases="+cases+" failures="+failures+first;if(cases==0 || failures!=0)throw new Exception(result);return result;
    }
}
'@
[ObjectIdsOriginal]::Run((Resolve-Path -LiteralPath $Binary).Path,(Resolve-Path -LiteralPath $Fixture).Path)
