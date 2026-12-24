using System.Diagnostics;
using System.IO;
using TWC.I2.Util;
using TWC.ProcessMonitor;

namespace TWC.I2.I2Service
{
	internal class I2Process : LocalProcess
	{
		protected override ProcessStartInfo CreateStartInfo()
		{
			string processFileName = base.Name + ".exe";
			ProcessStartInfo psi = new ProcessStartInfo();
			psi.CreateNoWindow = false;
			psi.Arguments = string.Format("\"{0}\"", Path.Combine(TWC.I2.Util.Config.ConfigRoot, "I2AppConfig.xml"));
			psi.FileName = Path.Combine(TWC.I2.Util.Config.RootPath, processFileName);
			psi.RedirectStandardInput = false;
			psi.UseShellExecute = false;
			psi.WorkingDirectory = TWC.I2.Util.Config.RootPath;
			return psi;
		}
	}
}
