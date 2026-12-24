using System.Configuration;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Timers;
using System;

namespace ShellLib
{
	public static class Tools
	{
		[StructLayout(LayoutKind.Sequential, Pack = 1)]
		private struct TokPriv1Luid
		{
			public int Count;

			public long Luid;

			public uint Attr;
		}

		[Flags]
		private enum ShutdownReason : uint
		{
			SHTDN_REASON_MAJOR_APPLICATION = 0x40000u,
			SHTDN_REASON_FLAG_PLANNED = 0x80000000u
		}

		private const uint SE_PRIVILEGE_ENABLED = 2u;

		private const uint TOKEN_QUERY = 8u;

		private const uint TOKEN_ADJUST_PRIVILEGES = 32u;

		private const string SE_SHUTDOWN_NAME = "SeShutdownPrivilege";

		private const int IDLE_THRESHOLD = 60;

		private static int iIdleCount;

		public static Timer Timer1;

		public static ClientIdleHandler ClientIdleHandler;

		private static TokPriv1Luid tp;

		private static IntPtr hproc = IntPtr.Zero;

		private static IntPtr htok = IntPtr.Zero;

		public static void EnableTimeout()
		{
			string enableLogout = ConfigurationSettings.AppSettings["EnableLogout"];
			if (!string.IsNullOrEmpty(enableLogout))
			{
				enableLogout = enableLogout.ToLower();
			}
			if (enableLogout != "true")
			{
				return;
			}
			Timer timer = new Timer();
			timer.Interval = Convert.ToDouble(ConfigurationSettings.AppSettings["Timeout"]);
			Timer1 = timer;
			Timer1.Elapsed += delegate
			{
				if (ClientIdleHandler.bActive)
				{
					ClientIdleHandler.bActive = false;
					iIdleCount = 0;
				}
				else if (iIdleCount >= 60)
				{
					iIdleCount = 0;
					Process.Start("c:\\windows\\system32\\rundll32.exe", "user32.dll, LockWorkStation");
				}
				else
				{
					iIdleCount++;
				}
			};
			Timer1.Start();
			ClientIdleHandler = new ClientIdleHandler();
			try
			{
				ClientIdleHandler.Start();
			}
			catch (Exception)
			{
			}
		}

		[DllImport("advapi32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern bool InitiateSystemShutdownEx(string lpMachineName, string lpMessage, uint dwTimeout, bool bForceAppsClosed, bool bRebootAfterShutdown, ShutdownReason dwReason);

		public static bool ShutdownAndReboot(bool restart)
		{
			if (OpenProcessToken())
			{
				if (LookupPrivilegeValue())
				{
					if (AdjustTokenPrivileges())
					{
						return InitiateSystemShutdown(restart);
					}
					return false;
				}
				return false;
			}
			return false;
		}

		[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
		private static extern bool OpenProcessToken(IntPtr h, uint acc, ref IntPtr phtok);

		[DllImport("advapi32.dll", SetLastError = true)]
		private static extern bool LookupPrivilegeValue(string host, string name, ref long pluid);

		[DllImport("kernel32.dll", ExactSpelling = true)]
		private static extern IntPtr GetCurrentProcess();

		[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
		private static extern bool AdjustTokenPrivileges(IntPtr htok, bool disall, ref TokPriv1Luid newst, int len, IntPtr prev, IntPtr relen);

		private static bool OpenProcessToken()
		{
			return OpenProcessToken(GetCurrentProcess(), 40u, ref htok);
		}

		private static bool LookupPrivilegeValue()
		{
			tp.Count = 1;
			tp.Luid = 0L;
			tp.Attr = 2u;
			return LookupPrivilegeValue(null, "SeShutdownPrivilege", ref tp.Luid);
		}

		private static bool AdjustTokenPrivileges()
		{
			return AdjustTokenPrivileges(htok, disall: false, ref tp, 0, IntPtr.Zero, IntPtr.Zero);
		}

		private static bool InitiateSystemShutdown(bool restart)
		{
			return InitiateSystemShutdownEx(null, null, 0u, bForceAppsClosed: true, restart, ShutdownReason.SHTDN_REASON_MAJOR_APPLICATION | ShutdownReason.SHTDN_REASON_FLAG_PLANNED);
		}
	}
}
