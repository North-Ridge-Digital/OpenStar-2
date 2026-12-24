using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Xml.XPath;
using System.Xml.Xsl;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.Util.Logging;

namespace TWC.I2.TrafficIncident
{
	public static class TrafficIncidentProcessor
	{
		private const short MAX_SHORT_DESC_LENGTH = 85;

		public static XmlDocument GetPrioritizedIncidents(XmlDocument docOrigIncidents)
		{
			Log.Info("TrafficIncidentProcessor - Begin");
			TrafficIncidentConfig config = new TrafficIncidentConfig();
			XmlDocument docPrioritizedIncidents = new XmlDocument();
			XPathNavigator nav = docOrigIncidents.CreateNavigator();
			try
			{
				double locLat = config.LocLat;
				double locLon = config.LocLon;
				Log.Info("TrafficIncidentProcessor - Primary Location lat/long={0},{1}", locLat, locLon);
				XsltArgumentList varList = new XsltArgumentList();
				varList.AddParam("locLat", string.Empty, locLat);
				varList.AddParam("locLon", string.Empty, locLon);
				TrafficIncidentXPathExtensions.CustomContext context = new TrafficIncidentXPathExtensions.CustomContext(new NameTable(), varList);
				context.AddNamespace("Extensions", "http://xpathExtensions");
				string strXPath = $"//DerivedTNRecord[Extensions:GetIncidentDistance(., $locLat, $locLon) <= {config.PrimaryRadius}]";
				XPathExpression xpath = XPathExpression.Compile(strXPath);
				xpath.SetContext(context);
				XmlElement rootOrig = docOrigIncidents.DocumentElement;
				XmlNode rootPrioritized = docPrioritizedIncidents.ImportNode(rootOrig, deep: false);
				docPrioritizedIncidents.AppendChild(rootPrioritized);
				bool bDone = false;
				int nRadiusIndex = 0;
				bool bKeepNode = false;
				string criterion = "";
				Dictionary<string, TrafficIncidentRecord> dicIncidentRecordsToKeep = new Dictionary<string, TrafficIncidentRecord>();
				while (!bDone && nRadiusIndex < 2)
				{
					int nCriterionIndex = 0;
					nRadiusIndex++;
					Log.Info("TrafficIncidentProcessor - Total of {0} incident(s) found within {1} mile radius", nav.Select(xpath).Count, (nRadiusIndex == 1) ? config.PrimaryRadius : config.SecondaryRadius);
					while (!bDone && nCriterionIndex < config.ConfigCriteria.Length)
					{
						criterion = config.GetCriterion(nCriterionIndex);
						foreach (XPathNavigator node in nav.Select(xpath))
						{
							double ranking = 0.0;
							bKeepNode = DoesNodeSatisfyCriterion(criterion, locLat, locLon, node, config, out ranking);
							LogIncidentNode(node, string.Format("Incident Found within {0} mile radius" + (bKeepNode ? " ***satisfying*** criteria {1}, ranking={2}" : " NOT satisfying criteria {1}"), (nRadiusIndex == 1) ? config.PrimaryRadius : config.SecondaryRadius, criterion, ranking));
							if (!bKeepNode)
							{
								continue;
							}
							foreach (XPathNavigator nodeDesc in node.Select("incident/short_desc"))
							{
								string desc = nodeDesc.Value.Trim();
								nodeDesc.SetValue(desc);
								if (desc.Length > 85)
								{
									Log.Warning("Incident with short description '{0}' longer than {1} chars found.", desc, (short)85);
								}
							}
							XmlNode nodeXml = (XmlNode)node.UnderlyingObject;
							XmlNode nodeToKeep = docPrioritizedIncidents.ImportNode(nodeXml, deep: true);
							TrafficIncidentRecord incidentRecord = new TrafficIncidentRecord(nodeToKeep, nRadiusIndex, nCriterionIndex, ranking);
							string incidentId = GetIncidentNodeValue(node, "incident_id");
							if (!dicIncidentRecordsToKeep.ContainsKey(incidentId))
							{
								dicIncidentRecordsToKeep.Add(incidentId, incidentRecord);
							}
						}
						nCriterionIndex++;
					}
					if (dicIncidentRecordsToKeep.Count >= config.NumberToStore)
					{
						bDone = true;
					}
					else if (nRadiusIndex < 2)
					{
						strXPath = $"//DerivedTNRecord[Extensions:GetIncidentDistance(., $locLat, $locLon) <= {config.SecondaryRadius}]";
						xpath = XPathExpression.Compile(strXPath);
						xpath.SetContext(context);
					}
					Log.Info("TrafficIncidentProcessor - {0} incident(s) found that satisfy criteria within {1} mile radius", dicIncidentRecordsToKeep.Count, (nRadiusIndex == 1) ? config.PrimaryRadius : config.SecondaryRadius);
				}
				if (dicIncidentRecordsToKeep.Count > 0)
				{
					int index = 0;
					foreach (KeyValuePair<string, TrafficIncidentRecord> item in from x in dicIncidentRecordsToKeep
						orderby x.Value.RadiusIndex, x.Value.CriterionIndex, x.Value.Ranking descending
						select x)
					{
						if (index <= config.NumberToStore - 1)
						{
							string incidentId2 = item.Key;
							XmlNode nodeToKeep2 = dicIncidentRecordsToKeep[incidentId2].Node;
							LogIncidentNode(nodeToKeep2, $"Keeping Incident {index}, that satisfied Criterion {config.GetCriterion(dicIncidentRecordsToKeep[incidentId2].CriterionIndex)} with Ranking {dicIncidentRecordsToKeep[incidentId2].Ranking}", bDebug: false);
							XmlElement elemIndex = docPrioritizedIncidents.CreateElement("index");
							elemIndex.InnerXml = index.ToString();
							nodeToKeep2.FirstChild.AppendChild(elemIndex);
							rootPrioritized.AppendChild(nodeToKeep2);
							index++;
							continue;
						}
						break;
					}
				}
			}
			catch (Exception ex)
			{
				throw new Exception($"TrafficIncidentProcessor - error in GetPrioritizedIncidents - message = {ex.Message}, stack trace = {ex.StackTrace}");
			}
			Log.Info("TrafficIncidentProcessor - End");
			return docPrioritizedIncidents;
		}

