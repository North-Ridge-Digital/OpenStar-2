using System.IO;
using System.Reflection;
using System.ServiceModel;
using System.Threading;
using System.Windows.Forms;
using System.Xml;
using System;
using TWC.ProcessMonitor;
using TWC.Util.Logging;
using TWC.Util.Task;
using TWC.Util;

namespace TWC.I2.Util
{
	public abstract class I2App
	{

		public static void Main(string[] args)
		{
			AppDomain d = AppDomain.CurrentDomain;
			d.UnhandledException += UnhandledException;
			Type i2AppType = null;
			Type[] types = Assembly.GetCallingAssembly().GetTypes();
			foreach (Type type in types)
			{
				if (type.IsSubclassOf(typeof(I2App)))
				{
					i2AppType = type;
					break;
				}
			}
			try
			{
				instance = (I2App)Activator.CreateInstance(i2AppType);
				instance.Setup(args);
				instance.Run();
			}
			catch (Exception ex)
			{
				Log.Error(ex.Message);
			}
			finally
			{
				instance.Stop();
				instance.Shutdown();
			}
		}
		protected static I2App instance;

		private TaskManager taskManager = new TaskManager();

		private string logFileName;

		private string remotingPort;

		private Toolbox.HandlerRoutine hr;

		private readonly bool useEventLoop;

		private WCFTask wcf;

		protected TaskManager TaskManager => taskManager;

		protected string LogFileName
		{
			get
			{
				return logFileName;
			}
			set
			{
				logFileName = value;
			}
		}

		protected string RemotingPort
		{
			get
			{
				return remotingPort;
			}
			set
			{
				remotingPort = value;
			}
		}

		protected I2App()
			: this(useEventLoop: false)
		{
		}

		protected virtual void Setup(string[] args)
		{
			string cfgFile;
			if (args.Length == 2)
			{
				if (args[0] != "/c")
				{
					throw new ApplicationException("invalid args");
				}
				cfgFile = args[1];
			}
			else
			{
				if (args.Length != 1)
				{
					throw new ApplicationException("invalid args: usage = <app> [/c] <config-file>");
				}
				cfgFile = args[0];
			}
			Config.LoadConfigFile(cfgFile);
			hr = Handler;
			Toolbox.SetConsoleCtrlHandler(hr, Add: true);
			Log.Debug("Console Control Handler Setup");
		}

		protected virtual void Run()
		{
			try
			{
				NetTcpBinding binding = new NetTcpBinding();
				binding.ReceiveTimeout = TimeSpan.MaxValue;
				wcf = new WCFTask(typeof(WCFService), typeof(II2Process), $"net.tcp://localhost:{RemotingPort}/II2Process/", binding);
				TaskManager.StartTask(wcf);
				Log.Info("Running...");
				InnerRun();
				Log.Info("Exiting...");
			}
			catch (Exception ex)
			{
				Log.Error(ex.ToString());
			}
			GC.KeepAlive(hr);
		}

		protected virtual void Stop()
		{
			Log.ShutdownAsyncLogging();
			TaskManager.StopAllTasks();
		}

		protected virtual void Shutdown()
		{
		}

		private bool Handler(Toolbox.CtrlTypes CtrlType)
		{
			string message = null;
			bool unhandledEvent = false;
			switch (CtrlType)
			{
			case Toolbox.CtrlTypes.CTRL_C_EVENT:
				message = "A CTRL_C_EVENT was raised by the user.";
				break;
			case Toolbox.CtrlTypes.CTRL_BREAK_EVENT:
				message = "A CTRL_BREAK_EVENT was raised by the user.";
				break;
			case Toolbox.CtrlTypes.CTRL_CLOSE_EVENT:
				message = "A CTRL_CLOSE_EVENT was raised by the user.";
				break;
			case Toolbox.CtrlTypes.CTRL_SHUTDOWN_EVENT:
				message = "A CTRL_SHUTDOWN_EVENT was raised by the user.";
				break;
			default:
				unhandledEvent = true;
				break;
			}
			if (unhandledEvent)
			{
				return false;
			}
			Log.Info(message);
			Stop();
			return true;
		}

		private void TaskManagerThreadProc(object oTaskManagerDone)
		{
			AutoResetEvent taskManagerDone = (AutoResetEvent)oTaskManagerDone;
			try
			{
				TaskManager.Wait();
			}
			catch (Exception ex)
			{
				Log.Error(ex.ToString());
			}
			finally
			{
				taskManagerDone.Set();
			}
		}

		private void InnerRun()
		{
			if (useEventLoop)
			{
				AutoResetEvent taskManagerDone = new AutoResetEvent(initialState: false);
				Thread taskManagerThread = new Thread(TaskManagerThreadProc);
				taskManagerThread.Start(taskManagerDone);
				while (!taskManagerDone.WaitOne(100, exitContext: false))
				{
					Application.DoEvents();
				}
			}
			else
			{
				TaskManager.Wait();
			}
		}

		private static void UnhandledException(object sender, UnhandledExceptionEventArgs e)
		{
			string baseName = Path.Combine(Config.LogRoot, $"UH-{Path.GetFileNameWithoutExtension(AppDomain.CurrentDomain.FriendlyName)}");
			LogFile log = new LogFile(baseName, "log", 1);
			XmlDocument message = new XmlDocument();
			XmlNode root = message.AppendChild(message.CreateElement("Error"));
			root.InnerText = $"{e}: {e.ExceptionObject}";
			log.Write(message);
		}

		protected I2App(bool useEventLoop)
		{
			this.useEventLoop = useEventLoop;
		}
	}
}
