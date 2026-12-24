using System;
using System.Diagnostics;
using System.Threading;

namespace TsiiDriverPostConfig;

internal class Program
{
	private static void Main(string[] args)
	{
		if (args.Length < 2)
		{
			Console.WriteLine("You must supply the IP address, and name of the TS_II_NDIS nic\ne.g. \"50.40.10.200 T2 ASI Data\"\n");
			return;
		}
		string text = args[0];
		string text2 = args[1];
		try
		{
			Console.WriteLine("Saving current network configuration...");
			Process.Start("netsh.exe", "interface dump > c:\networkCfg.dat");
			Thread.Sleep(5000);
			Console.WriteLine("Configuring TWC NDIS Nic with static ip: {0}", text);
			string text3 = "interface ip set address \"" + text2 + "\" static " + text + " 255.255.0.0";
			Console.WriteLine("iface: {0}", text3);
			Process.Start("netsh.exe", text3);
			Thread.Sleep(20000);
			Console.WriteLine("Adding permanent route 224.1.1.77");
			Process.Start("route.exe", "-p add 224.1.1.77 " + text);
			Thread.Sleep(2000);
			Console.WriteLine("TWC NDIS Nic/Driver configuration complete...");
			Thread.Sleep(2000);
		}
		catch (Exception ex)
		{
			Console.WriteLine("Exception: {0}", ex.Message);
		}
	}
}
