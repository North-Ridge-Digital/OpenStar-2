using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.ServiceModel;
using System.Xml;
using System;
using TWC.I2.PlaylistManagement;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.SE.Util.Web;
using TWC.Util.Performance;
using TWC.Util;

namespace TWC.I2.RemoteManagement.WebApplications
{
	internal class StatusWebApplication : IApplication
	{
		private MachineConfigManager cfgMgr = new MachineConfigManager();

		private static DataAccessLayer dal = new DataAccessLayer();

		protected Response LookupCounter(string categoryName, string counterName, string instanceName)
		{
			return Response.returnString(LookupCounterValue(categoryName, counterName, instanceName).ToString());
		}

		protected float LookupCounterValue(string categoryName, string counterName, string instanceName)
		{
			PerformanceCounter counter = TWC.Util.Performance.PerformanceCounterManager.Instance.GetCounter(counterName, categoryName, instanceName, isReadOnly: true);
			return counter.NextValue();
		}

		public bool CanHandleRequest(Request request)
		{
			return request.AbsolutePath.StartsWith("/status");
		}

		public Response HandleRequest(Request request)
		{
			if (!CanHandleRequest(request))
			{
				return null;
			}
			switch (request.Path)
			{
			case "status":
			{
				using ChannelFactory<II2Service> factory = new ChannelFactory<II2Service>(new NetTcpBinding(), new EndpointAddress(new Uri(Config.I2Service.RemotingUri)));
				II2Service i2Service = factory.CreateChannel();
				string tempFile = Toolbox.GetTempFileName(Config.VolatileRoot, "status");
				try
				{
					XmlDocument doc = new XmlDocument();
					i2Service.WriteStatus(tempFile);
					doc.Load(tempFile);
					XmlDocument performanceCountersStatusDoc = GetPerformanceCounters();
					foreach (XmlNode node in performanceCountersStatusDoc.DocumentElement.ChildNodes)
					{
						doc.DocumentElement.AppendChild(doc.ImportNode(node, deep: true));
					}
					return Response.returnString(doc.InnerXml, MediaType.Xml);
				}
				finally
				{
					File.Delete(tempFile);
				}
			}
			case "status/heid":
			{
				IList<string> configFiles = new List<string>();
				ProductConfig cfg = ProductConfig.LoadConfig(configFiles, DataViewTimes.BuildDataViewTimes(), dal);
				string heName = cfg.FindKey("HeadendName");
				if (string.IsNullOrEmpty(heName))
				{
					heName = "undefined HeadendName";
				}
				return Response.returnString(cfgMgr.GetHeadendId() + " : " + heName);
			}
			case "status/cpu":
				return LookupCounter("Processor", "% Processor Time", "_Total");
			case "status/mem":
				return LookupCounter("Memory", "% Committed Bytes In Use", "");
			default:
				return Response.Error;
			}
		}

		private XmlDocument GetPerformanceCounters()
		{
			XmlDocument doc = new XmlDocument();
			XmlNode root = doc.AppendChild(doc.CreateElement("status"));
			XmlElement watchPoints = doc.CreateElement("watchPoints");
			root.AppendChild(watchPoints);
			foreach (PerformanceCounterWatchPoint counter in Config.PerformanceCounterWatchPointList)
			{
				string counterName = counter.CounterName;
				try
				{
					ElapsedTimer et = new ElapsedTimer(counterName, Config.PerfCtI2ClientCategory);
					XmlElement watchPoint = doc.CreateElement("watchPoint");
					watchPoint.SetAttribute("name", counterName);
					watchPoint.SetAttribute("alertProgress", AlertProgress(et, counter.Threshold));
					watchPoint.SetAttribute("lastEventTime", LastEventTime(et));
					watchPoints.AppendChild(watchPoint);
				}
				catch
				{
				}
			}
			return doc;
		}

		public string AlertProgress(ElapsedTimer pc, float maxDuration)
		{
			if (pc.GetSample().RawValue == 0)
			{
				return "1";
			}
			long secs = pc.GetValue();
			return ((float)secs / maxDuration).ToString();
		}

		private string LastEventTime(ElapsedTimer pc)
		{
			CounterSample counter = pc.GetSample();
			if (counter.RawValue == 0)
			{
				return "n/a";
			}
			long milliseconds = (counter.CounterTimeStamp - counter.RawValue) / (counter.CounterFrequency / 1000);
			return DateTime.Now.AddMilliseconds(-milliseconds).ToString("MM/dd/yyyy HH:mm:ss");
		}
	}
}
