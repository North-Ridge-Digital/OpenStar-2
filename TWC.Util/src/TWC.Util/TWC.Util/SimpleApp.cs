#define TRACE
using System;
using System.Diagnostics;
using System.IO;
using System.ServiceProcess;
using System.Threading;
using TWC.Util.Logging;
using TWC.Util.Task;
using TWC.Util.WindowsService;

namespace TWC.Util;

public class SimpleApp
{
	public static TaskManager TaskManager = new TaskManager();

	public static string ServiceName;

	public static string ConfigFile;

	public static string ConfigElement;

	public static IAppSupport AppSupport = null;

	private static Toolbox.HandlerRoutine HR;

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

	public static void Main(string[] args)
	{
		try
		{
			if (args.Length == 0 || (args.Length > 0 && args[0] != "/c"))
			{
				if (args.Length > 0)
				{
					Trace.WriteLine("SETTING CONFIGELEMENT TO: " + args[0]);
					ConfigElement = args[0];
				}
				RunAsService();
			}
			else
			{
				Trace.WriteLine("RUNNING AS CONSOLE");
				if (args.Length > 2)
				{
					RunAsConsoleApp(args[1], args[2]);
				}
				else
				{
					RunAsConsoleApp(args[1]);
				}
			}
		}
		catch (Exception ex)
		{
			Log.Error("Exception: {0}", ex.ToString());
		}
	}

	public static bool Setup()
	{
		try
		{
			AppSupport.Setup();
			HR = Handler;
			Toolbox.SetConsoleCtrlHandler(HR, Add: true);
			Log.Debug("Console Control Handler Setup");
			return true;
		}
		catch (Exception ex)
		{
			Stop();
			try
			{
				Log.Error($"Setup Error: {ex.Message}");
				Log.Error($"Setup Error: {ex}");
			}
			catch
			{
			}
			finally
			{
				string fname = $"Logs\\Errors\\{Path.GetFileNameWithoutExtension(AppDomain.CurrentDomain.FriendlyName)}-CONFIG_ERROR.log";
				string contents = $"[{DateTime.Now}] Exception {ex.Message}: {ex}\n";
				File.AppendAllText(Toolbox.GetFilePath(fname), contents);
			}
			return false;
		}
	}

	public static void Start()
	{
		Run();
	}

	public static void Run()
	{
		try
		{
			Log.Info("Running...");
			TaskManager.Wait();
			Log.Info("Exiting...");
		}
		catch (Exception ex)
		{
			Log.Error(ex.Message);
			Log.Error(ex.ToString());
		}
	}

	public static void Stop()
	{
		Log.ShutdownAsyncLogging();
		TaskManager.StopAllTasks();
	}

	public static bool Handler(Toolbox.CtrlTypes CtrlType)
	{
		string format = "This message should never be seen!";
		bool flag = false;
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
		case Toolbox.CtrlTypes.CTRL_SHUTDOWN_EVENT:
			format = "A CTRL_SHUTDOWN_EVENT was raised by the user.";
			break;
		default:
			flag = true;
			break;
		}
		if (flag)
		{
			return false;
		}
		Log.Info(format);
		Stop();
		return true;
	}

	private static void RunAsService()
	{
		ServiceBase[] services = ((ConfigElement == null) ? AppSupport.GetServices() : AppSupport.GetServices(ConfigElement));
		ServiceBase.Run(services);
	}

	private static void RunAsConsoleApp(string cfgFile, string cfgElement)
	{
		Console.WriteLine("[{0}] Starting as console app", AppSupport.GetType().Assembly.CodeBase);
		AutoResetEvent setupComplete = new AutoResetEvent(initialState: false);
		SimpleServiceRunner simpleServiceRunner = new SimpleServiceRunner(cfgFile, cfgElement, RunAsService: false, setupComplete);
		simpleServiceRunner.RunService();
	}

	private static void RunAsConsoleApp(string cfgFile)
	{
		RunAsConsoleApp(cfgFile, null);
	}
}
