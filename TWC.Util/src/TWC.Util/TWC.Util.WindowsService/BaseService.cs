using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.ServiceProcess;
using System.Threading;
using TWC.Util.Logging;

namespace TWC.Util.WindowsService;

[Obsolete("This class is now deprecated. Please use SimpleService instead. No more AppDomains!")]
public class BaseService : ServiceBase
{
	private enum State
	{
		Stopped = 1,
		StopPending = 3,
		StartPending = 2,
		Running = 4,
		Paused = 7,
		PausePending = 6,
		ContinuePending = 5
	}

	public struct SERVICE_STATUS
	{
		public uint serviceType;

		public uint currentState;

		public uint controlsAccepted;

		public uint win32ExitCode;

		public uint serviceSpecificExitCode;

		public uint checkPoint;

		public uint waitHint;
	}

	private string ConfigFile;

	private string ConfigElement;

	private Type serviceType;

	private ServiceRunner runner;

	private Thread runnerThread;

	private SERVICE_STATUS status;

	private IContainer components;

	public BaseService(string configFile, Type type)
		: this(configFile, string.Empty, type)
	{
	}

	public BaseService(string configFile, string configElement, Type type)
	{
		ConfigFile = configFile;
		ConfigElement = configElement;
		serviceType = type;
		InitializeComponent();
	}

	public BaseService()
	{
		InitializeComponent();
	}

	protected override void OnStart(string[] args)
	{
		IntPtr serviceHandle = base.ServiceHandle;
		status.currentState = 2u;
		SetServiceStatus(serviceHandle, ref status);
		AutoResetEvent autoResetEvent = new AutoResetEvent(initialState: false);
		runner = new ServiceRunner(ConfigFile, ConfigElement, serviceType, asService: true, autoResetEvent);
		runnerThread = new Thread(runner.RunService);
		runnerThread.Start();
		autoResetEvent.WaitOne();
		status.currentState = ((!runner.Running) ? 1u : 4u);
		SetServiceStatus(serviceHandle, ref status);
	}

	protected override void OnStop()
	{
		try
		{
			runner.StopService();
			runnerThread.Join();
			runner.Dispose();
			IntPtr serviceHandle = base.ServiceHandle;
			status.currentState = 1u;
			SetServiceStatus(serviceHandle, ref status);
		}
		catch (Exception ex)
		{
			Log.Error(ex.ToString());
		}
		runner = null;
	}

	[DllImport("Advapi32.dll")]
	public static extern int SetServiceStatus(IntPtr hServ, ref SERVICE_STATUS pStat);

	protected override void Dispose(bool disposing)
	{
		if (disposing && components != null)
		{
			components.Dispose();
		}
		base.Dispose(disposing);
	}

	private void InitializeComponent()
	{
		components = new Container();
		base.ServiceName = "BaseService";
	}
}
