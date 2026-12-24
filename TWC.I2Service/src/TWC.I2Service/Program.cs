using System.IO;
using System.ServiceProcess;
using System.Threading;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.I2Service
{
	internal static class Program
	{
		private static AutoResetEvent shutdown = new AutoResetEvent(initialState: false);

		private static bool Handler(Toolbox.CtrlTypes CtrlType)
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
			shutdown.Set();
			return true;
		}

		private static void Main(string[] args)
		{
			AppDomain d = AppDomain.CurrentDomain;
			d.UnhandledException += UnhandledException;
			Config.LoadConfigFile(Path.Combine(Config.ConfigRoot, "I2AppConfig.xml"));
			Log.DisableAsynchWrites();
			EventLogger.LogDir = Config.EventRoot;
			if (args.Length != 0 && args[0] == "/c")
			{
				Toolbox.HandlerRoutine hr = Handler;
				Toolbox.SetConsoleCtrlHandler(hr, Add: true);
				Log.Debug("Console Control Handler Setup");
				I2Service srv = new I2Service(Shutdown);
				srv.StartI2();
				shutdown.WaitOne();
				srv.StopI2();
				GC.KeepAlive(hr);
				return;
			}
			try
			{
				ServiceBase[] ServicesToRun = new ServiceBase[1]
				{
					new I2Service(null)
				};
				ServiceBase.Run(ServicesToRun);
			}
			catch (Exception ex)
			{
				Log.Error($"Exception: {ex.ToString()}");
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

		private static void Shutdown()
		{
			shutdown.Set();
		}
	}
}
