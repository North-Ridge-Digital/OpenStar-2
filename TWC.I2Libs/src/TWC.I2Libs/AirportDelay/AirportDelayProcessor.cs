using System.Collections.Generic;
using System.Linq;
using System.Xml.Linq;
using System.Xml.XPath;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.Util.Logging;

namespace TWC.I2.AirportDelay
{
	public static class AirportDelayProcessor
	{
		private enum SortCriteria
		{
			CORE,
			CLOSED,
			EXCESS_CANCELLATIONS,
			FLIGHT_DELAYS
		}

		private const int MAX_DELAY_SECS = 840;

		private const int MAX_CORE_SLOTS = 10;

		private const int MAX_INDEX = 999;

		public static void ProcessAirportDelayRecord(XmlDocument docAirportDelayRecord)
		{
			DataAccessLayer dal = new DataAccessLayer();
			dal.StoreData(docAirportDelayRecord);
			try
			{
				AirportDelayConfig config = new AirportDelayConfig();
				if (config.Airports.Count() == 0)
				{
					Log.Error("Airport config file has no airports!");
					return;
				}
				Dictionary<string, int> dicAirportAttributes = new Dictionary<string, int>();
				List<string> keys = dal.GetDataKeysList("AirportDelays");
				foreach (string key in keys)
				{
					XmlDocument dr = dal.Get("AirportDelays", key);
					if (dr == null)
					{
						continue;
					}
					XDocument xDocRec = XDocument.Load(new XmlNodeReader(dr));
					if (xDocRec != null)
					{
						XElement elem = xDocRec.Element("AirportDelays");
						if (config.Airports[key].Priority <= 10)
						{
							dicAirportAttributes[key] = 0;
						}
						else if (AirportIsClosed(elem))
						{
							dicAirportAttributes[key] = 1;
						}
						else if (AirportHasExcessFlightCancellations(config, elem))
						{
							dicAirportAttributes[key] = 2;
						}
						else if (AirportHasFlightDelays(elem))
						{
							dicAirportAttributes[key] = 3;
						}
						else
						{
							dicAirportAttributes[key] = 999;
						}
					}
				}
				if (dicAirportAttributes.Count() == 0)
				{
					Log.Info("Dictionary empty. Nothing to do.");
					return;
				}
				List<KeyValuePair<string, int>> topAirports = (from a in (from a in dicAirportAttributes
						orderby a.Value, config.Airports[a.Key].Priority
						select a).Take(config.NumberOfTopAirports)
					orderby config.Airports[a.Key].AirportCode
					select a).ToList();
				if (topAirports == null || topAirports.Count() == 0)
				{
					Log.Info("Top {0) airport list empty. Nothing to do.", config.NumberOfTopAirports.ToString());
					return;
				}
				int numAirports = topAirports.Count() - topAirports.Count() % 4;
				if (numAirports < config.NumberOfTopAirports)
				{
					topAirports = topAirports.Take(numAirports).ToList();
					if (topAirports.Count() == 0)
					{
						Log.Info("Top {0} airport list empty. Nothing to do.", config.NumberOfTopAirports.ToString());
						return;
					}
				}
				string indexRecData = string.Join(",", topAirports.Select((KeyValuePair<string, int> a) => a.Key).ToList());
				if (!string.IsNullOrEmpty(indexRecData))
				{
					string indexRec = $"<Data type='AirportDelayIndexes'><AirportDelayIndexes><key>indexes</key><indexes>{indexRecData}</indexes></AirportDelayIndexes></Data>";
					XmlDocument docAirportDelayIndexes = new XmlDocument();
					docAirportDelayIndexes.LoadXml(indexRec);
					dal.StoreData(docAirportDelayIndexes);
				}
				if (numAirports > 0)
				{
					Log.Debug("Updated index record for {0} airports", numAirports);
				}
			}
			catch (Exception ex)
			{
				throw new Exception($"AirportDelayProcessor - error in ProcessAirportDelayRecord - message = {ex.Message}, stack trace = {ex.StackTrace}");
			}
		}

		private static bool AirportIsClosed(XElement node)
		{
			return GetXElementIntValue(node, "delays/reasons_all/delay[category = 'airport closure' or contains(reason,'closure')]/delay_sec") > 0;
		}

		private static bool AirportHasExcessFlightCancellations(AirportDelayConfig config, XElement elem)
		{
			int arrivalCancels = GetXElementIntValue(elem, "arrival/cancellations");
			int departureCancels = GetXElementIntValue(elem, "departure/cancellations");
			int arrivalCancelPercent = GetXElementIntValue(elem, "arrival/percentage_cancelled");
			int departureCancelPercent = GetXElementIntValue(elem, "departure/percentage_cancelled");
			if (arrivalCancelPercent > config.CanceledFlightsPercentageThreshold || arrivalCancels > config.NumberOfCanceledFlightsThreshold || departureCancelPercent > config.CanceledFlightsPercentageThreshold || departureCancels > config.NumberOfCanceledFlightsThreshold)
			{
				return true;
			}
			return false;
		}

		private static bool AirportHasFlightDelays(XElement elem)
		{
			if (GetXElementIntValue(elem, "delays/delay_sec") > 840)
			{
				return true;
			}
			return false;
		}

		private static int GetXElementIntValue(XElement node, string path)
		{
			XElement selectedNode = node.XPathSelectElement(path);
			return (selectedNode != null) ? Convert.ToInt32(selectedNode.Value) : 0;
		}

		private static string GetXElementValue(XElement node, string path)
		{
			XElement selectedNode = node.XPathSelectElement(path);
			return (selectedNode == null) ? string.Empty : selectedNode.Value;
		}

		private static string GetNodeValue(XmlNode node, string path)
		{
			XmlNode selectedNode = node.SelectSingleNode(path);
			return (selectedNode == null) ? string.Empty : selectedNode.InnerText;
		}
	}
}
