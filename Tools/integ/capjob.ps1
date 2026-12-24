# capjob.ps1 -- run a command line inside a Windows job object with a hard CPU-rate cap and
# kill-on-close (for test suites that start their own processes, e.g. I2jPipeline's
# run_cli_tests.sh through hiddesk).  Every process the command starts inherits the job.
#   powershell -NoProfile -File capjob.ps1 [-CpuCap 25] -Exe <program> -Args '<argument string>' [-Cwd dir]
# The command is created suspended, put into the job, then resumed, so no child escapes the cap.
# Exit code = the command's.  Closing this script (or Ctrl+C) kills the whole job.
param([int]$CpuCap = 25, [Parameter(Mandatory)][string]$Exe, [string]$Args = '', [string]$Cwd = (Get-Location).Path)
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class CapJob {
  [StructLayout(LayoutKind.Sequential)] struct SI { public int cb; public IntPtr r, d, t; public int x, y, xs, ys, xc, yc, fa, fl; public short sw, r2; public IntPtr r3, i, o, e; }
  [StructLayout(LayoutKind.Sequential)] struct PI { public IntPtr hP, hT; public int pid, tid; }
  [StructLayout(LayoutKind.Sequential)] struct BLI { public long a, b; public int lf; public UIntPtr mn, mx; public int ap; public UIntPtr aff; public int pc, sc; }
  [StructLayout(LayoutKind.Sequential)] struct IOC { public ulong a, b, c, d, e, f; }
  [StructLayout(LayoutKind.Sequential)] struct ELI { public BLI b; public IOC io; public UIntPtr pm, jm, ppu, pju; }
  [StructLayout(LayoutKind.Sequential)] struct CRC { public int flags; public int rate; }
  [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObjectW(IntPtr a, string n);
  [DllImport("kernel32", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr j, int c, ref ELI i, int l);
  [DllImport("kernel32", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr j, int c, ref CRC i, int l);
  [DllImport("kernel32", SetLastError = true)] static extern bool AssignProcessToJobObject(IntPtr j, IntPtr p);
  [DllImport("kernel32", SetLastError = true, CharSet = CharSet.Unicode)] static extern bool CreateProcessW(string a, System.Text.StringBuilder c, IntPtr pa, IntPtr ta, bool inh, int f, IntPtr env, string cwd, ref SI si, out PI pi);
  [DllImport("kernel32")] static extern int ResumeThread(IntPtr t);
  [DllImport("kernel32")] static extern int WaitForSingleObject(IntPtr h, int ms);
  [DllImport("kernel32")] static extern bool GetExitCodeProcess(IntPtr h, out int c);
  public static IntPtr Job;
  public static int Run(string exe, string args, string cwd, int cap) {
    Job = CreateJobObjectW(IntPtr.Zero, null);
    ELI e = new ELI(); e.b.lf = 0x2000; // KILL_ON_JOB_CLOSE
    if (!SetInformationJobObject(Job, 9, ref e, Marshal.SizeOf(e))) throw new Exception("limits " + Marshal.GetLastWin32Error());
    CRC c = new CRC(); c.flags = 1 | 4; c.rate = cap * 100; // ENABLE | HARD_CAP, 1/100 %
    if (!SetInformationJobObject(Job, 15, ref c, Marshal.SizeOf(c))) throw new Exception("cpu cap " + Marshal.GetLastWin32Error());
    SI si = new SI(); si.cb = Marshal.SizeOf(si); PI pi;
    var cl = new System.Text.StringBuilder("\"" + exe + "\" " + args);
    if (!CreateProcessW(exe, cl, IntPtr.Zero, IntPtr.Zero, true, 4 /*SUSPENDED*/, IntPtr.Zero, cwd, ref si, out pi)) throw new Exception("create " + Marshal.GetLastWin32Error());
    if (!AssignProcessToJobObject(Job, pi.hP)) throw new Exception("assign " + Marshal.GetLastWin32Error());
    ResumeThread(pi.hT);
    WaitForSingleObject(pi.hP, -1);
    int rc; GetExitCodeProcess(pi.hP, out rc); return rc;
  }
}
'@
"capjob: cap $CpuCap%, $Exe $Args"
$rc = [CapJob]::Run($Exe, $Args, $Cwd, $CpuCap)
"capjob: exit $rc"
exit $rc
