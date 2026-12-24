using System;
using System.Runtime.InteropServices;

namespace TWC.Util;

public class Win32Svc
{
	public enum ServiceType
	{
		SERVICE_KERNEL_DRIVER = 1,
		SERVICE_FILE_SYSTEM_DRIVER = 2,
		SERVICE_WIN32_OWN_PROCESS = 16,
		SERVICE_WIN32_SHARE_PROCESS = 32,
		SERVICE_INTERACTIVE_PROCESS = 256,
		SERVICETYPE_NO_CHANGE = -1
	}

	public enum ServiceStartType
	{
		SERVICE_BOOT_START = 0,
		SERVICE_SYSTEM_START = 1,
		SERVICE_AUTO_START = 2,
		SERVICE_DEMAND_START = 3,
		SERVICE_DISABLED = 4,
		SERVICESTARTTYPE_NO_CHANGE = -1
	}

	public enum ServiceErrorControl
	{
		SERVICE_ERROR_IGNORE = 0,
		SERVICE_ERROR_NORMAL = 1,
		SERVICE_ERROR_SEVERE = 2,
		SERVICE_ERROR_CRITICAL = 3,
		msidbServiceInstallErrorControlVital = 32768,
		SERVICEERRORCONTROL_NO_CHANGE = -1
	}

	public enum ServiceStateRequest
	{
		SERVICE_ACTIVE = 1,
		SERVICE_INACTIVE,
		SERVICE_STATE_ALL
	}

	public enum ServiceControlType
	{
		SERVICE_CONTROL_STOP = 1,
		SERVICE_CONTROL_PAUSE,
		SERVICE_CONTROL_CONTINUE,
		SERVICE_CONTROL_INTERROGATE,
		SERVICE_CONTROL_SHUTDOWN,
		SERVICE_CONTROL_PARAMCHANGE,
		SERVICE_CONTROL_NETBINDADD,
		SERVICE_CONTROL_NETBINDREMOVE,
		SERVICE_CONTROL_NETBINDENABLE,
		SERVICE_CONTROL_NETBINDDISABLE,
		SERVICE_CONTROL_DEVICEEVENT,
		SERVICE_CONTROL_HARDWAREPROFILECHANGE,
		SERVICE_CONTROL_POWEREVENT,
		SERVICE_CONTROL_SESSIONCHANGE
	}

	public enum ServiceState
	{
		SERVICE_STOPPED = 1,
		SERVICE_START_PENDING,
		SERVICE_STOP_PENDING,
		SERVICE_RUNNING,
		SERVICE_CONTINUE_PENDING,
		SERVICE_PAUSE_PENDING,
		SERVICE_PAUSED
	}

	public enum ServiceControlAccepted
	{
		SERVICE_ACCEPT_STOP = 1,
		SERVICE_ACCEPT_PAUSE_CONTINUE = 2,
		SERVICE_ACCEPT_SHUTDOWN = 4,
		SERVICE_ACCEPT_PARAMCHANGE = 8,
		SERVICE_ACCEPT_NETBINDCHANGE = 0x10,
		SERVICE_ACCEPT_HARDWAREPROFILECHANGE = 0x20,
		SERVICE_ACCEPT_POWEREVENT = 0x40,
		SERVICE_ACCEPT_SESSIONCHANGE = 0x80
	}

	public enum ServiceControlManagerType
	{
		SC_MANAGER_CONNECT = 1,
		SC_MANAGER_CREATE_SERVICE = 2,
		SC_MANAGER_ENUMERATE_SERVICE = 4,
		SC_MANAGER_LOCK = 8,
		SC_MANAGER_QUERY_LOCK_STATUS = 16,
		SC_MANAGER_MODIFY_BOOT_CONFIG = 32,
		SC_MANAGER_ALL_ACCESS = 983103
	}

	public enum ACCESS_TYPE
	{
		SERVICE_QUERY_CONFIG = 1,
		SERVICE_CHANGE_CONFIG = 2,
		SERVICE_QUERY_STATUS = 4,
		SERVICE_ENUMERATE_DEPENDENTS = 8,
		SERVICE_START = 16,
		SERVICE_STOP = 32,
		SERVICE_PAUSE_CONTINUE = 64,
		SERVICE_INTERROGATE = 128,
		SERVICE_USER_DEFINED_CONTROL = 256,
		SERVICE_ALL_ACCESS = 983551
	}

	public struct SERVICE_STATUS
	{
		public int dwServiceType;

		public int dwCurrentState;

