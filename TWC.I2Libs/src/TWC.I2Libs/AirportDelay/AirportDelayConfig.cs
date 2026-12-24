using System.Collections.Generic;
using System.IO;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.Util.Logging;

namespace TWC.I2.AirportDelay
{
	public class AirportDelayConfig
	{

		public AirportDelayConfig()
		{
			try
			{
				LoadAirportDelayConfig();
			}
			catch (Exception ex)
			{
				throw new Exception($"AirportDelayConfig() - error retrieving values from Config - message = {ex.Message}, stack trace = {ex.StackTrace}");
			}
		}
		private int canceledFlightsPercentageThreshold;

		private int numberOfCanceledFlightsThreshold;

		private int numberOfTopAirports;

		private Dictionary<string, AirportPriority> airports;

		public Dictionary<string, AirportPriority> Airports
		{
			get
			{
				return airports;
			}
			set
			{
				airports = value;
			}
		}

		public int CanceledFlightsPercentageThreshold
		{
			get
			{
				return canceledFlightsPercentageThreshold;
			}
			set
			{
				canceledFlightsPercentageThreshold = value;
			}
		}

		public int NumberOfCanceledFlightsThreshold
		{
			get
			{
				return numberOfCanceledFlightsThreshold;
			}
			set
			{
				numberOfCanceledFlightsThreshold = value;
			}
		}

		public int NumberOfTopAirports
		{
			get
			{
				return numberOfTopAirports;
			}
			set
			{
				numberOfTopAirports = value;
			}
		}

		private void LoadAirportDelayConfig()
		{
			XmlDocument doc = new XmlDocument();
			string fname = Path.Combine(Config.ManagedConfigRoot, "AirportDelayConfig.xml");
			if (File.Exists(fname))
			{
				doc.Load(fname);
			}
			canceledFlightsPercentageThreshold = GetConfigOptionInt(doc, "CanceledFlightsPercentageThreshold", 10);
			numberOfCanceledFlightsThreshold = GetConfigOptionInt(doc, "NumberOfCanceledFlightsThreshold", 100);
			numberOfTopAirports = GetConfigOptionInt(doc, "NumberOfTopAirports", 20);
			LoadAirportCodes(doc);
		}

		private void LoadAirportCodes(XmlDocument doc)
		{
			airports = new Dictionary<string, AirportPriority>();
			XmlNodeList airportNodes = doc.SelectNodes("/AirportDelayConfig/USAirports/USAirport");
			foreach (XmlNode node in airportNodes)
			{
				try
				{
					if (!string.IsNullOrEmpty(node.InnerText))
					{
						string[] airportDefs = node.InnerText.Split(',');
						int priority = Convert.ToInt32(airportDefs[0]);
						string airportName = airportDefs[2];
						string code = airportDefs[3];
						AirportPriority airport = new AirportPriority(priority, code, airportName);
						airports.Add(code, airport);
					}
				}
				catch (Exception innerException)
				{
					throw new Exception("LoadAirportCodes - Error processing USAirport: ", innerException);
				}
			}
		}

		private string GetConfigNodeValue(XmlDocument doc, string option)
		{
			string nodeValue = "";
			XmlElement e = (XmlElement)doc.SelectSingleNode($"/AirportDelayConfig/{option}");
			if (e != null)
			{
				nodeValue = e.InnerText;
			}
			return nodeValue;
		}

		private int GetConfigOptionInt(XmlDocument doc, string option, int defaultValue)
		{
			int value = 0;
			try
			{
				value = Convert.ToInt32(GetConfigNodeValue(doc, option));
			}
			catch (Exception ex)
			{
				Log.Error("AirportDelayConfig - error in GetConfigOptionInt, returning zero - Error getting value for {0}, Error Message = {1}", option, ex.Message);
			}
			return (value > 0) ? value : defaultValue;
		}
	}
}
