using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Xml.Linq;
using System.Xml.Schema;
using System.Xml;
using System;
using TWC.Util.Logging;

namespace TWC.I2.Util.DataAccess.DalStore
{
	internal class EventDataRecord
	{

		public static string GetEventRecord(string key, DateTime expiration, Dictionary<string, string> dicPlaylistValues)
		{
			XDocument doc = GetEventDocument(key);
			if (doc != null)
			{
				Dictionary<string, string> eventParams = GetEventParams(key, doc, dicPlaylistValues);
				if (seedTypeMap[key].ToLower() == SEED_TYPE_ALWAYS.ToLower())
				{
					SeedEventRotation(key);
				}
				return GetEventRecord(key, doc, eventParams);
			}
			return null;
		}

		private static XDocument GetEventDocument(string key)
		{
			string path = $"{EventDescriptorsPath}\\{key}.xml";
			if (!File.Exists(path))
			{
				return null;
			}
			try
			{
				string s = File.ReadAllText(path);
				XDocument doc = XDocument.Parse(s);
				XmlSchemaSet schemas = new XmlSchemaSet();
				schemas.Add("", XmlReader.Create(Path.Combine(Config.XmlSchemaRoot, "LocalEvents.xsd")));
				bool errors = false;
				doc.Validate(schemas, delegate(object o, ValidationEventArgs e)
				{
					Log.Error("EventDataRecord: Validation error, loading {0} : {1}", path, e.Exception);
					errors = true;
				});
				if (!errors)
				{
					return doc;
				}
				return null;
			}
			catch (Exception ex)
			{
				Log.Error("EventDataRecord: Error loading event record {0} : {1}", path, ex.ToString());
				return null;
			}
		}

		private static Dictionary<string, string> GetEventParams(string key, XDocument doc, Dictionary<string, string> dicPlaylistValues)
		{
			Dictionary<string, string> eventParams = new Dictionary<string, string>();
			eventParams[EVENT_PARAMS_LOGO] = "";
			if (dicPlaylistValues != null && dicPlaylistValues.ContainsKey("logo"))
			{
				eventParams[EVENT_PARAMS_LOGO] = dicPlaylistValues["logo"];
			}
			Config.LoadMachineProdutConfigFile();
			eventParams[EVENT_PARAMS_SYSTEM_ID] = Config.GetMachineProductConfigValueByKey("SystemId");
			eventParams[EVENT_PARAMS_MSO_CODE] = Config.GetMachineProductConfigValueByKey("MsoCode");
			eventParams[EVENT_PARAMS_STATE_CODE] = Config.GetMachineProductConfigValueByKey("StateCode");
			eventParams[EVENT_PARAMS_DMA_CODE] = Config.GetMachineProductConfigValueByKey("DmaCode");
			eventParams[EVENT_PARAMS_AREA_SERVED] = Config.GetMachineProductConfigValueByKey("AreaServed");
			Log.Debug("EventDataRecord:GetEventParams new MachineConfigManager");
			MachineConfigManager mcm = new MachineConfigManager(alwaysReloadCache: true);
			eventParams[EVENT_PARAMS_HEADEND_ID] = mcm.GetHeadendId();
			XElement eventsParent = doc.Element("Events");
			XAttribute typeAttr = eventsParent.Attribute("Type");
			eventParams[EVENT_PARAMS_EVENT_TYPE] = ((typeAttr == null) ? "" : typeAttr.Value.ToString());
			XAttribute filePathAttr = eventsParent.Attribute("FilePath");
			eventParams[EVENT_PARAMS_EVENT_FILE_PATH] = ((filePathAttr == null) ? "" : FileUtility.GetFullFilePath(filePathAttr.Value.ToString()));
			XAttribute defaultFileAttr = eventsParent.Attribute("DefaultFile");
			eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE] = ((defaultFileAttr == null) ? "" : FileUtility.GetFullFilePath(defaultFileAttr.Value).ToString());
			XAttribute filePrefixAttr = eventsParent.Attribute("FilePrefix");
			eventParams[EVENT_PARAMS_EVENT_FILE_PREFIX] = ((filePrefixAttr == null) ? "" : FileUtility.GetFullFilePath(filePrefixAttr.Value).ToString());
			XAttribute startRandomAttr = eventsParent.Attribute("StartRandom");
			eventParams[EVENT_PARAMS_EVENT_START_RANDOM] = ((startRandomAttr == null || startRandomAttr.Value.ToString().ToLower() != "true") ? "false" : "true");
			XAttribute seedTypeAttr = eventsParent.Attribute("SeedType");
			string seedType = ((seedTypeAttr == null) ? "" : seedTypeAttr.Value);
			seedTypeMap[key] = seedType;
			XAttribute seedFromDataTypeAttr = eventsParent.Attribute("SeedFromDataType");
			string seedFromDataType = ((seedFromDataTypeAttr == null) ? "" : seedFromDataTypeAttr.Value);
			seedFromDataTypeMap[key] = seedFromDataType;
			XAttribute seedFromKeyAttr = eventsParent.Attribute("SeedFromKey");
			string seedFromKey = ((seedFromKeyAttr == null) ? "" : seedFromKeyAttr.Value);
			seedFromKeyMap[key] = seedFromKey;
			XAttribute seedFromFieldAttr = eventsParent.Attribute("SeedFromField");
			string seedFromField = ((seedFromFieldAttr == null) ? "" : seedFromFieldAttr.Value);
			seedFromFieldMap[key] = seedFromField;
			int seedFromOffset = 0;
			XAttribute seedFromOffsetAttr = eventsParent.Attribute("SeedFromOffset");
			if (seedFromOffsetAttr != null && !int.TryParse(seedFromOffsetAttr.Value, out seedFromOffset))
			{
				seedFromOffset = 0;
			}
			seedFromOffsetMap[key] = seedFromOffset;
			return eventParams;
		}

