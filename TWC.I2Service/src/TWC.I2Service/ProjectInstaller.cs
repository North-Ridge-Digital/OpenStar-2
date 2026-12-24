using System.ComponentModel;
using System.Configuration.Install;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.ServiceProcess;
using System;
using TWC.I2.Util;
using TWC.Util;

namespace TWC.I2.I2Service
{
	[RunInstaller(true)]
	public class ProjectInstaller : Installer
	{

		public ProjectInstaller()
		{
			WriteEventLog("Entered ProjectInstaller");
			try
			{
				InitializeComponent();
				base.AfterInstall += ProjectInstaller_AfterInstall;
				performanceCounterInstaller = new PerformanceCounterInstaller();
				performanceCounterInstaller.CategoryHelp = "TWC I2 Performance Monitoring Counters";
				performanceCounterInstaller.CategoryName = Config.PerfCtI2ClientCategory;
				performanceCounterInstaller.CategoryType = PerformanceCounterCategoryType.SingleInstance;
				performanceCounterInstaller.Counters.AddRange(new CounterCreationData[11]
				{
					new CounterCreationData(string.Format(Config.PerfCtLastMsgIngesterPacketReceived, "Routine"), "The amount of elapsed time since the I2 Client successfully received Routine Packet.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(string.Format(Config.PerfCtLastMsgIngesterPacketReceived, "Priority"), "The amount of elapsed time since the I2 Client successfully received Priority Packet.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(string.Format(Config.PerfCtLastMsgIngesterPacketReceived, "OutOfBand"), "The amount of elapsed time since the I2 Client successfully received Priority Packet.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtLastPlaylistLoadReceived, "The amount of elapsed time since the I2 Client received Playlist Run trigger.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtLastPlaylistBuildSuccessLDL, "The amount of elapsed time since the I2 Client successfully generated LDL playlist.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtLastPlaylistBuildSuccessSidebar, "The amount of elapsed time since the I2 Client successfully generated Sidebar playlist.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtLastPlaylistBuildSuccessLOT8, "The amount of elapsed time since the I2 Client successfully generated LOT8 playlist.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtLastPlaylistBuildSuccessMisc, "The amount of elapsed time since the I2 Client successfully generated Misc playlist.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtLastPlaylistRunReceived, "The amount of elapsed time since the I2 Client received Playlist Run trigger.", PerformanceCounterType.ElapsedTime),
					new CounterCreationData(Config.PerfCtIRDEbNo, "The amount of IRD Ebno.", PerformanceCounterType.NumberOfItems32),
					new CounterCreationData(Config.PerfCtIRDSignalQuality, "The amount of IRD Signal Quality.", PerformanceCounterType.NumberOfItems32)
				});
				base.Installers.Add(performanceCounterInstaller);
				WriteEventLog("Perf counters done");
			}
			catch (Exception innerException)
			{
				throw new InstallException("Failed to install I2Service ", innerException);
			}
			WriteEventLog("Exit ProjectInstaller");
		}
		private IContainer components;

		private ServiceProcessInstaller serviceProcessInstaller;

		private ServiceInstaller serviceInstaller;

		private PerformanceCounterInstaller performanceCounterInstaller;

		protected override void Dispose(bool disposing)
		{
			if (disposing && components != null)
			{
				components.Dispose();
			}
			base.Dispose(disposing);
		}

		private void InitializeComponent()
		{
			serviceProcessInstaller = new ServiceProcessInstaller();
			serviceInstaller = new ServiceInstaller();
			serviceProcessInstaller.Account = ServiceAccount.LocalSystem;
			serviceProcessInstaller.Password = null;
			serviceProcessInstaller.Username = null;
			serviceInstaller.Description = "Manages all the I2 processes";
			serviceInstaller.DisplayName = "TWC I2 Service";
			serviceInstaller.ServiceName = "TWCI2Service";
			serviceInstaller.StartType = ServiceStartMode.Automatic;
			base.Installers.AddRange(new Installer[2] { serviceProcessInstaller, serviceInstaller });
		}

		private static void WriteEventLog(string sEvent)
		{
			try
			{
				string sSource = "I2Service Custom Installer";
				string sLog = "Application";
				if (!EventLog.SourceExists(sSource))
				{
					EventLog.CreateEventSource(sSource, sLog);
				}
				EventLog.WriteEntry(sSource, sEvent);
			}
			catch
			{
			}
		}

		private void ProjectInstaller_AfterInstall(object sender, InstallEventArgs e)
		{
			WriteEventLog("Entered AfterIstall");
			if (base.Context.Parameters.ContainsKey("installType") && base.Context.Parameters.ContainsKey("targetDir") && base.Context.Parameters.ContainsKey("uILevel"))
			{
				WriteEventLog(string.Format("installType {0}, uILevel {1}", base.Context.Parameters["installType"], base.Context.Parameters["uILevel"]));
				if (base.Context.Parameters["installType"] == "1" && base.Context.Parameters["uILevel"] == "5")
				{
					MulticastConfig dialog = new MulticastConfig();
					dialog.TargetDir = base.Context.Parameters["targetDir"];
					dialog.ShowDialog();
				}
			}
			WriteEventLog("Exited AfterIstall");
		}

		private static void SetInteractiveFlag()
		{
			int iSCManagerHandle = 0;
			int iSCManagerLockHandle = 0;
			int iServiceHandle = 0;
			IntPtr iScActionsPointer = default(IntPtr);
			try
			{
				iSCManagerHandle = Win32Svc.OpenSCManagerA(null, null, Win32Svc.ServiceControlManagerType.SC_MANAGER_ALL_ACCESS);
				if (iSCManagerHandle < 1)
				{
					throw new Exception("Unable to open the Services Manager.");
				}
				iSCManagerLockHandle = Win32Svc.LockServiceDatabase(iSCManagerHandle);
				if (iSCManagerLockHandle < 1)
				{
					throw new Exception("Unable to lock the Services Manager.");
				}
				iServiceHandle = Win32Svc.OpenServiceA(iSCManagerHandle, "TWCI2Service", Win32Svc.ACCESS_TYPE.SERVICE_ALL_ACCESS);
				if (iServiceHandle < 1)
				{
					throw new Exception("Unable to open the Service for modification.");
				}
				uint dwBytesNeeded = 0u;
				IntPtr ptr = Marshal.AllocHGlobal(4096);
				IntPtr sh = new IntPtr(iServiceHandle);
				Win32Svc.QueryServiceConfig(sh, ptr, 4096u, out dwBytesNeeded);
				Win32Svc.QUERY_SERVICE_CONFIG qUERY_SERVICE_CONFIG = new Win32Svc.QUERY_SERVICE_CONFIG();
				Marshal.PtrToStructure(ptr, (object)qUERY_SERVICE_CONFIG);
				Marshal.FreeHGlobal(ptr);
				Win32Svc.ChangeServiceConfigA(iServiceHandle, (Win32Svc.ServiceType)272, -1, -1, qUERY_SERVICE_CONFIG.lpBinaryPathName, null, 0, null, null, null, null);
			}
			finally
			{
				Marshal.FreeHGlobal(iScActionsPointer);
				if (iServiceHandle > 0)
				{
					Win32Svc.CloseServiceHandle(iServiceHandle);
				}
				if (iSCManagerLockHandle > 0)
				{
					Win32Svc.UnlockServiceDatabase(iSCManagerLockHandle);
				}
				if (iSCManagerHandle != 0)
				{
					Win32Svc.CloseServiceHandle(iSCManagerHandle);
				}
			}
		}
	}
}
