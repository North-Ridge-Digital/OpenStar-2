using System;
using System.Runtime.InteropServices;
using TWC.Util.Logging;

namespace TWC.SE.Util;

public class Shutdown
{
	[StructLayout(LayoutKind.Sequential, Pack = 1)]
	private struct TokPriv1Luid
	{
		public int Count;

		public long Luid;

		public uint Attr;
	}

	private struct LUID
	{
		public uint LowPart;

		public int HighPart;
	}

	private struct LUID_AND_ATTRIBUTES
	{
		public LUID Luid;

		public uint Attributes;
	}

	private struct TOKEN_PRIVILEGES
	{
		public uint PrivilegeCount;

		[MarshalAs(UnmanagedType.ByValArray, SizeConst = 1)]
		public LUID_AND_ATTRIBUTES[] Privileges;

		public TOKEN_PRIVILEGES(uint count)
		{
			PrivilegeCount = count;
			Privileges = new LUID_AND_ATTRIBUTES[count];
		}
	}

	[Flags]
	private enum ShutdownReason : uint
	{
		SHTDN_REASON_MAJOR_OTHER = 0u,
		SHTDN_REASON_MAJOR_NONE = 0u,
		SHTDN_REASON_MAJOR_HARDWARE = 0x10000u,
		SHTDN_REASON_MAJOR_OPERATINGSYSTEM = 0x20000u,
		SHTDN_REASON_MAJOR_SOFTWARE = 0x30000u,
		SHTDN_REASON_MAJOR_APPLICATION = 0x40000u,
		SHTDN_REASON_MAJOR_SYSTEM = 0x50000u,
		SHTDN_REASON_MAJOR_POWER = 0x60000u,
		SHTDN_REASON_MAJOR_LEGACY_API = 0x70000u,
		SHTDN_REASON_MINOR_OTHER = 0u,
		SHTDN_REASON_MINOR_NONE = 0xFFu,
		SHTDN_REASON_MINOR_MAINTENANCE = 1u,
		SHTDN_REASON_MINOR_INSTALLATION = 2u,
		SHTDN_REASON_MINOR_UPGRADE = 3u,
		SHTDN_REASON_MINOR_RECONFIG = 4u,
		SHTDN_REASON_MINOR_HUNG = 5u,
		SHTDN_REASON_MINOR_UNSTABLE = 6u,
		SHTDN_REASON_MINOR_DISK = 7u,
		SHTDN_REASON_MINOR_PROCESSOR = 8u,
		SHTDN_REASON_MINOR_NETWORKCARD = 0u,
		SHTDN_REASON_MINOR_POWER_SUPPLY = 0xAu,
		SHTDN_REASON_MINOR_CORDUNPLUGGED = 0xBu,
		SHTDN_REASON_MINOR_ENVIRONMENT = 0xCu,
		SHTDN_REASON_MINOR_HARDWARE_DRIVER = 0xDu,
		SHTDN_REASON_MINOR_OTHERDRIVER = 0xEu,
		SHTDN_REASON_MINOR_BLUESCREEN = 0xFu,
		SHTDN_REASON_MINOR_SERVICEPACK = 0x10u,
		SHTDN_REASON_MINOR_HOTFIX = 0x11u,
		SHTDN_REASON_MINOR_SECURITYFIX = 0x12u,
		SHTDN_REASON_MINOR_SECURITY = 0x13u,
		SHTDN_REASON_MINOR_NETWORK_CONNECTIVITY = 0x14u,
		SHTDN_REASON_MINOR_WMI = 0x15u,
		SHTDN_REASON_MINOR_SERVICEPACK_UNINSTALL = 0x16u,
		SHTDN_REASON_MINOR_HOTFIX_UNINSTALL = 0x17u,
		SHTDN_REASON_MINOR_SECURITYFIX_UNINSTALL = 0x18u,
		SHTDN_REASON_MINOR_MMC = 0x19u,
		SHTDN_REASON_MINOR_TERMSRV = 0x20u,
		SHTDN_REASON_FLAG_USER_DEFINED = 0x40000000u,
		SHTDN_REASON_FLAG_PLANNED = 0x80000000u,
		SHTDN_REASON_UNKNOWN = 0xFFu,
		SHTDN_REASON_LEGACY_API = 0x80070000u,
		SHTDN_REASON_VALID_BIT_MASK = 0xC0FFFFFFu
	}

