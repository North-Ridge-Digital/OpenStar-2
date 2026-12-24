using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.ServiceModel;
using System.Threading;
using System;
using ICSharpCode.SharpZipLib.Zip;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.SE.WCFContracts.StarProvision;
using TWC.Util.Logging;
using TWC.Util;

namespace prov
{
	public class Logger
	{
		public enum MsgType
		{
			Info,
			Error,
			Debug
		}

		public static string logFile;

		public static void Debug(string msg, params object[] args)
		{
			WriteLine("");
			Log.Debug(msg, args);
			WriteLine(msg, args);
			WriteToLog(MsgType.Debug, msg, args);
		}

		public static void Info(string msg, params object[] args)
		{
			WriteLine("");
			Log.Info(msg, args);
			WriteLine(msg, args);
			WriteToLog(MsgType.Info, msg, args);
		}

		public static void Error(string msg, params object[] args)
		{
			WriteLine("");
			Log.Error(msg, args);
			WriteLine(msg, args);
			WriteToLog(MsgType.Error, msg, args);
		}

		private static void WriteToLog(MsgType type, string msg, params object[] args)
		{
			if (logFile == null)
			{
				return;
			}
			FileStream fileStream = new FileStream(logFile, FileMode.OpenOrCreate);
			fileStream.Seek(0L, SeekOrigin.End);
			using StreamWriter sw = new StreamWriter(fileStream);
			sw.WriteLine(string.Format("{2}...{0}: {1}", type, string.Format(msg, args), DateTime.Now.ToString()));
		}

		private static void WriteLine(string msg, params object[] args)
		{
			Console.WriteLine(msg, args);
		}
	}

	public class Wcf : IStarProvisioningClient
	{
		private enum FileType
		{
			Data,
			Bundle
		}

		public enum GlobalType
		{
			MANAGED,
			CONTENT,
			DATA,
			ALL
		}

		private const string EXECUTIONER_WCF = "net.tcp://localhost:8082/ExecutionerWCFService";

		private const string PROVISIONER_WCF = "net.tcp://{0}:{1}/Prov";

		private const string PROVCLIENT_WCF = "net.tcp://{0}:{1}/ProvClient";

		private static int remotePort = 13001;

		private static int localPort = 13999;

		private static AutoResetEvent are = new AutoResetEvent(initialState: false);

		public static string TEMP_FOLDER;

		public static int TIMEOUT = 180;

		public static ServiceHost serviceHost;

		public static GlobalType globalType;

		public void StoreContentBundles(string universe, StarProvisioningResult result)
		{
			Logger.Info("Starting StoreContentBundles");
			IList<string> receivedFiles = StoreData(result);
			ShowFiles("Received File", receivedFiles);
			Logger.Info("Received Content Bundles");
			CallExecutioner(receivedFiles, FileType.Bundle);
			are.Set();
		}

		public void StoreDataFiles(StarProvisioningResult result)
		{
			Logger.Info("Starting StoreDataFiles");
			IList<string> receivedFiles = StoreData(result);
			ShowFiles("Received File", receivedFiles);
			Logger.Info("Received Data Files");
			CallExecutioner(receivedFiles, FileType.Data);
			are.Set();
		}

		public void StoreManagedBundle(string headendId, StarProvisioningResult result)
		{
			Logger.Info("Starting StoreManagedBundle");
			IList<string> receivedFiles = StoreData(result);
			ShowFiles("Received File", receivedFiles);
			Logger.Info("Received Managed Bundles");
			CallExecutioner(receivedFiles, FileType.Bundle);
			are.Set();
		}

		public static void StartServer(string localIp)
		{
			Logger.Info("Starting Listening Server");
			NetTcpBinding binding = new NetTcpBinding(SecurityMode.None, reliableSessionEnabled: false);
			binding.MaxReceivedMessageSize = 2147483647L;
			binding.SendTimeout = TimeSpan.FromMinutes(TIMEOUT);
			binding.ReceiveTimeout = TimeSpan.FromMinutes(TIMEOUT);
			binding.CloseTimeout = TimeSpan.FromMinutes(TIMEOUT);
			binding.OpenTimeout = TimeSpan.FromMinutes(TIMEOUT);
			Uri addressUri = new Uri($"net.tcp://{localIp}:{localPort}/ProvClient");
			serviceHost = new ServiceHost(typeof(Wcf));
			serviceHost.AddServiceEndpoint(typeof(IStarProvisioningClient), binding, addressUri);
			serviceHost.Faulted += serviceHost_Faulted;
			serviceHost.UnknownMessageReceived += serviceHost_UnknownMessageReceived;
			serviceHost.Open();
			Logger.Info("Listening Server Opened");
		}

