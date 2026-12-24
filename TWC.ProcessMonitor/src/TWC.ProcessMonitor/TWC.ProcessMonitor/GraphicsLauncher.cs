using System;
using System.Collections.Specialized;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Security;
using System.Text;
using TWC.Util.Logging;

namespace TWC.ProcessMonitor;

public static class GraphicsLauncher
{
	public struct SECURITY_ATTRIBUTES
	{
		public int Length;

		public IntPtr lpSecurityDescriptor;

		public bool bInheritHandle;
	}

	public struct STARTUPINFO
	{
		public int cb;

		public string lpReserved;

		public string lpDesktop;

		public string lpTitle;

		public uint dwX;

		public uint dwY;

		public uint dwXSize;

		public uint dwYSize;

		public uint dwXCountChars;

		public uint dwYCountChars;

		public uint dwFillAttribute;

		public uint dwFlags;

		public short wShowWindow;

		public short cbReserved2;

		public IntPtr lpReserved2;

		public IntPtr hStdInput;

		public IntPtr hStdOutput;

		public IntPtr hStdError;
	}

	public struct PROCESS_INFORMATION
	{
		public IntPtr hProcess;

		public IntPtr hThread;

		public uint dwProcessId;

		public uint dwThreadId;
	}

	private enum TOKEN_TYPE
	{
		TokenPrimary = 1,
		TokenImpersonation
	}

	private enum SECURITY_IMPERSONATION_LEVEL
	{
		SecurityAnonymous,
		SecurityIdentification,
		SecurityImpersonation,
		SecurityDelegation
	}

	[StructLayout(LayoutKind.Sequential, Pack = 1)]
	private struct TokPriv1Luid
	{
		public int Count;

		public long Luid;

		public uint Attr;
	}

	internal static class EnvironmentBlock
	{
		public static byte[] ToByteArray(StringDictionary sd, bool unicode)
		{
			string[] array = new string[sd.Count];
			byte[] array2 = null;
			sd.Keys.CopyTo(array, 0);
			string[] array3 = new string[sd.Count];
			sd.Values.CopyTo(array3, 0);
			StringBuilder stringBuilder = new StringBuilder();
			for (int i = 0; i < sd.Count; i++)
			{
				stringBuilder.Append(array[i]);
				stringBuilder.Append('=');
				stringBuilder.Append(array3[i]);
				stringBuilder.Append('\0');
			}
			stringBuilder.Append('\0');
			if (unicode)
			{
				return Encoding.Unicode.GetBytes(stringBuilder.ToString());
			}
			return Encoding.Default.GetBytes(stringBuilder.ToString());
		}
	}

	public const int TOKEN_DUPLICATE = 2;

	public const uint MAXIMUM_ALLOWED = 33554432u;

	public const int CREATE_NEW_CONSOLE = 16;

	public const int IDLE_PRIORITY_CLASS = 64;

	public const int NORMAL_PRIORITY_CLASS = 32;

	public const int HIGH_PRIORITY_CLASS = 128;

	public const int REALTIME_PRIORITY_CLASS = 256;

	private const uint SE_PRIVILEGE_ENABLED_BY_DEFAULT = 1u;

	private const uint SE_PRIVILEGE_ENABLED = 2u;

	private const uint SE_PRIVILEGE_REMOVED = 4u;

	private const uint SE_PRIVILEGE_USED_FOR_ACCESS = 2147483648u;

	private const string SE_ASSIGNPRIMARYTOKEN_NAME = "SeAssignPrimaryTokenPrivilege";

	private const string SE_TCB_NAME = "SeTcbPrivilege";

	private const string SE_CREATE_TOKEN_NAME = "SeCreateTokenPrivilege";

	private const string SE_INCREASE_QUOTA_NAME = "SeIncreaseQuotaPrivilege";

	[DllImport("kernel32.dll", SetLastError = true)]
	private static extern bool CloseHandle(IntPtr hSnapshot);

	[DllImport("kernel32.dll")]
	private static extern uint WTSGetActiveConsoleSessionId();

	[DllImport("advapi32.dll", CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Ansi, SetLastError = true)]
	public static extern bool CreateProcessAsUser(IntPtr hToken, string lpApplicationName, string lpCommandLine, ref SECURITY_ATTRIBUTES lpProcessAttributes, ref SECURITY_ATTRIBUTES lpThreadAttributes, bool bInheritHandle, int dwCreationFlags, IntPtr lpEnvironment, string lpCurrentDirectory, ref STARTUPINFO lpStartupInfo, out PROCESS_INFORMATION lpProcessInformation);

	[DllImport("kernel32.dll")]
	private static extern bool ProcessIdToSessionId(uint dwProcessId, ref uint pSessionId);

	[DllImport("advapi32.dll")]
	public static extern bool DuplicateTokenEx(IntPtr ExistingTokenHandle, uint dwDesiredAccess, ref SECURITY_ATTRIBUTES lpThreadAttributes, int TokenType, int ImpersonationLevel, ref IntPtr DuplicateTokenHandle);

	[DllImport("kernel32.dll")]
	private static extern IntPtr OpenProcess(uint dwDesiredAccess, bool bInheritHandle, uint dwProcessId);

