using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text.RegularExpressions;
using System.Threading;
using System.Xml.Serialization;
using System.Xml;
using System;
using TWC.I2.MsgEncode.ProcessingSteps;
using TWC.Tsii;
using TWC.Util.Configuration.Logging;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	public static class Config
	{

		private const string DEFAULT_TTS_BEEP_FILENAME_HD = "domestic\\crawlAudio\\TTS_Beep.wav";

		private const string DEFAULT_TTS_BEEP_FILENAME_SD = "domesticSD\\crawlAudio\\TTS_Beep.wav";

		private static bool ocmOn8Enabled = false;

		private static int ocmOn8CityCode;

		private static Multicast ocm8Multicast;

		private static string ocmOn8DataPid;

		private static Dictionary<string, string> machineProdutConfigDictionary = new Dictionary<string, string>();

		private static bool machineProductConfigLoaded = false;

		private static string ts2InAddress;

		private static string ts2InPort;

		private static string ts2InSrcAddress;

		private static bool ts2Enabled;

		private static string rootPath = "c:/Program Files/TWC/i2/";

		private static string systemRoot = null;

		private static string vizRoot = "c:\\Program Files\\vizrt\\viz";

		private static string volatileRoot = null;

		private static string altVolatileRoot = null;

		private static string dataRoot = null;

		private static string mapsRoot = null;

		private static string cfgRoot = null;

		private static string logRoot = null;

		private static string backChannelRoot = null;

		private static string eventRoot = null;

		private static string managedRoot = null;

		private static string changesetRoot = null;

		private static string installRoot = null;

		private static string xmlSchemaRoot = null;

		private static int maxPlaylistIterations = 100;

		private static Regex macroSubstitutionRegex = new Regex("\\{([^\\}]*)\\}", RegexOptions.Compiled);

		private static string processMonitorUri = "net.tcp://localhost:13123/II2Process/";

		private static string ibossAddress;

		private static string pipelineRoot = "c:\\Program Files\\TWC\\I2JrPipeline";

		private static HeadendProvisionEnum headendProvisionType = HeadendProvisionEnum.I2HD;

		private static HeadendProvisionEnum platform = HeadendProvisionEnum.I2HD;

		public static readonly string VIZ_PREFIX = "[VIZ_LOG]";

		public static readonly int DAL_MAX_CACHE_DIRTY_COUNT = 8;

		private static List<Multicast> multicastConfigs;

		private static bool webRequestDosProtect = true;

		private static int webRequestDosRequestLimit = 15;

		private static int webRequestDosDelay = 60000;

		private static int sceneLoadPreRoll = 8;

		private static int sceneCloseDelay = 3;

		private static int sceneLoadTimeout = 60;

		private static int playlistLoadTimeout = 54000;

		private static int playlistCleanupDelay = 30;

		private static int renderEngineReconnectDelay = 3;

		private static int renderEngineMaxRetryCount = 40;

		private static int renderEngineResponseTimeout = 12;

		private static bool renderTsiiTimers = true;

		private static bool bypassVizCrashHandler = false;

		private static int sceneAsyncOperationTimeout = 6;

		private static bool performanceMonitorEnabled = false;

		private static bool performanceLoggingEnabled = false;

		private static bool timeCodeDisplayEnabled = false;

		private static bool verboseLogEnabled = false;

		private static bool fileLogEnabled = false;

		private static bool renderPreviewEnabled = false;

		private static bool videoDongleEnabled = false;

		private static int renderPreviewWidth = 1920;

		private static int renderPreviewHeight = 1080;

		private static bool sdEnabled = false;

		private static List<string> layerUpdateList = new List<string>();

		private static int timeDriftThreshhold = 200;

		private static bool deleteStarBundleOnHookFailure = false;

		private static string bulletinCrawlLayer = "10";

		private static string textToSpeechVoice = "";

		private static int textToSpeechRate = -2;

		private static int textToSpeechVolume = 100;

		private static string textToSpeechBeep = null;

		private static int textToSpeechVoiceId = int.MinValue;

		private static bool defaultMovieEnabled = false;

		private static XmlNode defaultMoviesNode = null;

		private static int abortPumpBlockSecs = 120;

		private static FilePlayerFmt defaultFileFormat = FilePlayerFmt.FilePlayerFmt_Default;

		private static FilePlayerEnc defaultFileEncoding = FilePlayerEnc.FilePlayerEnc_Default;

		private static int defaultProgram = 1;

		private static long defaultVideoPid = -1L;

		private static long defaultAudioPid = -1L;

		private static bool enableSmoothing = true;

		private static bool useGDI = true;

		private static bool saveBorders = false;

		private static int maxImageCuts = 4;

		private static XmlNode remoteRenderNode = null;

		public static readonly string PerfCtI2ClientCategory = "TWC I2 Client";

		public static readonly string PerfCtLastMsgIngesterPacketReceived = "ET Last {0} Packet Received";

		public static readonly string PerfCtLastPlaylistLoadReceived = "ET Last Playlist Load Received";

		public static readonly string PerfCtLastPlaylistRunReceived = "ET Last Playlist Run Received";

		public static readonly string PerfCtLastPlaylistBuildSuccessLDL = "ET Last Playlist Build Success LDL";

		public static readonly string PerfCtLastPlaylistBuildSuccessSidebar = "ET Last Playlist Build Success Sidebar";

		public static readonly string PerfCtLastPlaylistBuildSuccessLOT8 = "ET Last Playlist Build Success LOT8";

		public static readonly string PerfCtLastPlaylistBuildSuccessMisc = "ET Last Playlist Build Success Misc";

		public static readonly string PerfCtIRDEbNo = "IRD Ebno Count";

		public static readonly string PerfCtIRDSignalQuality = "IRD Signal Quality";

		public static readonly List<PerformanceCounterWatchPoint> PerformanceCounterWatchPointList = new List<PerformanceCounterWatchPoint>();

		public static readonly List<string> MsgFeederDataTypes = new List<string>();

		public static XmlNode MsgFeederNode;

		private static Application[] apps = new Application[8]
		{
			new Application("I2Service", "I2Service", 12005),
			new Application("RenderController", "RenderController", 12001),
			new Application("Executioner", "ExecutionerWCFService", 8082),
			new Application("RemoteManagement"),
			new Application("MsgProcessor", "MsgProcessorWCFService", 5024),
			new Application("MsgIngester"),
			new Application("DataPump", "DataPumpWCFService", 7777),
			new Application("MsgFeeder", "MsgFeederWCFService", 8000)
		};

		public static string RootPath
		{
			get
			{
				return rootPath;
			}
			set
			{
				rootPath = value;
				Log.Info("RootPath = {0}", value);
			}
		}

		public static string AltVolatileRoot
		{
			get
			{
				return altVolatileRoot ?? Path.Combine(rootPath, "Volatile");
			}
			set
			{
				altVolatileRoot = value;
				Log.Info("AltVolatileRoot = {0}", AltVolatileRoot);
			}
		}

		public static string VolatileRoot
		{
			get
			{
				return volatileRoot ?? Path.Combine(rootPath, "Volatile");
			}
			set
			{
				volatileRoot = value;
				Log.Info("VolatileRoot = {0}", VolatileRoot);
			}
		}

		public static string RenderControlDocsRoot => Path.Combine(VolatileRoot, "RenderControlDocs");

		public static string DataRoot
		{
			get
			{
				return dataRoot ?? Path.Combine(rootPath, "Data");
			}
			set
			{
				dataRoot = value;
				Log.Info("DataRoot = {0}", DataRoot);
			}
		}

		public static string MapsRoot
		{
			get
			{
				return mapsRoot ?? Path.Combine(DataRoot, "Maps");
			}
			set
			{
				mapsRoot = value;
				Log.Info("MapsRoot = {0}", MapsRoot);
			}
		}

		public static string DataAccessLayerRoot => Path.Combine(DataRoot, "DAL");

		public static string ImageRoot => Path.Combine(DataRoot, "Image");

		public static string ImageCutsRoot => Path.Combine(DataRoot, "ImageCuts");

		public static string ConfigRoot
		{
			get
			{
				return cfgRoot ?? Path.Combine(rootPath, "Config");
			}
			set
			{
				cfgRoot = value;
				Log.Info("ConfigRoot = {0}", ConfigRoot);
			}
		}

		public static string LogRoot
		{
			get
			{
				return logRoot ?? Path.Combine(rootPath, "Logs");
			}
			set
			{
				logRoot = value;
				Log.Info("LogRoot = {0}", LogRoot);
			}
		}

		public static string ChangesetRoot
		{
			get
			{
				return changesetRoot ?? Path.Combine(rootPath, "Changesets");
			}
			set
			{
				changesetRoot = value;
				Log.Info("ChangesetRoot = {0}", ChangesetRoot);
			}
		}

		public static string BackChannelRoot
		{
			get
			{
				return backChannelRoot ?? Path.Combine(rootPath, "BackChannel");
			}
			set
			{
				backChannelRoot = value;
				Log.Info("BackChannelRoot = {0}", BackChannelRoot);
			}
		}

		public static string EventRoot
		{
			get
			{
				return eventRoot ?? Path.Combine(rootPath, "Events");
			}
			set
			{
				eventRoot = value;
				Log.Info("EventRoot = {0}", EventRoot);
			}
		}

		public static string StatusScriptsRoot => Path.Combine(ManagedRoot, "StatusScripts");

		public static string XmlSchemaRoot
		{
			get
			{
				return xmlSchemaRoot ?? Path.Combine(rootPath, "Xsd");
			}
			set
			{
				xmlSchemaRoot = value;
				Log.Info("XmlSchemaRoot = {0}", xmlSchemaRoot);
			}
		}

		public static string XslRoot
		{
			get
			{
				return xmlSchemaRoot ?? Path.Combine(rootPath, "Xsl");
			}
			set
			{
				xmlSchemaRoot = value;
				Log.Info("XmlSchemaRoot = {0}", xmlSchemaRoot);
			}
		}

		public static string ManagedRoot
		{
			get
			{
				return managedRoot ?? Path.Combine(rootPath, "Managed");
			}
			set
			{
				managedRoot = value;
				Log.Info("ManagedRoot = {0}", managedRoot);
			}
		}

		public static string InstallRoot
		{
			get
			{
				return installRoot ?? Path.Combine(rootPath, "Install");
			}
			set
			{
				installRoot = value;
				Log.Info("InstallRoot = {0}", installRoot);
			}
		}

		public static string UpgradesCatalogRoot => Path.Combine(SystemRoot, "Upgrades\\Catalogs");

		public static string ProductRoot => Path.Combine(ManagedRoot, "Products");

		public static string ThemeRoot => Path.Combine(ManagedRoot, "Themes");

		public static string FlavorsRoot => Path.Combine(ManagedRoot, "Flavors");

		public static string ManagedConfigRoot => Path.Combine(ManagedRoot, "Config");

		public static string AudioConfigRoot => Path.Combine(ManagedRoot, "AudioConfig");

		public static string DataRecordDescriptorsRoot => Path.Combine(ManagedRoot, "DataRecordDescriptors");

		public static string DataViewDescriptorsRoot => Path.Combine(ManagedRoot, "DataViewDescriptors");

		public static string DataViewDescriptorsXslRoot => Path.Combine(DataViewDescriptorsRoot, "Xsl");

		public static string DataImageDescriptorsRoot => Path.Combine(ManagedRoot, "DataImageDescriptors");

		public static string XslDataProcessorsRoot => Path.Combine(RootPath, "XslDataProcessors");

		public static string DataCutsRoot => Path.Combine(ManagedRoot, "DataCuts");

		public static string StarBundleStaging => Path.Combine(RootPath, "Staging");

		public static string StarBundleInvalidBundles
		{
			get
			{
				string path = Path.Combine(StateRoot, "InvalidStarBundles");
				if (!Directory.Exists(path))
				{
					Directory.CreateDirectory(path);
				}
				return path;
			}
		}

		public static string StarBundleDescriptors => Path.Combine(ManagedRoot, "StarBundleDescriptors");

		public static string SystemRoot
		{
			get
			{
				return systemRoot ?? Path.Combine(rootPath, "System");
			}
			set
			{
				systemRoot = value;
				Log.Info("SystemRoot = {0}", SystemRoot);
			}
		}

		public static string StateRoot => Path.Combine(rootPath, "State");

		public static string VizRoot
		{
			get
			{
				return vizRoot;
			}
			set
			{
				vizRoot = value;
				Log.Info("VizRoot = {0}", VizRoot);
			}
		}

		public static string VizDataRoot => Path.Combine(vizRoot, "data");

		public static string VizSceneRoot => Path.Combine(VizDataRoot, "scene");

		public static string VizAudioRoot => Path.Combine(VizDataRoot, "audio");

		public static string VizNoConsoleLogsRoot => Path.Combine(VizRoot, "NoConsoleLogs");

		public static string VizMovieClipRoot => Path.Combine(VizDataRoot, "movieClip");

		public static string VizExternalImageRoot => Path.Combine(VizDataRoot, "externalImage");

		public static string VizImageRoot => Path.Combine(VizDataRoot, "image");

		public static int MaxPlaylistIterations
		{
			get
			{
				return maxPlaylistIterations;
			}
			set
			{
				maxPlaylistIterations = value;
			}
		}

		public static List<Multicast> MsgIngesterMulticastConfigs => multicastConfigs;

		public static string BulletinCrawlLayer => bulletinCrawlLayer;

		public static string TextToSpeechVoice => textToSpeechVoice;

		public static int TextToSpeechRate => textToSpeechRate;

		public static int TextToSpeechVolume => textToSpeechVolume;

		public static string TextToSpeechBeep => textToSpeechBeep ?? DefaultTextToSpeechBeep;

		public static int TextToSpeechVoiceId => textToSpeechVoiceId;

		public static string DefaultTextToSpeechBeep
		{
			get
			{
				if (!PlatformIsI2Jr)
				{
					return "domestic\\crawlAudio\\TTS_Beep.wav";
				}
				return "domesticSD\\crawlAudio\\TTS_Beep.wav";
			}
		}

		public static int SceneLoadPreRoll => sceneLoadPreRoll;

		public static int SceneCloseDelay => sceneCloseDelay;

		public static int SceneLoadTimeout => sceneLoadTimeout;

		public static int SceneAsyncOperationTimeout => sceneAsyncOperationTimeout;

		public static int PlaylistLoadTimeout => playlistLoadTimeout;

		public static int PlaylistCleanupDelay => playlistCleanupDelay;

		public static List<string> RenderLayerUpdateList => layerUpdateList;

		public static int RenderEngineResponseTimeout => renderEngineResponseTimeout;

		public static int RenderEngineReconnectDelay => renderEngineReconnectDelay;

		public static int RenderEngineMaxRetryCount => renderEngineMaxRetryCount;

		public static bool RenderTsiiTimers => renderTsiiTimers;

		public static bool UseTsiiBoard { get; set; }

		public static bool BypassVizCrashHandler => bypassVizCrashHandler;

		public static bool PerformanceMonitorEnabled => performanceMonitorEnabled;

		public static bool PerformanceLoggingEnabled => performanceLoggingEnabled;

		public static bool TimeCodeDisplayEnabled => timeCodeDisplayEnabled;

		public static bool VerboseLogEnabled => verboseLogEnabled;

		public static bool FileLogEnabled => fileLogEnabled;

		public static bool RenderPreviewEnabled => renderPreviewEnabled;

		public static bool VideoDongleEnabled => videoDongleEnabled;

		public static int RenderPreviewWidth => renderPreviewWidth;

		public static int RenderPreviewHeight => renderPreviewHeight;

		public static bool SDEnabled => sdEnabled;

		public static bool WebRequestDosProtect => webRequestDosProtect;

		public static int WebRequestDosRequestLimit => webRequestDosRequestLimit;

		public static int WebRequestDosDelay => webRequestDosDelay;

		public static bool DefaultMovieEnabled => defaultMovieEnabled;

		public static int AbortPumpBlockSecs => abortPumpBlockSecs;

		public static XmlNode DefaultMovies => defaultMoviesNode;

		public static FilePlayerFmt DefaultFileFormat => defaultFileFormat;

		public static FilePlayerEnc DefaultFileEncoding => defaultFileEncoding;

		public static int DefaultProgram => defaultProgram;

		public static long DefaultVideoPid => defaultVideoPid;

		public static long DefaultAudioPid => defaultAudioPid;

		public static bool DeleteStarBundleOnHookFailure
		{
			get
			{
				return deleteStarBundleOnHookFailure;
			}
			set
			{
				deleteStarBundleOnHookFailure = value;
			}
		}

		public static XmlNode RemoteRender
		{
			get
			{
				return remoteRenderNode;
			}
			set
			{
				remoteRenderNode = value;
			}
		}

		public static bool EnableSmoothing
		{
			get
			{
				return enableSmoothing;
			}
			set
			{
				enableSmoothing = value;
			}
		}

		public static bool UseGDI
		{
			get
			{
				return useGDI;
			}
			set
			{
				useGDI = value;
			}
		}

		public static bool SaveBorders
		{
			get
			{
				return saveBorders;
			}
			set
			{
				saveBorders = value;
			}
		}

		public static int MaxImageCuts
		{
			get
			{
				return maxImageCuts;
			}
			set
			{
				maxImageCuts = value;
			}
		}

		public static string ProcessMonitorUri
		{
			get
			{
				return processMonitorUri;
			}
			set
			{
				processMonitorUri = value;
			}
		}

		public static string IBossProvisionerAddress
		{
			get
			{
				return ibossAddress;
			}
			set
			{
				ibossAddress = value;
			}
		}

		public static HeadendProvisionEnum HeadendProvisionType
		{
			get
			{
				return headendProvisionType;
			}
			set
			{
				headendProvisionType = value;
				Log.Info("HeadendProvisionType = {0}", headendProvisionType);
			}
		}

		public static HeadendProvisionEnum Platform
		{
			get
			{
				return platform;
			}
			set
			{
				platform = value;
				Log.Info("Platform = {0}", platform);
			}
		}

		public static bool PlatformIsI2HD => (platform & HeadendProvisionEnum.I2HD) != 0;

		public static bool PlatformIsI2Jr => (platform & HeadendProvisionEnum.I2JR) != 0;

		public static bool PlatformIsI2XD => (platform & HeadendProvisionEnum.I2XD) != 0;

		public static bool PlatformIsI2STV => (platform & HeadendProvisionEnum.I2STV) != 0;

		public static string PipelineConfigFile => Platform switch
		{
			HeadendProvisionEnum.I2HD => "startup_Hd.cfg", 
			HeadendProvisionEnum.I2JR => "startup.cfg", 
			HeadendProvisionEnum.I2XD => "startup_Xd.cfg", 
			_ => "startup_min.cfg", 
		};

		public static string PipelineRoot
		{
			get
			{
				return pipelineRoot;
			}
			set
			{
				pipelineRoot = value;
				Log.Info("PipelineRoot = {0}", pipelineRoot);
			}
		}

		public static string ProvisioningFlagPath => Path.Combine(VolatileRoot, "PROVISIONING");

		public static string GetProductDir(string prodGroup)
		{
			return Path.Combine(ProductRoot, prodGroup);
		}

		public static void LoadConfigFile(string fname)
		{
			XmlDocument doc = new XmlDocument();
			doc.Load(fname);
			XmlElement e = (XmlElement)doc.SelectSingleNode("/Config/RootPath");
			if (e != null)
			{
				RootPath = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/VolatileRoot");
			if (e != null)
			{
				VolatileRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/AltVolatileRoot");
			if (e != null)
			{
				AltVolatileRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataRoot");
			if (e != null)
			{
				DataRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/MapsRoot");
			if (e != null)
			{
				MapsRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ConfigRoot");
			if (e != null)
			{
				ConfigRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogRoot");
			if (e != null)
			{
				LogRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ChangesetRoot");
			if (e != null)
			{
				ChangesetRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/VizRoot");
			if (e != null)
			{
				VizRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ManagedRoot");
			if (e != null)
			{
				ManagedRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DeleteStarBundleOnHookFailure");
			if (e != null)
			{
				DeleteStarBundleOnHookFailure = bool.Parse(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ProcessManagerUri");
			if (e != null)
			{
				ProcessMonitorUri = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/IBossProvisionerAddress");
			if (e != null)
			{
				IBossProvisionerAddress = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/TwcPlatform");
			if (e != null && Enum.TryParse<HeadendProvisionEnum>(e.InnerText, ignoreCase: true, out var type) && Enum.IsDefined(typeof(HeadendProvisionEnum), type))
			{
				Platform = (HeadendProvisionType = type);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/HeadendProvisionType");
			if (e != null && Enum.TryParse<HeadendProvisionEnum>(e.InnerText, ignoreCase: true, out var type2) && Enum.IsDefined(typeof(HeadendProvisionEnum), type2))
			{
				HeadendProvisionType = type2;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/PipelineRoot");
			if (e != null)
			{
				PipelineRoot = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ZabbixPath");
			if (e != null)
			{
				ZabbixPath = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogHandlers");
			if (e != null)
			{
				foreach (XmlNode node in e.ChildNodes)
				{
					using XmlNodeReader reader = new XmlNodeReader(node);
					LogHandler hndlr = GetSerializer(node.Name).Deserialize(reader) as LogHandler;
					if (hndlr is TWC.Util.Configuration.Logging.LogFileLogHandler)
					{
						TWC.Util.Configuration.Logging.LogFileLogHandler lflh = hndlr as TWC.Util.Configuration.Logging.LogFileLogHandler;
						lflh.BaseFolder = Path.Combine(RootPath, lflh.BaseFolder);
					}
					Log.AddHandler(hndlr.Make());
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogLevel");
			if (e != null)
			{
				Log.SetLogLevel(Log.EnumParse<Log.EntryType>(e.InnerText));
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogErrorProcessingMode");
			if (e != null)
			{
				Log.SetErrorProcessingMode(Log.EnumParse<Log.ErrorProcessingMode>(e.InnerText));
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/AsynchronousLogging");
			if (e != null && e.InnerText.Equals("true", StringComparison.CurrentCultureIgnoreCase))
			{
				e = (XmlElement)doc.SelectSingleNode("/Config/AsynchronousLoggingPriority");
				if (e == null || !Enum.TryParse<ThreadPriority>(e.InnerText, out var tp))
				{
					tp = ThreadPriority.BelowNormal;
				}
				e = (XmlElement)doc.SelectSingleNode("/Config/AsynchronousQueueFullProcessingOption");
				if (e == null || !Enum.TryParse<AsynchronousLogWriter.QueueFullProcessingOption>(e.InnerText, out var qfpo))
				{
					qfpo = AsynchronousLogWriter.QueueFullProcessingOption.Drop;
				}
				e = (XmlElement)doc.SelectSingleNode("/Config/AsynchronousQueueDepthLimit");
				if (e == null || !int.TryParse(e.InnerText, out var qdl))
				{
					qdl = 10000;
				}
				ThreadPriority priority = tp;
				int queueDepthLimit = qdl;
				AsynchronousLogWriter.QueueFullProcessingOption queueFullProcessingOption = qfpo;
				Log.EnableAsynchWrites(priority, queueDepthLimit, queueFullProcessingOption);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogIncludeTimeStampEntry");
			if (e != null)
			{
				Log.SetTimeStampEntry(e.InnerText.Equals("true", StringComparison.CurrentCultureIgnoreCase));
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogIncludeProcessEntry");
			if (e != null)
			{
				Log.SetProcessEntry(e.InnerText.Equals("true", StringComparison.CurrentCultureIgnoreCase));
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/LogIncludeThreadEntry");
			if (e != null)
			{
				Log.SetThreadEntry(e.InnerText.Equals("true", StringComparison.CurrentCultureIgnoreCase));
			}
			XmlNodeList l = doc.SelectNodes("/Config/MsgIngester/Multicast");
			if (l != null)
			{
				multicastConfigs = new List<Multicast>();
				foreach (XmlNode node2 in l)
				{
					bool priority2 = false;
					XmlAttribute priNode = node2.Attributes["priority"];
					if (priNode != null && !string.IsNullOrEmpty(priNode.InnerText))
					{
						priority2 = Convert.ToBoolean(priNode.InnerText);
					}
					bool altVolatileRoot = false;
					XmlAttribute altVolatileNode = node2.Attributes["altVolatileRoot"];
					if (altVolatileNode != null && !string.IsNullOrEmpty(altVolatileNode.InnerText))
					{
						altVolatileRoot = Convert.ToBoolean(altVolatileNode.InnerText);
					}
					XmlAttribute ifAddressNode = node2.Attributes["ifAddress"];
					string ifAddress = null;
					if (ifAddressNode != null && !string.IsNullOrEmpty(ifAddressNode.InnerText))
					{
						ifAddress = Convert.ToString(ifAddressNode.InnerText);
					}
					XmlAttribute srcAddressNode = node2.Attributes["srcAddress"];
					string srcAddress = null;
					if (srcAddressNode != null && !string.IsNullOrEmpty(srcAddressNode.InnerText))
					{
						srcAddress = Convert.ToString(srcAddressNode.InnerText);
					}
					Multicast multicast = new Multicast();
					multicast.Name = node2.Attributes["name"].InnerText;
					multicast.Address = node2.Attributes["address"].InnerText;
					multicast.IfAddress = ifAddress;
					multicast.SrcAddress = srcAddress;
					multicast.Port = node2.Attributes["port"].InnerText;
					multicast.Priority = priority2;
					multicast.AltVolatileRoot = altVolatileRoot;
					Multicast multicast2 = multicast;
					multicastConfigs.Add(multicast2);
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/RemoteManagement/DosProtection");
			if (e != null)
			{
				webRequestDosProtect = e.GetAttribute("enabled") == "true";
				string requestLimit = e.GetAttribute("requestLimit");
				if (!string.IsNullOrEmpty(requestLimit))
				{
					webRequestDosRequestLimit = Convert.ToInt32(requestLimit);
				}
				string delay = e.GetAttribute("delay");
				if (!string.IsNullOrEmpty(delay))
				{
					webRequestDosDelay = Convert.ToInt32(delay);
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/TimeDriftThreshhold");
			if (e != null)
			{
				timeDriftThreshhold = Convert.ToInt32(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/BulletinCrawlLayer");
			if (e != null)
			{
				bulletinCrawlLayer = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/TextToSpeechVoice");
			if (e != null)
			{
				textToSpeechVoice = e.InnerText;
				string attribute = e.GetAttribute("rate");
				if (!string.IsNullOrWhiteSpace(attribute) && int.TryParse(attribute, out var value))
				{
					textToSpeechRate = value;
				}
				attribute = e.GetAttribute("volume");
				if (!string.IsNullOrWhiteSpace(attribute) && int.TryParse(attribute, out var value2))
				{
					textToSpeechVolume = value2;
				}
				attribute = e.GetAttribute("beep");
				if (!string.IsNullOrWhiteSpace(attribute))
				{
					textToSpeechBeep = attribute.Trim();
				}
				attribute = e.GetAttribute("id");
				if (!string.IsNullOrWhiteSpace(attribute) && int.TryParse(attribute, out var value3))
				{
					textToSpeechVoiceId = value3;
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/RenderController/Settings");
			if (e != null)
			{
				string preRoll = e.GetAttribute("preRoll");
				if (!string.IsNullOrEmpty(preRoll))
				{
					sceneLoadPreRoll = Convert.ToInt32(preRoll);
				}
				string closeDelay = e.GetAttribute("closeDelay");
				if (!string.IsNullOrEmpty(closeDelay))
				{
					sceneCloseDelay = Convert.ToInt32(closeDelay);
				}
				string cleanupDelay = e.GetAttribute("cleanupDelay");
				if (!string.IsNullOrEmpty(cleanupDelay))
				{
					playlistCleanupDelay = Convert.ToInt32(cleanupDelay);
				}
				string reconnectDelay = e.GetAttribute("reconnectDelay");
				if (!string.IsNullOrEmpty(reconnectDelay))
				{
					renderEngineReconnectDelay = Convert.ToInt32(reconnectDelay);
				}
				string reconnectMaxRetries = e.GetAttribute("reconnectMaxRetries");
				if (!string.IsNullOrEmpty(reconnectMaxRetries))
				{
					renderEngineMaxRetryCount = Convert.ToInt32(reconnectMaxRetries);
				}
				string tsiiBoardInstalled = e.GetAttribute("tsiiBoardInstalled");
				if (!string.IsNullOrEmpty(tsiiBoardInstalled))
				{
					renderTsiiTimers = Convert.ToBoolean(tsiiBoardInstalled);
					UseTsiiBoard = renderTsiiTimers;
				}
				string vizCrashHandler = e.GetAttribute("bypassVizCrashHandler");
				if (!string.IsNullOrEmpty(vizCrashHandler))
				{
					bypassVizCrashHandler = Convert.ToBoolean(vizCrashHandler);
				}
				foreach (XmlElement elem in e.SelectNodes("Layer"))
				{
					string allowUpdate = elem.GetAttribute("updateAllowed");
					if (!string.IsNullOrEmpty(allowUpdate) && Convert.ToBoolean(allowUpdate))
					{
						layerUpdateList.Add(elem.InnerText);
					}
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/RenderController/Timeouts");
			if (e != null)
			{
				string sLoadTimeout = e.GetAttribute("sceneLoadTimeout");
				if (!string.IsNullOrEmpty(sLoadTimeout))
				{
					sceneLoadTimeout = Convert.ToInt32(sLoadTimeout);
				}
				string pLoadTimeout = e.GetAttribute("playlistLoadTimeout");
				if (!string.IsNullOrEmpty(pLoadTimeout))
				{
					playlistLoadTimeout = Convert.ToInt32(pLoadTimeout);
				}
				string responseTimeout = e.GetAttribute("responseTimeout");
				if (!string.IsNullOrEmpty(responseTimeout))
				{
					renderEngineResponseTimeout = Convert.ToInt32(responseTimeout);
				}
				string sAsyncOperationTimeout = e.GetAttribute("sceneAsyncOperationTimeout");
				if (!string.IsNullOrEmpty(sAsyncOperationTimeout))
				{
					sceneAsyncOperationTimeout = Convert.ToInt32(sAsyncOperationTimeout);
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/RenderController/Logging");
			if (e != null)
			{
				string verboseLog = e.GetAttribute("verboseLogEnabled");
				if (!string.IsNullOrEmpty(verboseLog))
				{
					verboseLogEnabled = Convert.ToBoolean(verboseLog);
				}
				string fileLog = e.GetAttribute("fileLogEnabled");
				if (!string.IsNullOrEmpty(fileLog))
				{
					fileLogEnabled = Convert.ToBoolean(fileLog);
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/RenderController/Performance");
			if (e != null)
			{
				string perfMonitor = e.GetAttribute("performanceMonitorEnabled");
				if (!string.IsNullOrEmpty(perfMonitor))
				{
					performanceMonitorEnabled = Convert.ToBoolean(perfMonitor);
				}
				perfMonitor = e.GetAttribute("performanceLoggingEnabled");
				if (!string.IsNullOrEmpty(perfMonitor))
				{
					performanceLoggingEnabled = Convert.ToBoolean(perfMonitor);
				}
				string timeCode = e.GetAttribute("timeCodeDisplayEnabled");
				if (!string.IsNullOrEmpty(timeCode))
				{
					timeCodeDisplayEnabled = Convert.ToBoolean(timeCode);
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/RenderController/RenderOptions");
			if (e != null)
			{
				string renderPreview = e.GetAttribute("renderPreview");
				if (!string.IsNullOrEmpty(renderPreview))
				{
					renderPreviewEnabled = Convert.ToBoolean(renderPreview);
				}
				string videoDongle = e.GetAttribute("videoDongle");
				if (!string.IsNullOrEmpty(videoDongle))
				{
					videoDongleEnabled = Convert.ToBoolean(videoDongle);
				}
				string sRenderPreviewWidth = e.GetAttribute("renderPreviewWidth");
				if (!string.IsNullOrEmpty(sRenderPreviewWidth))
				{
					renderPreviewWidth = int.Parse(sRenderPreviewWidth);
				}
				string sRenderPreviewHeight = e.GetAttribute("renderPreviewHeight");
				if (!string.IsNullOrEmpty(sRenderPreviewHeight))
				{
					renderPreviewHeight = int.Parse(sRenderPreviewHeight);
				}
				string isSD = e.GetAttribute("sdEnabled");
				if (!string.IsNullOrEmpty(isSD))
				{
					sdEnabled = Convert.ToBoolean(isSD);
				}
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ImageProcessing/EnableSmoothing");
			if (e != null)
			{
				EnableSmoothing = Convert.ToBoolean(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ImageProcessing/UseGDI");
			if (e != null)
			{
				UseGDI = Convert.ToBoolean(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ImageProcessing/SaveBorders");
			if (e != null)
			{
				SaveBorders = Convert.ToBoolean(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/ImageProcessing/MaxImageCuts");
			if (e != null)
			{
				MaxImageCuts = Convert.ToInt32(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/AbortPumpBlockSecs");
			if (e != null)
			{
				abortPumpBlockSecs = Convert.ToInt32(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/DefaultMovieEnabled");
			if (e != null)
			{
				defaultMovieEnabled = Convert.ToBoolean(e.InnerText);
			}
			defaultMoviesNode = doc.SelectSingleNode("/Config/DataPump/DefaultMovies");
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/DefaultFilePlayerFormat");
			if (e != null)
			{
				defaultFileFormat = (FilePlayerFmt)Convert.ToInt32(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/DefaultFilePlayerEncoding");
			if (e != null)
			{
				defaultFileEncoding = (FilePlayerEnc)Convert.ToInt32(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/DefaultProgram");
			if (e != null)
			{
				defaultProgram = Convert.ToInt32(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/DefaultVideoPid");
			if (e != null)
			{
				defaultVideoPid = Convert.ToInt64(e.InnerText);
			}
			e = (XmlElement)doc.SelectSingleNode("/Config/DataPump/DefaultAudioPid");
			if (e != null)
			{
				defaultAudioPid = Convert.ToInt64(e.InnerText);
			}
			string dataType = "";
			XmlNodeList msgFeederDataTypeNodes = doc.SelectNodes("/Config/MsgFeeder/DataType");
			MsgFeederNode = doc.SelectSingleNode("/Config/MsgFeeder");
			if (msgFeederDataTypeNodes != null)
			{
				foreach (XmlNode node3 in msgFeederDataTypeNodes)
				{
					if (node3 != null)
					{
						dataType = node3.InnerText;
						if (!string.IsNullOrEmpty(dataType))
						{
							MsgFeederDataTypes.Add(dataType);
						}
					}
				}
			}
			XmlNodeList watchPointsNodes = doc.SelectNodes("/Config/WatchPoints/WatchPoint");
			if (watchPointsNodes != null)
			{
				foreach (XmlNode node4 in watchPointsNodes)
				{
					string name = node4.Attributes["name"].Value;
					int threshold = int.Parse(node4.Attributes["threshold"].Value);
					PerformanceCounterWatchPointList.Add(new PerformanceCounterWatchPoint
					{
						CounterName = name,
						Threshold = threshold
					});
				}
			}
			remoteRenderNode = doc.SelectSingleNode("/Config/RemoteRender");
			MsgDecryptEncryptBase.TempFolder = VolatileRoot;
		}

		private static Type[] GetLogHandlerTypes()
		{
			return new Type[8]
			{
				typeof(LogHandler),
				typeof(TWC.Util.Configuration.Logging.ConsoleLogHandler),
				typeof(TWC.Util.Configuration.Logging.DebugLogHandler),
				typeof(TWC.Util.Configuration.Logging.LogFileLogHandler),
				typeof(ErrorFloodHandler),
				typeof(TWC.Util.Configuration.Logging.UdpSendLogHandler),
				typeof(TWC.Util.Configuration.Logging.SMTPLogHandler),
				typeof(TWC.Util.Configuration.Logging.FilteredLogHandler)
			};
		}

		private static XmlSerializer GetSerializer(string name)
		{
			return name switch
			{
				"ConsoleLogHandler" => new XmlSerializer(typeof(TWC.Util.Configuration.Logging.ConsoleLogHandler)), 
				"FilteredLogHandler" => new XmlSerializer(typeof(TWC.Util.Configuration.Logging.FilteredLogHandler)), 
				"SMTPLogHandler" => new XmlSerializer(typeof(TWC.Util.Configuration.Logging.SMTPLogHandler)), 
				"LogFileLogHandler" => new XmlSerializer(typeof(TWC.Util.Configuration.Logging.LogFileLogHandler)), 
				"DebugLogHandler" => new XmlSerializer(typeof(TWC.Util.Configuration.Logging.DebugLogHandler)), 
				"UdpSendLogHandler" => new XmlSerializer(typeof(TWC.Util.Configuration.Logging.UdpSendLogHandler)), 
				_ => throw new NotSupportedException($"Serializer for {name} not found"), 
			};
		}

		public static string ResolveConfigPath(string dynamicPath)
		{
			return macroSubstitutionRegex.Replace(dynamicPath, delegate(Match m)
			{
				string value = m.Groups[1].Value;
				PropertyInfo property = typeof(Config).GetProperty(value);
				if (!(property != null) || !property.CanRead)
				{
					throw new Exception($"Path substitution failed. Property not defined. var: '{value}'");
				}
				object value2 = property.GetValue(null, null);
				string text = value2 as string;
				if (string.IsNullOrEmpty(text))
				{
					throw new Exception($"Path substitution failed. Property not defined. var: '{value}'");
				}
				return text;
			});
		}

		private static void FormatLogPath(XmlElement e, string logPath, string aName)
		{
			string path = RootPath;
			XmlElement xEl = (XmlElement)e.SelectSingleNode(logPath);
			string logName = xEl.GetAttribute("value");
			if (!Path.IsPathRooted(logName))
			{
				logName = Path.Combine(path, logName);
			}
			logName = string.Format(logName, aName);
			xEl.SetAttribute("value", logName);
		}

		public static bool MachineIsProvisioned()
		{
			try
			{
				if (string.IsNullOrWhiteSpace(IBossProvisionerAddress))
				{
					Log.Warning("No IBOSS provisioner address is defined in I2AppConfig.xml");
				}
				else
				{
					Log.Debug("IBOSS provisioner address:" + IBossProvisionerAddress);
				}
				string xmlFilename = Path.Combine(ManagedConfigRoot, "MachineConfig.xml");
				XmlDocument doc = new XmlDocument();
				doc.Load(xmlFilename);
				XmlNode headendIdNode = doc.SelectSingleNode("MachineConfig/HeadendId");
				if (headendIdNode == null)
				{
					throw new Exception("HeadendId node is missing in " + xmlFilename);
				}
				if (string.IsNullOrWhiteSpace(headendIdNode.InnerText))
				{
					throw new Exception("HeadendId node is blank in " + xmlFilename);
				}
				Log.Debug("HeadendId:" + headendIdNode.InnerText);
				xmlFilename = Path.Combine(ManagedConfigRoot, "MachineProductCfg.xml");
				doc = new XmlDocument();
				doc.Load(xmlFilename);
				XmlNodeList configNodes = doc.SelectNodes("Config/ConfigDef/ConfigItems/ConfigItem");
				int configValuesFound = 0;
				foreach (XmlNode configNode in configNodes)
				{
					if (configNode is XmlElement e)
					{
						string value = e.GetAttribute("value");
						if (!string.IsNullOrWhiteSpace(value))
						{
							configValuesFound++;
						}
					}
				}
				if (configNodes.Count == 0)
				{
					throw new Exception("There are no values configured in " + xmlFilename);
				}
				Log.Debug("Configured values:" + configValuesFound);
				xmlFilename = Path.Combine(ManagedConfigRoot, "StarFlags.xml");
				doc = new XmlDocument();
				doc.Load(xmlFilename);
				XmlNodeList flagNodes = doc.SelectNodes("StarFlags/Flag");
				bool universeFound = false;
				foreach (XmlNode flagNode in flagNodes)
				{
					if (!string.IsNullOrWhiteSpace(flagNode.InnerText) && flagNode.InnerText.ToLower().Contains("universe"))
					{
						universeFound = true;
						Log.Debug("Universe:" + flagNode.InnerText);
					}
				}
				if (!universeFound)
				{
					Log.Warning("No universe is specified in " + xmlFilename);
				}
				return true;
			}
			catch (Exception ex)
			{
				Log.Error(ex.Message);
				return false;
			}
		}
		[Flags]
		public enum HeadendProvisionEnum
		{
			None = 0,
			I2HD = 1,
			I2JR = 2,
			I2XD = 4,
			I2STV = 8
		}

		public sealed class Application
		{

			public Application(string name)
				: this(name, null, 0)
			{
			}

			public Application(string name, string remotingName, int remotingPort)
			{
				Name = name;
				RemotingName = remotingName;
				RemotingPort = remotingPort;
			}
			public string Name;

			public string RemotingName;

			public int RemotingPort;

			public string RemotingUri => $"net.tcp://localhost:{RemotingPort}/{RemotingName}/";

			public string RemotingUriHTTP => $"http://localhost:{RemotingPort}/{RemotingName}/";
		}

		public static string ZabbixPath { get; set; }

		public static Application I2Service => apps[0];

		public static Application RenderController => apps[1];

		public static Application Executioner => apps[2];

		public static Application RemoteManagement => apps[3];

		public static Application MsgProcessor => apps[4];

		public static Application MsgIngester => apps[5];

		public static Application DataPump => apps[6];

		public static Application MsgFeeder => apps[7];

		public static IEnumerable<Application> Applications => apps;

		public static int TimeDriftThreshhold => timeDriftThreshhold;

		public static bool OcmOn8Enabled => ocmOn8Enabled;

		public static int OcmOn8CityCode => ocmOn8CityCode;

		public static Multicast Ocm8Multicast => ocm8Multicast;

		public static string OcmOn8DataPid => ocmOn8DataPid;

		public static void LoadOcmOn8ConfigFile()
		{
			LoadMachineProdutConfigFile();
			string value = null;
			value = GetMachineProductConfigValueByKey("OcmOn8CityCode");
			if (value != null)
			{
				int.TryParse(value, out ocmOn8CityCode);
			}
			value = GetMachineProductConfigValueByKey("OcmOn8DataPid");
			if (value != null)
			{
				ocmOn8DataPid = value;
			}
			value = GetMachineProductConfigValueByKey("OcmOn8Enabled");
			if (value != null)
			{
				ocmOn8Enabled = value == "true";
			}
			string mcIp = GetMachineProductConfigValueByKey("OcmOn8MsgIngesterMulticastIpAddress");
			if (mcIp == null)
			{
				ocmOn8Enabled = false;
			}
			string mcPort = GetMachineProductConfigValueByKey("OcmOn8MsgIngesterMulticastPort");
			if (mcPort == null)
			{
				mcPort = "7789";
			}
			if (OcmOn8Enabled)
			{
				Multicast multicast = new Multicast();
				multicast.Name = "LocalOCM";
				multicast.Address = mcIp;
				multicast.IfAddress = "127.0.0.1";
				multicast.SrcAddress = null;
				multicast.Port = mcPort;
				multicast.Priority = false;
				multicast.AltVolatileRoot = true;
				Multicast multicast2 = multicast;
				multicastConfigs.Add(multicast2);
				ocm8Multicast = multicast2;
			}
		}

		public static string GetMachineProductConfigValueByKey(string key)
		{
			string value = null;
			Dictionary<string, string> dict = machineProdutConfigDictionary;
			if (dict.ContainsKey(key))
			{
				string wk = dict[key];
				if (!string.IsNullOrEmpty(wk))
				{
					value = wk;
				}
			}
			return value;
		}

		public static void LoadMachineProdutConfigFile(string fname = null)
		{
			if (machineProductConfigLoaded)
			{
				return;
			}
			if (fname == null)
			{
				fname = ManagedConfigRoot + "\\MachineProductCfg.xml";
			}
			XmlDocument doc = new XmlDocument();
			try
			{
				doc.Load(fname);
			}
			catch (FileNotFoundException)
			{
				return;
			}
			catch (DirectoryNotFoundException)
			{
				return;
			}
			string key = null;
			string value = null;
			Dictionary<string, string> dict = machineProdutConfigDictionary;
			foreach (XmlElement e in doc.SelectNodes("Config/ConfigDef/ConfigItems/ConfigItem"))
			{
				if (e.Name == "ConfigItem")
				{
					key = e.Attributes.GetNamedItem("key").Value;
					value = e.Attributes.GetNamedItem("value").Value;
					dict[key] = value;
				}
			}
			machineProductConfigLoaded = true;
		}

		public static string Ts2InAddress => ts2InAddress;

		public static string Ts2InPort => ts2InPort;

		public static string Ts2InSrcAddress => ts2InSrcAddress;

		public static bool Ts2Enabled => ts2Enabled;

		public static void LoadSwDecoderConfigFile(string fname)
		{
			XmlDocument doc = new XmlDocument();
			try
			{
				doc.Load(fname);
			}
			catch (FileNotFoundException)
			{
				return;
			}
			catch (DirectoryNotFoundException)
			{
				return;
			}
			XmlElement e = (XmlElement)doc.SelectSingleNode("/SwDecoderConfig/StarData2/Ts2InAddress");
			if (e != null)
			{
				ts2InAddress = e.InnerText;
				ts2Enabled = true;
			}
			e = (XmlElement)doc.SelectSingleNode("/SwDecoderConfig/StarData2/Ts2InPort");
			if (e != null)
			{
				ts2InPort = e.InnerText;
			}
			e = (XmlElement)doc.SelectSingleNode("/SwDecoderConfig/StarData2/Ts2InSrcAddress");
			if (e != null)
			{
				ts2InSrcAddress = e.InnerText;
			}
		}
	}
}
