using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System;
using TWC.I2.Util;
using TWC.ProcessMonitor;
using TWC.Util.Logging;

namespace TWC.I2.RenderController.Viz
{
	internal class Win32Window
	{

		[DllImport("user32.dll", SetLastError = true)]
		private static extern IntPtr FindWindow(string lpClassName, string lpWindowName);

		[DllImport("user32.dll", SetLastError = true)]
		private static extern IntPtr FindWindowEx(IntPtr parentHandle, IntPtr childAfter, string className, string lpWindowName);

		[DllImport("user32.dll", SetLastError = true)]
		private static extern IntPtr GetWindow(IntPtr hWnd, uint uCmd);

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern int GetWindowTextLength(IntPtr hWnd);

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern int GetWindowText(IntPtr hWnd, StringBuilder lpString, int nMaxCount);

		[DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
		private static extern IntPtr SendMessage(IntPtr hWnd, uint Msg, IntPtr wParam, IntPtr lParam);

		[DllImport("user32.dll", SetLastError = true)]
		private static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);

		public static Win32Window Find(string className, string windowName)
		{
			return FindNext(null, className, windowName);
		}

		public static Win32Window FindNext(Win32Window current, string className, string windowName)
		{
			IntPtr hWnd = FindWindowEx(IntPtr.Zero, current?.hWnd ?? IntPtr.Zero, className, windowName);
			if (hWnd.Equals(IntPtr.Zero))
			{
				return null;
			}
			return new Win32Window(hWnd);
		}
		private enum GetWindow_Cmd : uint
		{
			GW_HWNDFIRST,
			GW_HWNDLAST,
			GW_HWNDNEXT,
			GW_HWNDPREV,
			GW_OWNER,
			GW_CHILD,
			GW_ENABLEDPOPUP
		}

		private IntPtr hWnd;

		public string Text
		{
			get
			{
				int length = GetWindowTextLength(hWnd);
				StringBuilder sb = new StringBuilder(length + 1);
				GetWindowText(hWnd, sb, sb.Capacity);
				return sb.ToString();
			}
		}

		public IList<Win32Window> Children
		{
			get
			{
				List<Win32Window> children = new List<Win32Window>();
				IntPtr child = GetWindow(hWnd, 5u);
				while (!child.Equals(IntPtr.Zero))
				{
					children.Add(new Win32Window(child));
					child = GetWindow(child, 2u);
				}
				return children;
			}
		}

		public void Close()
		{
			SendMessage(hWnd, 16u, IntPtr.Zero, IntPtr.Zero);
		}

		public void PushButton()
		{
			SendMessage(hWnd, 256u, new IntPtr(32), IntPtr.Zero);
			SendMessage(hWnd, 257u, new IntPtr(32), IntPtr.Zero);
		}

		public Process Process
		{
			get
			{
				uint dwProcessId = 0u;
				if (GetWindowThreadProcessId(hWnd, out dwProcessId) != 0)
				{
					return Process.GetProcessById((int)dwProcessId);
				}
				return null;
			}
		}

		private Win32Window(IntPtr hWnd)
		{
			this.hWnd = hWnd;
		}
	}

	internal class VizProcess : GraphicsProcess
	{
		private Thread watchVizPopups;

		protected override ProcessStartInfo CreateStartInfo()
		{
			ProcessStartInfo psi = new ProcessStartInfo();
			psi.CreateNoWindow = false;
			psi.FileName = Path.Combine(TWC.I2.Util.Config.VizRoot, "viz.exe");
			psi.UseShellExecute = false;
			psi.WorkingDirectory = TWC.I2.Util.Config.VizRoot;
			psi.Arguments = GetVizLaunchParameters();
			return psi;
		}

		private string GetVizLaunchParameters()
		{
			StringBuilder args = new StringBuilder();
			args.Append("-n -W");
			if (TWC.I2.Util.Config.FileLogEnabled)
			{
				args.Append(" -C");
			}
			if (TWC.I2.Util.Config.VerboseLogEnabled)
			{
				args.Append(" -v");
			}
			if (!TWC.I2.Util.Config.VideoDongleEnabled)
			{
				args.Append(" -J");
			}
			if (TWC.I2.Util.Config.BypassVizCrashHandler)
			{
				args.Append(" -w");
			}
			return args.ToString();
		}

		public override void Start()
		{
			base.Start();
			if (base.Running)
			{
				WatchVizPopups();
			}
		}

		public override bool Attach()
		{
			if (base.Attach())
			{
				WatchVizPopups();
				return true;
			}
			return false;
		}

		public override void Kill()
		{
			try
			{
				Log.Info("Kill all possible viz processes");
				Process[] vizProcesses = Process.GetProcessesByName("viz");
				if (vizProcesses != null && vizProcesses.Length > 0)
				{
					Process[] array = vizProcesses;
					foreach (Process vizProcess in array)
					{
						vizProcess.Kill();
					}
				}
			}
			catch (InvalidOperationException)
			{
			}
		}

		private void WatchVizPopups()
		{
			if (watchVizPopups == null || watchVizPopups.ThreadState != System.Threading.ThreadState.Running)
			{
				watchVizPopups = new Thread(WatchVizPopupsThread);
				watchVizPopups.Start();
			}
		}

		private void WatchVizPopupsThread()
		{
			while (base.Running)
			{
				Thread.Sleep(1000);
				try
				{
					Win32Window last = null;
					while (true)
					{
						Win32Window popup = Win32Window.FindNext(last, "#32770", null);
						if (popup == null)
						{
							break;
						}
						Process p = popup.Process;
						if (p == null || p.Id != base.Process.Id)
						{
							last = popup;
							continue;
						}
						IList<Win32Window> children = popup.Children;
						string message = null;
						if (children.Count == 3)
						{
							message = children[2].Text;
						}
						else if (children.Count == 2)
						{
							message = children[1].Text;
						}
						if (string.IsNullOrEmpty(message))
						{
							Log.Error("Viz Popup Error: \"\".");
						}
						else
						{
							Log.Error("Viz Popup Error: \"{0}\".", message);
						}
						popup.Close();
					}
				}
				catch (Exception ex)
				{
					Log.Error("Exception in WatchVizPopupsThread: " + ex.Message);
				}
			}
		}
	}
}
