using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.ServiceModel;
using System.Threading;
using System.Xml;
using TWC.SE.Util;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.ProcessMonitor;

public abstract class Monitor : AbstractTask
{
	public delegate void RestartMachine();

	private class MonitoredProcess
	{
		private IProcess process;

		private int restartCount;

		private bool starting;

		private bool waiting;

		private DateTime startAt;

		private int restartAfterDays;

		public string Name => process.Name;

		public int RestartCount => restartCount;

		public bool Started
		{
			get
			{
				if (!waiting && !starting)
				{
					return Running;
				}
				return false;
			}
		}

		public bool Starting => starting;

		public bool Waiting
		{
			get
			{
				return waiting;
			}
			set
			{
				waiting = value;
			}
		}

		public DateTime StartAt
		{
			get
			{
				return startAt;
			}
			set
			{
				startAt = value;
			}
		}

		public bool Running => process.Running;

		public TimeSpan Uptime => process.Uptime;

		public int FailedPingCount { get; set; }

		public int RestartAfterDays
		{
			get
			{
				return restartAfterDays;
			}
			set
			{
				restartAfterDays = value;
			}
		}

		public event EventHandler Exited
		{
			add
			{
				process.Exited += value;
			}
			remove
			{
				process.Exited -= value;
			}
		}

		public MonitoredProcess(string name, IProcess process, string remotingAddress, int startupMode = 0)
		{
			process.StartupMode = startupMode;
			restartCount = 0;
			starting = true;
			startAt = DateTime.Now;
			waiting = false;
			this.process = process;
			this.process.Name = name;
			this.process.RemotingAddress = remotingAddress;
			restartAfterDays = -1;
		}

		public void CheckUptime(int startupDuration)
		{
			if (Running)
			{
				double num = (double)startupDuration - process.Uptime.TotalMilliseconds;
				if (num < 0.0010000000474974513)
				{
					waiting = false;
					starting = false;
					restartCount = 0;
				}
			}
		}

		public void Start()
		{
			starting = true;
			waiting = false;
			startAt = DateTime.Now;
			restartCount = 0;
			process.Start();
		}

		public void Restart()
		{
			if (!starting)
			{
				starting = true;
			}
			else
			{
				restartCount++;
			}
			waiting = false;
			startAt = DateTime.Now;
			Log.Info("Restarting " + Name);
			EventLogger.LogEvent(new ProcessRestartEvent(Name));
			process.Start();
		}

		public void Stop()
		{
			Log.Info("Process " + process.Name + " Uptime: " + process.Uptime);
			process.Stop();
		}

		public void Kill()
		{
			process.Kill();
		}

		public bool Attach()
		{
			return process.Attach();
		}

		internal II2Process GetProcessProxy()
		{
			if (string.IsNullOrEmpty(process.RemotingAddress))
			{
				return null;
			}
			Uri uri = new Uri(process.RemotingAddress);
			ChannelFactory<II2Process> channelFactory = new ChannelFactory<II2Process>(new NetTcpBinding(), new EndpointAddress(uri));
			Log.Debug("Created Proxy for port {0} for name {1}", process.RemotingAddress, process.Name);
			return channelFactory.CreateChannel();
		}
	}

	public enum State
	{
		Stopped,
		StartingServiceMode,
		WaitingForProcessUptime,
		Running
	}

	private const int SecondsPerDay = 86400;

	private static readonly TimeSpan RestartTimeFudgeFactor = new TimeSpan(0, 2, 0);

	private static Monitor instance;

	private Thread watchThread;

	private Dictionary<string, MonitoredProcess> processes;

	private Stack<MonitoredProcess> processStack;

	private AutoResetEvent checkEvent;

	private EventHandler processExited;

	private DateTime startTime;

	private Config config;

	private State state;

	private bool degradedThisProcess;

	private RestartMachine restartMachine;

	private PersistentData persistentData;

	private object locked;

	private IRunner OnStateChangeRunner;

	private WCFTask wcf;

	private TaskManager taskManager = new TaskManager();

	private string wcfAddress = "net.tcp://localhost:{0}/II2Process/";

	protected abstract string ConfigPath { get; }

	protected abstract string ConfigSchemaPath { get; }

	protected abstract string PersistentDataPath { get; }