	private const uint SE_PRIVILEGE_ENABLED_BY_DEFAULT = 1u;

	private const uint SE_PRIVILEGE_ENABLED = 2u;

	private const uint SE_PRIVILEGE_REMOVED = 4u;

	private const uint SE_PRIVILEGE_USED_FOR_ACCESS = 2147483648u;

	private const uint TOKEN_QUERY = 8u;

	private const uint TOKEN_ADJUST_PRIVILEGES = 32u;

	private const string SE_SHUTDOWN_NAME = "SeShutdownPrivilege";

	private TokPriv1Luid tp;

	private IntPtr hproc = IntPtr.Zero;

	private IntPtr htok = IntPtr.Zero;

	[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
	private static extern bool AdjustTokenPrivileges(IntPtr htok, bool disall, ref TokPriv1Luid newst, int len, IntPtr prev, IntPtr relen);

	[DllImport("advapi32.dll", SetLastError = true)]
	private static extern bool LookupPrivilegeValue(string host, string name, ref long pluid);

	[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
	private static extern bool OpenProcessToken(IntPtr h, uint acc, ref IntPtr phtok);

	[DllImport("advapi32.dll", CharSet = CharSet.Auto, SetLastError = true)]
	[return: MarshalAs(UnmanagedType.Bool)]
	private static extern bool AdjustTokenPrivileges(IntPtr TokenHandle, [MarshalAs(UnmanagedType.Bool)] bool DisableAllPrivileges, ref TOKEN_PRIVILEGES NewState, uint BufferLength, ref TOKEN_PRIVILEGES PreviousState, IntPtr ReturnLength);

	[DllImport("advapi32.dll", CharSet = CharSet.Auto, SetLastError = true)]
	private static extern bool InitiateSystemShutdownEx(string lpMachineName, string lpMessage, uint dwTimeout, bool bForceAppsClosed, bool bRebootAfterShutdown, ShutdownReason dwReason);

	[DllImport("kernel32.dll", ExactSpelling = true)]
	private static extern IntPtr GetCurrentProcess();

	private Shutdown()
	{
		hproc = GetCurrentProcess();
	}

	private bool OpenProcessToken()
	{
		return OpenProcessToken(hproc, 40u, ref htok);
	}

	private bool LookupPrivilegeValue()
	{
		tp.Count = 1;
		tp.Luid = 0L;
		tp.Attr = 2u;
		return LookupPrivilegeValue(null, "SeShutdownPrivilege", ref tp.Luid);
	}

	private bool AdjustTokenPrivileges()
	{
		return AdjustTokenPrivileges(htok, disall: false, ref tp, 0, IntPtr.Zero, IntPtr.Zero);
	}

	private bool InitiateSystemShutdown()
	{
		return InitiateSystemShutdownEx(null, null, 0u, bForceAppsClosed: true, bRebootAfterShutdown: true, ShutdownReason.SHTDN_REASON_MAJOR_APPLICATION | ShutdownReason.SHTDN_REASON_FLAG_PLANNED);
	}

	public static bool ShutdownAndReboot()
	{
		Shutdown shutdown = new Shutdown();
		if (!shutdown.OpenProcessToken())
		{
			Log.Error("failed to OpenProcessToken for restart. Win32Error = {0}", Marshal.GetLastWin32Error());
			return false;
		}
		if (!shutdown.LookupPrivilegeValue())
		{
			Log.Error("failed to LookupPrivilegeValue for restart. Win32Error = {0}", Marshal.GetLastWin32Error());
			return false;
		}
		if (!shutdown.AdjustTokenPrivileges())
		{
			Log.Error("failed to AdjustTokenPrivileges for restart. Win32Error = {0}", Marshal.GetLastWin32Error());
			return false;
		}
		if (!shutdown.InitiateSystemShutdown())
		{
			Log.Error("failed to InitiateSystemShutdownEx for restart. Win32Error = {0}", Marshal.GetLastWin32Error());
			return false;
		}
		Log.Info("rebooting computer");
		return true;
	}
}
