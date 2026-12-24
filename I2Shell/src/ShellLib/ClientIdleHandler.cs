using System.Diagnostics;
using System.Runtime.InteropServices;
using System;

namespace ShellLib
{
	public class ClientIdleHandler : IDisposable
	{
		public delegate int HookProc(int nCode, IntPtr wParam, IntPtr lParam);

		private bool set;

		public static bool bActive;

		private static int hHookKbd;

		private static int hHookMouse;

		public event HookProc MouseHookProcedure;

		public event HookProc KbdHookProcedure;

		public static int MouseHookProc(int nCode, IntPtr wParam, IntPtr lParam)
		{
			bActive = true;
			return CallNextHookEx(hHookMouse, nCode, wParam, lParam);
		}

		public static int KbdHookProc(int nCode, IntPtr wParam, IntPtr lParam)
		{
			bActive = true;
			return CallNextHookEx(hHookKbd, nCode, wParam, lParam);
		}

		public void Start()
		{
			if (set)
			{
				return;
			}
			if (hHookMouse == 0)
			{
				this.MouseHookProcedure = MouseHookProc;
				this.KbdHookProcedure = KbdHookProc;
				hHookMouse = SetWindowsHookEx(14, this.MouseHookProcedure, GetModuleHandle(Process.GetCurrentProcess().MainModule.ModuleName), 0);
				if (hHookMouse == 0)
				{
					Close();
				}
			}
			if (hHookKbd == 0)
			{
				hHookKbd = SetWindowsHookEx(13, this.KbdHookProcedure, GetModuleHandle(Process.GetCurrentProcess().MainModule.ModuleName), 0);
				if (hHookKbd == 0)
				{
					Close();
				}
			}
			set = true;
		}

		public void Close()
		{
			if (hHookMouse != 0)
			{
				bool ret = UnhookWindowsHookEx(hHookMouse);
				hHookMouse = 0;
			}
			if (hHookKbd != 0)
			{
				bool ret2 = UnhookWindowsHookEx(hHookKbd);
				hHookKbd = 0;
			}
			set = false;
		}

		public void Dispose()
		{
			if (hHookMouse != 0 || hHookKbd != 0)
			{
				Close();
			}
		}

		[DllImport("user32.dll", CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Auto)]
		public static extern int SetWindowsHookEx(int idHook, HookProc lpfn, IntPtr hInstance, int threadId);

		[DllImport("user32.dll", CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Auto)]
		public static extern bool UnhookWindowsHookEx(int idHook);

		[DllImport("user32.dll", CallingConvention = CallingConvention.StdCall, CharSet = CharSet.Auto)]
		public static extern int CallNextHookEx(int idHook, int nCode, IntPtr wParam, IntPtr lParam);

		[DllImport("kernel32.dll")]
		public static extern string GetLastError();

		[DllImport("kernel32.dll")]
		public static extern IntPtr GetModuleHandle(string name);
	}
}