	protected int ServiceMode
	{
		get
		{
			int num = 0;
			lock (locked)
			{
				return persistentData.ServiceMode;
			}
		}
		set
		{
			persistentData.ServiceMode = value;
		}
	}

	protected bool AlreadyRebooted
	{
		get
		{
			return persistentData.AlreadyRebooted;
		}
		set
		{
			persistentData.AlreadyRebooted = value;
		}
	}

	public Config.ServiceMode CurrentServiceMode
	{
		get
		{
			int serviceMode = ServiceMode;
			if (serviceMode < config.ServiceModes.Count)
			{
				return config.ServiceModes[serviceMode];
			}
			return null;
		}
	}

	public State CurrentState
	{
		get
		{
			lock (locked)
			{
				return state;
			}
		}
	}

	internal static Monitor Instance => instance;

	public Monitor(RestartMachine restartMachine)
	{
		this.restartMachine = restartMachine;
		processes = new Dictionary<string, MonitoredProcess>();
		processStack = new Stack<MonitoredProcess>();
		checkEvent = new AutoResetEvent(initialState: false);
		processExited = Process_Exited;
		locked = new object();
		state = State.Stopped;
		degradedThisProcess = false;
		config = SETools.DeserializeObject<Config>(ConfigPath, ConfigSchemaPath);
		try
		{
			persistentData = ReadPersistentData();
		}
		catch (Exception ex)
		{
			persistentData = new PersistentData();
			Log.Error("Error '{0}' reading PersistentData file, resetting to default settings", ex.Message);
		}
		Config.OnStateChangeHandler onStateChange = config.OnStateChange;
		if (onStateChange != null)
		{
			OnStateChangeRunner = onStateChange.StateChangeProcess.Create();
			OnStateChangeRunner.Location = onStateChange.StateChangeProcess.Location;
		}
		NetTcpBinding binding = new NetTcpBinding
		{
			ReceiveTimeout = TimeSpan.MaxValue
		};
		wcf = new WCFTask(typeof(WCFService), typeof(II2Process), string.Format(wcfAddress, config.ProcessMonitorWCFPort), binding);
		taskManager.StartTask(wcf);
		instance = this;
		foreach (Config.Application application in config.ServiceModes[0].Applications)
		{
			processes.Add(application.Name, null);
		}
	}

	public override void Start()
	{
		base.Start();
		StartProcesses();
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		taskManager.StopAllTasks();
		StopProcesses();
		SignalStop();
	}

	public void RestartProcesses()
	{
		StopProcesses();
		Thread.Sleep(2000);
		degradedThisProcess = false;
		ServiceMode = 0;
		StartProcesses();
	}

	public void RestartProcess(string processName)
	{
		lock (locked)
		{
			if (!processes.ContainsKey(processName))
			{
				return;
			}
			MonitoredProcess monitoredProcess = processes[processName];
			if (monitoredProcess != null)
			{
				if (monitoredProcess.Running)
				{
					KillProcess(processName);
					Thread.Sleep(2000);
				}
				monitoredProcess.Start();
			}
		}
	}

	public bool ShutdownAndRestartMachine()
	{
		lock (locked)
		{
			if (restartMachine != null)
			{
				restartMachine();
			}
			else
			{
				bool flag = false;
				int num = 0;
				while (!flag)
				{
					num++;
					flag = Shutdown.ShutdownAndReboot();
					if (!flag)
					{
						if (num > 5)
						{
							Log.Error("Error attempting to ShutdownAndReboot - NO MORE RETRIES");
							return false;
						}
						Log.Error("Error attempting to ShutdownAndReboot - attempt #" + num);
						Thread.Sleep(2000);
					}
					else
					{
						Log.Info("Stopping processes due to successful Shutdown request");
						Stop();
					}
				}
			}
		}
		return true;
	}

	public TimeSpan Uptime(string processName)
	{
		MonitoredProcess monitoredProcess = processes[processName];
		if (monitoredProcess != null && monitoredProcess.Running)
		{
			return monitoredProcess.Uptime;
		}
		return new TimeSpan(0, 0, 0);
	}

