using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Threading;
using System;
using TWC.Util.Logging;

namespace prov
{
	internal class Program
	{
		private enum ProvType
		{
			HEADEND,
			GLOBAL,
			QUERY
		}

		private static string headendId;

		private static string remoteIp;

		private static string localIp;

		private static string universe;

		private static bool isRunning = true;

		private static ProvType provType;

		internal static string CurrentDirectory = "C:\\Program Files\\TWC\\I2";

		internal static double timeout = 10.0;

		private static Wcf.GlobalType globalType = Wcf.GlobalType.ALL;

		private static void Main(string[] args)
		{
			try
			{
				Log.AddHandler(new LogFileLogHandler("Logs/prov", "log", 24));
				List<string> flags = args.ToList().FindAll((string f) => f.StartsWith("-"));
				List<string> names = args.ToList().FindAll((string f) => !f.StartsWith("-"));
				if (!ParseArgs(flags, names))
				{
					Logger.Info("Could not parse args");
					return;
				}
				Thread t = new Thread(DotPrinter);
				t.Start();
				Logger.Info("Starting {0} Prov Type from {1}", provType, CurrentDirectory);
				if (provType != ProvType.QUERY)
				{
					Wcf.StartServer(localIp);
				}
				Wcf.TEMP_FOLDER = Path.Combine(CurrentDirectory, "Volatile");
				switch (provType)
				{
				case ProvType.GLOBAL:
					Wcf.BootstrapFlag(universe);
					Wcf.CallProvisionerGlobal(localIp, remoteIp, universe, globalType);
					break;
				case ProvType.HEADEND:
				{
					string he = Wcf.GetHeadendId(localIp, remoteIp, headendId);
					Logger.Info("Sent HeadendId {0}, Got back HeadendId {1}", headendId, he);
					Wcf.BootstrapStarBundle(he);
					Wcf.CallProvisionerHeadend(localIp, remoteIp, he);
					break;
				}
				case ProvType.QUERY:
					PrintUsage();
					break;
				}
			}
			catch (Exception ex)
			{
				Logger.Error(ex.ToString());
			}
			finally
			{
				if (Wcf.serviceHost != null)
				{
					Logger.Info("Closing Service");
					Wcf.serviceHost.Close();
					Logger.Info("Closed Service");
				}
				Logger.Info("Finished");
				isRunning = false;
				Logger.Info("Finished provisioning...");
			}
		}

		private static bool ParseArgs(IList<string> flags, IList<string> names)
		{
			provType = ProvType.QUERY;
			if (names.Remove("universe"))
			{
				provType = ProvType.GLOBAL;
			}
			if (names.Remove("headend"))
			{
				provType = ProvType.HEADEND;
			}
			for (int x = 0; x < flags.Count; x++)
			{
				switch (flags[x])
				{
				case "-h":
				case "-H":
					headendId = names[x];
					break;
				case "-l":
				case "-L":
					localIp = names[x];
					break;
				case "-r":
				case "-R":
					remoteIp = names[x];
					break;
				case "-u":
				case "-U":
					universe = names[x];
					break;
				case "-q":
				case "-Q":
					provType = ProvType.QUERY;
					break;
				case "-t":
				case "-T":
					timeout = Convert.ToDouble(names[x]);
					break;
				case "-m":
				case "-M":
					globalType = Wcf.GlobalType.MANAGED;
					break;
				case "-c":
				case "-C":
					globalType = Wcf.GlobalType.CONTENT;
					break;
				case "-d":
				case "-D":
					globalType = Wcf.GlobalType.DATA;
					break;
				default:
					Logger.Info("Unknown argument {0}", x);
					return false;
				}
			}
			return true;
		}

		private static void PrintUsage()
		{
			Console.WriteLine("");
			Console.WriteLine("Usage: ");
			Console.WriteLine("prov universe|headend [flags]");
			Console.WriteLine("");
			Console.WriteLine("");
			Console.WriteLine("List of possible flags: ");
			Console.WriteLine("-h or -H for Headend Id");
			Console.WriteLine("-l or -L for Local Ip");
			Console.WriteLine("-r or -R for Remote Ip");
			Console.WriteLine("-u or -U for Universe");
			Console.WriteLine("-q or -Q for testing the Provisioning Flag (undocumented)");
			Console.WriteLine("-t or -T for changing the connection timeout (default is 10 minutes");
			Console.WriteLine("-m or -M for calling only Managed global function");
			Console.WriteLine("-c or -C for calling only Content global function");
			Console.WriteLine("-d or -D for calling only Data global function");
			Console.WriteLine(" these flags can be in any order and either case");
			Console.WriteLine("");
			Console.WriteLine("");
			Console.WriteLine("There are two modes of operation for this script");
			Console.WriteLine("1) Provisioning Global Data");
			Console.WriteLine("     Example: prov universe -u Domestic_Universe -l <YourLocalIp> -r <IpOfTheProvServer>");
			Console.WriteLine("");
			Console.WriteLine("");
			Console.WriteLine("2) Provisioning Headend-Specific Data");
			Console.WriteLine("     Example: prov headend -h <HeadendId> -l <YourLocalIp> -r <IpOfTheProvServer>");
			Console.WriteLine("");
			Console.WriteLine("");
			Console.WriteLine("Generally, Global provisioning should be done first, then followed by the headend-specific provisioning");
			Console.WriteLine("");
			Console.WriteLine("");
		}

		private static void DotPrinter()
		{
			Console.WriteLine("");
			while (isRunning)
			{
				Thread.Sleep(500);
				Console.Write(".");
			}
		}
	}
}
