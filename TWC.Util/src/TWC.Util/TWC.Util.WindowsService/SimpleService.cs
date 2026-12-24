#define TRACE
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.ServiceProcess;
using System.Threading;
using TWC.Util.Logging;

namespace TWC.Util.WindowsService;

public class SimpleService : ServiceBase
{
	private IContainer components;

	private string ConfigFile;

	private string ConfigElement;

	private Thread runnerThread;

	private SimpleServiceRunner runner;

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

	public SimpleService(string configFile)
		: this(configFile, null)
	{
	}

	public SimpleService(string configFile, string configElement)
	{
		Trace.WriteLine($"In Constructor of Simple Service with {configFile} and {configElement}");
		ConfigFile = configFile;
		ConfigElement = configElement;
		InitializeComponent();
	}

	public SimpleService()
	{
		Trace.WriteLine("In DefaultConstructor of SimpleService");
		InitializeComponent();
	}

	protected override void OnStart(string[] args)
	{
		Trace.WriteLine($"On Start of SimpleService:  {ConfigFile} {ConfigElement}");
		AutoResetEvent autoResetEvent = new AutoResetEvent(initialState: false);
		runner = new SimpleServiceRunner(ConfigFile, ConfigElement, RunAsService: true, autoResetEvent);
		runnerThread = new Thread(runner.RunService);
		runnerThread.Start();
		autoResetEvent.WaitOne();
		if (!runner.Running)
		{
			Stop();
		}
	}

	protected override void OnStop()
	{
		try
		{
			runner.StopService();
			runnerThread.Join();
		}
		catch (Exception ex)
		{
			Log.Error(ex.ToString());
		}
	}
}