	public bool RestartProcessesIfDue()
	{
		List<MonitoredProcess> list = new List<MonitoredProcess>();
		foreach (MonitoredProcess value in processes.Values)
		{
			if (value == null)
			{
				continue;
			}
			int num = ((value.RestartAfterDays < 0) ? config.AppRestartAfterDays : value.RestartAfterDays);
			if (num >= 1)
			{
				if (value.Uptime.Add(RestartTimeFudgeFactor).TotalSeconds >= (double)(num * 86400))
				{
					Log.Info("Stopping and restarting {0} because it has reached its maximum uptime ({1} days is greater than or equal to {2} days)", value.Name, value.Uptime.Days, num);
					list.Add(value);
				}
				else
				{
					Log.Debug("Letting {0} continue because it has not reached its maximum uptime ({1} days is less than {2} days))", value.Name, value.Uptime.Days, num);
				}
			}
			else
			{
				Log.Debug("Letting {0} continue because it has no maximum uptime", value.Name);
			}
		}
		if (list.Count == 0)
		{
			return false;
		}
		StopProcesses(list);
		foreach (MonitoredProcess item in list)
		{
			item.Start();
		}
		return true;
	}

	public XmlDocument StatusDoc()
	{
		XmlDocument xmlDocument = new XmlDocument();
		XmlElement xmlElement = xmlDocument.CreateElement("status");
		XmlElement xmlElement2 = xmlDocument.CreateElement("serviceMode");
		xmlElement2.InnerText = ((CurrentServiceMode != null) ? CurrentServiceMode.Name : "None");
		xmlElement.AppendChild(xmlElement2);
		XmlElement xmlElement3 = xmlDocument.CreateElement("processes");
		xmlElement.AppendChild(xmlElement3);
		foreach (Config.Application application in config.ServiceModes[0].Applications)
		{
			MonitoredProcess monitoredProcess = processes[application.Name];
			XmlElement xmlElement4 = xmlDocument.CreateElement("process");
			xmlElement4.SetAttribute("name", application.Name);
			if (monitoredProcess != null && monitoredProcess.Running)
			{
				xmlElement4.SetAttribute("up", "true");
				xmlElement4.SetAttribute("uptime", monitoredProcess.Uptime.ToString());
			}
			else
			{
				xmlElement4.SetAttribute("up", "false");
				xmlElement4.SetAttribute("uptime", "N/A - not running");
				if (monitoredProcess != null)
				{
					xmlElement4.SetAttribute("restartCount", monitoredProcess.RestartCount.ToString());
					if (monitoredProcess.StartAt.CompareTo(DateTime.Now) > 0)
					{
						xmlElement4.SetAttribute("startingAt", monitoredProcess.StartAt.ToString("yyyy-MM-dd HH:mm:ss"));
					}
				}
			}
			xmlElement3.AppendChild(xmlElement4);
		}
		xmlDocument.AppendChild(xmlElement);
		return xmlDocument;
	}

	private void StartProcesses()
	{
		if (degradedThisProcess)
		{
			ProcessStateChangeHandler(SETools.ProcessChangeStates.PRELEVELCHANGE);
		}
		else
		{
			ProcessStateChangeHandler(SETools.ProcessChangeStates.PRESTART);
		}
		lock (locked)
		{
			degradedThisProcess = false;
			state = State.StartingServiceMode;
			checkEvent.Set();
		}
		watchThread = new Thread(WatchThread);
		watchThread.Start();
		if (degradedThisProcess)
		{
			ProcessStateChangeHandler(SETools.ProcessChangeStates.POSTLEVELCHANGE);
		}
		else
		{
			ProcessStateChangeHandler(SETools.ProcessChangeStates.POSTSTART);
		}
	}

	private void StopProcesses()
	{
		ProcessStateChangeHandler(SETools.ProcessChangeStates.PRESTOP);
		lock (locked)
		{
			if (state == State.Stopped)
			{
				return;
			}
			state = State.Stopped;
			watchThread.Abort();
			MonitoredProcess[] array = processStack.ToArray();
			foreach (MonitoredProcess monitoredProcess in array)
			{
				monitoredProcess.Stop();
			}
			Thread.Sleep(config.ShutdownDuration);
			while (processStack.Count > 0)
			{
				KillProcess(processStack.Pop().Name);
			}
		}
		ProcessStateChangeHandler(SETools.ProcessChangeStates.POSTSTOP);
	}

