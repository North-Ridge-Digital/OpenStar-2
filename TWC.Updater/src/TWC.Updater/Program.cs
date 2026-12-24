using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.ServiceProcess;
using System.Threading;
using System;
using Microsoft.Win32.SafeHandles;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Updater
{
	internal class Program
	{
		private const uint EVENT_ALL_ACCESS = 2031619u;

		[DllImport("Kernel32.dll", SetLastError = true)]
		private static extern IntPtr OpenEvent(uint dwDesiredAccess, bool bInheritHandle, string lpName);

		private static ManualResetEvent GetEvent(string name)
		{
			ManualResetEvent notifyEvent = null;
			if (!string.IsNullOrEmpty(name))
			{
				IntPtr notifyEventHandle = OpenEvent(2031619u, bInheritHandle: false, name);
				if (notifyEventHandle != IntPtr.Zero)
				{
					ManualResetEvent manualResetEvent = new ManualResetEvent(initialState: false);
					manualResetEvent.SafeWaitHandle = new SafeWaitHandle(notifyEventHandle, ownsHandle: true);
					notifyEvent = manualResetEvent;
				}
			}
			return notifyEvent;
		}

		private static void Main(string[] args)
		{
			Log.AddHandler(new LogFileLogHandler(Path.Combine(Configure.RootPath, "Logs/TWC.Updater"), "log", 24));
			Log.SetLogLevel(Log.EntryType.Debug);
			bool pause = false;
			UpdaterState state = new UpdaterState();
			bool stopClient = true;
			try
			{
				if (args.Length < 1)
				{
					Log.Error("Invalid args");
					Console.WriteLine("Invalid args");
					return;
				}
				pause = args[0] == "pause";
				if (pause)
				{
					Log.AddHandler(new ConsoleLogHandler());
				}
				ManualResetEvent notifyInstallEvent = GetEvent("I2Install");
				ManualResetEvent notifyInstallNoStopEvent = GetEvent("I2InstallNoStop");
				ManualResetEvent notifyNoInstallEvent = GetEvent("I2NoInstall");
				string releaseName = string.Empty;
				bool cont = false;
				bool forceAllowed = false;
				for (int i = 1; i < args.Length; i++)
				{
					switch (i)
					{
					case 1:
						releaseName = args[i];
						break;
					case 2:
						cont = bool.Parse(args[i]);
						break;
					case 3:
						forceAllowed = args[i] == "force";
						break;
					}
				}
				if (cont)
				{
					if (!state.Load() || state.RebootCount > 10)
					{
						Log.Info((state.RebootCount > 10) ? "Too many reboots - not continuing the install" : "No install to continue");
						if (notifyNoInstallEvent != null)
						{
							notifyNoInstallEvent.Set();
						}
						else
						{
							StartI2Service();
						}
						state.Clear();
						return;
					}
					Log.Info("Continuing with install");
					releaseName = state.ReleaseName;
					bool flag = (state.ForceAllowed = forceAllowed || state.ForceAllowed);
					forceAllowed = flag;
				}
				else
				{
					state.ForceAllowed = forceAllowed;
					if (!forceAllowed)
					{
						FolderSnapshot snapshot = FolderSnapshot.Load(Configure.UpgradesFolder);
						if (snapshot != null && snapshot.IsUpToDate())
						{
							if (snapshot.Counter++ >= 10 && snapshot.Counter % 10 != 0)
							{
								state.Clear();
								Log.Info("No install needed (per folder snapshot)");
								if (notifyNoInstallEvent != null)
								{
									notifyNoInstallEvent.Set();
								}
								else
								{
									StartI2Service();
								}
								return;
							}
						}
						else
						{
							FolderSnapshot.Create(Configure.UpgradesFolder, "*.zip");
						}
					}
				}
				DisposableList<Install> installs = GetInstalls(state, releaseName);
				if (installs == null || installs.Count == 0)
				{
					state.Clear();
					Log.Info("No install needed");
					if (notifyNoInstallEvent != null)
					{
						notifyNoInstallEvent.Set();
					}
					else
					{
						StartI2Service();
					}
					return;
				}
				stopClient = installs.Exists((Install install) => install.Manifest.StopClient);
				if (stopClient)
				{
					if (notifyInstallEvent != null)
					{
						Log.Info("Stopping I2Service");
						notifyInstallEvent.Set();
						if (!WaitForI2ServiceToStop())
						{
							state.Clear();
							notifyNoInstallEvent?.Set();
							StartI2Service();
							return;
						}
					}
					else
					{
						Log.Info("Not stopping I2Service");
					}
				}
				else
				{
					notifyInstallNoStopEvent?.Set();
				}
				bool result = true;
				bool rebootingClient = false;
				while (result)
				{
					result = ProcessInstalls(installs, state, releaseName);
					if (!result)
					{
						Log.Info("ProcessInstalls returned false");
						rebootingClient = true;
						break;
					}
					installs = GetInstalls(state, releaseName);
					if (installs == null || installs.Count == 0)
					{
						Log.Info("No more installs");
						state.Clear();
						break;
					}
				}
				notifyNoInstallEvent?.Set();
				if (stopClient && !rebootingClient)
				{
					StartI2Service();
				}
			}
			catch (Exception ex)
			{
				string msg = $"Error updating I2Service: '{ex.Message}'.";
				Log.Error(msg, ex);
				Console.WriteLine(msg);
				Console.WriteLine(ex.ToString());
				try
				{
					FolderSnapshot.Delete(Configure.UpgradesFolder);
					state.Clear();
				}
				catch
				{
				}
			}
			if (pause)
			{
				Console.Write("Hit any key...");
				Console.ReadKey();
				Console.WriteLine("");
			}
		}

		private static DisposableList<Install> GetInstalls(UpdaterState state, string releaseName)
		{
			state.UsingForce = false;
			DisposableList<Install> installs = (string.IsNullOrEmpty(releaseName) ? InstallManager.FindUpdates(state.UsingForce) : InstallManager.FindUpdates(state.UsingForce, releaseName));
			if (installs != null && installs.Count > 0)
			{
				RemoveWorkedOn(installs, state.WorkedOn);
			}
			if ((installs == null || installs.Count == 0) && state.ForceAllowed)
			{
				state.UsingForce = true;
				installs = (string.IsNullOrEmpty(releaseName) ? InstallManager.FindUpdates(state.UsingForce) : InstallManager.FindUpdates(state.UsingForce, releaseName));
				if (installs != null && installs.Count > 0)
				{
					RemoveWorkedOn(installs, state.WorkedOn);
				}
			}
			return installs;
		}

		private static bool ProcessInstalls(DisposableList<Install> installs, UpdaterState state, string releaseName)
		{
			using (installs)
			{
				foreach (Install install in installs)
				{
					Log.Info("Install '{0}' needed", install.Name);
					state.WorkedOn.Add(install.Name);
					state.ReleaseName = releaseName;
					state.Save();
					bool inProgress = state.InProgress.Contains(install.Name);
					InstallResult result = InstallManager.InstallUpdate(install, inProgress);
					if (result == InstallResult.InProgressRebootNeeded)
					{
						state.WorkedOn.Remove(install.Name);
						state.InProgress.Add(install.Name);
					}
					if (result == InstallResult.SuccessWithReboot || result == InstallResult.InProgressRebootNeeded)
					{
						Log.Info("ShutdownAndReboot due to install result of {0} for {1}", result, install.Name);
						state.RebootCount++;
						state.Save();
						Shutdown.ShutdownAndReboot();
						return false;
					}
				}
			}
			return true;
		}

		private static void StartI2Service()
		{
			try
			{
				Log.Debug("Starting I2Service");
				ServiceController i2Controller = new ServiceController("TWCI2Service");
				while (i2Controller.Status != ServiceControllerStatus.Stopped && i2Controller.Status != ServiceControllerStatus.Paused && i2Controller.Status != ServiceControllerStatus.Running && i2Controller.Status != ServiceControllerStatus.StartPending)
				{
					Log.Debug("Waiting for I2Service to leave '{0}'", i2Controller.Status.ToString());
					Thread.Sleep(2000);
					i2Controller.Refresh();
				}
				if (i2Controller.Status != ServiceControllerStatus.Stopped && i2Controller.Status != ServiceControllerStatus.Paused)
				{
					return;
				}
				while (i2Controller.Status != ServiceControllerStatus.StartPending && i2Controller.Status != ServiceControllerStatus.Running)
				{
					try
					{
						i2Controller.Start();
						break;
					}
					catch (Exception ex)
					{
						Log.Error($"Error starting I2Service: '{ex.Message}'.", ex);
						Log.Error("Will retry starting I2Service in 2 seconds");
						Thread.Sleep(2000);
						i2Controller.Refresh();
					}
				}
			}
			catch (Exception ex2)
			{
				Log.Error($"Error starting I2Service: '{ex2.Message}'.", ex2);
			}
		}

		private static bool WaitForI2ServiceToStop()
		{
			try
			{
				Log.Debug("Waiting for I2Service to Stop");
				ServiceController i2Controller = new ServiceController("TWCI2Service");
				while (i2Controller.Status != ServiceControllerStatus.Stopped)
				{
					Log.Debug("Waiting for I2Service to leave '{0}'", i2Controller.Status.ToString());
					Thread.Sleep(2000);
					i2Controller.Refresh();
				}
				return true;
			}
			catch (Exception ex)
			{
				Log.Error($"Error Waiting for I2Service to Stop: '{ex.Message}'.", ex);
				return false;
			}
		}

		private static void RemoveWorkedOn(DisposableList<Install> installs, IList<string> workedOn)
		{
			if (installs == null)
			{
				return;
			}
			List<Install> alreadyWorkedOn = new List<Install>();
			foreach (Install install in installs.Where((Install install2) => workedOn.Contains(install2.Name)))
			{
				Log.Debug($"Skipping '{install.Name}' already attempted to install");
				alreadyWorkedOn.Add(install);
			}
			foreach (Install remove in alreadyWorkedOn)
			{
				installs.Remove(remove);
			}
		}
	}
}
