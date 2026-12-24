param([Parameter(Mandatory=$true)][string]$Fixture,[string]$Binary='G:\viz\plugin\imageClip.evp',[ValidateSet(0,1)][int]$Sse2=0)
$ErrorActionPreference='Stop'
if([IntPtr]::Size -ne 4){throw 'Use SysWOW64 WindowsPowerShell.'}
Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
public static class MipOracle {
 [DllImport("kernel32",SetLastError=true)] static extern IntPtr VirtualAlloc(IntPtr address,UIntPtr size,uint type,uint protection);
 [DllImport("kernel32")] static extern bool VirtualProtect(IntPtr address,UIntPtr size,uint protection,out uint old);
 [DllImport("kernel32")] static extern bool VirtualFree(IntPtr address,UIntPtr size,uint type);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Scale(int c,int w,int h,IntPtr src,int ow,int oh,IntPtr dst);
 static void Copy(byte[] file,IntPtr memory,int rva,int length) {
  int pe=BitConverter.ToInt32(file,60),table=pe+24+BitConverter.ToUInt16(file,pe+20);
  for(int i=0;i<BitConverter.ToUInt16(file,pe+6);++i) {
   int s=table+i*40,va=BitConverter.ToInt32(file,s+12),size=BitConverter.ToInt32(file,s+16);
   if(rva>=va && rva+length<=va+size) {Marshal.Copy(file,BitConverter.ToInt32(file,s+20)+rva-va,IntPtr.Add(memory,rva),length);return;}
  }
  throw new Exception("range outside module");
 }
 public static string Run(string binary,string fixture,int sse2) {
  byte[] file=File.ReadAllBytes(binary);
  using(var sha=SHA256.Create())if(BitConverter.ToString(sha.ComputeHash(file)).Replace("-","")!="252A8B03F2D23C4B557E4638CDF9A1C7FDE790915BF6E324103F4A03E529CD88")throw new Exception("unexpected plugin");
  // Map only audited resampler, jump table, ftol helper and half constant at
  // original addresses. No imports, DLL entry point, engine or license execute.
  IntPtr memory=VirtualAlloc(new IntPtr(0x10000000),(UIntPtr)0x20000,0x3000,4);
  if(memory!=new IntPtr(0x10000000))throw new Exception("preferred address unavailable");
  long bytes=0,different=0;int cases=0,max=0;string first="";
  try {
   Copy(file,memory,0x1ec0,0x8e4);Copy(file,memory,0xcbb0,0xab);Copy(file,memory,0x10d10,8);
   // Select either original ftol branch; executable bytes remain unmodified.
   Marshal.WriteInt32(memory,0x16394,sse2);
   uint old;if(!VirtualProtect(memory,(UIntPtr)0x20000,0x20,out old))throw new Exception("protect failed");
   var scale=(Scale)Marshal.GetDelegateForFunctionPointer(IntPtr.Add(memory,0x1ec0),typeof(Scale));
   using(var input=new BinaryReader(File.OpenRead(fixture)))while(input.BaseStream.Position<input.BaseStream.Length) {
    int c=input.ReadInt32(),w=input.ReadInt32(),h=input.ReadInt32(),ow=input.ReadInt32(),oh=input.ReadInt32();
    if(c<1||c>4||w<1||h<1||w>8192||h>8192||ow<1||oh<1||ow>2048||oh>2048)throw new Exception("unsafe fixture dimensions");
    byte[] src=input.ReadBytes(w*h*c),expected=input.ReadBytes(ow*oh*c),actual=new byte[expected.Length];
    if(src.Length!=w*h*c||expected.Length!=ow*oh*c)throw new Exception("short fixture");
    var a=GCHandle.Alloc(src,GCHandleType.Pinned);var b=GCHandle.Alloc(actual,GCHandleType.Pinned);
    try{scale(c,w,h,a.AddrOfPinnedObject(),ow,oh,b.AddrOfPinnedObject());}finally{a.Free();b.Free();}
    for(int i=0;i<actual.Length;++i)if(actual[i]!=expected[i]) {
     ++different;max=Math.Max(max,Math.Abs(actual[i]-expected[i]));
     if(first=="")first=" first_case="+cases+" channels="+c+" size="+w+"x"+h+" byte="+i+" native="+actual[i]+" replacement="+expected[i];
    }
    bytes+=actual.Length;++cases;
   }
   GC.KeepAlive(scale);
  }finally{VirtualFree(memory,UIntPtr.Zero,0x8000);}
  if(cases==0)throw new Exception("empty fixture");
  return "sse2="+sse2+" cases="+cases+" bytes="+bytes+" different="+different+" max_error="+max+first;
 }
}
'@
[MipOracle]::Run((Resolve-Path -LiteralPath $Binary).Path,(Resolve-Path -LiteralPath $Fixture).Path,$Sse2)