	private void StopProcesses(IEnumerable<MonitoredProcess> processesToStop)
	{
		foreach (MonitoredProcess item in processesToStop)
		{
			if (processStack.Contains(item))
			{
				item.Stop();
			}
		}
		Thread.Sleep(config.ShutdownDuration);
		foreach (MonitoredProcess item2 in processesToStop)
		{
			if (processStack.Contains(item2))
			{
				KillProcess(item2.Name);
			}
		}
	}

	private void ProcessStateChangeHandler(SETools.ProcessChangeStates state)
	{
		if (OnStateChangeRunner != null)
		{
			OnStateChangeRunner.State = state;
			OnStateChangeRunner.Run();
		}
	}

	private void KillProcess(string processName)
	{
		if (processes[processName] != null)
		{
			MonitoredProcess monitoredProcess = processes[processName];
			if (monitoredProcess.Running)
			{
				monitoredProcess.Kill();
			}
		}
	}

	private void StartProcess(Config.Application app)
	{
		if (processes[app.Name] != null)
		{
			MonitoredProcess monitoredProcess = processes[app.Name];
			if (!monitoredProcess.Running)
			{
				try
				{
					monitoredProcess.Exited -= processExited;
					monitoredProcess.Start();
					monitoredProcess.Exited += processExited;
					processStack.Push(monitoredProcess);
					return;
				}
				catch (Exception ex)
				{
					Log.Error("Exception starting " + app.Name + ": " + ex.ToString());
					return;
				}
			}
		}
		try
		{
			string remotingAddress = (string.IsNullOrEmpty(app.RemotingPort) ? null : string.Format(wcfAddress, app.RemotingPort));
			MonitoredProcess monitoredProcess2 = new MonitoredProcess(app.Name, app.Create(), remotingAddress, config.StartupMode);
			monitoredProcess2.RestartAfterDays = app.RestartAfterDays;
			if (!monitoredProcess2.Attach())
			{
				monitoredProcess2.Start();
			}
			monitoredProcess2.Exited += processExited;
			processes[app.Name] = monitoredProcess2;
			processStack.Push(monitoredProcess2);
		}
		catch (Exception ex2)
		{
			Log.Error("Exception starting " + app.Name + ": " + ex2.ToString());
		}
	}

	private void Process_Exited(object sender, EventArgs e)
	{
		if (!System.Threading.Monitor.TryEnter(locked, 5000))
		{
			if (state == State.Stopped)
			{
				return;
			}
			try
			{
				Log.Error("Could not enter monitor for process {0}", ((Process)sender).ProcessName);
				return;
			}
			catch (Exception e2)
			{
				Log.Debug(e2);
				return;
			}
		}
		try
		{
			if (state == State.Running)
			{
				state = State.WaitingForProcessUptime;
				checkEvent.Set();
			}
		}
		finally
		{
			System.Threading.Monitor.Exit(locked);
		}
	}

	private bool StartServiceMode()
	{
		for (int i = 0; i < config.ServiceModeAttempts; i++)
		{
			if (i > 0)
			{
				Thread.Sleep(1000);
			}
			if (StartServices())
			{
				return true;
			}
		}
		return false;
	}

	private bool StartServices()
	{
		processStack.Clear();
		foreach (string key in processes.Keys)
		{
			if (!CurrentServiceMode.HasApplication(key))
			{
				KillProcess(key);
			}
		}
		foreach (Config.Application application in CurrentServiceMode.Applications)
		{
			StartProcess(application);
			Thread.Sleep(config.StartupWait);
		}
		if (processStack.Count < CurrentServiceMode.Applications.Count)
		{
			return false;
		}
		return true;
	}

	private bool DidAllProcessStart()
	{
		foreach (Config.Application application in CurrentServiceMode.Applications)
		{
			if (!processes[application.Name].Started)
			{
				return false;
			}
		}
		return true;
	}

