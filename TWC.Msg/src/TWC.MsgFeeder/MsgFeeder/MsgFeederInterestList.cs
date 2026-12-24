using System.IO;
using System.Linq;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.Util.Logging;

namespace TWC.I2.MsgFeeder
{
	public static class MsgFeederInterestList
	{
		private static XmlDocument docInterestList;

		public static void Load(string path)
		{
			if (docInterestList == null)
			{
				docInterestList = new XmlDocument();
				docInterestList.PreserveWhitespace = false;
				docInterestList.Load(path);
			}
		}

		public static string GetICAO(string locKey)
		{
			if (docInterestList == null)
			{
				Log.Error("Interest List was not loaded... cannot get ICAO code");
				return "";
			}
			string icaoCode = "";
			XmlNode node = docInterestList.SelectSingleNode(string.Format("mapping/map[@dicastid='{0}' or @teccid='{0}' or @airportid='{0}']", locKey));
			if (node != null)
			{
				icaoCode = node.Attributes["icao"].Value;
			}
			return icaoCode;
		}

		public static string GetAlertId(XmlNode i2mNode)
		{
			if (docInterestList == null)
			{
				Log.Error("Interest List was not loaded... cannot get the alert id");
				return "";
			}
			string alertId = "";
			string ePhenom = i2mNode.SelectSingleNode("BEHdr/bEvent/ePhenom").InnerText;
			string eSgnfcnc = i2mNode.SelectSingleNode("BEHdr/bEvent/eSgnfcnc").InnerText;
			string eETN = i2mNode.SelectSingleNode("BEHdr/bEvent/eETN").InnerText;
			string eOfficeId = i2mNode.SelectSingleNode("BEHdr/bEvent/eOfficeId").InnerText;
			string eActionCd = i2mNode.SelectSingleNode("BEHdr/bEvent/eActionCd").InnerText;
			string bLocCd = i2mNode.SelectSingleNode("BEHdr/bLocations/bLocCd").InnerText;
			string bStCd = i2mNode.SelectSingleNode("BEHdr/bLocations/bStCd").InnerText;
			string procTm = i2mNode.SelectSingleNode("BEHdr/procTm").InnerText;
			string bPIL = i2mNode.SelectSingleNode("BEHdr/bPIL").InnerText;
			XmlNode node = docInterestList.SelectSingleNode($"mapping/alert[@ePhenom='{ePhenom}' and @eSgnfcnc='{eSgnfcnc}']");
			if (node != null && (string.IsNullOrEmpty(node.Attributes["eOfficeId"].Value) || node.Attributes["eOfficeId"].Value.ToLower() == "all" || node.Attributes["eOfficeId"].Value.Split(',').Contains(eOfficeId)) && (string.IsNullOrEmpty(node.Attributes["eActionCd"].Value) || node.Attributes["eActionCd"].Value.ToLower() == "all" || node.Attributes["eActionCd"].Value.Split(',').Contains(eActionCd)) && (string.IsNullOrEmpty(node.Attributes["bPIL"].Value) || node.Attributes["bPIL"].Value.ToLower() == "all" || node.Attributes["bPIL"].Value.Split(',').Contains(bPIL)))
			{
				alertId = ePhenom + "_" + eSgnfcnc + "_" + eETN + "_" + eOfficeId;
				if (eSgnfcnc == "A")
				{
					DateTime curTime = DateTime.Now;
					bool recordEvent = true;
					alertId = ePhenom + "_" + eSgnfcnc + "_" + eETN;
					string watchEventsPath = Path.Combine(Config.RootPath, "Config\\WatchEvents.xml");
					XmlDocument docWatchEvents = new XmlDocument();
					if (File.Exists(watchEventsPath))
					{
						docWatchEvents.Load(watchEventsPath);
					}
					else
					{
						XmlNode docWatchEventsRoot = docWatchEvents.CreateElement("Watch");
						docWatchEvents.AppendChild(docWatchEventsRoot);
					}
					if (docWatchEvents.SelectNodes("Watch/Event") != null)
					{
						XmlNodeList watchEventList = docWatchEvents.SelectNodes("Watch/Event");
						foreach (XmlNode watchEvent in watchEventList)
						{
							if (DateTime.ParseExact(watchEvent.Attributes["procTm"].Value, "yyyyMMddHHmmss", null) < DateTime.Now.AddHours(-26.0))
							{
								watchEvent.ParentNode.RemoveChild(watchEvent);
							}
							else
							{
								if (!(ePhenom == watchEvent.Attributes["ePhenom"].Value) || !(eSgnfcnc == watchEvent.Attributes["eSgnfcnc"].Value) || !(eETN == watchEvent.Attributes["eETN"].Value))
								{
									continue;
								}
								XmlNode dataTypeNode = Config.MsgFeederNode.SelectSingleNode("DataType[.='BERecord']");
								int alertsBatchTime = Convert.ToInt32(dataTypeNode.Attributes["batchIntervalSeconds"].Value);
								if (bLocCd == watchEvent.Attributes["bLocCd"].Value)
								{
									recordEvent = false;
									if (DateTime.ParseExact(procTm, "yyyyMMddHHmmss", null) != DateTime.ParseExact(watchEvent.Attributes["procTm"].Value, "yyyyMMddHHmmss", null))
									{
										alertId = "";
									}
								}
								if (DateTime.ParseExact(procTm, "yyyyMMddHHmmss", null) > DateTime.ParseExact(watchEvent.Attributes["procTm"].Value, "yyyyMMddHHmmss", null).AddSeconds(alertsBatchTime))
								{
									alertId = "";
									recordEvent = false;
								}
							}
						}
					}
					if (recordEvent)
					{
						XmlDocument tempDocWatchEvents = new XmlDocument();
						XmlNode tempDocWatchEventsRoot = tempDocWatchEvents.CreateElement("Watch");
						tempDocWatchEvents.AppendChild(tempDocWatchEventsRoot);
						tempDocWatchEventsRoot.InnerXml = docWatchEvents.DocumentElement.InnerXml;
						XmlNode tempWatchEventNode = tempDocWatchEvents.CreateElement("Event");
						XmlAttribute tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("Time");
						tempWatchEventNodeAtt.Value = curTime.ToString("yyyyMMddHHmmss");
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("procTm");
						tempWatchEventNodeAtt.Value = procTm;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("bLocCd");
						tempWatchEventNodeAtt.Value = bLocCd;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("bStCd");
						tempWatchEventNodeAtt.Value = bStCd;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("ePhenom");
						tempWatchEventNodeAtt.Value = ePhenom;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("eSgnfcnc");
						tempWatchEventNodeAtt.Value = eSgnfcnc;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("eETN");
						tempWatchEventNodeAtt.Value = eETN;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempWatchEventNodeAtt = tempDocWatchEvents.CreateAttribute("eOfficeId");
						tempWatchEventNodeAtt.Value = eOfficeId;
						tempWatchEventNode.Attributes.Append(tempWatchEventNodeAtt);
						tempDocWatchEventsRoot.AppendChild(tempWatchEventNode);
						tempDocWatchEvents.Save(watchEventsPath);
					}
				}
			}
			return alertId;
		}

		public static string GetTropicalId(XmlNode i2mNode)
		{
			if (docInterestList == null)
			{
				Log.Error("Interest List was not loaded... cannot get the tropical id");
				return "";
			}
			string tropicalId = "";
			string storm_id = i2mNode.SelectSingleNode("storm_id").InnerText;
			string basin = i2mNode.SelectSingleNode("basin").InnerText;
			string pil = i2mNode.SelectSingleNode("pil").InnerText;
			XmlNode node = docInterestList.SelectSingleNode($"mapping/tropical[@name='Tropical Advisory']");
			if (node != null && (string.IsNullOrEmpty(node.Attributes["basin"].Value) || node.Attributes["basin"].Value.ToLower() == "all" || node.Attributes["basin"].Value.Split(',').Contains(basin)) && (string.IsNullOrEmpty(node.Attributes["pil"].Value) || node.Attributes["pil"].Value.ToLower() == "all" || node.Attributes["pil"].Value.Split(',').Contains(pil)))
			{
				tropicalId = storm_id;
			}
			return tropicalId;
		}
	}
}