		private static void serviceHost_UnknownMessageReceived(object sender, UnknownMessageReceivedEventArgs e)
		{
			Logger.Error("Unkown message received");
		}

		private static void serviceHost_Faulted(object sender, EventArgs e)
		{
			Logger.Error("Service Host Faulted");
		}

		public static void BootstrapStarBundle(string headendId)
		{
			Logger.Info("Bootstrapping Client with Headend Id {0}", headendId);
			IExecutioner proxy = CreateProxy<IExecutioner>("net.tcp://localhost:8082/ExecutionerWCFService", securityMode: true);
			proxy.Execute($"bootstrapStarBundle(HeadendId={headendId})");
		}

		public static void BootstrapFlag(string flag)
		{
			Logger.Info("Bootstrapping Client with StarFlag {0}", flag);
			IExecutioner proxy = CreateProxy<IExecutioner>("net.tcp://localhost:8082/ExecutionerWCFService", securityMode: true);
			proxy.Execute($"bootstrapStarFlags(Flag={flag})");
		}

		public static void CallProvisionerGlobal(string localIp, string remoteIp, string universe, GlobalType globalType)
		{
			Logger.Info("Calling Provisioner Global");
			ConnectionInfo connectionInfo = new ConnectionInfo();
			connectionInfo.ConnectionType = ConnectionType.NetTcp;
			connectionInfo.Host = localIp;
			connectionInfo.Port = localPort;
			connectionInfo.Service = "ProvClient";
			ConnectionInfo connectionInfo2 = connectionInfo;
			if (globalType == GlobalType.MANAGED || globalType == GlobalType.ALL)
			{
				Logger.Info("Calling Get Managed");
				IStarProvisioning getManagedProxy = CreateProxy<IStarProvisioning>($"net.tcp://{remoteIp}:{remotePort}/Prov", securityMode: false);
				getManagedProxy.GetManagedBundleByUniverse(universe, connectionInfo2);
				Logger.Info("Finished making Get Managed call, Waiting");
				are.WaitOne();
			}
			if (globalType == GlobalType.CONTENT || globalType == GlobalType.ALL)
			{
				Logger.Info("Calling Get Content");
				IStarProvisioning getContentProxy = CreateProxy<IStarProvisioning>($"net.tcp://{remoteIp}:{remotePort}/Prov", securityMode: false);
				Logger.Info("Made Content CreateProxy");
				getContentProxy.GetContentBundle(universe, connectionInfo2);
				Logger.Info("Finished making Get Content call, Waiting");
				are.WaitOne();
			}
			if (globalType == GlobalType.DATA || globalType == GlobalType.ALL)
			{
				Logger.Info("Calling Get Data");
				IStarProvisioning getDataProxy = CreateProxy<IStarProvisioning>($"net.tcp://{remoteIp}:{remotePort}/Prov", securityMode: false);
				getDataProxy.GetDataFiles(universe, connectionInfo2);
				Logger.Info("Finished making Get Data call, Waiting");
				are.WaitOne();
			}
			Logger.Info("Finished Calling Provisioner Global");
		}

		public static void CallProvisionerHeadend(string localIp, string remoteIp, string headendId)
		{
			Logger.Info("Calling Provisioner Headend");
			IStarProvisioning proxy = CreateProxy<IStarProvisioning>($"net.tcp://{remoteIp}:{remotePort}/Prov", securityMode: false);
			ConnectionInfo connectionInfo = new ConnectionInfo();
			connectionInfo.ConnectionType = ConnectionType.NetTcp;
			connectionInfo.Host = localIp;
			connectionInfo.Port = localPort;
			connectionInfo.Service = "ProvClient";
			ConnectionInfo connectionInfo2 = connectionInfo;
			Logger.Info("Calling Get Managed");
			proxy.GetManagedBundleByHeadend(headendId, connectionInfo2);
			are.WaitOne();
			Logger.Info("Finished Calling Provisioner Headend");
		}

		public static string GetHeadendId(string localIp, string remoteIp, string headendId)
		{
			Logger.Info("Calling GetHeadendId with Id: {0}", headendId);
			return CreateProxy<IStarProvisioning>($"net.tcp://{remoteIp}:{remotePort}/Prov", securityMode: false).GetHeadendId(headendId);
		}

