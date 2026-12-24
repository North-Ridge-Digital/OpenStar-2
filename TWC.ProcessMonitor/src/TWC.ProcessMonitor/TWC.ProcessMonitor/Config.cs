using System;
using System.Collections.Generic;
using System.Xml.Serialization;
using TWC.SE.Util;

namespace TWC.ProcessMonitor;

[XmlRoot("ProcessMonitorConfig")]
public class Config
{
	public class Application
	{
		[XmlAttribute("type")]
		public string Type;

		[XmlText]
		public string Name;

		[XmlAttribute("port")]
		public string RemotingPort;

		[XmlAttribute("restartAfterDays")]
		public int RestartAfterDays = -1;

		public IProcess Create()
		{
			Type type = System.Type.GetType(Type);
			return (IProcess)Activator.CreateInstance(type);
		}
	}

	public class ServiceMode
	{
		[XmlElement("Name")]
		public string Name;

		[XmlArray("Applications")]
		[XmlArrayItem("Application")]
		public List<Application> Applications = new List<Application>();

		public bool HasApplication(string name)
		{
			foreach (Application application in Applications)
			{
				if (application.Name == name)
				{
					return true;
				}
			}
			return false;
		}
	}

	public class Handler
	{
		[XmlText]
		public string Location;

		[XmlAttribute("type")]
		public string Type;

		internal IRunner Create()
		{
			Type type = System.Type.GetType(Type);
			return (IRunner)Activator.CreateInstance(type);
		}
	}

	public class OnStateChangeHandler
	{
		[XmlElement("Handler")]
		public Handler StateChangeProcess;
	}

	[XmlElement("ProcessMonitorWCFPort")]
	public string ProcessMonitorWCFPort = "13123";

	[XmlElement("StartupDuration")]
	public int StartupDuration = 5000;

	[XmlElement("ShutdownDuration")]
	public int ShutdownDuration = 4000;

	[XmlElement("StartupWait")]
	public int StartupWait = 2000;

	[XmlElement("StartupMode")]
	public int StartupMode;

	[XmlElement("RestartAttempts")]
	public int RestartAttempts = -1;

	[XmlElement("ServiceModeAttempts")]
	public int ServiceModeAttempts = 3;

	[XmlElement("AllowReboot")]
	public bool AllowReboot = true;

	[XmlArrayItem("ServiceMode")]
	[XmlArray("ServiceModes")]
	public List<ServiceMode> ServiceModes = new List<ServiceMode>();

	[XmlArray("RestartDelays")]
	[XmlArrayItem("RestartDelay")]
	public List<uint> RestartDelays = new List<uint>();

	[XmlElement("OnStateChangeHandler")]
	public OnStateChangeHandler OnStateChange;

	[XmlElement("AppRestartAfterDays")]
	public int AppRestartAfterDays;

	[XmlElement("MaxFailedPingCount")]
	public int MaxFailedPingCount { get; set; }
}