		private static string GetIncidentNodeValue(XmlNode node, string elemName)
		{
			string nodeValue = "";
			if (node == null)
			{
				return nodeValue;
			}
			string nodePath = $"incident/{elemName}";
			if (!string.IsNullOrEmpty(nodePath))
			{
				XmlNode myNode = node.SelectSingleNode(nodePath);
				if (myNode != null)
				{
					nodeValue = myNode.InnerXml;
				}
			}
			return nodeValue;
		}

		private static string GetIncidentNodeValue(XPathNavigator nodeXPath, string elemName)
		{
			XmlNode nodeXml = (XmlNode)nodeXPath.UnderlyingObject;
			return GetIncidentNodeValue(nodeXml, elemName);
		}

		private static void LogIncidentNode(XmlNode node, string prefix, bool bDebug = true)
		{
			string msg = string.Format("TrafficIncidentProcessor - {0} - Incident Record: IncidentId={1}, Type={2}, Severity={3}, Event Code={4}, Lat/Long={5},{6}, Short Desc={7}, From Free Flow Mins={8}, Start Time={9}", prefix, GetIncidentNodeValue(node, "incident_id"), GetIncidentNodeValue(node, "type"), GetIncidentNodeValue(node, "svrty"), GetIncidentNodeValue(node, "event_cd"), GetIncidentNodeValue(node, "lat"), GetIncidentNodeValue(node, "lon"), GetIncidentNodeValue(node, "short_desc"), GetIncidentNodeValue(node, "from_free_flow_mins"), (GetIncidentNodeValue(node, "startTime") == "") ? GetIncidentNodeValue(node, "start_time_gmt") : GetIncidentNodeValue(node, "startTime"));
			if (bDebug)
			{
				Log.Debug(msg);
			}
			else
			{
				Log.Info(msg);
			}
		}

		private static void LogIncidentNode(XPathNavigator nodeXPath, string prefix, bool bDebug = true)
		{
			XmlNode nodeXml = (XmlNode)nodeXPath.UnderlyingObject;
			LogIncidentNode(nodeXml, prefix, bDebug);
		}

