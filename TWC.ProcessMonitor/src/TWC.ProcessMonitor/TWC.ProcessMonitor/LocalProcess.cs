using System;
using System.ComponentModel;
using System.Diagnostics;
using TWC.ProcessMonitor.Stop;
using TWC.Util.Logging;

namespace TWC.ProcessMonitor;

public abstract class LocalProcess : IProcess
{
	private int startupMode;

	private string name;

	private string remotingAddress;

	private Process process;

	public int StartupMode
	{
		get
		{
			return startupMode;
		}
		set
		{
			startupMode = value;
		}
	}

	public bool Running
	{
		get
		{
			try
			{
				return !Process.HasExited;
			}
			catch (InvalidOperationException)
			{
			}
			return false;
		}
	}

	public string Name
	{
		get
		{
			return name;
		}
		set
		{
			name = value;
			Process.StartInfo = CreateStartInfo();
		}
	}

	protected virtual string ProcessName => name;

	public TimeSpan Uptime
	{
		get
		{
			if (!Running)
			{
				return TimeSpan.Zero;
			}
			try
			{
				return DateTime.Now - Process.StartTime;
			}
			catch (InvalidOperationException)
			{
			}
			return TimeSpan.Zero;
		}
	}

	public string RemotingAddress
	{
		get
		{
			return remotingAddress;
		}
		set
		{
			remotingAddress = value;
		}
	}

	protected Process Process
	{
		get
		{
			return process;
		}
		set
		{
			process = value;
		}
	}

	public event EventHandler Exited
	{
		add
		{
			Process.Exited += value;
		}
		remove
		{
			Process.Exited -= value;
		}
	}

	public LocalProcess()
	{
		process = new Process();
		process.EnableRaisingEvents = true;
		startupMode = 0;
	}

	protected abstract ProcessStartInfo CreateStartInfo();

	public virtual void Start()
	{
		try
		{
			Log.Info("Starting '{0}'", name);
			Process.Start();
		}
		catch (InvalidOperationException)
		{
		}
		catch (Win32Exception)
		{
		}
	}

	public virtual void Stop()
	{
		try
		{
			Log.Info("Stopping '{0}'", name);
			if (Process.MainWindowHandle != IntPtr.Zero)
			{
				Process.CloseMainWindow();
			}
			else
			{
				StopProcess.Stop(Process.Id);
			}
		}
		catch (InvalidOperationException)
		{
		}
		catch (Win32Exception)
		{
		}
	}

	public virtual void Kill()
	{
		try
		{
			Log.Info("Killing '{0}'", name);
			Process.Kill();
		}
		catch (InvalidOperationException)
		{
		}
		catch (Win32Exception)
		{
		}
	}

	public virtual bool Attach()
	{
		try
		{
			Process[] processesByName = Process.GetProcessesByName(ProcessName);
			if (processesByName == null || processesByName.Length == 0)
			{
				return false;
			}
			Log.Info("Attaching to '{0}'", name);
			processesByName[0].StartInfo = process.StartInfo;
			process = processesByName[0];
			process.EnableRaisingEvents = true;
			return true;
		}
		catch (InvalidOperationException)
		{
		}
		return false;
	}
}
