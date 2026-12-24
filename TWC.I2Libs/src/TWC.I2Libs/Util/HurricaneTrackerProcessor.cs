using System.Collections.Generic;
using System.Linq;
using System.Xml.Linq;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	public static class HurricaneTrackerProcessor
	{
		private const string HT_RECORD_TYPE = "DerivedHTRecord";

		public static void ProcessHTRecord(XmlDocument docNewRecord)
		{
			try
			{
				DataAccessLayer dal = new DataAccessLayer();
				XmlDocument docDerivedHTRecords = new XmlDocument();
				XmlNode newRecStormIdNode = docNewRecord.SelectSingleNode("Data/DerivedHTRecord/HTHdr/HTStrmId");
				string newRecStormId = newRecStormIdNode.FirstChild.Value;
				string newRecStormName = newRecStormIdNode.Attributes["HTStrmNm"].Value;
				string stormName = "*" + newRecStormName.ToUpper();
				bool bIsOfInterest = stormName.StartsWith("*TROPICAL DEPRESSION") || stormName.StartsWith("*TROPICAL STORM") || stormName.StartsWith("*HURRICANE");
				XmlElement rootNewRec = docNewRecord.DocumentElement;
				XmlNode rootDerivedHTRecords = docDerivedHTRecords.ImportNode(rootNewRec, deep: false);
				docDerivedHTRecords.AppendChild(rootDerivedHTRecords);
				List<string> keys = dal.GetDataKeysList("DerivedHTRecord");
				foreach (string key in keys)
				{
					XmlDocument dr = dal.Get("DerivedHTRecord", key);
					if (dr != null && dr.HasChildNodes)
					{
						XmlNode recStormIdNode = dr.SelectSingleNode("DerivedHTRecord/HTHdr/HTStrmId");
						string stormId = recStormIdNode.FirstChild.Value;
						if (stormId != newRecStormId)
						{
							XmlNode currRecord = docDerivedHTRecords.ImportNode(dr.FirstChild, deep: true);
							rootDerivedHTRecords.AppendChild(currRecord);
						}
					}
				}
				if (bIsOfInterest)
				{
					XmlNode newRecord = docDerivedHTRecords.ImportNode(docNewRecord.SelectSingleNode("Data/DerivedHTRecord"), deep: true);
					rootDerivedHTRecords.AppendChild(newRecord);
				}
				XDocument xdocPrioritizedRecords = XDocument.Load(new XmlNodeReader(docDerivedHTRecords));
				uint i = 0u;
				foreach (XElement elem in from x in xdocPrioritizedRecords.Element("Data").Elements("DerivedHTRecord").Elements("HTHdr")
					orderby x.Element("HTStrmId").Value
					select x)
				{
					XElement index = elem.Parent.Element("index");
					if (index != null)
					{
						index.Value = i.ToString();
					}
					else
					{
						XElement newElem = new XElement("index");
						newElem.Value = i.ToString();
						elem.Parent.AddFirst(newElem);
					}
					i++;
				}
				dal.Delete("DerivedHTRecord");
				XmlDocument xmldoc = new XmlDocument();
				xmldoc.Load(xdocPrioritizedRecords.CreateReader());
				dal.StoreData(xmldoc);
			}
			catch (Exception ex)
			{
				Log.Error($"Error in HurricaneTrackerProcessor - {ex.Message}", ex);
			}
		}
	}
}