		private static string GetEventRecord(string key, XDocument doc, Dictionary<string, string> eventParams)
		{
			IEnumerable<EventInfo> events = doc.Element("Events").Elements("Event").Select(delegate(XElement elem)
			{
				DateTime startDate = MakeFullDateTime(elem, "StartDate", "StartTime", "00:00:00");
				DateTime endDate = MakeFullDateTime(elem, "EndDate", "EndTime", "23:59:59");
				XAttribute xAttribute = elem.Attribute("Logo");
				XAttribute xAttribute2 = elem.Attribute("SystemId");
				XAttribute xAttribute3 = elem.Attribute("HeadendId");
				XAttribute xAttribute4 = elem.Attribute("MsoCode");
				XAttribute xAttribute5 = elem.Attribute("StateCode");
				XAttribute xAttribute6 = elem.Attribute("DmaCode");
				XAttribute xAttribute7 = elem.Attribute("AreaServed");
				XAttribute xAttribute8 = elem.Element("Text").Attribute("key");
				return new EventInfo
				{
					StartDate = startDate,
					EndDate = endDate,
					Text = elem.Element("Text").Value,
					TextKey = ((xAttribute8 == null) ? "" : xAttribute8.Value),
					Logo = ((xAttribute == null) ? "" : xAttribute.Value),
					SystemId = ((xAttribute2 == null) ? "" : xAttribute2.Value),
					HeadendId = ((xAttribute3 == null) ? "" : xAttribute3.Value),
					MsoCode = ((xAttribute4 == null) ? "" : xAttribute4.Value),
					StateCode = ((xAttribute5 == null) ? "" : xAttribute5.Value),
					DmaCode = ((xAttribute6 == null) ? "" : xAttribute6.Value),
					AreaServed = ((xAttribute7 == null) ? "" : xAttribute7.Value)
				};
			});
			events = events.Where((EventInfo e) => IsActiveEvent(DateTime.Now, eventParams, e));
			events = AttributeFilter(events);
			EventInfo ev = null;
			if (!events.Any())
			{
				if (!(eventParams[EVENT_PARAMS_EVENT_TYPE] == EVENT_TYPE_LOCAL_IMAGE))
				{
					return null;
				}
				if (string.IsNullOrEmpty(eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE]))
				{
					Log.Error("Failed to find a valid event file because no valid Events were found for type LocalImage for this datetime/logo/SystemId/HeadendId, no 'DefaultFile' specified - NO BACKGROUND FOUND!");
					return null;
				}
				ev = new EventInfo();
				ev.Text = eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE];
				Log.Warning("Failed to find a valid event file because no valid Events were found for type LocalImage for this datetime/logo/SystemId/HeadendId, defaulting to 'DefaultFile', {0}", ev.Text);
			}
			else
			{
				ev = SelectFromRotation(key, events, eventParams);
				if (eventParams[EVENT_PARAMS_EVENT_TYPE] == EVENT_TYPE_LOCAL_IMAGE)
				{
					EventInfo evSelected = null;
					if (HandleImageEvent(key, events, eventParams, ev, out evSelected))
					{
						ev = evSelected;
					}
					else
					{
						if (string.IsNullOrEmpty(eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE]))
						{
							Log.Error("Failed to find a valid event file because image file could not be found for type LocalImage for this datetime/logo/SystemId/HeadendId, no 'DefaultFile' specified - NO BACKGROUND FOUND!");
							return null;
						}
						ev = new EventInfo();
						ev.Text = eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE];
						Log.Warning("Failed to find a valid event file because image file could not be found, defaulting to 'DefaultFile', {0}", ev.Text);
					}
				}
			}
			XmlDocument result = new XmlDocument();
			XmlElement evtNode = result.CreateElement("event");
			XmlElement textNode = result.CreateElement("text");
			XmlText textContent = result.CreateTextNode((ev == null) ? "" : ev.Text);
			textNode.AppendChild(textContent);
			if (!string.IsNullOrEmpty(ev.TextKey))
			{
				textNode.SetAttribute("key", ev.TextKey);
			}
			evtNode.AppendChild(textNode);
			if (!string.IsNullOrEmpty(eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE]))
			{
				XmlElement metaDataNode = result.CreateElement("defaultFile");
				XmlText metaDataContent = result.CreateTextNode(eventParams[EVENT_PARAMS_EVENT_DEFAULT_FILE]);
				metaDataNode.AppendChild(metaDataContent);
				evtNode.AppendChild(metaDataNode);
			}
			if (!string.IsNullOrEmpty(eventParams[EVENT_PARAMS_EVENT_FILE_PREFIX]))
			{
				XmlElement metaDataNode2 = result.CreateElement("filePrefix");
				XmlText metaDataContent2 = result.CreateTextNode(eventParams[EVENT_PARAMS_EVENT_FILE_PREFIX]);
				metaDataNode2.AppendChild(metaDataContent2);
				evtNode.AppendChild(metaDataNode2);
			}
			result.AppendChild(evtNode);
			return result.OuterXml;
		}

		private static bool HandleImageEvent(string key, IEnumerable<EventInfo> events, Dictionary<string, string> eventParams, EventInfo ev, out EventInfo evSelected)
		{
			evSelected = new EventInfo();
			bool bValidEvent = false;
			uint numTries;
			for (numTries = 0u; numTries < 20; numTries++)
			{
				if (IsValidEvent(ev, eventParams[EVENT_PARAMS_EVENT_TYPE], eventParams[EVENT_PARAMS_EVENT_FILE_PATH]))
				{
					Log.Info("Found a valid event file = {0}", ev.Text);
					bValidEvent = true;
					break;
				}
				LogInvalidEvent(ev, eventParams[EVENT_PARAMS_EVENT_FILE_PATH]);
				ev = SelectFromRotation(key, events, eventParams);
			}
			if (bValidEvent)
			{
				evSelected = ev;
			}
			else
			{
				Log.Warning("Failed to find a valid event file after {0} tries for key '{1}'", numTries.ToString(), key);
			}
			return bValidEvent;
		}

		private static void LogInactiveEvent(DateTime now, Dictionary<string, string> eventParams, EventInfo e)
		{
		}

		private static void LogInvalidEvent(EventInfo e, string eventFilePath)
		{
			if (!string.IsNullOrEmpty(eventFilePath))
			{
				Log.Warning("Event {0} with file path {1} is invalid - file not found, skipping", e.Text, FileUtility.GetFullFilePath(eventFilePath));
			}
			else
			{
				Log.Warning("Event {0} is invalid, skipping", e.Text);
			}
		}

		private static bool IsActiveEvent(DateTime now, Dictionary<string, string> eventParams, EventInfo e)
		{
			string logo = eventParams[EVENT_PARAMS_LOGO];
			string systemId = eventParams[EVENT_PARAMS_SYSTEM_ID];
			string headendId = eventParams[EVENT_PARAMS_HEADEND_ID];
			string msoCode = eventParams[EVENT_PARAMS_MSO_CODE];
			string stateCode = eventParams[EVENT_PARAMS_STATE_CODE];
			string dmaCode = eventParams[EVENT_PARAMS_DMA_CODE];
			string areaServed = eventParams[EVENT_PARAMS_AREA_SERVED];
			if (now < e.StartDate)
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (now > e.EndDate)
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsTimeSatisfied(now, e))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsLogoSatisfied(logo, e))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsAttributeSatisfied(systemId, e.SystemId))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsAttributeSatisfied(headendId, e.HeadendId))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsAttributeSatisfied(msoCode, e.MsoCode))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsAttributeSatisfied(stateCode, e.StateCode))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsAttributeSatisfied(dmaCode, e.DmaCode))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			if (!IsAttributeSatisfied(areaServed, e.AreaServed))
			{
				LogInactiveEvent(now, eventParams, e);
				return false;
			}
			return true;
		}

		private static bool IsTimeSatisfied(DateTime now, EventInfo e)
		{
			TimeSpan t1 = e.StartDate.TimeOfDay;
			TimeSpan t2 = e.EndDate.TimeOfDay;
			TimeSpan timeNow = now.TimeOfDay;
			if (t1 < t2)
			{
				if (timeNow >= t1)
				{
					return timeNow <= t2;
				}
				return false;
			}
			if (!(timeNow >= t1))
			{
				return timeNow <= t2;
			}
			return true;
		}

		private static bool IsLogoSatisfied(string logo, EventInfo e)
		{
			if (string.IsNullOrEmpty(logo))
			{
				return true;
			}
			if (!string.IsNullOrEmpty(e.Logo))
			{
				return logo.ToLower() == e.Logo.ToLower();
			}
			return true;
		}

		private static bool IsAttributeSatisfied(string configItem, string eventAttribute)
		{
			if (string.IsNullOrEmpty(eventAttribute))
			{
				return true;
			}
			if (!string.IsNullOrEmpty(configItem))
			{
				List<string> configItemElemList = configItem.Split(',').ToList();
				List<string> eventAttributeElemList = eventAttribute.Split(',').ToList();
				foreach (string configItemElem in configItemElemList)
				{
					foreach (string eventAttributeElem in eventAttributeElemList)
					{
						if (eventAttributeElem.ToLower() == configItemElem.ToLower())
						{
							return true;
						}
					}
				}
			}
			return false;
		}

		private static bool IsValidEvent(EventInfo e, string eventType, string eventFilePath)
		{
			bool bValid = true;
			if (eventType == EVENT_TYPE_LOCAL_IMAGE)
			{
				bValid = DoesEventFileExist(e.Text, eventFilePath);
			}
			return bValid;
		}

		private static IEnumerable<EventInfo> AttributeFilter(IEnumerable<EventInfo> activeEvents)
		{
			if (activeEvents.Any((EventInfo elem) => elem.SystemId.Length > 0 || elem.HeadendId.Length > 0 || elem.MsoCode.Length > 0 || elem.StateCode.Length > 0 || elem.DmaCode.Length > 0 || elem.AreaServed.Length > 0))
			{
				activeEvents = activeEvents.Where((EventInfo elem) => elem.SystemId.Length > 0 || elem.HeadendId.Length > 0 || elem.MsoCode.Length > 0 || elem.StateCode.Length > 0 || elem.DmaCode.Length > 0 || elem.AreaServed.Length > 0);
			}
			return activeEvents;
		}

		private static EventInfo SelectFromRotation(string key, IEnumerable<EventInfo> events, Dictionary<string, string> eventParams)
		{
			string eventSeedType = seedTypeMap[key];
			string eventStartRandom = eventParams[EVENT_PARAMS_EVENT_START_RANDOM];
			int id = 0;
			if (!rotationIdMap.Keys.Contains(key))
			{
				if (!string.IsNullOrEmpty(eventStartRandom) && eventStartRandom.ToLower() == "true")
				{
					Random r = new Random();
					id = r.Next(0, events.Count() - 1);
				}
			}
			else
			{
				rotationIdMap.TryGetValue(key, out id);
			}
			EventInfo ev = events.Skip(id % events.Count()).First();
			Log.Debug("EventDataRecord: SelectFromRotation, key={0}, ev={1}, id={2}", key, ev.Text, id.ToString());
			id = (rotationIdMap[key] = id + 1);
			if (eventSeedType.ToLower() == SEED_TYPE_ALWAYS.ToLower())
			{
				string currTime = DateTime.UtcNow.ToString("yyyyMMddHHmmss");
				DataAccessLayer dal = new DataAccessLayer();
				XmlDocument dataRecord = new XmlDocument();
				string value = (string.IsNullOrEmpty(ev.TextKey) ? ev.Text : ev.TextKey);
				dataRecord.InnerXml = string.Format("<Data type='{0}'><{0}><Key>{1}</Key><Value>{2}</Value><procTm>{3}</procTm></{0}></Data>", seedFromDataTypeMap[key], key, value, currTime);
				dal.StoreData(dataRecord);
				Log.Debug("SelectFromRotation(): Saved seed data to datastore, DataType={0}, DataKey={1}, DataValue={2}, Record={3}", seedFromDataTypeMap[key], key, value, dataRecord.InnerXml);
			}
			return ev;
		}

		private static DateTime DateAttribute(XElement e, string name, DateTime dt)
		{
			XAttribute a = e.Attribute(name);
			if (a != null)
			{
				return DateTime.Parse(a.Value);
			}
			return dt;
		}

		private static TimeSpan TimespanAttribute(XElement e, string name, TimeSpan ts)
		{
			XAttribute a = e.Attribute(name);
			if (a != null)
			{
				return TimeSpan.Parse(a.Value);
			}
			return ts;
		}

		private static DateTime MakeFullDateTime(XElement elem, string arg_date, string arg_time, string dfltTm)
		{
			XAttribute dateAttr = elem.Attribute(arg_date);
			XAttribute timeAttr = elem.Attribute(arg_time);
			string time = "";
			DateTime date = DateTime.Today;
			time = ((timeAttr == null) ? dfltTm : timeAttr.Value);
			if (dateAttr != null)
			{
				date = DateTime.Parse(dateAttr.Value);
			}
			return date + TimeSpan.Parse(time);
		}

		private static bool DoesEventFileExist(string eventText, string eventFilePath)
		{
			bool bExists = false;
			string fullFilePath = "";
			if (!string.IsNullOrEmpty(eventFilePath))
			{
				fullFilePath = FileUtility.GetFullFilePath(eventFilePath);
				fullFilePath = FileUtility.GetFullFilePath($"{fullFilePath}\\{eventText}.*");
			}
			if (!string.IsNullOrEmpty(fullFilePath))
			{
				bExists = FileUtility.DoesFileExist(fullFilePath);
			}
			return bExists;
		}

		private static void SetEventRotation(string key, int id)
		{
			if (id >= 0)
			{
				rotationIdMap[key] = id;
				Log.Debug("EventDataRecord:SetEventRotation(): Setting id to {0} for key {1}", id.ToString(), key);
			}
		}

		public static void SeedOnDemandEventRotations()
		{
			List<string> keyList = new List<string>();
			foreach (string key in rotationIdMap.Keys)
			{
				keyList.Add(key);
			}
			foreach (string key2 in keyList)
			{
				if (!string.IsNullOrEmpty(seedTypeMap[key2]) && seedTypeMap[key2].ToLower() == SEED_TYPE_ON_DEMAND.ToLower() && !string.IsNullOrEmpty(seedFromDataTypeMap[key2]) && !string.IsNullOrEmpty(seedFromKeyMap[key2]) && !string.IsNullOrEmpty(seedFromFieldMap[key2]))
				{
					SeedEventRotation(key2);
				}
			}
		}

		private static void SeedEventRotation(string key)
		{
			bool foundGoodSeedRecord = false;
			try
			{
				DataAccessLayer dal = new DataAccessLayer();
				XmlDocument seedRecord = dal.Get(seedFromDataTypeMap[key], seedFromKeyMap[key]);
				if (seedRecord != null)
				{
					XmlNode seedRecordNode = seedRecord.SelectSingleNode(seedFromDataTypeMap[key] + "/" + seedFromFieldMap[key]);
					if (seedRecordNode != null)
					{
						string seedRecordIdentifier = seedRecordNode.InnerXml;
						if (!string.IsNullOrEmpty(seedRecordIdentifier))
						{
							foundGoodSeedRecord = true;
							SetEventRotationAtValue(key, seedRecordIdentifier, seedFromOffsetMap[key]);
							Log.Debug("SeedEventRotation succeeded in EventDataRecord for key={0}, SeedType={1}, SeedFromDataType={2}, SeedFromKey={3}, SeedFromField={4}, SeedFromOffset={5}", key, seedTypeMap[key], seedFromDataTypeMap[key], seedFromKeyMap[key], seedFromFieldMap[key], seedFromOffsetMap[key].ToString());
						}
					}
				}
				if (!foundGoodSeedRecord)
				{
					SetEventRotation(key, 0);
				}
			}
			catch (Exception ex)
			{
				Log.Warning("SeedEventRotation failed in EventDataRecord for key={0}, SeedType={1}, SeedFromDataType={2}, SeedFromKey={3}, SeedFromField={4}, SeedFromOffset={5}, Reason: {6}", key, seedTypeMap[key], seedFromDataTypeMap[key], seedFromKeyMap[key], seedFromFieldMap[key], seedFromOffsetMap[key].ToString(), ex.Message);
			}
		}

		private static int SetEventRotationAtValue(string key, string valueToMatch, int offset = 0)
		{
			int id = 0;
			bool bFound = false;
			string eventRecord = "";
			string firstRec = "";
			int MAX_ITERATIONS = 100000;
			int i = 0;
			XDocument doc = GetEventDocument(key);
			if (doc == null)
			{
				return id;
			}
			Dictionary<string, string> eventParams = GetEventParams(key, doc, null);
			while (!bFound && i < MAX_ITERATIONS)
			{
				eventRecord = GetEventRecord(key, doc, eventParams);
				if (i == 0)
				{
					firstRec = eventRecord;
				}
				else if (firstRec == eventRecord)
				{
					Log.Debug("SetEventRotationAtValue: key={0}, valueToMatch={1}, offset={2}. Looped all the way around, index = {3}", key, valueToMatch, offset, i.ToString());
					SetEventRotation(key, 0);
					break;
				}
				XmlDocument eventRecDoc = new XmlDocument();
				eventRecDoc.LoadXml(eventRecord);
				XmlNode node = null;
				if (eventRecDoc.SelectSingleNode("event/text[@key]") != null)
				{
					node = eventRecDoc.SelectSingleNode("event/text[@key='" + valueToMatch + "']");
					if (node != null)
					{
						bFound = true;
					}
				}
				else
				{
					node = eventRecDoc.SelectSingleNode("event/text");
					if (node != null && node.InnerXml.ToLower() == valueToMatch.ToLower())
					{
						bFound = true;
					}
				}
				i++;
			}
			id = rotationIdMap[key];
			if (bFound && offset != 0)
			{
				SetEventRotation(key, rotationIdMap[key] + offset);
				id += offset;
			}
			return id;
		}
		private class EventInfo
		{
			public DateTime StartDate;

			public DateTime EndDate;

			public string Text;

			public string TextKey;

			public string Logo;

			public string SystemId;

			public string HeadendId;

			public string MsoCode;

			public string StateCode;

			public string DmaCode;

			public string AreaServed;
		}

		private const int MAX_TRIES = 20;

		public static string EventDescriptorsPath;

		private static readonly Dictionary<string, int> rotationIdMap;

		private static readonly Dictionary<string, string> seedTypeMap;

		private static readonly Dictionary<string, string> seedFromDataTypeMap;

		private static readonly Dictionary<string, string> seedFromKeyMap;

		private static readonly Dictionary<string, string> seedFromFieldMap;

		private static readonly Dictionary<string, int> seedFromOffsetMap;

		private static string EVENT_TYPE_LOCAL_IMAGE;

		private static string SEED_TYPE_ON_DEMAND;

		private static string SEED_TYPE_ALWAYS;

		private static string EVENT_PARAMS_LOGO;

		private static string EVENT_PARAMS_SYSTEM_ID;

		private static string EVENT_PARAMS_HEADEND_ID;

		private static string EVENT_PARAMS_MSO_CODE;

		private static string EVENT_PARAMS_STATE_CODE;

		private static string EVENT_PARAMS_DMA_CODE;

		private static string EVENT_PARAMS_AREA_SERVED;

		private static string EVENT_PARAMS_EVENT_TYPE;

		private static string EVENT_PARAMS_EVENT_FILE_PATH;

		private static string EVENT_PARAMS_EVENT_DEFAULT_FILE;

		private static string EVENT_PARAMS_EVENT_FILE_PREFIX;

		private static string EVENT_PARAMS_EVENT_START_RANDOM;

		static EventDataRecord()
		{
			rotationIdMap = new Dictionary<string, int>();
			seedTypeMap = new Dictionary<string, string>();
			seedFromDataTypeMap = new Dictionary<string, string>();
			seedFromKeyMap = new Dictionary<string, string>();
			seedFromFieldMap = new Dictionary<string, string>();
			seedFromOffsetMap = new Dictionary<string, int>();
			EVENT_TYPE_LOCAL_IMAGE = "LocalImage";
			SEED_TYPE_ON_DEMAND = "ondemand";
			SEED_TYPE_ALWAYS = "always";
			EVENT_PARAMS_LOGO = "logo";
			EVENT_PARAMS_SYSTEM_ID = "SystemId";
			EVENT_PARAMS_HEADEND_ID = "HeadendId";
			EVENT_PARAMS_MSO_CODE = "MsoCode";
			EVENT_PARAMS_STATE_CODE = "StateCode";
			EVENT_PARAMS_DMA_CODE = "DmaCode";
			EVENT_PARAMS_AREA_SERVED = "AreaServed";
			EVENT_PARAMS_EVENT_TYPE = "eventType";
			EVENT_PARAMS_EVENT_FILE_PATH = "eventFilePath";
			EVENT_PARAMS_EVENT_DEFAULT_FILE = "eventDefaultFile";
			EVENT_PARAMS_EVENT_FILE_PREFIX = "eventFilePrefix";
			EVENT_PARAMS_EVENT_START_RANDOM = "eventStartRandom";
			EventDescriptorsPath = Path.Combine(Config.ManagedRoot, "Events");
		}
	}
}
