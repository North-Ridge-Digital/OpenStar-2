using System.Collections.Generic;
using System.IO;
using System.Xml;
using System;
using TWC.I2.Common;
using TWC.I2.Rulesets;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.SE.Util.BackChannelEvents;
using TWC.SE.Util;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.PlaylistManagement
{
	public class PlaylistBuilder
	{

		public PlaylistBuilder(DataAccessLayer dal, JobContext context, PlaylistParameters playlistParameters)
			: this(dal, playlistParameters)
		{
			this.context = context;
		}

		public PlaylistBuilder(DataAccessLayer dal, PlaylistParameters playlistParameters)
		{
			xsds = new string[2]
			{
				Path.Combine(Config.XmlSchemaRoot, "FlavorFile.xsd"),
				Path.Combine(Config.XmlSchemaRoot, "Ruleset.xsd")
			};
			this.dal = dal;
			this.playlistParameters = playlistParameters;
		}

		private const string COPY_SPLIT_THEME = "PlaylistBuilder.CopySplit";

		private const int MaximumAttemptsForReloadAndRepeatPlaylists = 1;

		private readonly string[] xsds;

		private DataAccessLayer dal;

		private PlaylistParameters playlistParameters;

		private static GeoImageTable<ImageSequenceDef> imageSeqs = new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd");

		private static GeoImageTable<CMRDef> cmrs = new GeoImageTable<CMRDef>("CMRDefs.xml", "CMRDefs.xsd");

		private JobContext context;

		private bool copySplitWasGenerated;

		private XmlDocument cleanupPlaylist;

		public bool CopySplitWasGenerated => copySplitWasGenerated;

		public XmlDocument CleanupPlaylist => cleanupPlaylist;

		public XmlDocument GeneratePlaylist()
		{
			imageSeqs.SetDirty();
			cmrs.SetDirty();
			return GeneratePlaylist(new DynamicPlaylistEngine(imageSeqs, cmrs));
		}

		public XmlDocument GeneratePlaylist(IDynamicPlaylistEngine ple)
		{
			copySplitWasGenerated = false;
			XmlDocument identity = dal.Get("identity", "identity");
			if (bool.TryParse(XmlUtil.GetNodeValue(identity.SelectSingleNode("identity/disableLocalization")), out var disableLocalization) && disableLocalization)
			{
				Log.Warning("Localization is disabled. Playlist will not be generated");
				return null;
			}
			EventLogger.LogEvent(new PlaylistGenBeginEvent(playlistParameters.PresentationId, playlistParameters.FlavorList));
			XmlDocument playlistDoc = null;
			XmlDocument plEventDoc = null;
			bool success = false;
			int attemptsMade = 0;
			while (!success)
			{
				playlistDoc = (plEventDoc = null);
				try
				{
					List<string> themeFiles = GetThemeFiles(playlistParameters.FlavorList);
					List<PlaylistInfo> playlists = GetPlaylistList(themeFiles, ple);
					playlistDoc = CreatePlaylistDoc(playlists);
					plEventDoc = CreatePlaylistEventDoc(playlistDoc);
					attemptsMade++;
					copySplitWasGenerated = themeFiles.Contains("PlaylistBuilder.CopySplit");
					if (copySplitWasGenerated)
					{
						success = true;
						continue;
					}
					if (playlists.Count > 0)
					{
						success = playlists.TrueForAll((PlaylistInfo p) => !p.IsEmpty);
					}
					bool canTryAgain = playlistParameters.ReloadAndRepeat && attemptsMade < 1;
					if (success || !canTryAgain)
					{
						break;
					}
					playlistParameters.Iteration++;
					continue;
				}
				finally
				{
					EventLogger.LogEvent(new PlaylistGenEndEvent(playlistParameters.PresentationId, playlistParameters.FlavorList, plEventDoc, success));
				}
			}
			if (!success)
			{
				Log.Warning("PlaylistBuilder - Playlist could not be generated. Either no products are enabled after ruleset evaluation or a problem occurred while attempting to build the playlist for the requested duration.");
				if (playlistParameters.ReloadAndRepeat)
				{
					CreateCancelPreviousIterationsDoc();
				}
				return null;
			}
			return playlistDoc;
		}
		private class ProductGroupInfo
		{
			private List<string> productGroups = new List<string>();

			private List<string> displayBuckets = new List<string>();

			private List<string> displayIcons = new List<string>();

			private string id;

			private bool repeat;

			private bool reloadAndRepeat;

			private string transition;

			private string scrollWindow;

			public List<string> ProductGroups
			{
				get
				{
					return productGroups;
				}
				set
				{
					productGroups = value;
				}
			}

			public List<string> DisplayBuckets
			{
				get
				{
					return displayBuckets;
				}
				set
				{
					displayBuckets = value;
				}
			}

			public List<string> DisplayIcons
			{
				get
				{
					return displayIcons;
				}
				set
				{
					displayIcons = value;
				}
			}

			public string Id
			{
				get
				{
					return id;
				}
				set
				{
					id = value;
				}
			}

			public bool Repeat
			{
				get
				{
					return repeat;
				}
				set
				{
					repeat = value;
				}
			}

			public bool ReloadAndRepeat
			{
				get
				{
					return reloadAndRepeat;
				}
				set
				{
					reloadAndRepeat = value;
				}
			}

			public string Transition
			{
				get
				{
					return transition;
				}
				set
				{
					transition = value;
				}
			}

			public string ScrollWindow
			{
				get
				{
					return scrollWindow;
				}
				set
				{
					scrollWindow = value;
				}
			}

			public override string ToString()
			{
				return "ProductGroupInfo(Id:" + id.ToString() + ", repeat:" + repeat + ", reloadAndRepeat:" + reloadAndRepeat + ", transition:" + ((transition == null) ? "null" : transition.ToString()) + ", scrollWindow:" + ((scrollWindow == null) ? "null" : scrollWindow.ToString());
			}
		}

		private XmlDocument CreatePlaylistDoc(List<PlaylistInfo> playlists)
		{
			if (playlists.Count == 0)
			{
				return null;
			}
			bool reloadAndRepeat = false;
			playlists.ForEach(delegate(PlaylistInfo p)
			{
				if (p.ReloadAndRepeat)
				{
					reloadAndRepeat = true;
				}
			});
			int duration = playlistParameters.ActualDuration;
			if (reloadAndRepeat)
			{
				playlists.ForEach(delegate(PlaylistInfo p)
				{
					if (p.ActualDuration < duration)
					{
						duration = p.ActualDuration;
					}
				});
			}
			XmlDocument d = new XmlDocument();
			XmlElement loadPlaylistNode = d.CreateElement("LoadPlaylist");
			loadPlaylistNode.SetAttribute("id", playlistParameters.PresentationId);
			loadPlaylistNode.SetAttribute("totalDuration", duration.ToString());
			playlistParameters.AddXmlElement(loadPlaylistNode);
			d.AppendChild(loadPlaylistNode);
			foreach (PlaylistInfo playlist in playlists)
			{
				XmlNode node = d.ImportNode(playlist.Xml.DocumentElement, deep: true);
				loadPlaylistNode.AppendChild(node);
			}
			return d;
		}

		private XmlDocument CreatePlaylistEventDoc(XmlDocument playlistDoc)
		{
			XmlDocument d = new XmlDocument();
			XmlElement loadPlaylistNode = d.CreateElement("playlist");
			d.AppendChild(loadPlaylistNode);
			if (playlistDoc != null)
			{
				foreach (XmlNode window in playlistDoc.SelectNodes("LoadPlaylist/Window"))
				{
					XmlElement w = d.CreateElement("window");
					w.SetAttribute("id", window.Attributes["id"].Value);
					foreach (XmlNode sceneRef in window.SelectNodes("SceneSequence/SceneRef"))
					{
						XmlElement scene = d.CreateElement("scene");
						scene.SetAttribute("id", sceneRef.Attributes["sceneId"].Value);
						string pathXPath = string.Format("Scenes/Scene[@id='{0}']/@path", sceneRef.Attributes["sceneId"].Value);
						scene.SetAttribute("path", window.SelectSingleNode(pathXPath).InnerText);
						scene.SetAttribute("duration", sceneRef.Attributes["duration"].Value);
						w.AppendChild(scene);
					}
					loadPlaylistNode.AppendChild(w);
				}
			}
			return d;
		}

		private void CreateCancelPreviousIterationsDoc()
		{
			int underscore = playlistParameters.PresentationId.LastIndexOf('_');
			if (underscore >= 0)
			{
				cleanupPlaylist = new XmlDocument();
				XmlElement cancelElement = XmlUtil.CreateElement(cleanupPlaylist, "CancelPlaylist");
				cancelElement.SetAttribute("id", playlistParameters.PresentationId.Substring(0, underscore));
			}
		}

		private List<PlaylistInfo> GetPlaylistList(List<string> themeFiles, IDynamicPlaylistEngine ple)
		{
			List<PlaylistInfo> pls = new List<PlaylistInfo>();
			Dictionary<string, DataRef> mapDict = new Dictionary<string, DataRef>();
			int themeIdx = 0;
			foreach (string themeFile in themeFiles)
			{
				themeIdx++;
				if (string.IsNullOrEmpty(themeFile) || themeFile == "PlaylistBuilder.CopySplit")
				{
					continue;
				}
				List<ProductGroupInfo> prodInfo = GetProductGroupInfoList(themeFile);
				foreach (ProductGroupInfo info in prodInfo)
				{
					bool success = false;
					try
					{
						EventLogger.LogEvent(new PlaylistWindowGenBeginEvent(info.Id, themeFile));
						playlistParameters.ReloadAndRepeat = info.ReloadAndRepeat;
						PlaylistInfo playlist = ple.BuildPlaylist(playlistParameters, info.ProductGroups, info.DisplayBuckets, info.DisplayIcons, info.Repeat, dal, mapDict);
						if (playlist == null)
						{
							pls.Clear();
							break;
						}
						XmlElement win = (XmlElement)playlist.Xml.SelectSingleNode("Window");
						win.SetAttribute("id", info.Id);
						win.SetAttribute("transition", info.Transition);
						if (!string.IsNullOrEmpty(info.ScrollWindow))
						{
							win.SetAttribute("scrollWindow", info.ScrollWindow);
						}
						pls.Add(playlist);
						success = true;
					}
					catch (Exception ex)
					{
						if (themeIdx == 1 || ex.Message != "DynamicPlaylistEngine unable to build playlist at requested duration")
						{
							throw new Exception($"Failed to build playlist for theme: '{themeFile}' window: '{info.Id}'.", ex);
						}
					}
					finally
					{
						EventLogger.LogEvent(new PlaylistWindowGenEndEvent(info.Id, themeFile, success));
					}
				}
			}
			if (pls.Count > 1 && pls[0].ReloadAndRepeat)
			{
				PlaylistInfo longestCandidatePlaylist = null;
				foreach (PlaylistInfo playlistinfo in pls)
				{
					if (!playlistinfo.HasSingleFixedProduct && (longestCandidatePlaylist == null || playlistinfo.ActualDuration > longestCandidatePlaylist.ActualDuration))
					{
						longestCandidatePlaylist = playlistinfo;
					}
				}
				if (longestCandidatePlaylist != null)
				{
					foreach (PlaylistInfo playlistinfo2 in pls)
					{
						if (playlistinfo2.ActualDuration > longestCandidatePlaylist.ActualDuration)
						{
							TruncatePlaylist(playlistinfo2, longestCandidatePlaylist.ActualDuration);
						}
					}
				}
			}
			if (mapDict.Count > 0)
			{
				ImageCutter.CutImages(mapDict);
			}
			else
			{
				Log.Debug("GetPlaylistList() No images to verify/cut.");
			}
			return pls;
		}

		private void TruncatePlaylist(PlaylistInfo info, long newDuration)
		{
			long modifiedDuration = 0L;
			foreach (object node in info.Xml.SelectNodes("Window/SceneSequence/SceneRef"))
			{
				if (node is XmlElement element && long.TryParse(element.GetAttribute("duration"), out var d))
				{
					if (d + modifiedDuration > newDuration)
					{
						d = newDuration - modifiedDuration;
						element.SetAttribute("duration", d.ToString());
					}
					modifiedDuration += d;
				}
			}
		}

		private List<ProductGroupInfo> GetProductGroupInfoList(string themePath)
		{
			List<ProductGroupInfo> prodGroupInfoList = new List<ProductGroupInfo>();
			XmlDocument themeDoc = LoadThemeFiles(themePath);
			foreach (XmlElement e in themeDoc.SelectNodes("/Theme/Window"))
			{
				ProductGroupInfo prodGroupInfo = new ProductGroupInfo();
				XmlNodeList prodGroups = e.SelectNodes("ProdGroup");
				prodGroupInfo.ProductGroups = ListifyNodeList(prodGroups);
				XmlNodeList displayBuckets = e.SelectNodes("DisplayBuckets/DisplayBucket");
				prodGroupInfo.DisplayBuckets = ListifyNodeList(displayBuckets);
				XmlNodeList displayIcons = e.SelectNodes("DisplayIcons/DisplayIcon");
				prodGroupInfo.DisplayIcons = ListifyNodeList(displayIcons);
				prodGroupInfo.Id = e.GetAttribute("id");
				string repeat = e.GetAttribute("repeat").ToLower();
				if (repeat == "true")
				{
					prodGroupInfo.Repeat = true;
				}
				else
				{
					prodGroupInfo.Repeat = false;
				}
				string reloadAndRepeat = e.GetAttribute("reloadandrepeat").ToLower();
				if (reloadAndRepeat == "true")
				{
					prodGroupInfo.ReloadAndRepeat = true;
				}
				else
				{
					prodGroupInfo.ReloadAndRepeat = false;
				}
				prodGroupInfo.Transition = e.GetAttribute("transition");
				prodGroupInfo.ScrollWindow = e.GetAttribute("scrollWindow");
				prodGroupInfoList.Add(prodGroupInfo);
			}
			return prodGroupInfoList;
		}

		private string BuildPath(string root, string baseName)
		{
			return Path.Combine(root, $"{baseName}.xml");
		}

		private List<string> GetThemeFiles(IEnumerable<string> flavors)
		{
			List<string> themes = new List<string>();
			foreach (string flavor in flavors)
			{
				themes.Add(GetThemeFile(dal, flavor));
			}
			return themes;
		}

		private string GetThemeFile(DataAccessLayer dal, string flavor)
		{
			bool success = false;
			string result = null;
			EventLogger.LogEvent(new ThemeLoadBeginEvent(flavor));
			try
			{
				result = DeriveTheme(dal, flavor);
				if (result != null)
				{
					success = true;
				}
				else if (!string.IsNullOrEmpty(flavor))
				{
					Log.Warning("couldn't derive theme for flavor '{0}'", flavor);
				}
			}
			finally
			{
				EventLogger.LogEvent(new ThemeLoadEndEvent(flavor, result, success));
			}
			return result;
		}

		private string DeriveTheme(DataAccessLayer dal, string flavor)
		{
			string flavorFile = "";
			if (!string.IsNullOrEmpty(flavor))
			{
				flavorFile = BuildPath(Config.FlavorsRoot, flavor);
			}
			string theme = "";
			Log.Debug("DeriveTheme: Checking for existence of flavorFile={0}", flavorFile);
			if (!string.IsNullOrEmpty(flavorFile) && File.Exists(flavorFile))
			{
				RuleResult ruleResult = ProcessFlavorFile(dal, flavorFile);
				if (ruleResult != null)
				{
					if (!string.IsNullOrEmpty(ruleResult.Movie))
					{
						string fileName = ruleResult.Movie;
						bool validFile = false;
						Log.Debug("DeriveTheme:Movie filename={0}", fileName);
						if (!Path.IsPathRooted(fileName))
						{
							fileName = DataPumpInterface.GetMovieFileName(ruleResult.Movie);
							Log.Debug("DeriveTheme: Path is not rooted, Full Movie filename={0}", fileName);
						}
						if (File.Exists(fileName) || File.Exists(fileName + ".temp"))
						{
							validFile = true;
							Log.Debug("DeriveTheme: File exists for filename={0}", fileName);
						}
						else if (Config.DefaultMovieEnabled)
						{
							Log.Debug("DeriveTheme: Config.DefaultMovieEnabled={0}", Config.DefaultMovieEnabled.ToString());
							double fps = 30.0;
							double durationSecs = (double)playlistParameters.Duration / fps + 0.05;
							string path = $"DefaultMovie[@duration='{Convert.ToInt32(durationSecs)}']";
							Log.Debug("DeriveTheme: Looking for default movie path={0}", path);
							XmlNode movie = Config.DefaultMovies.SelectSingleNode(path);
							if (movie != null)
							{
								fileName = movie.Attributes["name"].Value;
								Log.Debug("DeriveTheme: Looking for default movie filename={0}", fileName);
								Log.Warning("Movie {0} does not exist. Attempting to load default movie {1}.", ruleResult.Movie, fileName);
								if (File.Exists(fileName))
								{
									Log.Debug("DeriveTheme: Found default movie filename={0}", fileName);
									validFile = true;
								}
							}
							else
							{
								Log.Warning("Movie {0} does not exist. Cannot find default movie with path {1}.", ruleResult.Movie, path);
							}
						}
						LoadInfo loadInfo = new LoadInfo();
						loadInfo.PresentationId = playlistParameters.PresentationId;
						loadInfo.Duration = playlistParameters.Duration;
						loadInfo.Time = DateTime.UtcNow;
						loadInfo.Valid = validFile;
						LoadInfo loadInfo2 = loadInfo;
						loadInfo2.SaveLoadProperties(context);
						if (validFile)
						{
							Log.Debug("DeriveTheme: About to call DataPumpInterface.LoadCopySplit() for filename={0}, presentationId={1}", fileName, playlistParameters.PresentationId);
							DataPumpInterface dpi = new DataPumpInterface();
							dpi.LoadCopySplit(context, fileName, playlistParameters.PresentationId);
							theme = "PlaylistBuilder.CopySplit";
						}
						else
						{
							Log.Warning("Movie {0} not loaded.  Movie file does not exist.", fileName);
							string errorString = "Movie [" + fileName + "] does not exist.";
							AdAuditRecord.LogEvent(playlistParameters.PresentationId, success: false, errorString);
						}
					}
					else
					{
						theme = ruleResult.Theme;
					}
				}
				else
				{
					Log.Debug("DeriveTheme: Returned from ProcessFlavorFile with flavorFile={0}, ruleResult is null", flavorFile);
					AdAuditRecord.LogEvent(playlistParameters.PresentationId, success: false, "No decision found.");
				}
			}
			else
			{
				theme = flavor;
				AdAuditRecord.LogEvent(playlistParameters.PresentationId, success: false, "Neither a playlist nor a copy split was generated.");
			}
			Log.Info("PlaylistBuilder: Flavor={0}, Derived Theme={1}", flavor, theme);
			if (string.IsNullOrEmpty(theme))
			{
				Log.Debug("DeriveTheme: No theme, returning value of null");
				return null;
			}
			if (theme == "PlaylistBuilder.CopySplit")
			{
				Log.Debug("DeriveTheme: 'Copy Split', returning value of {0}", theme);
				return theme;
			}
			string themeFile = BuildPath(Config.ThemeRoot, theme);
			Log.Debug("DeriveTheme: Checking to see if theme file exists, returning value of {0}", File.Exists(themeFile) ? themeFile : "null");
			if (!File.Exists(themeFile))
			{
				return null;
			}
			return themeFile;
		}

		private RuleResult ProcessFlavorFile(DataAccessLayer dal, string flavor)
		{
			XmlDocument doc = SETools.LoadXmlDocument(flavor, xsds);
			XmlNode rulesetNode = doc.DocumentElement.SelectSingleNode("Ruleset");
			if (rulesetNode == null)
			{
				RuleResult ruleResult = new RuleResult();
				ruleResult.Theme = doc.DocumentElement.GetAttribute("theme");
				return ruleResult;
			}
			ProductConfig cfg = LoadConfig(dal, flavor);
			Dictionary<string, XmlDocument> data = LoadData(cfg, dal, rulesetNode);
			using IRuleset<RuleResult> rs = XmlParser.parseRulesetXmlDoc(doc, "Results", ParseRuleResult);
			return rs.Evaluate(data);
		}

		private ProductConfig LoadConfig(DataAccessLayer dal, string flavor)
		{
			IList<string> configFiles = new List<string>();
			configFiles.Add($"{flavor}_Cfg.xml");
			return ProductConfig.LoadConfig(configFiles, DataViewTimes.BuildDataViewTimes(), dal);
		}

		private Dictionary<string, XmlDocument> LoadData(ProductConfig cfg, DataAccessLayer dal, XmlNode rulesetNode)
		{
			Dictionary<string, XmlDocument> data = new Dictionary<string, XmlDocument>();
			XmlNodeList refs = rulesetNode.SelectNodes("DataRefs/Ref");
			if (refs == null)
			{
				return data;
			}
			List<DataRef> ruleDataRefs = new List<DataRef>();
			foreach (XmlNode r in refs)
			{
				ruleDataRefs.Add(DataRef.CreateFromNode(r));
			}
			foreach (DataRef d in ruleDataRefs)
			{
				cfg.LoadData(d, dal);
				data[d.Name] = d.Data;
			}
			return data;
		}

		private List<string> ListifyNodeList(XmlNodeList nodes)
		{
			List<string> results = new List<string>();
			foreach (XmlNode node in nodes)
			{
				results.Add(node.InnerText);
			}
			return results;
		}

		public RuleResult ParseRuleResult(XmlNode resultNode)
		{
			XmlNode theme = resultNode.SelectSingleNode("Theme | theme");
			XmlNode movie = resultNode.SelectSingleNode("Movie | movie");
			RuleResult ruleResult = new RuleResult();
			ruleResult.Theme = ((theme == null) ? string.Empty : theme.InnerText);
			ruleResult.Movie = ((movie == null) ? string.Empty : movie.InnerText);
			return ruleResult;
		}

		private XmlDocument LoadThemeFiles(string fname)
		{
			return SETools.LoadXmlDocument(fname, Path.Combine(Config.XmlSchemaRoot, "ThemeFile.xsd"));
		}
	}

	public class RuleResult
	{
		public string Theme;

		public string Movie;

		public override string ToString()
		{
			return "RuleResult(Theme:" + (Theme ?? "null") + ", Movie:" + (Movie ?? "null") + ")";
		}
	}
}
