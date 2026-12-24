using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.ServiceModel;
using System.ServiceProcess;
using System.Threading;
using System.Xml;
using System;
using TWC.I2.I2Service.WCF;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.ProcessMonitor;
using TWC.Util.Logging;

namespace TWC.I2.I2Service
{
	public class I2Service : ServiceBase
	{

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}
		private static I2Service instance;

		private I2ProcessMonitor monitor;

		private ServiceHost svc;

		private IContainer components;

		public static I2Service Instance => instance;

		private void InitializeComponent()
		{
			base.ServiceName = "TWCI2Service";
		}

		public I2Service(TWC.ProcessMonitor.Monitor.RestartMachine restartMachine)
		{
			InitializeComponent();
			svc = null;
			instance = this;
			monitor = new I2ProcessMonitor(restartMachine);
		}

		protected override void OnStart(string[] args)
		{
			try
			{
				Uri address = new Uri(TWC.I2.Util.Config.I2Service.RemotingUri);
				NetTcpBinding binding = new NetTcpBinding();
				svc = new ServiceHost(typeof(I2ServiceWCFService));
				svc.AddServiceEndpoint(typeof(II2Service), binding, address);
				svc.Open();
				if (!ContinueUpdates())
				{
					monitor.Start();
				}
				else
				{
					StopI2();
				}
			}
			catch (Exception ex)
			{
				Log.Error("Exception while trying to start I2Service: " + ex.ToString());
				throw;
			}
		}

		protected override void OnStop()
		{
			try
			{
				svc.Close();
				monitor.Stop();
			}
			catch (Exception ex)
			{
				Log.Error("Exception while trying to stop I2Service: " + ex.ToString());
				throw;
			}
		}

		public void StartI2()
		{
			OnStart(null);
		}

		public void StopI2(bool shutdownAndRestart = true)
		{
			if (base.ServiceHandle != IntPtr.Zero)
			{
				Stop();
				return;
			}
			if (monitor.CurrentState != TWC.ProcessMonitor.Monitor.State.Stopped)
			{
				OnStop();
			}
			if (shutdownAndRestart)
			{
				monitor.ShutdownAndRestartMachine();
			}
		}

		public int GetServiceMode()
		{
			return monitor.GetServiceMode();
		}

		public void RestartProcesses()
		{
			monitor.RestartProcesses();
		}

		public void RestartProcess(string processName)
		{
			monitor.RestartProcess(processName);
		}

		public void ShutdownAndRestartMachine()
		{
			monitor.ShutdownAndRestartMachine();
		}

		public TimeSpan Uptime(string processName)
		{
			return monitor.Uptime(processName);
		}

		public bool RestartProcessesIfDue()
		{
			return monitor.RestartProcessesIfDue();
		}

		public XmlDocument StatusDoc()
		{
			return monitor.StatusDoc();
		}

		public bool InstallUpdates()
		{
			return InstallUpdate(null, cont: false);
		}

		public bool InstallUpdate(string releaseName)
		{
			return InstallUpdate(releaseName, cont: false);
		}

		private bool ContinueUpdates()
		{
			Process[] upgraders = Process.GetProcessesByName("TWC.UpdaterWithLibs");
			if (upgraders.Length > 0)
			{
				return false;
			}
			for (int i = 0; i < 10; i++)
			{
				try
				{
					return InstallUpdate(null, cont: true);
				}
				catch (Exception ex)
				{
					Log.Error("Exception while calling InstallUpdate(null,true): " + ex.ToString());
					Thread.Sleep(1000);
				}
			}
			return false;
		}

		private bool InstallUpdate(string releaseName, bool cont)
		{
			if (releaseName == null)
			{
				releaseName = string.Empty;
			}
			EventWaitHandle[] handles = new EventWaitHandle[3];
			try
			{
				handles[0] = new EventWaitHandle(initialState: false, EventResetMode.ManualReset, "I2Install");
				handles[1] = new EventWaitHandle(initialState: false, EventResetMode.ManualReset, "I2InstallNoStop");
				handles[2] = new EventWaitHandle(initialState: false, EventResetMode.ManualReset, "I2NoInstall");
				string processDir = "c:\\temp";
				string processFileName = Path.Combine(processDir, "TWC.UpdaterWithLibs.exe");
				if (!Directory.Exists(processDir))
				{
					Directory.CreateDirectory(processDir);
				}
				Log.Debug("Copying Updater out to temp");
				File.Copy(Path.Combine(TWC.I2.Util.Config.RootPath, "TWC.UpdaterWithLibs.exe"), processFileName, overwrite: true);
				Log.Debug("Copying util out to temp");
				File.Copy(Path.Combine(TWC.I2.Util.Config.RootPath, "TWC.Util.dll"), Path.Combine(processDir, "TWC.Util.dll"), overwrite: true);
				ProcessStartInfo psi = new ProcessStartInfo();
				psi.CreateNoWindow = false;
				psi.FileName = processFileName;
				psi.UseShellExecute = true;
				psi.WorkingDirectory = TWC.I2.Util.Config.RootPath;
				psi.Arguments = " \"" + TWC.I2.Util.Config.ConfigRoot + "\" \"" + releaseName + "\" " + cont;
				using Process process = Process.Start(psi);
				int res = 258;
				while (true)
				{
					switch (res)
					{
					case 258:
						if (process.HasExited)
						{
							Log.Error("Update process exited without signaling");
							return false;
						}
						break;
					case 0:
						Log.Info("Update process signaled it is going to install an update");
						return true;
					case 1:
						Log.Info("Updated process signaled it is going to install an update but I2Service stop is not required");
						return false;
					default:
						Log.Info("Update process signaled nothing to install");
						return false;
					}
					res = WaitHandle.WaitAny(handles, 1000, exitContext: false);
				}
			}
			catch (Exception innerException)
			{
				throw new Exception("Exception during InstallUpdate", innerException);
			}
			finally
			{
				if (handles[0] != null)
				{
					handles[0].Close();
				}
				if (handles[1] != null)
				{
					handles[1].Close();
				}
				if (handles[2] != null)
				{
					handles[2].Close();
				}
			}
		}
	}
}
