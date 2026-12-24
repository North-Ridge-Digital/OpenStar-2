using System.Xml;
using TWC.I2.WCF;
using TWC.Util.Logging;

namespace TWC.I2.I2Service.WCF
{
	internal class I2ServiceWCFService : II2Service
	{
		public void ReceiveShutdownEvent()
		{
			I2Service.Instance.StopI2(shutdownAndRestart: false);
		}

		public void RestartProcess(string name)
		{
			I2Service.Instance.RestartProcess(name);
		}

		public void ShutdownAndRestartMachine()
		{
			I2Service.Instance.ShutdownAndRestartMachine();
		}

		public void WriteStatus(string path)
		{
			XmlDocument doc = I2Service.Instance.StatusDoc();
			doc.Save(path);
		}

		public void InstallUpdates()
		{
			if (I2Service.Instance.InstallUpdates())
			{
				I2Service.Instance.StopI2();
			}
			else if (I2Service.Instance.GetServiceMode() != 0)
			{
				Log.Info("No updates to install or stop is not required, running in degraded mode - will attempt to restart all processes");
				RestartProcesses();
			}
			else
			{
				I2Service.Instance.RestartProcessesIfDue();
			}
		}

		public void InstallUpdate(string releaseName)
		{
			if (I2Service.Instance.InstallUpdate(releaseName))
			{
				I2Service.Instance.StopI2();
			}
		}

		public void RestartProcesses()
		{
			I2Service.Instance.RestartProcesses();
		}
	}
}
