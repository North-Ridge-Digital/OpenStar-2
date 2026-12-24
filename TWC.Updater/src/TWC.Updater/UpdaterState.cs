using System.Collections.Generic;
using System.IO;
using System.Xml.Serialization;
using System;
using TWC.SE.Util;
using TWC.Util.Logging;

namespace TWC.I2.Updater
{
	public class Configure
	{
		public static string RootPath = "C:\\Program Files\\TWC\\I2";

		public static string ManagedRoot = "C:\\Program Files\\TWC\\I2\\Managed";

		public static string SystemRoot = "C:\\Program Files\\TWC\\I2\\System";

		public static string UpgradesFolder = SystemRoot + "\\Upgrades";

		public static string VolatileRoot = "C:\\Program Files\\TWC\\I2\\Volatile";
	}

	[XmlType("UpdaterState")]
	public class UpdaterState
	{

		[XmlElement("ForceAllowed")]
		public bool ForceAllowed { get; set; }

		[XmlIgnore]
		public bool UsingForce { get; set; }

		public void Save()
		{
			string statePath = Path.Combine(Configure.RootPath, "UpdateState.xml");
			SETools.SerializeObject(this, statePath);
		}

		public bool Load()
		{
			string statePath = Path.Combine(Configure.RootPath, "UpdateState.xml");
			if (File.Exists(statePath))
			{
				try
				{
					UpdaterState newState = SETools.DeserializeObject<UpdaterState>(statePath);
					if (newState != null)
					{
						RebootCount = newState.RebootCount;
						ReleaseName = newState.ReleaseName;
						WorkedOnStrings = newState.WorkedOnStrings;
						InProgressStrings = newState.InProgressStrings;
						return true;
					}
				}
				catch (Exception ex)
				{
					Log.Error("Error reading UpdaterState", ex);
					return false;
				}
			}
			return false;
		}

		public void Clear()
		{
			string statePath = Path.Combine(Configure.RootPath, "UpdateState.xml");
			rebootCount = 0;
			releaseName = null;
			workedOn.Clear();
			inProgress.Clear();
			if (File.Exists(statePath))
			{
				File.Delete(statePath);
			}
		}
		private const string STATE_FILE = "UpdateState.xml";

		private int rebootCount;

		private string releaseName;

		private List<string> workedOn = new List<string>();

		private List<string> inProgress = new List<string>();

		[XmlElement("RebootCount")]
		public int RebootCount
		{
			get
			{
				return rebootCount;
			}
			set
			{
				rebootCount = value;
			}
		}

		[XmlElement("ReleaseName")]
		public string ReleaseName
		{
			get
			{
				return releaseName;
			}
			set
			{
				releaseName = value;
			}
		}

		[XmlArray("WorkedOn")]
		[XmlArrayItem("ReleaseName", typeof(string))]
		public string[] WorkedOnStrings
		{
			get
			{
				return workedOn.ToArray();
			}
			set
			{
				workedOn.Clear();
				workedOn.AddRange(value);
			}
		}

		[XmlIgnore]
		public IList<string> WorkedOn => workedOn;

		[XmlArray("InProgress")]
		[XmlArrayItem("ReleaseName", typeof(string))]
		public string[] InProgressStrings
		{
			get
			{
				return inProgress.ToArray();
			}
			set
			{
				inProgress.Clear();
				inProgress.AddRange(value);
			}
		}

		[XmlIgnore]
		public IList<string> InProgress => inProgress;
	}
}