	private void WatchThread()
	{
		string text = null;
		DateTime dateTime = DateTime.MinValue;
		DateTime dateTime2 = DateTime.MinValue;
		int num = 0;
		ushort num2 = 0;
		while (true)
		{
			try
			{
				while (true)
				{
					checkEvent.WaitOne(1000, exitContext: false);
					lock (locked)
					{
						if (state == State.StartingServiceMode)
						{
							if (StartServiceMode())
							{
								startTime = DateTime.Now;
								state = State.WaitingForProcessUptime;
							}
							else
							{
								DegradeOnceOrReboot();
							}
							checkEvent.Set();
						}
						else if (state == State.WaitingForProcessUptime)
						{
							foreach (Config.Application application in CurrentServiceMode.Applications)
							{
								MonitoredProcess monitoredProcess = processes[application.Name];
								if (!monitoredProcess.Running && !monitoredProcess.Attach())
								{
									if (config.AllowReboot && monitoredProcess.RestartCount == config.RestartAttempts)
									{
										DegradeOnceOrReboot();
										checkEvent.Set();
										continue;
									}
									if (!monitoredProcess.Waiting)
									{
										monitoredProcess.Waiting = true;
										monitoredProcess.StartAt = DateTime.Now.AddMilliseconds(RestartDelay(monitoredProcess.RestartCount));
									}
									if (monitoredProcess.Waiting && monitoredProcess.StartAt.CompareTo(DateTime.Now) <= 0)
									{
										monitoredProcess.Waiting = false;
										monitoredProcess.Exited -= processExited;
										monitoredProcess.Restart();
										monitoredProcess.Exited += processExited;
									}
								}
								processes[application.Name].CheckUptime(config.StartupDuration);
							}
							if (DidAllProcessStart())
							{
								state = State.Running;
								continue;
							}
							Thread.Sleep(100);
							checkEvent.Set();
						}
						else
						{
							if (state != State.Running)
							{
								continue;
							}
							AlreadyRebooted = false;
							bool flag = false;
							if (++num2 % 30 == 0)
							{
								flag = true;
								num2 = 0;
							}
							foreach (Config.Application application2 in CurrentServiceMode.Applications)
							{
								MonitoredProcess monitoredProcess2 = processes[application2.Name];
								if (!monitoredProcess2.Running)
								{
									state = State.WaitingForProcessUptime;
									checkEvent.Set();
								}
								else if (flag)
								{
									PingProcess(application2, monitoredProcess2);
								}
							}
							continue;
						}
					}
				}
			}
			catch (ThreadAbortException)
			{
			}
			catch (Exception ex2)
			{
				bool flag2 = true;
				bool flag3 = false;
				bool flag4 = false;
				if (ex2.Message == text)
				{
					num++;
					if (DateTime.Now < dateTime2)
					{
						flag2 = false;
					}
					else if (dateTime2 != DateTime.MinValue)
					{
						flag3 = true;
						flag2 = false;
					}
					else if (num > 10)
					{
						flag3 = true;
						flag2 = false;
						num = 0;
					}
				}
				else
				{
					flag4 = DateTime.Now < dateTime2;
				}
				if (flag3 || flag4)
				{
					if (num > 0)
					{
						TimeSpan timeSpan = DateTime.Now - dateTime;
						string format = $"Exception in worker thread: {text} ({num} times in preceding {Math.Round(timeSpan.TotalSeconds)} seconds)";
						Log.Error(format);
						num = 0;
					}
					if (flag4)
					{
						dateTime = (dateTime2 = DateTime.MinValue);
					}
					else
					{
						dateTime = DateTime.Now;
						dateTime2 = dateTime.AddSeconds(60.0);
						num = 1;
					}
				}
				if (flag2)
				{
					Log.Error("Exception in worker thread: " + ex2.Message);
					if (ex2.Message != text)
					{
						text = ex2.Message;
					}
				}
				checkEvent.Set();
			}
		}
	}

