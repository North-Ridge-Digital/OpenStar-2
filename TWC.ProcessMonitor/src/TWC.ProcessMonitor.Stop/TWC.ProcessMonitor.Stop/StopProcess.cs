using System.Diagnostics;
using System.Reflection;
using System.Runtime.InteropServices;

namespace TWC.ProcessMonitor.Stop;

public class StopProcess
{
	public static void Stop(int processId)
	{
		string location = Assembly.GetExecutingAssembly().Location;
		ProcessStartInfo processStartInfo = new ProcessStartInfo();
		processStartInfo.FileName = location;
		processStartInfo.Arguments = processId.ToString();
		processStartInfo.CreateNoWindow = true;
		processStartInfo.UseShellExecute = false;
		Process.Start(processStartInfo);
	}

	[DllImport("kernel32.dll", SetLastError = true)]
	private static extern bool AttachConsole(uint dwProcessId);

	[DllImport("kernel32.dll", SetLastError = true)]
	private static extern bool GenerateConsoleCtrlEvent(uint dwCtrlEvent, uint dwProcessGroupId);

	private static void Main(string[] args)
	{
		if (args.Length == 1)
		{
			uint dwProcessId = uint.Parse(args[0]);
			if (AttachConsole(dwProcessId))
			{
				bool flag = GenerateConsoleCtrlEvent(0u, 0u);
			}
		}
	}
}
