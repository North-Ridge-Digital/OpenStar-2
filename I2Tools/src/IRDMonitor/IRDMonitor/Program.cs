using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Xml;
using TWC.I2.Util;
using TWC.SE.SNMP;
using TWC.Util.Performance;

namespace IRDMonitor;

internal class Program
{
	private const string verboseConst = "-verbose";

	private const string firmwareConst = "-firmwareversion";

	private const string updateConst = "-updatecounters";

	private const string displayEbnoConst = "-ebno";

	private const string displaySignalConst = "-signal";

	private const string displayConst = "-display";

	private const string modelConst = "-model";

	private const string unitAddrConst = "-unitaddr";

	private const string channelConst = "-channel";

	private const string uptimeConst = "-uptime";

	private const string nicNameConst = "-nicname";

	private const string nicPortConst = "-nicport";

	private const string disableSourceCheckConst = "-disablesourcecheck";

	private static bool verbose = false;

	private static bool showFirmwareVersion = false;

	private static bool updateCounters = false;

	private static bool displayCounters = false;

	private static bool showModel = false;

	private static bool showUnitAddr = false;

	private static bool showChannel = false;

	private static bool showUptime = false;

	private static bool showEbno = false;

	private static bool showSignal = false;

	private static bool replySourceCheck = true;

	private static bool anfEnabled = false;

	private static string irdIpAddress = string.Empty;

	private static string nicName = string.Empty;

	private static int nicPort = 161;

	private static string ANFConfigPath = Path.Combine(Config.ConfigRoot, "ANFConfig.xml");

	private static void Main(string[] args)
	{
		try
		{
			getOptions(args);
			getIRDIpAddress();
			IrdInterface irdInterface;
			if (string.IsNullOrEmpty(nicName))
			{
				irdInterface = new IrdInterface(irdIpAddress, replySourceCheck);
				if (verbose)
				{
					Console.WriteLine("IrdInterface configured. Check reply source IP = {0}", replySourceCheck.ToString());
				}
			}
			else
			{
				irdInterface = new IrdInterface(irdIpAddress, nicName, nicPort, noModel: false, replySourceCheck);
				if (verbose)
				{
					Console.WriteLine("IrdInterface configured for NIC {0} port {1}, 'Check reply source IP' = {2}.", nicName, nicPort, replySourceCheck.ToString());
				}
			}
			reportAnyError(irdInterface);
			TWC.Util.Performance.PerformanceCounterManager instance = TWC.Util.Performance.PerformanceCounterManager.Instance;
			SetEbnoPerformanceCounter(instance, irdInterface);
			SetSignalQualityPerformanceCounter(instance, irdInterface);
			getFirmwareVersion(irdInterface);
			getModel(irdInterface);
			getChannel(irdInterface);
			getUnitAddress(irdInterface);
			getUptime(irdInterface);
		}
		catch (Exception ex)
		{
			if (verbose)
			{
				Console.WriteLine(ex.ToString());
			}
			else
			{
				Console.WriteLine(ex.Message);
			}
			Environment.Exit(1);
		}
	}

	private static void reportAnyError(IrdInterface irdInterface)
	{
		if (irdInterface.ErrorInfo != string.Empty)
		{
			if (irdInterface.ErrorInfo.Contains("Request has reached maximum retries"))
			{
				irdInterface.ErrorInfo += " IRD is not responding.";
			}
			throw new Exception(irdInterface.ErrorInfo);
		}
	}

	private static void processCounter(PerformanceCounter counter, long? updateValue, bool showValue)
	{
		if (displayCounters)
		{
			long rawValue = counter.RawValue;
			Console.WriteLine("Current {0} = {1}", counter.CounterName, rawValue);
		}
		if (updateCounters && updateValue.HasValue)
		{
			counter.RawValue = updateValue.Value;
			if (displayCounters)
			{
				Console.WriteLine("Updated {0} = {1}", counter.CounterName, counter.RawValue);
			}
		}
		if (showValue && !displayCounters)
		{
			Console.WriteLine("{0}", counter.RawValue);
		}
	}

	private static void SetSignalQualityPerformanceCounter(TWC.Util.Performance.PerformanceCounterManager pcm, IrdInterface irdInterface)
	{
		long? num = null;
		num = irdInterface.SignalQuality;
		reportAnyError(irdInterface);
		try
		{
			PerformanceCounter counter = pcm.GetCounter(Config.PerfCtIRDSignalQuality, Config.PerfCtI2ClientCategory);
			processCounter(counter, num, showSignal);
		}
		catch (Exception ex)
		{
			if (verbose)
			{
				Console.WriteLine("Exception accessing Performance counter {0}: {1}", Config.PerfCtIRDSignalQuality, ex.ToString());
			}
		}
	}

	private static void getFirmwareVersion(IrdInterface irdInterface)
	{
		if (showFirmwareVersion)
		{
			string text = irdInterface.FirmwareVersion;
			reportAnyError(irdInterface);
			if (text == string.Empty)
			{
				text = "Not Found.";
			}
			if (verbose)
			{
				Console.WriteLine("IRD Firmware Version = '{0}'", text);
			}
			else
			{
				Console.WriteLine(text);
			}
		}
	}

