using System.IO;
using System.Linq;
using System.ServiceModel.Syndication;
using System.ServiceModel;
using System.Xml;
using System;
using TWC.I2.MsgFeeder.WCF;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.I2.MsgFeeder
{
	public class MsgFeederApp : I2App
	{
		private WebServiceWCFTask wcf;

		private string fileDir = "C:\\Program Files\\TWC\\i2\\Volatile\\MsgIngester-7787\\";

		public static MsgFeederApp Instance => (MsgFeederApp)I2App.instance;

		protected override void Setup(string[] args)
		{
			base.LogFileName = "MsgFeeder";
			base.RemotingPort = "13008";
			base.Setup(args);
			foreach (Multicast config in Config.MsgIngesterMulticastConfigs)
			{
				if (config.Name == "Routine")
				{
					string volatileRoot = (config.AltVolatileRoot ? Config.AltVolatileRoot : Config.VolatileRoot);
					fileDir = Path.Combine(volatileRoot, $"MsgIngester-{config.Port}\\");
					break;
				}
			}
			MsgFeederInterestList.Load(Path.Combine(Config.RootPath, "Config\\MsgFeederInterestList.xml"));
			try
			{
				WebHttpBinding webHttpBinding = new WebHttpBinding();
				webHttpBinding.ReceiveTimeout = TimeSpan.MaxValue;
				webHttpBinding.SendTimeout = TimeSpan.MaxValue;
				webHttpBinding.OpenTimeout = TimeSpan.FromMinutes(10.0);
				webHttpBinding.CloseTimeout = TimeSpan.FromMinutes(10.0);
				WebHttpBinding binding = webHttpBinding;
				wcf = new WebServiceWCFTask(typeof(MsgFeederWCFService), typeof(IMsgFeeder), Config.MsgFeeder.RemotingUriHTTP, binding);
				base.TaskManager.StartTask(wcf);
				Log.Info("Msg Feeder App - Atom Feed Service running...");
			}
			catch (Exception ex)
			{
				Log.Error("MsgFeeder exception: {0}", ex.Message);
			}
		}

		private void cleanupFeedDir(string dir, string feedType)
		{
			try
			{
				DirectoryInfo feedDir = new DirectoryInfo(dir);
				FileInfo[] files = feedDir.GetFiles();
				FileInfo[] i2mFiles = feedDir.GetFiles("*.i2m");
				if (i2mFiles.Count() == 0)
				{
					Log.Debug("MsgFeeder Feed Dir Cleanup: Nothing to clean up.");
					return;
				}
				FileInfo lastFile = i2mFiles.OrderByDescending((FileInfo f) => f.LastWriteTime).First();
				Log.Debug("{0} created at {1}", lastFile.FullName, lastFile.LastWriteTime);
				TimeSpan batchFileTime = TimeSpan.FromMinutes(5.0);
				XmlNodeList dataTypeNodes = Config.MsgFeederNode.SelectNodes("DataType");
				foreach (XmlNode dataTypeNode in dataTypeNodes)
				{
					if (dataTypeNode.InnerText == feedType)
					{
						batchFileTime = TimeSpan.FromSeconds(Convert.ToDouble(dataTypeNode.Attributes["batchIntervalSeconds"].Value));
					}
				}
				FileInfo[] array = files;
				foreach (FileInfo file in array)
				{
					if (!(lastFile.LastWriteTime - file.LastWriteTime > batchFileTime))
					{
						continue;
					}
					switch (feedType)
					{
					case "BEUrgent":
					case "BERecord":
					case "TropicalAdvisory":
						if (file.LastAccessTime - file.LastWriteTime < TimeSpan.FromSeconds(4.0))
						{
							continue;
						}
						break;
					}
					file.Delete();
					Log.Debug("Delete file: {0} of {1}m:{2}s older", file.FullName, batchFileTime.Minutes, batchFileTime.Seconds);
				}
			}
			catch (Exception ex)
			{
				Log.Error("MsgFeeder Feed Dir Cleanup: {0}", ex.Message);
			}
		}

		public Atom10FeedFormatter GetFeed(string feedType)
		{
			if (Config.MsgFeederDataTypes.Contains(feedType))
			{
				string xmlDir = fileDir + $"..\\twcfeeds\\{feedType}\\";
				cleanupFeedDir(xmlDir, feedType);
				if (feedType == "BEUrgent" && Config.MsgFeederDataTypes.Contains("BERecord"))
				{
					string BERecordDir = fileDir + $"..\\twcfeeds\\BERecord\\";
					cleanupFeedDir(BERecordDir, "BERecord");
				}
				TWCSyndicationFeed twcFeed = new TWCSyndicationFeed();
				twcFeed.feedType = feedType;
				twcFeed.feedDir = xmlDir;
				return twcFeed.GetAtomFeed();
			}
			Log.Error("MsgFeederApp - GetFeed - Requested feed type not supported: {0}", feedType);
			return null;
		}
	}
}
