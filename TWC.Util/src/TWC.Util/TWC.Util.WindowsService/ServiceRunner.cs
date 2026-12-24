using System;
using System.IO;
using System.Reflection;
using System.Runtime.Remoting;
using System.Security.Policy;
using System.Threading;

namespace TWC.Util.WindowsService;

[Obsolete("This class is now deprecated. Please use SimpleServiceRunner instead. No more AppDomains!")]
public class ServiceRunner : IDisposable
{
	private string config;

	private string configElement;

	private Type t;

	private App.AppStub stub;

	private AppDomain domain;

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

	public ServiceRunner(string Config, Type supportType, bool asService, AutoResetEvent setupComplete)
	{
		config = Config;
		configElement = string.Empty;
		t = supportType;
		service = asService;
		this.setupComplete = setupComplete;
	}

	public ServiceRunner(string Config, string ConfigElement, Type supportType, bool asService, AutoResetEvent setupComplete)
	{
		config = Config;
		configElement = ConfigElement;
		t = supportType;
		service = asService;
		this.setupComplete = setupComplete;
	}

	public void RunService()
	{
		Evidence evidence = AppDomain.CurrentDomain.Evidence;
		Evidence securityInfo = new Evidence(evidence);
		AppDomain appDomain = AppDomain.CreateDomain(config, securityInfo);
		appDomain.UnhandledException += UnhandledException;
		Assembly[] assemblies = AppDomain.CurrentDomain.GetAssemblies();
		foreach (Assembly assembly in assemblies)
		{
			appDomain.Load(assembly.GetName());
		}
		ObjectHandle objectHandle = appDomain.CreateInstance(Assembly.GetExecutingAssembly().FullName, typeof(App.AppStub).ToString());
		stub = (App.AppStub)objectHandle.Unwrap();
		domain = appDomain;
		stub.RunningAsService = service;
		IAppSupport support = (IAppSupport)appDomain.CreateInstance(t.Assembly.FullName, t.ToString()).Unwrap();
		running = stub.Setup(config, configElement, support);
		setupComplete.Set();
		if (running)
		{
			stub.Start();
		}
	}

	private static void UnhandledException(object sender, UnhandledExceptionEventArgs e)
	{
		string fname = $"Logs\\{Path.GetFileNameWithoutExtension(AppDomain.CurrentDomain.FriendlyName)}-UH.log";
		string contents = $"[{DateTime.Now}] Exception {e.ToString()}: {e.ExceptionObject.ToString()}\n";
		File.AppendAllText(Toolbox.GetFilePath(fname), contents);
	}

	public void StopService()
	{
		stub.Stop();
	}

	public void Dispose()
	{
		AppDomain.Unload(domain);
		stub = null;
		domain = null;
	}
}