		private static bool DoesNodeSatisfyCriterion(string criterion, double locLat, double locLon, XPathNavigator node, TrafficIncidentConfig config, out double ranking)
		{
			bool bKeepNode = false;
			ranking = 0.0;
			try
			{
				int svty = Convert.ToInt32(GetIncidentNodeValue(node, "svrty"));
				int type = Convert.ToInt32(GetIncidentNodeValue(node, "type"));
				int eventCode = Convert.ToInt32(GetIncidentNodeValue(node, "event_cd"));
				string strStartTime = GetIncidentNodeValue(node, "start_time_gmt");
				DateTime startTime;
				if (!string.IsNullOrEmpty(strStartTime))
				{
					try
					{
						startTime = new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc).AddSeconds(Convert.ToDouble(strStartTime)).ToLocalTime();
					}
					catch (Exception ex)
					{
						Log.Error("Error getting 'start_time_gmt' in TrafficIncidentProcessor - Exception: {0}", ex.ToString());
						throw ex;
					}
				}
				else
				{
					strStartTime = GetIncidentNodeValue(node, "startTime");
					if (string.IsNullOrEmpty(strStartTime))
					{
						Log.Error("Error getting start time in TrafficIncidentProcessor - both 'start_time_gmt' and 'startTime' are missing or empty. Cannot process traffic incident!");
						return false;
					}
					try
					{
						CultureInfo provider = CultureInfo.InvariantCulture;
						startTime = DateTime.ParseExact(strStartTime, "yyyyMMddHHmmss", provider);
					}
					catch (Exception ex2)
					{
						Log.Error("Error getting 'startTime' in TrafficIncidentProcessor - Exception: {0}", ex2.ToString());
						throw ex2;
					}
				}
				switch (criterion)
				{
				case "Sev4":
					if (svty == 4)
					{
						bKeepNode = true;
					}
					break;
				case "Type4":
					if (type == 4 && svty == 3)
					{
						bKeepNode = true;
					}
					break;
				case "Type1":
					if (type == 1 && svty != 4 && config.Type1EventCodesToInclude.Length > 0 && config.Type1EventCodesToInclude.Any((string e) => eventCode.ToString().Contains(e)) && DateTime.Now <= startTime.AddMinutes(config.StartTimeThresholdMinutes1))
					{
						bKeepNode = true;
					}
					break;
				case "Type2":
					if (type == 2 && svty != 4 && config.Type2EventCodesToInclude.Length > 0 && config.Type2EventCodesToInclude.Any((string e) => eventCode.ToString().Contains(e)))
					{
						bKeepNode = true;
					}
					break;
				case "Type3":
					if (type != 3 || svty == 4)
					{
						break;
					}
					if (config.Type3EventCodesToExclude.Length > 0)
					{
						if (!config.Type3EventCodesToExclude.Any((string e) => eventCode.ToString().Contains(e)))
						{
							bKeepNode = true;
						}
					}
					else
					{
						bKeepNode = true;
					}
					break;
				case "Type1Older":
					if (type == 1 && svty != 4 && config.Type1EventCodesToInclude.Length > 0 && config.Type1EventCodesToInclude.Any((string e) => eventCode.ToString().Contains(e)) && DateTime.Now <= startTime.AddMinutes(config.StartTimeThresholdMinutes2) && DateTime.Now > startTime.AddMinutes(config.StartTimeThresholdMinutes1))
					{
						bKeepNode = true;
					}
					break;
				}
				if (bKeepNode)
				{
					switch (criterion)
					{
					case "Sev4":
					case "Type4":
					case "Type1":
					case "Type1Older":
					{
						double proximity = GetIncidentDistance(node, locLat, locLon);
						if (proximity >= 0.0)
						{
							ranking = 1.0 / (1.0 + proximity);
						}
						break;
					}
					case "Type2":
					{
						if (config.Type2EventCodesToInclude.Length <= 0)
						{
							break;
						}
						int i = 0;
						string[] type2EventCodesToInclude = config.Type2EventCodesToInclude;
						foreach (string evcd in type2EventCodesToInclude)
						{
							i++;
							if (eventCode.ToString().ToLower() == evcd.ToLower())
							{
								ranking = 1.0 / (double)i;
								break;
							}
						}
						break;
					}
					case "Type3":
					{
						string nodeFromTypicalMins = GetIncidentNodeValue(node, "from_typical_mins");
						double fromTypicalMins = Convert.ToDouble(nodeFromTypicalMins);
						ranking = fromTypicalMins;
						break;
					}
					}
				}
			}
			catch (Exception ex3)
			{
				throw new Exception($"TrafficIncidentProcessor - error in DoesNodeSatisfyCriterion - message = {ex3.Message}, stack trace = {ex3.StackTrace}");
			}
			return bKeepNode;
		}

		public static double GetIncidentDistance(XPathNodeIterator node, double locLat, double locLon)
		{
			double incidentLat = Convert.ToDouble(node.Current.SelectSingleNode("incident/lat").InnerXml);
			double incidentLon = Convert.ToDouble(node.Current.SelectSingleNode("incident/lon").InnerXml);
			return GeoUtility.distance(locLat, locLon, incidentLat, incidentLon, 'M');
		}

		public static double GetIncidentDistance(XPathNavigator node, double locLat, double locLon)
		{
			double incidentLat = Convert.ToDouble(GetIncidentNodeValue(node, "lat"));
			double incidentLon = Convert.ToDouble(GetIncidentNodeValue(node, "lon"));
			return GeoUtility.distance(locLat, locLon, incidentLat, incidentLon, 'M');
		}
	}

	public class TrafficIncidentRecord
	{

		private TrafficIncidentRecord()
		{
		}

		public TrafficIncidentRecord(XmlNode argNode, int argRadiusIndex, int argCriterionIndex, double argRanking)
		{
			node = argNode;
			radiusIndex = argRadiusIndex;
			criterionIndex = argCriterionIndex;
			ranking = argRanking;
		}
		private XmlNode node;

		private int radiusIndex;

		private int criterionIndex;

		private double ranking;

		public XmlNode Node
		{
			get
			{
				return node;
			}
			private set
			{
			}
		}

		public int RadiusIndex
		{
			get
			{
				return radiusIndex;
			}
			private set
			{
			}
		}

		public int CriterionIndex
		{
			get
			{
				return criterionIndex;
			}
			private set
			{
			}
		}

		public double Ranking
		{
			get
			{
				return ranking;
			}
			private set
			{
			}
		}
	}
}