	[DllImport("advapi32", SetLastError = true)]
	[SuppressUnmanagedCodeSecurity]
	private static extern bool OpenProcessToken(IntPtr ProcessHandle, int DesiredAccess, ref IntPtr TokenHandle);

	[DllImport("advapi32.dll", ExactSpelling = true, SetLastError = true)]
	private static extern bool AdjustTokenPrivileges(IntPtr htok, bool disall, ref TokPriv1Luid newst, int len, IntPtr prev, IntPtr relen);

	[DllImport("advapi32.dll", SetLastError = true)]
	private static extern bool LookupPrivilegeValue(string host, string name, ref long pluid);

	public static bool StartProcess(ProcessStartInfo csStartInfo, bool hideWindow, int forceSession, out Process newProc)
	{
		uint dwProcessId = 0u;
		IntPtr DuplicateTokenHandle = IntPtr.Zero;
		IntPtr TokenHandle = IntPtr.Zero;
		IntPtr zero = IntPtr.Zero;
		newProc = null;
		PROCESS_INFORMATION lpProcessInformation = default(PROCESS_INFORMATION);
		uint num = WTSGetActiveConsoleSessionId();
		Log.Info("Active session is {0}", num);
		if (forceSession >= 0)
		{
			num = (uint)forceSession;
			Log.Info("Trying session {0} anyway", num);
		}
		Process[] processesByName = Process.GetProcessesByName("winlogon");
		Process[] array = processesByName;
		foreach (Process process in array)
		{
			if (process.SessionId == (int)num)
			{
				dwProcessId = (uint)process.Id;
			}
		}
		zero = OpenProcess(33554432u, bInheritHandle: false, dwProcessId);
		if (!OpenProcessToken(zero, 2, ref TokenHandle))
		{
			Log.Error("OpenProcessToken() failed");
			CloseHandle(zero);
			return false;
		}
		SECURITY_ATTRIBUTES lpThreadAttributes = default(SECURITY_ATTRIBUTES);
		lpThreadAttributes.Length = Marshal.SizeOf((object)lpThreadAttributes);
		if (!DuplicateTokenEx(TokenHandle, 33554432u, ref lpThreadAttributes, 1, 1, ref DuplicateTokenHandle))
		{
			CloseHandle(zero);
			CloseHandle(TokenHandle);
			return false;
		}
		EnablePrivilege(DuplicateTokenHandle, "SeAssignPrimaryTokenPrivilege");
		EnablePrivilege(DuplicateTokenHandle, "SeIncreaseQuotaPrivilege");
		EnablePrivilege(DuplicateTokenHandle, "SeTcbPrivilege");
		EnablePrivilege(DuplicateTokenHandle, "SeCreateTokenPrivilege");
		STARTUPINFO lpStartupInfo = default(STARTUPINFO);
		lpStartupInfo.cb = Marshal.SizeOf((object)lpStartupInfo);
		lpStartupInfo.lpDesktop = "winsta0\\default";
		int dwCreationFlags = 48;
		if (hideWindow)
		{
			lpStartupInfo.dwFlags = 1u;
			lpStartupInfo.wShowWindow = 0;
		}
		string fileName = csStartInfo.FileName;
		string arguments = csStartInfo.Arguments;
		string workingDirectory = csStartInfo.WorkingDirectory;
		arguments = $"\"{fileName}\" {arguments}";
		byte[] value = EnvironmentBlock.ToByteArray(csStartInfo.EnvironmentVariables, unicode: false);
		GCHandle gCHandle = GCHandle.Alloc(value, GCHandleType.Pinned);
		IntPtr lpEnvironment = gCHandle.AddrOfPinnedObject();
		bool flag = CreateProcessAsUser(DuplicateTokenHandle, null, arguments, ref lpThreadAttributes, ref lpThreadAttributes, bInheritHandle: false, dwCreationFlags, lpEnvironment, workingDirectory, ref lpStartupInfo, out lpProcessInformation);
		int num2 = ((!flag) ? Marshal.GetLastWin32Error() : 0);
		CloseHandle(zero);
		CloseHandle(TokenHandle);
		CloseHandle(DuplicateTokenHandle);
		if (gCHandle.IsAllocated)
		{
			gCHandle.Free();
		}
		if (flag)
		{
			newProc = Process.GetProcessById((int)lpProcessInformation.dwProcessId);
		}
		else
		{
			Log.Error("CreateProcessAsUser() result: {0}", num2);
		}
		return flag;
	}

	private static bool EnablePrivilege(IntPtr token, string privilege)
	{
		TokPriv1Luid newst = new TokPriv1Luid
		{
			Count = 1,
			Luid = 0L,
			Attr = 2u
		};
		if (!LookupPrivilegeValue(null, privilege, ref newst.Luid))
		{
			int lastWin32Error = Marshal.GetLastWin32Error();
			Log.Warning("LookupPrivilegeValue({0}) call failed with error number {1}", privilege ?? "", lastWin32Error);
			return false;
		}
		if (!AdjustTokenPrivileges(token, disall: false, ref newst, 0, IntPtr.Zero, IntPtr.Zero))
		{
			int lastWin32Error2 = Marshal.GetLastWin32Error();
			Log.Warning("AdjustTokenPrivileges({0}) call failed with error number {1}", privilege ?? "", lastWin32Error2);
			return false;
		}
		return true;
	}
}
