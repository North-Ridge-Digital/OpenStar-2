using System.Collections.Generic;
using System.IO;
using System.Xml.Serialization;
using System.Xml;
using System;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util
{
	public class MachineConfigManager : IMachineConfigManager
	{
		private const string MACHINE_CONFIG_FILE = "MachineConfig.xml";

		private const string STAR_FLAGS_FILE = "StarFlags.xml";

		private const string STAR_FLAGS_XSD = "StarFlags.xsd";

		private bool alwaysReloadCache;

		private string starFlagFile;

		private string machineConfigFile;

		private FileObjectCache<StarFlags> sfCache;

		private FileObjectCache<MachineConfig> mcCache;

		public MachineConfigManager()
			: this(alwaysReloadCache: true)
		{
		}

		public MachineConfigManager(bool alwaysReloadCache)
		{
			Log.Debug("new MachineConfigManager alwaysReloadCache={0}", alwaysReloadCache);
			this.alwaysReloadCache = alwaysReloadCache;
			starFlagFile = Path.Combine(Config.ManagedConfigRoot, "StarFlags.xml");
			machineConfigFile = Path.Combine(Config.ManagedConfigRoot, "MachineConfig.xml");
			GetCache();
		}

		public MachineConfigManager(string starFlagsPath, string machineConfigPath, bool alwaysReloadCache)
		{
			starFlagFile = starFlagsPath;
			machineConfigFile = machineConfigPath;
			this.alwaysReloadCache = alwaysReloadCache;
			GetCache();
		}

		private void GetCache()
		{
			Log.Debug("GetCache new FileObjectCache for StarFlagsLoader");
			sfCache = new FileObjectCache<StarFlags>(StarFlagsLoader, alwaysReloadCache);
			mcCache = new FileObjectCache<MachineConfig>(MachineConfigLoader, alwaysReloadCache);
		}

		public IList<string> GetFlags()
		{
			StarFlags starFlags = sfCache.Get(starFlagFile);
			if (starFlags == null || starFlags.Flags == null)
			{
				return new List<string>();
			}
			return starFlags.Flags;
		}

		public bool HasFlag(string flag)
		{
			StarFlags starFlags = sfCache.Get(starFlagFile);
			if (starFlags == null || starFlags.Flags == null)
			{
				return false;
			}
			return starFlags.Flags.Contains(flag);
		}

		public bool HasAllFlags(IList<string> flags)
		{
			foreach (string flag in flags)
			{
				if (!HasFlag(flag))
				{
					return false;
				}
			}
			return true;
		}

		public string GetHeadendId()
		{
			return mcCache.Get(machineConfigFile).HeadendId;
		}

		private static StarFlags StarFlagsLoader(string fname)
		{
			StarFlags sf = new StarFlags();
			if (File.Exists(fname))
			{
				XmlDocument doc = SETools.LoadXmlDocument(fname, Path.Combine(Config.XmlSchemaRoot, "StarFlags.xsd"));
				XmlNodeList flagNodes = doc.GetElementsByTagName("Flag");
				foreach (XmlNode flag in flagNodes)
				{
					sf.Flags.Add(flag.InnerXml);
				}
			}
			return sf;
		}

		private static MachineConfig MachineConfigLoader(string fname)
		{
			MachineConfig mf = new MachineConfig();
			if (File.Exists(fname))
			{
				try
				{
					mf = SETools.DeserializeObject<MachineConfig>(fname);
				}
				catch (Exception innerException)
				{
					throw new Exception($"Invalid xml file {fname}", innerException);
				}
			}
			return mf;
		}
	}

	[XmlRoot]
	public class StarFlags
	{
		[XmlArrayItem("Flag")]
		public List<string> Flags = new List<string>();
	}
}
