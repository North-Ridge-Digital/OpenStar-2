using System.IO;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.Util.Logging;

namespace TWC.I2.TrafficIncident
{
	public class TrafficIncidentConfig
	{

		public string GetCriterion(int index)
		{
			string criterion = "Sev4";
			if (index >= 0 && index < configCriteria.Length)
			{
				string configIndex = configCriteria[index];
				int iConfigCriterion = Convert.ToInt32(configIndex) - 1;
				if (iConfigCriterion >= 0 && iConfigCriterion < CRITERIA.Length)
				{
					criterion = CRITERIA[iConfigCriterion];
				}
			}
			return criterion;
		}
		public const string SEV4 = "Sev4";

		public const string TYPE1 = "Type1";

		public const string TYPE2 = "Type2";

		public const string TYPE3 = "Type3";

		public const string TYPE4 = "Type4";

		public const string TYPE1OLDER = "Type1Older";

		public const int NUM_RADII = 2;

		private int trafficIncidentNumberToStore = 3;

		private int trafficIncidentPrimaryRadius = 15;

		private int trafficIncidentSecondaryRadius = 30;

		private string trafficIncidentCriteriaOrder = "1,2,3,4,5,6";

		private string trafficIncidentType1EventCodesToInclude = "16,24,25,26,27,240,303,323,363,401,402,405,492,735,799,925,926,938,943,945,947,949,956,957,961,965,969,980,982,987,993,995,1020,1035,1338,2000";

		private string trafficIncidentType2EventCodesToInclude = "";

		private string trafficIncidentType3EventCodesToExclude = "16,24,25,26,27,240,303,323,363,401,402,405,492,735,799,925,926,938,943,945,947,949,956,957,961,965,969,980,982,987,993,995,1020,1035,1338,2000";

		private int trafficIncidentStartTimeThresholdMinutes1 = 10080;

		private int trafficIncidentStartTimeThresholdMinutes2 = 40320;

		private string[] type1EventCodesToInclude = new string[0];

		private string[] type2EventCodesToInclude = new string[0];

		private string[] type3EventCodesToExclude = new string[0];

		private double locLat;

		private double locLon;

		private char[] DIRECTION_CHARS = new char[4] { 'N', 'S', 'E', 'W' };

		private string[] CRITERIA = new string[6] { "Sev4", "Type4", "Type1", "Type2", "Type3", "Type1Older" };

		private string[] configCriteria = new string[6] { "1", "2", "3", "4", "5", "6" };

		public int NumberToStore
		{
			get
			{
				return trafficIncidentNumberToStore;
			}
			private set
			{
			}
		}

		public int PrimaryRadius
		{
			get
			{
				return trafficIncidentPrimaryRadius;
			}
			private set
			{
			}
		}

		public int SecondaryRadius
		{
			get
			{
				return trafficIncidentSecondaryRadius;
			}
			private set
			{
			}
		}

		public string[] ConfigCriteria
		{
			get
			{
				return configCriteria;
			}
			private set
			{
			}
		}

		public string[] Type1EventCodesToInclude
		{
			get
			{
				return type1EventCodesToInclude;
			}
			private set
			{
			}
		}

		public string[] Type2EventCodesToInclude
		{
			get
			{
				return type2EventCodesToInclude;
			}
			private set
			{
			}
		}

		public string[] Type3EventCodesToExclude
		{
			get
			{
				return type3EventCodesToExclude;
			}
			private set
			{
			}
		}

		public int StartTimeThresholdMinutes1
		{
			get
			{
				return trafficIncidentStartTimeThresholdMinutes1;
			}
			private set
			{
			}
		}

		public int StartTimeThresholdMinutes2
		{
			get
			{
				return trafficIncidentStartTimeThresholdMinutes2;
			}
			private set
			{
			}
		}

		public double LocLat
		{
			get
			{
				return locLat;
			}
			private set
			{
			}
		}

		public double LocLon
		{
			get
			{
				return locLon;
			}
			private set
			{
			}
		}

		private XmlDocument GetIdentityRecord()
		{
			XmlDocument doc = new XmlDocument();
			string fname = Path.Combine(Config.ManagedConfigRoot, "MachineProductCfg.xml");
			if (File.Exists(fname))
			{
				doc.Load(fname);
			}
			return doc;
		}

		private void LoadTrafficConfig()
		{
			XmlDocument doc = new XmlDocument();
			string fname = Path.Combine(Config.ManagedConfigRoot, "TrafficConfig.xml");
			if (File.Exists(fname))
			{
				doc.Load(fname);
			}
			trafficIncidentNumberToStore = GetTrafficConfigOptionInt(doc, "IncidentNumberToStore");
			trafficIncidentPrimaryRadius = GetTrafficConfigOptionInt(doc, "IncidentPrimaryRadius");
			trafficIncidentSecondaryRadius = GetTrafficConfigOptionInt(doc, "IncidentSecondaryRadius");
			trafficIncidentCriteriaOrder = GetTrafficConfigOptionString(doc, "IncidentCriteriaOrder");
			trafficIncidentType1EventCodesToInclude = GetTrafficConfigOptionString(doc, "IncidentType1EventCodesToInclude");
			trafficIncidentType2EventCodesToInclude = GetTrafficConfigOptionString(doc, "IncidentType2EventCodesToInclude");
			trafficIncidentType3EventCodesToExclude = GetTrafficConfigOptionString(doc, "IncidentType3EventCodesToExclude");
			trafficIncidentStartTimeThresholdMinutes1 = GetTrafficConfigOptionInt(doc, "IncidentStartTimeThresholdMinutes1");
			trafficIncidentStartTimeThresholdMinutes2 = GetTrafficConfigOptionInt(doc, "IncidentStartTimeThresholdMinutes2");
		}

