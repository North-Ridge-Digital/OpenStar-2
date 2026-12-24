using System;
using System.ServiceProcess;
using System.Threading;
using TWC.Util.Logging;
using TWC.Util.Task;
using TWC.Util.WindowsService;

namespace TWC.Util;

[Obsolete("This class is now deprecated. Please use SimpleApp instead. No more AppDomains!")]
public class App
{
	public class AppStub : MarshalByRefObject
	{
		private bool service;

		public bool RunningAsService
		{
			get
			{
				return service;
			}
			set
			{
				service = value;
			}
		}

		public override object InitializeLifetimeService()
		{
			return null;
		}

		public bool Setup(string configFile, IAppSupport support)
		{
			return Setup(configFile, string.Empty, support);
		}

		public bool Setup(string configFile, string configElement, IAppSupport support)
		{
			if (service)
			{
				Toolbox.RootFromAssembly();
			}
			ConfigFile = Toolbox.GetFilePath(configFile);
			ConfigElement = configElement;
			AppSupport = support;
			return App.Setup();
		}

		public void Start()
		{
			Run();
		}

		public void Stop()
		{
			App.Stop();
		}
	}

	public static TaskManager TaskManager = new TaskManager();

	public static string ServiceName;

	public static string ConfigFile;

	public static string ConfigElement;

	public static IAppSupport AppSupport = null;

	public static bool Setup()
	{
		try
		{
			AppSupport.Setup();
			Toolbox.HandlerRoutine handler = Handler;
			Toolbox.SetConsoleCtrlHandler(handler, Add: true);
			return true;
		}
		catch (Exception ex)
		{
			try
			{
				Log.Error(ex.Message);
				Log.Error(ex.ToString());
			}
			catch
			{
			}
			return false;
		}
	}

	public static void Run()
	{
		try
		{
			Toolbox.HandlerRoutine obj = Handler;
			Log.Info("Running...");
			TaskManager.Wait();
			Log.Info("Exiting...");
			GC.KeepAlive(obj);
		}
		catch (Exception ex)
		{
			Log.Error(ex.Message);
			Log.Error(ex.ToString());
		}
	}

	public static void Stop()
	{
		TaskManager.StopAllTasks();
	}

	public static bool Handler(Toolbox.CtrlTypes CtrlType)
	{
		string format = "This message should never be seen!";
		switch (CtrlType)
		{
		case Toolbox.CtrlTypes.CTRL_C_EVENT:
			format = "A CTRL_C_EVENT was raised by the user.";
			break;
		case Toolbox.CtrlTypes.CTRL_BREAK_EVENT:
			format = "A CTRL_BREAK_EVENT was raised by the user.";
			break;
		case Toolbox.CtrlTypes.CTRL_CLOSE_EVENT:
			format = "A CTRL_CLOSE_EVENT was raised by the user.";
			break;
		case Toolbox.CtrlTypes.CTRL_LOGOFF_EVENT:
			format = "A CTRL_LOGOFF_EVENT was raised by the user.";
			break;
		case Toolbox.CtrlTypes.CTRL_SHUTDOWN_EVENT:
			format = "A CTRL_SHUTDOWN_EVENT was raised by the user.";
			break;
		}
		Log.Info(format);
		Stop();
		return true;
	}

	public static void Main(string[] args)
	{
		try
		{
			if (args.Length == 0 || (args.Length > 0 && args[0] != "/c"))
			{
				if (args.Length > 0)
				{
					ConfigElement = args[0];
				}
				RunAsService();
				return;
			}
			Console.WriteLine("[{0}] Starting as console app", AppSupport.GetType().Assembly.CodeBase);
			AutoResetEvent setupComplete = new AutoResetEvent(initialState: false);
			ServiceRunner serviceRunner;
			if (args.Length > 2)
			{
				Log.Debug($"Starting configuration: {args[1]} with {args[2]}");
				serviceRunner = new ServiceRunner(args[1], args[2], AppSupport.GetType(), asService: false, setupComplete);
			}
			else
			{
				serviceRunner = new ServiceRunner(args[1], AppSupport.GetType(), asService: false, setupComplete);
			}
			serviceRunner.RunService();
		}
		catch (Exception ex)
		{
			Log.Error("Exception: {0}", ex.ToString());
		}
	}

	private static void RunAsService()
	{
		ServiceBase[] services = ((ConfigElement == null) ? AppSupport.GetServices() : AppSupport.GetServices(ConfigElement));
		ServiceBase.Run(services);
	}
}
