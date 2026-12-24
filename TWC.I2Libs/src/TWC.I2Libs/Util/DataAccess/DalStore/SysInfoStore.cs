using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Xml;
using System;
using TWC.Util.Logging;

namespace TWC.I2.Util.DataAccess.DalStore
{
	public class SysInfoStore : AbtsractDalStore
	{
		private delegate string RecProducer(string key, DateTime expiration, Dictionary<string, string> dicPlaylistValues);

		private const string TagTemplate = "<{0}>{1}</{0}>";

		private readonly string recType;

		private readonly RecProducer recProducer;

		static SysInfoStore()
		{
		}

		public SysInfoStore(string recType)
		{
			this.recType = recType;
			switch (recType)
			{
			case "system":
				recProducer = GetSystemRecord;
				break;
			case "identity":
				recProducer = GetIdentityRecord;
				break;
			case "event":
				recProducer = EventDataRecord.GetEventRecord;
				break;
			}
		}

		public static string GetSystemRecord(string key, DateTime now, Dictionary<string, string> dicPlaylistValues)
		{
			Log.Debug("SysInfoStore:GetSystemRecord new MachineConfigManager");
			MachineConfigManager mcm = new MachineConfigManager();
			return GetSystemRecord(mcm, now, dicPlaylistValues);
		}

		public static string GetSystemRecord(MachineConfigManager mcm, DateTime now, Dictionary<string, string> dicPlaylistValues)
		{
			return GetSystemRecord(mcm.GetHeadendId(), mcm.GetFlags(), now, dicPlaylistValues);
		}

		public static string GetSystemRecord(string headendId, IEnumerable<string> keywords, DateTime now, Dictionary<string, string> dicPlaylistValues)
		{
			string versionString = "";
			string versionNumber = "0000000";
			try
			{
				Version version = Assembly.GetExecutingAssembly().GetName().Version;
				versionString = $"{version.Major}.{version.Minor}.{version.Build}.{version.Revision}";
				versionNumber = $"{version.Major}{version.Minor:000}{version.Build:000}";
			}
			catch (Exception ex)
			{
				Log.Error("An error occurred while trying to get version number, Exception = " + ex.Message.ToString());
			}
			Log.Debug("i2VersionString = " + versionString + ", i2VersionNumber = " + versionNumber);
			StringBuilder sb = new StringBuilder("<system>");
			sb.AppendFormat("<{0}>{1}</{0}>", "headendId", headendId);
			sb.Append("<keywords>  ");
			foreach (string kw in keywords)
			{
				sb.AppendFormat("{0}, ", kw);
			}
			sb.Length -= 2;
			sb.Append("</keywords>");
			sb.AppendFormat("<{0}>{1}</{0}>", "date", now.ToString("MM/dd/yyyy"));
			sb.AppendFormat("<{0}>{1}</{0}>", "time", now.ToString("HH:mm:ss"));
			sb.AppendFormat("<{0}>{1}</{0}>", "dateUTC", now.ToUniversalTime().ToString("MM/dd/yyyy"));
			sb.AppendFormat("<{0}>{1}</{0}>", "timeUTC", now.ToUniversalTime().ToString("HH:mm:ss"));
			sb.AppendFormat("<{0}>{1}</{0}>", "day", (int)now.DayOfWeek);
			sb.AppendFormat("<{0}>{1}</{0}>", "month", now.Month);
			sb.AppendFormat("<{0}>{1}</{0}>", "dayMonth", now.Day);
			sb.AppendFormat("<{0}>{1}</{0}>", "hour", now.ToString("HH"));
			sb.AppendFormat("<{0}>{1}</{0}>", "minute", now.ToString("mm"));
			sb.AppendFormat("<{0}>{1}</{0}>", "second", now.ToString("ss"));
			sb.AppendFormat("<{0}>{1}</{0}>", "logo", (dicPlaylistValues != null && dicPlaylistValues.ContainsKey("logo")) ? dicPlaylistValues["logo"] : "");
			sb.AppendFormat("<{0}>{1}</{0}>", "flavor", (dicPlaylistValues != null && dicPlaylistValues.ContainsKey("flavor")) ? dicPlaylistValues["flavor"] : "");
			sb.AppendFormat("<{0}>{1}</{0}>", "tagInstanceId", (dicPlaylistValues != null && dicPlaylistValues.ContainsKey("tagInstanceId")) ? dicPlaylistValues["tagInstanceId"] : "");
			sb.AppendFormat("<{0}>{1}</{0}>", "i2VersionString", versionString);
			sb.AppendFormat("<{0}>{1}</{0}>", "i2VersionNumber", versionNumber);
			sb.Append("</system>");
			return sb.ToString();
		}

		public static string GetIdentityRecord(XmlDocument doc)
		{
			StringBuilder sb = new StringBuilder();
			using (XmlWriter writer = XmlWriter.Create(sb))
			{
				writer.WriteStartDocument();
				writer.WriteStartElement("identity");
				foreach (XmlElement node in doc.SelectNodes("/Config/ConfigDef/ConfigItems/ConfigItem"))
				{
					writer.WriteStartElement(node.GetAttribute("key"));
					writer.WriteString(node.GetAttribute("value"));
					writer.WriteEndElement();
				}
				writer.WriteEndElement();
				writer.WriteEndDocument();
			}
			return sb.ToString();
		}

		public static string GetIdentityRecord()
		{
			XmlDocument doc = new XmlDocument();
			string fname = Path.Combine(Config.ManagedConfigRoot, "MachineProductCfg.xml");
			if (File.Exists(fname))
			{
				doc.Load(fname);
			}
			return GetIdentityRecord(doc);
		}

		public override string Get(string key, DateTime expiration, bool bAllFieldsRequired, Dictionary<string, string> dicPlaylistValues)
		{
			if (recProducer == null)
			{
				return null;
			}
			return recProducer(key, expiration, dicPlaylistValues);
		}

		public override void Store(XmlElement record)
		{
			ReadOnlyException();
		}

		public override void StoreData(string fileName)
		{
			ReadOnlyException();
		}

		public override List<string> GetAllKeys()
		{
			return recType switch
			{
				"system" => new string[1] { "system" }.ToList(), 
				"identity" => new string[1] { "identity" }.ToList(), 
				"event" => Directory.GetFiles(EventDataRecord.EventDescriptorsPath).ToList(), 
				_ => null, 
			};
		}

		public override void Truncate()
		{
		}

		public override void Clear()
		{
		}

		public override void Delete(string key)
		{
			ReadOnlyException();
		}

		private static string GetIdentityRecord(string key, DateTime expiration, Dictionary<string, string> dicPlaylistValues)
		{
			return GetIdentityRecord();
		}

		private void ReadOnlyException()
		{
			string msg = $"'{recType}' records are read-only";
			throw new InvalidOperationException(msg);
		}
	}
}
