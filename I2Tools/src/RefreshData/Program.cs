using System.Collections.Generic;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.Util;

namespace RefreshData
{
	public class Program
	{
		private static List<string> keyRecords = new List<string>();

		private static List<string> DFRecordTimes = new List<string>();

		private static List<string> DHRecordTimes = new List<string>();

		private static List<string> DDRecordTimes = new List<string>();

		private static void ShowUsage()
		{
			Console.WriteLine();
			Console.WriteLine("Usage: DataRefresh {RecordType} {key}");
			Console.WriteLine();
		}

		private static void LoadValidTimes()
		{
			DFRecordTimes.Add("DayPlusZero");
			DFRecordTimes.Add("DayPlusOne");
			DFRecordTimes.Add("DayPlusTwo");
			DFRecordTimes.Add("DayPlusThree");
			DFRecordTimes.Add("DayPlusFour");
			DFRecordTimes.Add("DayPlusFive");
			DFRecordTimes.Add("DayPlusSix");
			DFRecordTimes.Add("DayPlusSeven");
			DFRecordTimes.Add("DayPlusEight");
			DHRecordTimes.Add("HourPlusZero");
			DHRecordTimes.Add("HourPlusOne");
			DHRecordTimes.Add("HourPlusTwo");
			DHRecordTimes.Add("HourPlusThree");
			DHRecordTimes.Add("HourPlusFour");
			DHRecordTimes.Add("HourPlusFive");
			DHRecordTimes.Add("HourPlusSix");
			DHRecordTimes.Add("HourPlusSeven");
			DHRecordTimes.Add("HourPlusEight");
			DHRecordTimes.Add("HourPlusNine");
			DHRecordTimes.Add("HourPlusTen");
			DHRecordTimes.Add("HourPlusEleven");
			DHRecordTimes.Add("HourPlusTwelve");
			DHRecordTimes.Add("HourPlusThirteen");
			DHRecordTimes.Add("HourPlusFourteen");
			DHRecordTimes.Add("HourPlusFifteen");
			DHRecordTimes.Add("HourPlusSixteen");
			DHRecordTimes.Add("HourPlusSeventeen");
			DHRecordTimes.Add("HourPlusEightteen");
			DHRecordTimes.Add("HourPlusNineteen");
			DHRecordTimes.Add("HourPlusTwenty");
			DHRecordTimes.Add("HourPlusTwentyOne");
			DHRecordTimes.Add("HourPlusTwentyTwo");
			DHRecordTimes.Add("HourPlusTwentyThree");
			DHRecordTimes.Add("HourPlusTwentyFour");
			DHRecordTimes.Add("HourPlusTwentyFive");
			DHRecordTimes.Add("HourPlusTwentySix");
			DHRecordTimes.Add("HourPlusTwentySeven");
			DHRecordTimes.Add("HourPlusTwentyEight");
			DHRecordTimes.Add("HourPlusTwentyNine");
			DHRecordTimes.Add("HourPlusThirty");
			DHRecordTimes.Add("HourPlusThirtyOne");
			DHRecordTimes.Add("HourPlusThirtyTwo");
			DHRecordTimes.Add("HourPlusThirtyThree");
			DHRecordTimes.Add("HourPlusThirtyFour");
			DHRecordTimes.Add("HourPlusThirtyFive");
			DHRecordTimes.Add("HourPlusThirtySix");
			DHRecordTimes.Add("HourPlusThirtySeven");
			DHRecordTimes.Add("HourPlusThirtyEight");
			DHRecordTimes.Add("HourPlusThirtyNine");
			DHRecordTimes.Add("HourPlusForty");
			DHRecordTimes.Add("HourPlusFortyOne");
			DHRecordTimes.Add("HourPlusFortyTwo");
			DHRecordTimes.Add("HourPlusFortyThree");
			DHRecordTimes.Add("HourPlusFortyFour");
			DHRecordTimes.Add("HourPlusFortyFive");
			DHRecordTimes.Add("HourPlusFortySix");
			DHRecordTimes.Add("HourPlusFortySeven");
			DDRecordTimes.Add("DayPlusZero");
			DDRecordTimes.Add("DayPlusOne");
			DDRecordTimes.Add("DayPlusTwo");
			DDRecordTimes.Add("DayPlusThree");
			DDRecordTimes.Add("DayPlusFour");
			DDRecordTimes.Add("DayPlusFive");
			DDRecordTimes.Add("DayPlusSix");
			DDRecordTimes.Add("DayPlusSeven");
			DDRecordTimes.Add("DayPlusEight");
			DDRecordTimes.Add("DayPlusNine");
		}

