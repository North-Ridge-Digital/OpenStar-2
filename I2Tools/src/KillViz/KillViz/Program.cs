using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace KillViz;

internal class Program
{
	private static void Main(string[] args)
	{
		if (args.Length == 0)
		{
			List<Process> list = new List<Process>(Process.GetProcessesByName("viz"));
			{
				foreach (Process item in list)
				{
					item.Kill();
				}
				return;
			}
		}
		Console.WriteLine("KillViz.exe doesn't need any args.  It just killz the Viz.exe process by name.");
	}
}
