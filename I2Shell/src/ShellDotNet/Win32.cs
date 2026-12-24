using System.Runtime.InteropServices;
using System;

namespace ShellDotNet
{
	public class Win32
	{
		[Flags]
		internal enum ACCESS_MASK : uint
		{
			DELETE = 0x10000u,
			READ_CONTROL = 0x20000u,
			WRITE_DAC = 0x40000u,
			WRITE_OWNER = 0x80000u,
			SYNCHRONIZE = 0x100000u,
			STANDARD_RIGHTS_REQUIRED = 0xF0000u,
			STANDARD_RIGHTS_READ = 0x20000u,
			STANDARD_RIGHTS_WRITE = 0x20000u,
			STANDARD_RIGHTS_EXECUTE = 0x20000u,
			STANDARD_RIGHTS_ALL = 0x1F0000u,
			SPECIFIC_RIGHTS_ALL = 0xFFFFu,
			ACCESS_SYSTEM_SECURITY = 0x1000000u,
			MAXIMUM_ALLOWED = 0x2000000u,
			GENERIC_READ = 0x80000000u,
			GENERIC_WRITE = 0x40000000u,
			GENERIC_EXECUTE = 0x20000000u,
			GENERIC_ALL = 0x10000000u,
			DESKTOP_READOBJECTS = 1u,
			DESKTOP_CREATEWINDOW = 2u,
			DESKTOP_CREATEMENU = 4u,
			DESKTOP_HOOKCONTROL = 8u,
			DESKTOP_JOURNALRECORD = 0x10u,
			DESKTOP_JOURNALPLAYBACK = 0x20u,
			DESKTOP_ENUMERATE = 0x40u,
			DESKTOP_WRITEOBJECTS = 0x80u,
			DESKTOP_SWITCHDESKTOP = 0x100u,
			WINSTA_ENUMDESKTOPS = 1u,
			WINSTA_READATTRIBUTES = 2u,
			WINSTA_ACCESSCLIPBOARD = 4u,
			WINSTA_CREATEDESKTOP = 8u,
			WINSTA_WRITEATTRIBUTES = 0x10u,
			WINSTA_ACCESSGLOBALATOMS = 0x20u,
			WINSTA_EXITWINDOWS = 0x40u,
			WINSTA_ENUMERATE = 0x100u,
			WINSTA_READSCREEN = 0x200u,
			WINSTA_ALL_ACCESS = 0x37Fu
		}

		internal const int SW_RESTORE = 9;

		public static bool Is64Bit()
		{
			bool bIs64Bit = false;
			char[] path = new char[256];
			if (GetSystemWow64Directory(path, (uint)path.Length) != 0)
			{
				bIs64Bit = true;
			}
			return bIs64Bit;
		}

		[DllImport("user32.dll")]
		internal static extern bool IsIconic(IntPtr hWnd);

		[DllImport("user32.dll")]
		internal static extern int ShowWindow(IntPtr hWnd, int nCmdShow);

		[DllImport("user32.dll")]
		internal static extern bool SetForegroundWindow(IntPtr hWnd);

		[DllImport("user32.dll")]
		internal static extern IntPtr CreateDesktop([MarshalAs(UnmanagedType.LPWStr)] string desktopName, [MarshalAs(UnmanagedType.LPWStr)] string device, [MarshalAs(UnmanagedType.LPWStr)] string deviceMode, [MarshalAs(UnmanagedType.U4)] int flags, [MarshalAs(UnmanagedType.U4)] ACCESS_MASK accessMask, [MarshalAs(UnmanagedType.LPStruct)] SECURITY_ATTRIBUTES attributes);

		[DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		public static extern bool CloseDesktop(IntPtr handle);

		[DllImport("kernel32.dll", SetLastError = true)]
		public static extern int GetSystemWow64Directory([In][Out] char[] lpBuffer, [MarshalAs(UnmanagedType.U4)] uint size);
	}

	public class Desktop : IDisposable
	{

		[DllImport("user32.dll")]
		private static extern IntPtr CreateDesktop(string lpszDesktop, IntPtr lpszDevice, IntPtr pDevmode, int dwFlags, long dwDesiredAccess, IntPtr lpsa);

		[DllImport("user32.dll")]
		private static extern bool SwitchDesktop(IntPtr hDesktop);

		[DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
		[return: MarshalAs(UnmanagedType.Bool)]
		public static extern bool CloseDesktop(IntPtr handle);

		[DllImport("user32.dll")]
		public static extern bool SetThreadDesktop(IntPtr hDesktop);

		[DllImport("user32.dll")]
		public static extern IntPtr GetThreadDesktop(int dwThreadId);

		[DllImport("kernel32.dll")]
		public static extern int GetCurrentThreadId();

		public void Dispose()
		{
			SwitchToOrginal();
			((IDisposable)this).Dispose();
		}

		protected virtual void Dispose(bool fDisposing)
		{
			if (fDisposing)
			{
				CloseDesktop(DesktopPtr);
			}
		}
		[Flags]
		internal enum DESKTOP_ACCESS_MASK : uint
		{
			DESKTOP_NONE = 0u,
			DESKTOP_READOBJECTS = 1u,
			DESKTOP_CREATEWINDOW = 2u,
			DESKTOP_CREATEMENU = 4u,
			DESKTOP_HOOKCONTROL = 8u,
			DESKTOP_JOURNALRECORD = 0x10u,
			DESKTOP_JOURNALPLAYBACK = 0x20u,
			DESKTOP_ENUMERATE = 0x40u,
			DESKTOP_WRITEOBJECTS = 0x80u,
			DESKTOP_SWITCHDESKTOP = 0x100u,
			GENERIC_ALL = 0x1FFu
		}

		private IntPtr _hOrigDesktop;

		public IntPtr DesktopPtr;

		private string _sMyDesk;

		public string DesktopName
		{
			get
			{
				return _sMyDesk;
			}
			set
			{
				_sMyDesk = value;
			}
		}

		void IDisposable.Dispose()
		{
			Dispose(fDisposing: true);
			GC.SuppressFinalize(this);
		}

		public Desktop()
		{
			_sMyDesk = "";
		}

		public Desktop(string sDesktopName)
		{
			_hOrigDesktop = GetCurrentDesktopPtr();
			_sMyDesk = sDesktopName;
			DesktopPtr = CreateMyDesktop();
		}

		public void show()
		{
			SetThreadDesktop(DesktopPtr);
			SwitchDesktop(DesktopPtr);
		}

		public void SwitchToOrginal()
		{
			SwitchDesktop(_hOrigDesktop);
			SetThreadDesktop(_hOrigDesktop);
		}

		private IntPtr CreateMyDesktop()
		{
			return CreateDesktop(_sMyDesk, IntPtr.Zero, IntPtr.Zero, 0, 511L, IntPtr.Zero);
		}

		public IntPtr GetCurrentDesktopPtr()
		{
			return GetThreadDesktop(GetCurrentThreadId());
		}
	}
}
