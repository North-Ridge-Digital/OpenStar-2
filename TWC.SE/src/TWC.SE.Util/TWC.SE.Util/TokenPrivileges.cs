using System;
using System.Runtime.InteropServices;

namespace TWC.SE.Util;

public static class TokenPrivileges
{
	[StructLayout(LayoutKind.Sequential, Pack = 1)]
	private struct TOKEN_PRIVILEGES
	{
		public int Count;

		public long Luid;

		public uint Attr;
	}

	private const uint SE_PRIVILEGE_ENABLED_BY_DEFAULT = 1u;

	private const uint SE_PRIVILEGE_ENABLED = 2u;

	private const uint SE_PRIVILEGE_REMOVED = 4u;

	private const uint SE_PRIVILEGE_USED_FOR_ACCESS = 2147483648u;

	private const int TOKEN_QUERY = 8;

	private const int TOKEN_ADJUST_PRIVILEGES = 32;

	public const string SE_TIME_ZONE_NAME = "SeTimeZonePrivilege";

	public const string SE_SHUTDOWN_NAME = "SeShutdownPrivilege";

	public const string SE_RESTORE_NAME = "SeRestorePrivilege";

	public const string SE_BACKUP_NAME = "SeBackupPrivilege";

	[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
	private static extern bool AdjustTokenPrivileges(IntPtr htok, bool disall, ref TOKEN_PRIVILEGES newst, int len, IntPtr prev, IntPtr relen);

	[DllImport("kernel32.dll", ExactSpelling = true)]
	private static extern IntPtr GetCurrentProcess();

	[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
	private static extern bool OpenProcessToken(IntPtr h, int acc, ref IntPtr phtok);

	[DllImport("advapi32.dll", SetLastError = true)]
	private static extern bool LookupPrivilegeValue(string host, string name, ref long pluid);

	public static bool EnablePrivilege(string privilege)
	{
		try
		{
			IntPtr currentProcess = GetCurrentProcess();
			IntPtr phtok = IntPtr.Zero;
			OpenProcessToken(currentProcess, 40, ref phtok);
			TOKEN_PRIVILEGES newst = default(TOKEN_PRIVILEGES);
			newst.Count = 1;
			newst.Luid = 0L;
			newst.Attr = 2u;
			LookupPrivilegeValue(null, privilege, ref newst.Luid);
			return AdjustTokenPrivileges(phtok, disall: false, ref newst, 0, IntPtr.Zero, IntPtr.Zero);
		}
		catch
		{
			return false;
		}
	}

	public static bool DisablePrivilege(string privilege)
	{
		try
		{
			IntPtr currentProcess = GetCurrentProcess();
			IntPtr phtok = IntPtr.Zero;
			OpenProcessToken(currentProcess, 40, ref phtok);
			TOKEN_PRIVILEGES newst = default(TOKEN_PRIVILEGES);
			newst.Count = 1;
			newst.Luid = 0L;
			newst.Attr = 0u;
			LookupPrivilegeValue(null, privilege, ref newst.Luid);
			return AdjustTokenPrivileges(phtok, disall: false, ref newst, 1024, IntPtr.Zero, IntPtr.Zero);
		}
		catch
		{
			return false;
		}
	}
}
