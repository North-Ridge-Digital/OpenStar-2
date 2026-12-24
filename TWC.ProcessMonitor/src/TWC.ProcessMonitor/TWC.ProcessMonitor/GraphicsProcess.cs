using System.Diagnostics;
using TWC.Util.Logging;

namespace TWC.ProcessMonitor;

public abstract class GraphicsProcess : LocalProcess
{
	private ProcessStartInfo userStartInfo;

	private bool hideWindow;

	private int forceSession = -1;

	public int ForceSession
	{
		get
		{
			return forceSession;
		}
		set
		{
			forceSession = value;
		}
	}

	public bool UseActiveSession
	{
		get
		{
			return forceSession < 0;
		}
		set
		{
			forceSession = -1;
		}
	}

	public bool HideWindow
	{
		get
		{
			return hideWindow;
		}
		set
		{
			hideWindow = value;
		}
	}

	public override void Start()
	{
		if (base.StartupMode == 1)
		{
			Log.Info("Starting '{0}' as Graphics process", base.Name);
			if (userStartInfo == null)
			{
				userStartInfo = base.Process.StartInfo;
			}
			if (GraphicsLauncher.StartProcess(userStartInfo, HideWindow, ForceSession, out var newProc))
			{
				base.Process = newProc;
				Log.Info("newProc.Id: {0}", newProc.Id);
			}
		}
		else
		{
			Log.Info("Starting '{0}' as non-Graphics process", base.Name);
			base.Start();
		}
	}
}