	private static void getModel(IrdInterface irdInterface)
	{
		if (showModel)
		{
			string text = irdInterface.ModelName;
			reportAnyError(irdInterface);
			if (text == string.Empty)
			{
				text = "Not Found.";
			}
			if (verbose)
			{
				Console.WriteLine("IRD model = '{0}'", text);
			}
			else
			{
				Console.WriteLine(text);
			}
		}
	}

	private static void getUnitAddress(IrdInterface irdInterface)
	{
		if (showUnitAddr)
		{
			string text = irdInterface.UnitAddress;
			reportAnyError(irdInterface);
			if (text == string.Empty)
			{
				text = "Not Found.";
			}
			if (verbose)
			{
				Console.WriteLine("IRD unit address = '{0}'", text);
			}
			else
			{
				Console.WriteLine(text);
			}
		}
	}

	private static void getChannel(IrdInterface irdInterface)
	{
		if (showChannel)
		{
			string text = irdInterface.Channel.ToString();
			reportAnyError(irdInterface);
			if (text == string.Empty)
			{
				text = "Not Found.";
			}
			if (verbose)
			{
				Console.WriteLine("IRD current channel = '{0}'", text);
			}
			else
			{
				Console.WriteLine(text);
			}
		}
	}

	private static void getUptime(IrdInterface irdInterface)
	{
		if (showUptime)
		{
			string uptime = irdInterface.Uptime;
			reportAnyError(irdInterface);
			if (verbose)
			{
				Console.WriteLine("IRD uptime = '{0}'", uptime);
			}
			else
			{
				Console.WriteLine("{0}", uptime);
			}
		}
	}

	private static void SetEbnoPerformanceCounter(TWC.Util.Performance.PerformanceCounterManager pcm, IrdInterface irdInterface)
	{
		long? num = null;
		num = irdInterface.EbNo;
		reportAnyError(irdInterface);
		try
		{
			PerformanceCounter counter = pcm.GetCounter(Config.PerfCtIRDEbNo, Config.PerfCtI2ClientCategory);
			processCounter(counter, (!(num > 99)) ? num : (num / 10), showEbno);
		}
		catch (Exception ex)
		{
			if (verbose)
			{
				Console.WriteLine("Exception accessing Performance counter {0}: {1}", Config.PerfCtIRDEbNo, ex.ToString());
			}
		}
	}

	private static void getIRDIpAddress()
	{
		XmlDocument xmlDocument = new XmlDocument();
		if (!File.Exists(ANFConfigPath))
		{
			Console.WriteLine("No IRD definition.");
			Environment.Exit(2);
		}
		xmlDocument.Load(ANFConfigPath);
		XmlNode xmlNode = xmlDocument.SelectSingleNode("ANFConfig/EnableANF");
		if (xmlNode != null)
		{
			anfEnabled = XmlConvert.ToBoolean(xmlNode.InnerText);
		}
		if (!anfEnabled)
		{
			throw new Exception("ANF Disabled");
		}
		XmlNode xmlNode2 = xmlDocument.SelectSingleNode("ANFConfig/IpAddress");
		if (xmlNode2 == null)
		{
			throw new Exception("No IRD IpAddress defined in ANFConfig.");
		}
		irdIpAddress = xmlNode2.InnerText;
	}

	private static void showOptions()
	{
		Console.WriteLine("usage: IRDMonitor {0} {1} {2} {3} {4} {5} {6} {7} {8} {9} {10} {11} {12}", "-verbose", "-display", "-firmwareversion", "-updatecounters", "-ebno", "-signal", "-model", "-unitaddr", "-channel", "-uptime", "-nicname", "-nicport", "-disablesourcecheck");
	}

	private static void getOptions(string[] args)
	{
		if (args.Length < 1)
		{
			showOptions();
			Environment.Exit(1);
		}
		for (int i = 0; i < args.Length; i++)
		{
			string text = args[i].ToLower();
			if (verbose)
			{
				Console.WriteLine("Verifying option {0}", text);
			}
			switch (text)
			{
			case "-verbose":
			{
				verbose = true;
				string arg = Assembly.GetExecutingAssembly().GetName().Version.ToString();
				Console.WriteLine("IRDMonitor version {0}", arg);
				break;
			}
			case "-firmwareversion":
				showFirmwareVersion = true;
				break;
			case "-updatecounters":
				updateCounters = true;
				break;
			case "-display":
				displayCounters = true;
				break;
			case "-ebno":
				showEbno = true;
				break;
			case "-signal":
				showSignal = true;
				break;
			case "-model":
				showModel = true;
				break;
			case "-unitaddr":
				showUnitAddr = true;
				break;
			case "-channel":
				showChannel = true;
				break;
			case "-uptime":
				showUptime = true;
				break;
			case "-nicname":
				nicName = args[++i];
				break;
			case "-nicport":
				nicPort = Convert.ToInt32(args[++i]);
				break;
			case "-disablesourcecheck":
				replySourceCheck = false;
				break;
			default:
				showOptions();
				Environment.Exit(1);
				break;
			}
		}
	}
}