		private static void UpdateProcessTimes(XmlDocument doc, string prefix)
		{
			string procTmNode = $"{prefix}Hdr/procTm";
			XmlElement e = doc.DocumentElement;
			XmlNode n = e.SelectSingleNode(procTmNode);
			n.InnerText = DateTime.Now.ToString("yyyyMMddHHmmss");
			_ = $"{prefix}Data/fcstValGMT";
			string locValDayNode = $"{prefix}Data/locValDay";
			Dictionary<string, string> timeDict = (Dictionary<string, string>)DataViewTimes.BuildDataViewTimes();
			int index = 0;
			LoadValidTimes();
			XmlNodeList nodes = e.SelectNodes(locValDayNode);
			foreach (XmlNode node in nodes)
			{
				switch (prefix)
				{
				case "DF":
					node.InnerText = timeDict[DFRecordTimes[index]];
					break;
				case "DH":
					node.InnerText = timeDict[DHRecordTimes[index]];
					break;
				case "DD":
					switch (index)
					{
					case 0:
						node.InnerText = timeDict[DDRecordTimes[0]];
						break;
					case 1:
						node.InnerText = timeDict[DDRecordTimes[0]];
						break;
					case 2:
					case 3:
						node.InnerText = timeDict[DDRecordTimes[1]];
						break;
					default:
						node.InnerText = timeDict[DDRecordTimes[index - 2]];
						break;
					}
					break;
				default:
					Console.WriteLine("UNSUPPORTED RECORD TYPE '{0}'. CANNOT UPDATE (YET).", e);
					break;
				case "MO":
					break;
				}
				index++;
			}
		}

		private static void UpdateRecord(string recordType, string key)
		{
			DataDescriptor desc = DataDescriptor.CreateFromDataType(recordType);
			if (desc is DataRecordDescriptor)
			{
				DataAccessLayer dal = new DataAccessLayer();
				XmlDocument record = dal.Get(recordType, key);
				string recordPrefix = recordType.Substring(0, 2);
				if (record != null)
				{
					UpdateProcessTimes(record, recordPrefix);
					dal.Store(recordType);
				}
				else
				{
					Console.WriteLine("No Record exists with that type ({0}) and key ({1}). Cannot update.", recordType, key);
				}
			}
			else
			{
				if (!(desc is DataViewDescriptor))
				{
					throw new ArgumentException("Unrecognized Data Type: {0}", recordType);
				}
				Console.WriteLine("DataViews ({0}) cannot be updated. Views do not expire", recordType);
			}
		}

		private static void Main(string[] args)
		{
			bool doAll = false;
			if (args.Length == 0)
			{
				ShowUsage();
				return;
			}
			if (args.Length == 1 && args[0].Equals("/all"))
			{
				doAll = true;
			}
			if (doAll)
			{
				keyRecords.Add("72227016");
				keyRecords.Add("72227024");
				keyRecords.Add("72311000");
				keyRecords.Add("72219020");
				keyRecords.Add("72227000");
				keyRecords.Add("72206041");
				string recordType = "DDRecord";
				foreach (string coopId in keyRecords)
				{
					Console.WriteLine("Updating {0} record with coopId {1}", recordType, coopId);
					UpdateRecord(recordType, coopId);
				}
				recordType = "DHRecord";
				foreach (string coopId2 in keyRecords)
				{
					Console.WriteLine("Updating {0} record with coopId {1}", recordType, coopId2);
					UpdateRecord(recordType, coopId2);
				}
				recordType = "DFRecord";
				foreach (string coopId3 in keyRecords)
				{
					Console.WriteLine("Updating {0} record with coopId {1}", recordType, coopId3);
					UpdateRecord(recordType, coopId3);
				}
			}
			else
			{
				string recordType2;
				string key;
				try
				{
					recordType2 = args[0];
					key = args[1];
				}
				catch (IndexOutOfRangeException arg)
				{
					Console.WriteLine("Command line error: {0}", arg);
					ShowUsage();
					return;
				}
				UpdateRecord(recordType2, key);
			}
			Console.WriteLine("Press Any Key to Finish");
			Console.ReadLine();
		}
	}
}