		public int dwControlsAccepted;

		public int dwWin32ExitCode;

		public int dwServiceSpecificExitCode;

		public int dwCheckPoint;

		public int dwWaitHint;
	}

	[StructLayout(LayoutKind.Sequential)]
	public class QUERY_SERVICE_CONFIG
	{
		[MarshalAs(UnmanagedType.U4)]
		public uint dwServiceType;

		[MarshalAs(UnmanagedType.U4)]
		public uint dwStartType;

		[MarshalAs(UnmanagedType.U4)]
		public uint dwErrorControl;

		[MarshalAs(UnmanagedType.LPWStr)]
		public string lpBinaryPathName;

		[MarshalAs(UnmanagedType.LPWStr)]
		public string lpLoadOrderGroup;

		[MarshalAs(UnmanagedType.U4)]
		public uint dwTagID;

		[MarshalAs(UnmanagedType.LPWStr)]
		public string lpDependencies;

		[MarshalAs(UnmanagedType.LPWStr)]
		public string lpServiceStartName;

		[MarshalAs(UnmanagedType.LPWStr)]
		public string lpDisplayName;
	}

	public enum SC_ACTION_TYPE
	{
		SC_ACTION_NONE,
		SC_ACTION_RESTART,
		SC_ACTION_REBOOT,
		SC_ACTION_RUN_COMMAND
	}

	public struct SC_ACTION
	{
		public SC_ACTION_TYPE SCActionType;

		public int Delay;
	}

	public enum InfoLevel
	{
		SERVICE_CONFIG_DESCRIPTION = 1,
		SERVICE_CONFIG_FAILURE_ACTIONS
	}

	public struct SERVICE_DESCRIPTION
	{
		[MarshalAs(UnmanagedType.LPTStr)]
		public string lpDescription;
	}

	public struct SERVICE_FAILURE_ACTIONS
	{
		public int dwResetPeriod;

		[MarshalAs(UnmanagedType.LPTStr)]
		public string lpRebootMsg;

		[MarshalAs(UnmanagedType.LPTStr)]
		public string lpCommand;

		public int cActions;

		public int lpsaActions;
	}

	public const int STANDARD_RIGHTS_REQUIRED = 983040;

	public const int GENERIC_READ = int.MinValue;

	public const int ERROR_INSUFFICIENT_BUFFER = 122;

	public const int SERVICE_NO_CHANGE = -1;

	[DllImport("advapi32.dll")]
	public static extern int LockServiceDatabase(int hSCManager);

	[DllImport("advapi32.dll")]
	public static extern bool UnlockServiceDatabase(int hSCManager);

	[DllImport("kernel32.dll")]
	public static extern void CopyMemory(IntPtr pDst, SC_ACTION[] pSrc, int ByteLen);

	[DllImport("advapi32.dll")]
	public static extern bool ChangeServiceConfigA(int hService, ServiceType dwServiceType, int dwStartType, int dwErrorControl, string lpBinaryPathName, string lpLoadOrderGroup, int lpdwTagId, string lpDependencies, string lpServiceStartName, string lpPassword, string lpDisplayName);

	[DllImport("advapi32.dll")]
	public static extern bool ChangeServiceConfig2A(int hService, InfoLevel dwInfoLevel, [MarshalAs(UnmanagedType.Struct)] ref SERVICE_DESCRIPTION lpInfo);

	[DllImport("advapi32.dll")]
	public static extern bool ChangeServiceConfig2A(int hService, InfoLevel dwInfoLevel, [MarshalAs(UnmanagedType.Struct)] ref SERVICE_FAILURE_ACTIONS lpInfo);

	[DllImport("advapi32.dll")]
	public static extern int OpenServiceA(int hSCManager, string lpServiceName, ACCESS_TYPE dwDesiredAccess);

	[DllImport("advapi32.dll")]
	public static extern int OpenSCManagerA(string lpMachineName, string lpDatabaseName, ServiceControlManagerType dwDesiredAccess);

	[DllImport("advapi32.dll")]
	public static extern bool CloseServiceHandle(int hSCObject);

	[DllImport("advapi32.dll")]
	public static extern bool QueryServiceConfigA(int hService, [MarshalAs(UnmanagedType.Struct)] ref QUERY_SERVICE_CONFIG lpServiceConfig, int cbBufSize, int pcbBytesNeeded);

	[DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
	public static extern bool QueryServiceConfig(IntPtr hService, IntPtr intPtrQueryConfig, uint cbBufSize, out uint pcbBytesNeeded);
}
