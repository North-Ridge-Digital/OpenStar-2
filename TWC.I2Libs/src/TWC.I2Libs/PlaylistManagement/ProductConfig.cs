using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml.Serialization;
using System.Xml;
using System;
using TWC.I2.Common;
using TWC.I2.Rulesets;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.Util.Logging;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("Config")]
	public class ProductConfig
	{

		public static void ResetMachineConfig()
		{
			lock (locker)
			{
				machineConfigDef = null;
			}
		}

		public static ProductConfig LoadConfig(IEnumerable<string> configFiles, IDictionary<string, string> dataViewTimes, DataAccessLayer dal)
		{
			string configRoot = Config.ManagedConfigRoot;
			XmlDocument doc = null;
			ProductConfig result = new ProductConfig(dataViewTimes);
			try
			{
				lock (locker)
				{
					if (machineConfigDef == null)
					{
						doc = new XmlDocument();
						doc.Load(configRoot + "\\MachineProductCfg.xml");
						machineConfigDef = GetConfigDef(result, doc, dal, configRoot + "\\MachineProductCfg.xml");
					}
					SetConfigFromElement(result, machineConfigDef);
				}
			}
			catch (Exception ex)
			{
				Log.Error("ProductConfig problem loading '{0}' - '{1}')", configRoot + "\\MachineProductCfg.xml", ex.Message);
			}
			foreach (string configPath in configFiles)
			{
				try
				{
					doc = new XmlDocument();
					doc.Load(configPath);
					XmlNode configDef = GetConfigDef(result, doc, dal, configPath);
					SetConfigFromElement(result, configDef);
				}
				catch (FileNotFoundException)
				{
				}
			}
			return result;
		}

		public string FindKey(string key)
		{
			return FindKey(key, 0);
		}

		public XmlDocument FindRecord(string key)
		{
			XmlDocument doc = null;
			recordDictionary.TryGetValue(key, out doc);
			return doc;
		}

		public void LoadData(DataRef d, DataAccessLayer dal)
		{
			string key = d.Key;
			Match m = r.Match(key);
			if (m.Length > 0)
			{
				key = FindKey(key);
				if (key == null)
				{
					throw new PlaylistManagementException($"Unable resolve key {d.Key} in DataRef");
				}
			}
			d.ResolvedKey = key;
			if (d.NoLookupRequired)
			{
				d.Data = new XmlDocument();
				XmlElement n1 = d.Data.CreateElement(d.DataType);
				d.Data.AppendChild(n1);
				XmlNode n2 = d.Data.CreateElement("value");
				n1.AppendChild(n2);
				m = r.Match(d.Key);
				if (m.Length == 0)
				{
					key = FindKey(key);
					if (key == null)
					{
						throw new PlaylistManagementException($"Unable resolve key {d.Key} in DataRef");
					}
				}
				n2.AppendChild(d.Data.CreateTextNode(key));
				return;
			}
			XmlDocument doc = FindRecord(key);
			if (doc != null)
			{
				d.Data = doc;
			}
			if (d.Data == null)
			{
				d.Data = vcm.GetAndBuildAudio(d.DataType, d.ResolvedKey, dal);
			}
			if (d.Data == null)
			{
				d.Data = dal.Get(d.DataType, key, d.AllFieldsRequired);
			}
			if (d.Data == null)
			{
				return;
			}
			List<Override> overrides = null;
			if (d.Key[0] != '{')
			{
				return;
			}
			string overKey = d.Key.Substring(1, d.Key.Length - 2);
			overrideDictionary.TryGetValue(overKey, out overrides);
			if (overrides == null)
			{
				return;
			}
			d.Data = (XmlDocument)d.Data.Clone();
			foreach (Override o in overrides)
			{
				XmlNode node = d.Data.SelectSingleNode(d.DataType + "/" + o.name);
				if (node != null)
				{
					XmlNode oNode = node.Attributes.GetNamedItem("overridable");
					if (oNode != null && oNode.Value.Equals("true"))
					{
						node.InnerText = o.value;
						Log.Info("Overriding '{0}' value to '{1}' for key '{2}'", o.name, o.value, overKey);
					}
				}
			}
		}
		private struct Override
		{
			public string name;

			public string value;
		}

		private Dictionary<string, XmlDocument> recordDictionary = new Dictionary<string, XmlDocument>();

		private Dictionary<string, string> configDictionary = new Dictionary<string, string>();

		private IDictionary<string, string> dataViewTimesDictionary = new Dictionary<string, string>();

		private IDictionary<string, List<Override>> overrideDictionary = new Dictionary<string, List<Override>>();

		private int id;

		private Regex r = new Regex("({[^{]*})");

		private static XmlNode machineConfigDef = null;

		private static object locker = new object();

		private VocalClipManager vcm = new VocalClipManager();

		public Dictionary<string, XmlDocument> RecordDictionary => recordDictionary;

		public int ID
		{
			get
			{
				return id;
			}
			set
			{
				id = value;
			}
		}

		protected Dictionary<string, string> ConfigDictionary => configDictionary;

		private string FindKey(string key, int i)
		{
			string originalKey = key;
			while (i < 10)
			{
				i++;
				Match m = r.Match(key);
				if (m.Length > 0)
				{
					string indirect = FindKey(m.Value.Substring(1, m.Value.Length - 2), ++i);
					if (indirect == null)
					{
						return null;
					}
					key = key.Replace(m.Value, indirect);
					m = r.Match(key);
					if (m.Length == 0)
					{
						return key;
					}
					continue;
				}
				string val = CheckDictionaries(key);
				if (val != null)
				{
					Match rm = r.Match(val);
					if (rm.Length > 0)
					{
						key = val;
						continue;
					}
				}
				return val;
			}
			Log.Error("ProductConfig error - circular references for key ('{0}')", originalKey);
			return null;
		}

		private string CheckDictionaries(string key)
		{
			string result = null;
			if (!configDictionary.TryGetValue(key, out result))
			{
				dataViewTimesDictionary.TryGetValue(key, out result);
			}
			return result;
		}

		private static string RunRules(ProductConfig config, XmlDocument doc, DataAccessLayer dal)
		{
			using IRuleset<string> rs = XmlParser.parseRulesetXmlDoc(doc, "ConfigDef", ParseRuleResult);
			XmlNode dataRefsNode = doc.DocumentElement.SelectSingleNode("Ruleset/DataRefs");
			List<DataRef> dRefs = DeserializeDataRefs(dataRefsNode);
			Dictionary<string, XmlDocument> data = new Dictionary<string, XmlDocument>();
			foreach (DataRef d in dRefs)
			{
				config.LoadData(d, dal);
				data[d.Name] = d.Data;
			}
			return rs.Evaluate(data);
		}

		public static string ParseRuleResult(XmlNode resultNode)
		{
			return (resultNode as XmlElement).GetAttribute("name");
		}

		private static XmlNode GetConfigDef(ProductConfig config, XmlDocument doc, DataAccessLayer dal, string configFile)
		{
			string configDefName = RunRules(config, doc, dal);
			if (string.IsNullOrEmpty(configDefName))
			{
				configDefName = "default";
			}
			XmlNode configDef = null;
			configDef = ((!(configDefName == "default")) ? doc.SelectSingleNode("Config/ConfigDef[@name='" + configDefName + "']") : doc.SelectSingleNode("Config/ConfigDef[@name='default']|Config/ConfigDef[not(@name)]"));
			if (configDef == null)
			{
				Log.Warning($"ConfigDef \"{configDefName}\" section is not defined in {configFile}.");
				throw new PlaylistManagementException("no default config found");
			}
			return configDef;
		}

		private static void SetConfigFromElement(ProductConfig result, XmlNode configDef)
		{
			string key = null;
			string value = null;
			Override over = default(Override);
			foreach (XmlElement e in configDef.SelectNodes("ConfigItems/ConfigItem|ConfigRecords/ConfigRecord"))
			{
				if (e.Name == "ConfigItem")
				{
					key = e.Attributes.GetNamedItem("key").Value;
					value = e.Attributes.GetNamedItem("value").Value;
					result.ConfigDictionary[key] = value;
					XmlNodeList overrideNodes = e.SelectNodes("override");
					if (overrideNodes != null && overrideNodes.Count > 0)
					{
						List<Override> overrideList = new List<Override>();
						foreach (XmlElement oElement in overrideNodes)
						{
							over.name = oElement.Attributes.GetNamedItem("name").Value;
							over.value = oElement.Attributes.GetNamedItem("value").Value;
							if (!string.IsNullOrEmpty(over.name) && !string.IsNullOrEmpty(over.value))
							{
								overrideList.Add(over);
							}
						}
						result.overrideDictionary[key] = overrideList;
					}
					else
					{
						result.overrideDictionary[key] = null;
					}
				}
				else
				{
					key = e.Attributes.GetNamedItem("key").Value;
					XmlDocument newDoc = new XmlDocument();
					newDoc.AppendChild(newDoc.ImportNode(e.FirstChild, deep: true));
					result.RecordDictionary[key] = newDoc;
				}
			}
		}

		private static List<DataRef> DeserializeDataRefs(XmlNode datarefs)
		{
			List<DataRef> results = new List<DataRef>();
			if (datarefs == null)
			{
				return results;
			}
			foreach (XmlNode n in datarefs.SelectNodes("Ref"))
			{
				results.Add(DataRef.CreateFromNode(n));
			}
			return results;
		}

		public ProductConfig(IDictionary<string, string> dataViewTimes)
		{
			if (dataViewTimes != null)
			{
				dataViewTimesDictionary = dataViewTimes;
			}
		}
	}
}