		private static void CallExecutioner(IList<string> receivedFiles, FileType fileType)
		{
			Logger.Info("Calling Executioner");
			IExecutioner proxy = CreateProxy<IExecutioner>("net.tcp://localhost:8082/ExecutionerWCFService", securityMode: true);
			foreach (string file in receivedFiles)
			{
				Logger.Info("Processing File {0}", file);
				switch (fileType)
				{
				case FileType.Bundle:
					Logger.Info("Calling Stage Star Bundle with File {0}", file);
					try
					{
						proxy.Execute($"stageStarBundle(File={file})");
					}
					catch (TimeoutException ex)
					{
						Logger.Error("Timeout exception talking to Executioner {0}", ex);
					}
					catch (CommunicationException ex2)
					{
						Logger.Error("Communication exception talking to Executioner {0}", ex2);
					}
					break;
				case FileType.Data:
					if (FileIsArchive(file))
					{
						Logger.Info("Extracting Archive {0}", file);
						ExtractAndSend(proxy, file);
					}
					else
					{
						SendStoreData(proxy, file);
					}
					break;
				default:
					Logger.Info("Unknown type");
					break;
				}
			}
			Logger.Info("Finished Calling Executioner");
		}

		private static void ExtractAndSend(IExecutioner proxy, string dataBundle)
		{
			using ZipFile zipFile = new ZipFile(dataBundle);
			List<string> dataFiles = new List<string>();
			try
			{
				foreach (ZipEntry e in zipFile)
				{
					if (e.IsFile)
					{
						string dataFile = Toolbox.GetTempFileName(TEMP_FOLDER, e.Name);
						dataFiles.Add(dataFile);
						using (FileStream file = File.OpenWrite(dataFile))
						{
							Toolbox.CopyStream(zipFile.GetInputStream(e), file);
						}
						SendStoreData(proxy, dataFile);
					}
				}
			}
			finally
			{
				foreach (string dataFile2 in dataFiles)
				{
					File.Delete(dataFile2);
				}
			}
		}

		private static void SendStoreData(IExecutioner proxy, string dataFile)
		{
			Logger.Info("Sending file {0} to I2", dataFile);
			try
			{
				proxy.Execute($"storeData(File={dataFile})");
			}
			catch (TimeoutException ex)
			{
				Logger.Error("Timeout exception talking to Executioner {0}", ex);
			}
			catch (CommunicationException ex2)
			{
				Logger.Error("Communication exception talking to Executioner {0}", ex2);
			}
		}

		private static bool FileIsArchive(string file)
		{
			if (Path.GetExtension(file) == ".zip" || Path.GetExtension(file) == ".ZIP")
			{
				return true;
			}
			return false;
		}

		private static T CreateProxy<T>(string addr, bool securityMode)
		{
			EndpointAddress address = new EndpointAddress(addr);
			NetTcpBinding binding = new NetTcpBinding(SecurityMode.None, reliableSessionEnabled: false);
			if (securityMode)
			{
				binding = new NetTcpBinding();
			}
			Logger.Info("Setting timeout value to {0} minutes, if this operation does not complete within alotted time, it will be aborted", TIMEOUT);
			binding.MaxReceivedMessageSize = 2147483647L;
			binding.SendTimeout = TimeSpan.FromMinutes(TIMEOUT);
			binding.ReceiveTimeout = TimeSpan.FromMinutes(TIMEOUT);
			binding.CloseTimeout = TimeSpan.FromMinutes(TIMEOUT);
			binding.OpenTimeout = TimeSpan.FromMinutes(TIMEOUT);
			ChannelFactory<T> channel = new ChannelFactory<T>(binding, address);
			return channel.CreateChannel();
		}

		private void ShowFiles(string msg, IList<string> receivedFiles)
		{
			foreach (string file in receivedFiles)
			{
				Logger.Info("{0} {1}", msg, file);
			}
		}

		private IList<string> StoreData(StarProvisioningResult result)
		{
			if (result == null)
			{
				Logger.Info("Result is null, cannot continue");
				return null;
			}
			if (!result.Succeeded)
			{
				Logger.Info("Did not succeed getting bundles with message {0}", result.Message);
				return null;
			}
			Logger.Info("Succeeded getting server listing, starting download, success message: {0}", result.Message);
			ShowFiles("Listed file", result.Files);
			List<string> downloadedFiles = new List<string>();
			result.Files.ToList().ForEach(delegate(string f)
			{
				string text = Path.Combine(TEMP_FOLDER, Path.GetFileName(f));
				try
				{
					if (Ftp.DownloadFile(f, text, required: true))
					{
						downloadedFiles.Add(text);
					}
				}
				catch (Exception ex)
				{
					Logger.Error("Failed to download file {0} with exception {1}", f, ex);
				}
			});
			if (downloadedFiles.Count == result.Files.Length)
			{
				Logger.Info("Finished download");
			}
			else
			{
				Logger.Error("{0} files were requested; {1} were downloaded and {2} were not.", result.Files.Length, downloadedFiles.Count, result.Files.Length - downloadedFiles.Count);
			}
			return downloadedFiles;
		}
	}
}
