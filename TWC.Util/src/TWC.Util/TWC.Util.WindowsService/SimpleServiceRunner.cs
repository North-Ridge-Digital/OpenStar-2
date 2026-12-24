#define TRACE
using System;
using System.Diagnostics;
using System.IO;
using System.Threading;

namespace TWC.Util.WindowsService;

public class SimpleServiceRunner
{
	private string configFile;

	private string configElement;

	private bool service;

	private AutoResetEvent setupComplete;

	private bool running;

	public bool Running
	{
		get
		{
			return running;
		}
		set
		{
			running = value;
		}
	}

	public SimpleServiceRunner(string ConfigFile, string ConfigElement, bool RunAsService, AutoResetEvent setupComplete)
	{
		configFile = ConfigFile;
		configElement = ConfigElement;
		service = RunAsService;
		this.setupComplete = setupComplete;
	}

	public void RunService()
	{
		Trace.WriteLine($"In RunService() with ConfigFile {configFile} and ConfigElement {configElement}:");
		AppDomain currentDomain = AppDomain.CurrentDomain;
		currentDomain.UnhandledException += UnhandledException;
		if (service)
		{
			Toolbox.RootFromAssembly();
		}
		SimpleApp.ConfigFile = Toolbox.GetFilePath(configFile);
		SimpleApp.ConfigElement = configElement;
		running = SimpleApp.Setup();
		setupComplete.Set();
		if (running)
		{
			SimpleApp.Start();
		}
	}

	private static void UnhandledException(object sender, UnhandledExceptionEventArgs e)
	{
		string fname = $"Logs\\Errors\\{Path.GetFileNameWithoutExtension(AppDomain.CurrentDomain.FriendlyName)}-UH.log";
		string contents = $"[{DateTime.Now}] Exception {e}: {e.ExceptionObject}\n";
		File.AppendAllText(Toolbox.GetFilePath(fname), contents);
	}

	public void StopService()
	{
		SimpleApp.Stop();
	}
}