	private void PingProcess(Config.Application processName, MonitoredProcess process)
	{
		II2Process processProxy = process.GetProcessProxy();
		if (processProxy == null)
		{
			return;
		}
		bool flag = false;
		try
		{
			flag = processProxy.Ping();
			if (flag)
			{
				Log.Debug("Successfully pinged {0} at {1}", processName.Name, DateTime.Now);
				process.FailedPingCount = 0;
			}
		}
		catch (Exception ex)
		{
			Log.Error("Error communicating with process {0}, {1}", processName.Name, ex);
		}
		if (!flag)
		{
			process.FailedPingCount++;
			Log.Error("Ping of {0} was not successful, failed ping count is now {1}", processName.Name, process.FailedPingCount);
		}
		if (flag || process.FailedPingCount % config.MaxFailedPingCount != 0)
		{
			int num = 0;
			foreach (MonitoredProcess value in processes.Values)
			{
				if (value != null && value.FailedPingCount == 1)
				{
					num++;
				}
			}
			if (flag || num != 4)
			{
				return;
			}
			try
			{
				Log.Error("Kill viz to clearup the possible TCP/UDP lockup");
				Process[] processesByName = Process.GetProcessesByName("viz");
				if (processesByName != null && processesByName.Length > 0)
				{
					Process[] array = processesByName;
					foreach (Process process2 in array)
					{
						process2.Kill();
					}
				}
				Thread.Sleep(1000);
				Process[] processesByName2 = Process.GetProcessesByName("I2jPipeline");
				if (processesByName2 != null && processesByName2.Length > 1)
				{
					Log.Error("Kill non-exited I2jPipeline processes if any");
					Process[] array2 = processesByName2;
					foreach (Process process3 in array2)
					{
						process3.Kill();
					}
				}
				return;
			}
			catch (InvalidOperationException)
			{
				return;
			}
		}
		if (process.FailedPingCount == 5 * config.MaxFailedPingCount && config.AllowReboot)
		{
			DegradeOnceOrReboot();
			return;
		}
		if (process.FailedPingCount == 3 * config.MaxFailedPingCount)
		{
			process.Kill();
		}
		process.Exited -= processExited;
		process.Restart();
		process.Exited += processExited;
	}

	private PersistentData ReadPersistentData()
	{
		PersistentData persistentData = new PersistentData();
		if (File.Exists(PersistentDataPath))
		{
			persistentData = SETools.DeserializeObject<PersistentData>(PersistentDataPath);
			File.Delete(PersistentDataPath);
		}
		if (persistentData.ServiceMode >= config.ServiceModes.Count)
		{
			persistentData.ServiceMode = 0;
		}
		return persistentData;
	}

	private void WritePersistentData()
	{
		Log.Debug("Writing Persistent Data to {0}", PersistentDataPath);
		SETools.SerializeObject(persistentData, PersistentDataPath);
	}

	private bool Degrade()
	{
		if (ServiceMode == config.ServiceModes.Count - 1)
		{
			return false;
		}
		degradedThisProcess = true;
		ServiceMode++;
		Log.Error("Degraded service modes during " + state.ToString() + ".");
		return true;
	}

	private void Reboot()
	{
		if (config.AllowReboot)
		{
			AlreadyRebooted = true;
			WritePersistentData();
			if (ShutdownAndRestartMachine())
			{
				Stop();
			}
		}
	}

	private void DegradeOnceOrReboot()
	{
		if (!AlreadyRebooted || degradedThisProcess)
		{
			string text = "";
			if (!AlreadyRebooted)
			{
				text = "We've never rebooted";
			}
			else if (degradedThisProcess)
			{
				text = "Degraded process";
			}
			EventLogger.LogEvent(new MachineRebootEvent("Monitor", text));
			if (!string.IsNullOrEmpty(text))
			{
				Log.Info(text);
			}
			Reboot();
		}
		else if (Degrade())
		{
			state = State.StartingServiceMode;
		}
		else
		{
			Log.Info("Nothing we can do");
			EventLogger.LogEvent(new MachineShutdownEvent("Monitor", "Nothing we can do"));
			Stop();
		}
	}

	protected uint RestartDelay(int restartCount)
	{
		if (config.RestartDelays.Count == 0)
		{
			Log.Info("There are no RestartDelays, returing 0 (this is bad)");
			return 0u;
		}
		uint num = ((config.RestartDelays.Count <= restartCount) ? config.RestartDelays[config.RestartDelays.Count - 1] : config.RestartDelays[restartCount]);
		Log.Debug("Returning RestartDelay of {0} for RestartCount of {1}", num, restartCount);
		return num;
	}

	internal void SendRefreshCachedCultureInfo()
	{
		CultureInfo.CurrentCulture.ClearCachedData();
		TimeZoneInfo.ClearCachedData();
		RestartProcesses();
	}
}