		private void GetPrimaryLocationLatLon(XmlDocument docIdentityRec, out double lat, out double lon)
		{
			lat = 0.0;
			lon = 0.0;
			try
			{
				XmlNode nodePrimaryLatLong = docIdentityRec.SelectSingleNode("//ConfigItem[@key='PrimaryLatitudeLongitude']");
				if (nodePrimaryLatLong != null)
				{
					string latLong = nodePrimaryLatLong.Attributes["value"].Value;
					string[] values = latLong.Split('-');
					string strlon = values[0];
					string strlat = values[1];
					lat = Convert.ToDouble(strlat.Trim(DIRECTION_CHARS));
					if (strlat.ToLower().Contains("s"))
					{
						lat *= -1.0;
					}
					lon = Convert.ToDouble(strlon.Trim(DIRECTION_CHARS));
					if (strlon.ToLower().Contains("w"))
					{
						lon *= -1.0;
					}
					return;
				}
				throw new Exception("TrafficIncidentConfig - cannot locate 'PrimaryLatitudeLongitude' value in Identity record");
			}
			catch (Exception ex)
			{
				throw new Exception($"TrafficIncidentConfig - error calculating Primary Lat/Long from Identity record - message = {ex.Message}, stack trace = {ex.StackTrace}");
			}
		}

		private string GetTrafficConfigNodeValue(XmlDocument doc, string option)
		{
			string nodeValue = "";
			XmlElement e = (XmlElement)doc.SelectSingleNode($"/TrafficConfig/{option}");
			if (e != null)
			{
				nodeValue = e.InnerText;
			}
			return nodeValue;
		}

		private string GetTrafficConfigOptionString(XmlDocument doc, string option)
		{
			return GetTrafficConfigNodeValue(doc, option);
		}

		private int GetTrafficConfigOptionInt(XmlDocument doc, string option)
		{
			int value = 0;
			try
			{
				value = Convert.ToInt32(GetTrafficConfigNodeValue(doc, option));
			}
			catch (Exception ex)
			{
				Log.Error("TrafficIncidentConfig - error in GetTrafficConfigOption(), returning zero - Error getting value for {0}, Error Message = {1}", option, ex.Message);
			}
			return value;
		}

		public TrafficIncidentConfig()
		{
			try
			{
				LoadTrafficConfig();
				XmlDocument docIdentityRec = GetIdentityRecord();
				XmlNode nodePrimaryRadius = docIdentityRec.SelectSingleNode("//ConfigItem[@key='TrafficIncidentPrimaryRadius']");
				if (nodePrimaryRadius != null && !string.IsNullOrEmpty(nodePrimaryRadius.Attributes["value"].Value))
				{
					trafficIncidentPrimaryRadius = Convert.ToInt32(nodePrimaryRadius.Attributes["value"].Value);
				}
				XmlNode nodeSecondaryRadius = docIdentityRec.SelectSingleNode("//ConfigItem[@key='TrafficIncidentSecondaryRadius']");
				if (nodeSecondaryRadius != null && !string.IsNullOrEmpty(nodeSecondaryRadius.Attributes["value"].Value))
				{
					trafficIncidentSecondaryRadius = Convert.ToInt32(nodeSecondaryRadius.Attributes["value"].Value);
				}
				GetPrimaryLocationLatLon(docIdentityRec, out locLat, out locLon);
				if (!string.IsNullOrEmpty(trafficIncidentCriteriaOrder))
				{
					configCriteria = trafficIncidentCriteriaOrder.Split(',');
				}
				if (!string.IsNullOrEmpty(trafficIncidentType1EventCodesToInclude))
				{
					type1EventCodesToInclude = trafficIncidentType1EventCodesToInclude.Split(',');
				}
				if (!string.IsNullOrEmpty(trafficIncidentType2EventCodesToInclude))
				{
					type2EventCodesToInclude = trafficIncidentType2EventCodesToInclude.Split(',');
				}
				if (!string.IsNullOrEmpty(trafficIncidentType3EventCodesToExclude))
				{
					type3EventCodesToExclude = trafficIncidentType3EventCodesToExclude.Split(',');
				}
			}
			catch (Exception ex)
			{
				throw new Exception($"TrafficIncidentConfig - error retrieving values from Identity record and/or Config - message = {ex.Message}, stack trace = {ex.StackTrace}");
			}
		}
	}
}
