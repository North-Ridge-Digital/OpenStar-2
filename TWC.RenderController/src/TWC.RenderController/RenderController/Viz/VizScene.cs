using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml;
using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.RenderController.Viz.DataRef;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizAudioTrack : ICloneable
	{

		public string DirectorId { get; set; }

		public VizAudioTrack(int track)
		{
			this.track = track;
		}

		public object Clone()
		{
			VizAudioTrack clone = (VizAudioTrack)MemberwiseClone();
			clone.director = (VizDirector)director.Clone();
			return clone;
		}
		private int track;

		private string clip;

		private string volume;

		private string balance;

		private VizDirector director;

		public string ClipChannel
		{
			get
			{
				return clip;
			}
			set
			{
				clip = value;
			}
		}

		public string VolumeChannel
		{
			get
			{
				return volume;
			}
			set
			{
				volume = value;
			}
		}

		public string BalanceChannel
		{
			get
			{
				return balance;
			}
			set
			{
				balance = value;
			}
		}

		public VizDirector Director
		{
			get
			{
				return director;
			}
			set
			{
				director = value;
			}
		}

		public int Track => track;
	}

	public class VizScene : Scene
	{

		public long ExtraDelayFrames { get; internal set; }

		public static bool operator ==(VizScene s1, VizScene s2)
		{
			if (object.ReferenceEquals(s1, s2))
			{
				return true;
			}
			if ((object)s1 == null || (object)s2 == null)
			{
				return false;
			}
			if (s1.ScenePath != s2.ScenePath)
			{
				return false;
			}
			if (s1.lastUpdateTime != s2.lastUpdateTime)
			{
				return false;
			}
			return true;
		}

		public static bool operator !=(VizScene s1, VizScene s2)
		{
			return !(s1 == s2);
		}

		public override int GetHashCode()
		{
			return base.GetHashCode();
		}

		public override bool Equals(object o)
		{
			return this == (VizScene)o;
		}

		public VizScene()
			: base(string.Empty, string.Empty)
		{
		}

		public override object Clone()
		{
			return new VizScene(this);
		}

		private void LoadScene(bool noEngine)
		{
			if (runTimeName == null)
			{
				string vizSceneRoot = GetVizSceneRoot();
				fullScenePath = Path.Combine(vizSceneRoot, base.ScenePath + ".peak");
				StoreTimestamp();
				metaDataFile = Path.Combine(vizSceneRoot, base.ScenePath + "_SceneLayout.xml");
				sceneRefsFile = Path.Combine(vizSceneRoot, base.ScenePath + "_SceneRefs.xml");
				dataGraphFile = Path.Combine(vizSceneRoot, base.ScenePath + "_SceneDataGraph.xml");
				string sceneDir = Path.GetDirectoryName(fullScenePath) + "\\_runtime";
				string relativePath = sceneDir.Replace(vizSceneRoot + "\\", "");
				if (!Directory.Exists(sceneDir))
				{
					Directory.CreateDirectory(sceneDir);
				}
				runTimeName = Toolbox.GetTempFileName(sceneDir, $"i2_{Path.GetFileNameWithoutExtension(fullScenePath)}", ".peak");
				File.Copy(fullScenePath, runTimeName, overwrite: true);
				vizPath = $"SCENE*{relativePath.Replace('\\', '/')}/{Path.GetFileNameWithoutExtension(runTimeName)}";
				vizShortName = Path.GetFileName(vizPath);
				LoadSceneLayout();
				foreach (VizDataReference vdr in dataRefs)
				{
					vdr.VizScenePath = vizPath;
				}
			}
			if (!noEngine)
			{
				VizConnection.Instance().SendBackgroundLoad(vizPath, base.ConnectionSessionId);
			}
		}

		private void StoreTimestamp()
		{
			lastUpdateTime = File.GetLastWriteTime(fullScenePath);
		}

		private string GetVizSceneRoot()
		{
			return Path.Combine(Config.VizDataRoot, "scene");
		}

		private void ProcessDoc(XmlDocument doc)
		{
			XmlElement root = doc.DocumentElement;
			XmlAttribute attr = root.Attributes["type"];
			sceneType = attr.Value;
			foreach (XmlElement element in root.SelectNodes("Timeline"))
			{
				string name = XmlUtil.GetAttr(element, "name");
				long duration = Convert.ToInt32(XmlUtil.GetAttr(element, "duration"));
				long startFrame = Convert.ToInt32(XmlUtil.GetAttr(element, "start"));
				VizDirector director = new VizDirector(name, duration, startFrame, this);
				foreach (XmlElement e in element.SelectNodes("Event"))
				{
					string eventName = XmlUtil.GetAttr(e, "name");
					string eventType = XmlUtil.GetAttr(e, "type");
					long eventTime = Convert.ToInt32(XmlUtil.GetAttr(e, "time"));
					long eventDuration = Convert.ToInt32(XmlUtil.GetAttr(e, "duration", "-1"));
					director.CreateEvent(eventName, eventType, eventTime, eventDuration);
				}
				foreach (XmlElement e2 in element.SelectNodes("Animation"))
				{
					string path = XmlUtil.GetAttr(e2, "path");
					director.CreateAnimation(path);
				}
				foreach (XmlElement e3 in element.SelectNodes("Track"))
				{
					int track = Convert.ToInt32(XmlUtil.GetAttr(e3, "channel"));
					foreach (XmlElement clip in e3.SelectNodes("Clips/Clip"))
					{
						long time = Convert.ToInt32(XmlUtil.GetAttr(clip, "time"));
						float clipStart = Convert.ToSingle(XmlUtil.GetAttr(clip, "clipStart"));
						float clipEnd = Convert.ToSingle(XmlUtil.GetAttr(clip, "clipEnd"));
						string clipFilename = clip.InnerText;
						director.CreateClip(track, time, clipStart, clipEnd, clipFilename);
					}
				}
				directorList.Add(director);
			}
			foreach (XmlElement element2 in root.SelectNodes("Audio/Audio"))
			{
				string audioPath = XmlUtil.GetAttr(element2, "path");
				string refName = XmlUtil.GetAttr(element2, "refName");
				int start = Convert.ToInt32(XmlUtil.GetAttr(element2, "startFrame", "0"));
				int end = Convert.ToInt32(XmlUtil.GetAttr(element2, "endFrame", "0"));
				int track2 = Convert.ToInt32(XmlUtil.GetAttr(element2, "track"));
				double volume = Convert.ToDouble(XmlUtil.GetAttr(element2, "level", "1"));
				double balance = Convert.ToDouble(XmlUtil.GetAttr(element2, "balance", "0"));
				double inputVolume = Convert.ToDouble(XmlUtil.GetAttr(element2, "mix", "0.2"));
				bool truncate = Convert.ToBoolean(XmlUtil.GetAttr(element2, "truncate", "False"));
				int mode = Convert.ToInt32(XmlUtil.GetAttr(element2, "mode", "-1"));
				if (!audioClips.ContainsKey(refName))
				{
					audioClips.Add(refName, new List<VizI2Audio>());
				}
				VizI2Audio audio = new VizI2Audio(audioPath, volume, balance, start, end, track2, inputVolume, truncate, mode, this);
				audioClips[refName].Add(audio);
				sortedAudioClips.Add(audio);
			}
			sortedAudioClips.Sort(VizI2Audio.Comparer);
			foreach (XmlElement element3 in root.SelectNodes("DesignAutoLayouts/DesignAutoLayout"))
			{
				string path2 = XmlUtil.GetAttr(element3, "path");
				int layoutFrame = Convert.ToInt32(XmlUtil.GetAttr(element3, "layoutFrame", "0"));
				autoLayoutList.Add(new VizI2AutoLayout(path2, layoutFrame));
			}
			foreach (XmlElement element4 in root.SelectNodes("RoadLabelManagers/RoadLabelManager"))
			{
				string path3 = XmlUtil.GetAttr(element4, "path");
				roadLabelManagerList.Add(path3);
			}
			foreach (XmlElement element5 in root.SelectNodes("Scrollers/Scroller"))
			{
				string name2 = XmlUtil.GetAttr(element5, "name");
				string type = XmlUtil.GetAttr(element5, "type");
				string key = XmlUtil.GetAttr(element5, "key");
				bool single = XmlUtil.GetAttr(element5, "mode", "Multi") == "Single";
				string linkedObject = XmlUtil.GetAttr(element5, "linkedObject", "");
				string ttsAudioDirector = XmlUtil.GetAttr(element5, "ttsAudioDirector", "");
				string ttsAudioPath = XmlUtil.GetAttr(element5, "ttsAudioPath", "");
				VizScroller scroll = new VizScroller(name2, type, key, linkedObject, ttsAudioDirector, ttsAudioPath, single, this);
				scrollerList.Add(scroll);
			}
			foreach (XmlElement element6 in root.SelectNodes("PlaylistScrollers/PlaylistScroller"))
			{
				string path4 = XmlUtil.GetAttr(element6, "path");
				string directorName = XmlUtil.GetAttr(element6, "timeline");
				string dataTable = XmlUtil.GetAttr(element6, "dataTable");
				int playOffset = Convert.ToInt32(XmlUtil.GetAttr(element6, "offset", "0"));
				string stype = XmlUtil.GetAttr(element6, "scrollType", "text");
				int introProducts = Convert.ToInt32(XmlUtil.GetAttr(element6, "delay", "0"));
				int introFrames = Convert.ToInt32(XmlUtil.GetAttr(element6, "delayOffset", "0"));
				int outroProducts = Convert.ToInt32(XmlUtil.GetAttr(element6, "leadOutDelay", "0"));
				int outroFrames = Convert.ToInt32(XmlUtil.GetAttr(element6, "leadOutDelayOffset", "0"));
				int delayVisibilityFrames = Convert.ToInt32(XmlUtil.GetAttr(element6, "delayVisibilityFrames", "12"));
				int initialTransitionFrames = Convert.ToInt32(XmlUtil.GetAttr(element6, "initialTransitionFrames", "7"));
				int finalTruncatedFrames = Convert.ToInt32(XmlUtil.GetAttr(element6, "finalTruncatedFrames", "4"));
				int repeatedItemCount = Convert.ToInt32(XmlUtil.GetAttr(element6, "repeatedItemCount", "0"));
				VizPlaylistScroller.PLAYLIST_SCROLLER_TYPE vizScrollerType = VizPlaylistScroller.PLAYLIST_SCROLLER_TYPE.TEXT;
				if (stype.ToLower() == "text")
				{
					vizScrollerType = VizPlaylistScroller.PLAYLIST_SCROLLER_TYPE.TEXT;
				}
				else if (stype.ToLower() == "image")
				{
					vizScrollerType = VizPlaylistScroller.PLAYLIST_SCROLLER_TYPE.IMAGE;
				}
				else if (stype.ToLower() == "progressbar")
				{
					vizScrollerType = VizPlaylistScroller.PLAYLIST_SCROLLER_TYPE.PROGRESS_BAR;
				}
				VizDirector director2 = GetDirector(directorName);
				VizPlaylistScroller scroller = new VizPlaylistScroller(this, path4, director2, dataTable, playOffset, vizScrollerType, introProducts, introFrames, outroProducts, outroFrames, delayVisibilityFrames, initialTransitionFrames, finalTruncatedFrames, repeatedItemCount);
				foreach (XmlElement containerNode in element6.SelectNodes("Container"))
				{
					string container = XmlUtil.GetAttr(containerNode, "path");
					int offset = Convert.ToInt32(XmlUtil.GetAttr(containerNode, "offset"));
					scroller.CreateContainer(container, offset);
				}
				playlistScrollers.Add(scroller);
			}
			foreach (XmlElement element7 in root.SelectNodes("WarningPolygons/WarningPolygons"))
			{
				string warningPolygonsPath = XmlUtil.GetAttr(element7, "path");
				warningPolygons.Add(warningPolygonsPath);
			}
			foreach (XmlElement element8 in root.SelectNodes("Movies/Movie"))
			{
				string path5 = XmlUtil.GetAttr(element8, "path");
				string refName2 = XmlUtil.GetAttr(element8, "refName");
				string pausePoint = XmlUtil.GetAttr(element8, "event");
				double start2 = Convert.ToDouble(XmlUtil.GetAttr(element8, "start"));
				movies.Add(new VizMovie(path5, refName2, pausePoint, start2));
			}
			foreach (XmlElement element9 in root.SelectNodes("MinMaxControllers/MinMaxController"))
			{
				string path6 = XmlUtil.GetAttr(element9, "path");
				string fieldName = XmlUtil.GetAttr(element9, "fieldName");
				int sequenceGroup = Convert.ToInt32(XmlUtil.GetAttr(element9, "sequenceGroup"));
				string stype2 = XmlUtil.GetAttr(element9, "type");
				float dataRange = Convert.ToSingle(XmlUtil.GetAttr(element9, "dataRange"));
				VizMinMaxController.VizMinMaxControllerType type2 = ((!(stype2 == "fixed max")) ? ((stype2 == "fixed min") ? VizMinMaxController.VizMinMaxControllerType.FixedMin : VizMinMaxController.VizMinMaxControllerType.FullRange) : VizMinMaxController.VizMinMaxControllerType.FixedMax);
				minMaxControllers.Add(new VizMinMaxController(path6, fieldName, sequenceGroup, type2, dataRange));
			}
			foreach (XmlElement element10 in root.SelectNodes("DataWriters/DataWriter"))
			{
				string path7 = XmlUtil.GetAttr(element10, "path");
				string sourceDataType = XmlUtil.GetAttr(element10, "sourceDataType");
				string sourceDataField = XmlUtil.GetAttr(element10, "sourceDataField");
				string targetDataType = XmlUtil.GetAttr(element10, "targetDataType");
				string targetDataField = XmlUtil.GetAttr(element10, "targetDataField");
				dataWriters.Add(new VizDataWriter(path7, sourceDataType, sourceDataField, targetDataType, targetDataField));
			}
			XmlNode scenePreloadNode = root.SelectSingleNode("ScenePreload/ScenePreload");
			if (scenePreloadNode != null)
			{
				bool useStartTime = Convert.ToBoolean(XmlUtil.GetAttr(scenePreloadNode, "useStartTime", "False"));
				scenePreload = new VizScenePreload(useStartTime);
			}
			foreach (XmlElement element11 in root.SelectNodes("PausePointControllers/PausePointController"))
			{
				string path8 = XmlUtil.GetAttr(element11, "path");
				string fieldName2 = XmlUtil.GetAttr(element11, "fieldName");
				string name3 = XmlUtil.GetAttr(element11, "name");
				int totalDurationOffset = Convert.ToInt32(XmlUtil.GetAttr(element11, "totalDurationOffset"));
				pausePointControllers.Add(new VizPausePointController(path8, fieldName2, name3, totalDurationOffset));
			}
			foreach (XmlElement element12 in root.SelectNodes("SceneTransitionInfo"))
			{
				string initialPausePoint = XmlUtil.GetAttr(element12, "initialPausePoint", "");
				int initialOffsetFrames = Convert.ToInt32(XmlUtil.GetAttr(element12, "initialOffsetFrames", "0"));
				string finalPausePoint = XmlUtil.GetAttr(element12, "finalPausePoint", "");
				int finalOffsetFrames = Convert.ToInt32(XmlUtil.GetAttr(element12, "finalOffsetFrames", "0"));
				sceneTransitionInfo = new VizSceneTransitionInfo(initialPausePoint, initialOffsetFrames, finalPausePoint, finalOffsetFrames);
			}
		}

		private void LoadSceneLayout()
		{
			try
			{
				XmlDocument doc = new XmlDocument();
				doc.Load(metaDataFile);
				ProcessDoc(doc);
			}
			catch (Exception arg)
			{
				throw new ApplicationException($"Error reading scene layout file {metaDataFile}. Either file does not exist or some other error occurred. Cannot load the scene {VizShortName}. Reason: {arg}");
			}
		}

		public override void AddDataReference(DataReference dr)
		{
			VizDataReference vdr = (VizDataReference)dr;
			dataRefs.Add(vdr);
			base.AddDataReference(dr);
		}

		public bool LoadScene(Playlist p, bool loadAudio, long durationLimit)
		{
			return LoadScene(p, loadAudio, durationLimit, noEngine: false);
		}

		public bool LoadScene(Playlist p, bool loadAudio, long durationLimit, bool noEngine)
		{
			if (base.isLoaded)
			{
				Log.Debug("{0} already loaded!", VizPath);
				return false;
			}
			LoadScene(noEngine);
			if (noEngine)
			{
				return true;
			}
			LoadMinMaxControllers();
			LoadData(p, loadAudio, durationLimit);
			LoadWarningData();
			LayoutMaps();
			ProcessDataWriters();
			LoadPausePointControllers();
			base.isLoaded = true;
			return true;
		}

		private void LoadData(Playlist p, bool loadAudio, long durationLimit)
		{
			InitScrollers(durationLimit);
			foreach (VizDataReference vdr in dataRefs)
			{
				vdr.ExecuteLoadCommands(p);
				if (!audioClips.ContainsKey(vdr.Name))
				{
					continue;
				}
				foreach (VizI2Audio audio in audioClips[vdr.Name])
				{
					audio.ResolveAudioClip(DefaultDirector, durationLimit, vdr);
				}
			}
			if (loadAudio)
			{
				double startTime = 0.0;
				foreach (VizI2Audio audio2 in DynamicAudioClips)
				{
					startTime += audio2.LoadAudioClip(startTime);
				}
			}
			foreach (VizScroller scroll in scrollerList)
			{
				foreach (VizI2Audio audio3 in DynamicAudioClips)
				{
					if (scroll.TTSAudioPath == audio3.Path)
					{
						scroll.TTSAudio = audio3;
					}
				}
				scroll.ExecuteLoadCommands(p);
			}
		}

		private void LoadMinMaxControllers()
		{
			if (minMaxControllers.Count == 0)
			{
				return;
			}
			if (dataGraph == null)
			{
				try
				{
					dataGraph = new XmlDocument();
					dataGraph.Load(dataGraphFile);
				}
				catch (Exception ex)
				{
					Log.Error("Error loading scene data graph file {0}. Reason: {1}. Skipping I2MinMaxControllers", dataGraphFile, ex);
					return;
				}
			}
			if (sceneRefs == null)
			{
				try
				{
					sceneRefs = new XmlDocument();
					sceneRefs.Load(sceneRefsFile);
				}
				catch (Exception ex2)
				{
					Log.Error("Error loading scene refs file {0}. Reason: {1}. Skipping I2MinMaxControllers", sceneRefsFile, ex2);
					return;
				}
			}
			foreach (VizMinMaxController controller in minMaxControllers)
			{
				try
				{
					List<string> refs = new List<string>();
					foreach (XmlElement element in sceneRefs.DocumentElement.SelectNodes(string.Format("Refs/Ref[@sequence = \"{0}\" or starts-with(@sequence, \"{0}.\")]", controller.SequenceGroup)))
					{
						refs.Add(element.Attributes["name"].Value);
					}
					bool valid = false;
					float dataMin = 0f;
					float dataMax = 0f;
					foreach (VizDataReference vdr in dataRefs)
					{
						if (!refs.Contains(vdr.Name) || !vdr.DataTable.ContainsKey(controller.FieldName))
						{
							continue;
						}
						string svalue = vdr.DataTable[controller.FieldName];
						if (!string.IsNullOrEmpty(svalue))
						{
							float value = Convert.ToSingle(svalue);
							if (!valid)
							{
								dataMin = (dataMax = value);
								valid = true;
							}
							else
							{
								dataMin = Math.Min(dataMin, value);
								dataMax = Math.Max(dataMax, value);
							}
						}
					}
					switch (controller.Type)
					{
					case VizMinMaxController.VizMinMaxControllerType.FixedMin:
						dataMax = dataMin + controller.DataRange;
						break;
					case VizMinMaxController.VizMinMaxControllerType.FixedMax:
						dataMin = dataMax - controller.DataRange;
						break;
					}
					string xpathFullPath = $"DataGraphNode/DataGraphNode/FullPath[text()='{controller.Path}']";
					if (!valid)
					{
						continue;
					}
					List<string> cmds = new List<string>();
					foreach (VizDataReference dataRef in dataRefs)
					{
						_ = dataRef;
						foreach (XmlElement element2 in dataGraph.DocumentElement.SelectNodes(xpathFullPath))
						{
							XmlNode pluginNameNode = element2.ParentNode.SelectSingleNode("PluginName");
							if (pluginNameNode != null && !string.IsNullOrEmpty(pluginNameNode.InnerText))
							{
								if (pluginNameNode.InnerText == "DataKeyFrame")
								{
									cmds.Add($"{vizPath}*TREE*{controller.Path}*FUNCTION*DataKeyFrame*dataMin SET {dataMin}");
									cmds.Add($"{vizPath}*TREE*{controller.Path}*FUNCTION*DataKeyFrame*dataMax SET {dataMax}");
								}
								else if (pluginNameNode.InnerText == "DataGraphPoint")
								{
									cmds.Add($"{vizPath}*TREE*{controller.Path}*FUNCTION*DataGraphPoint*dataMin SET {dataMin}");
									cmds.Add($"{vizPath}*TREE*{controller.Path}*FUNCTION*DataGraphPoint*dataMax SET {dataMax}");
								}
								else if (pluginNameNode.InnerText == "DataPosition")
								{
									cmds.Add($"{vizPath}*TREE*{controller.Path}*FUNCTION*DataPosition*dataMin SET {dataMin}");
									cmds.Add($"{vizPath}*TREE*{controller.Path}*FUNCTION*DataPosition*dataMax SET {dataMax}");
								}
							}
						}
					}
					if (cmds.Count > 0)
					{
						VizConnection.Instance().SendGenericCmdsWOResponse(cmds, base.ConnectionSessionId);
					}
				}
				catch (Exception ex3)
				{
					Log.Error("Error processing scene {0} MinMaxController {1}. Reason: {2}.", vizPath, controller.Path, ex3);
				}
			}
		}

		private void LoadPausePointControllers()
		{
			foreach (VizPausePointController controller in pausePointControllers)
			{
				int numPausePoints = 0;
				try
				{
					foreach (VizDataReference vdr in dataRefs)
					{
						if (controller.Path == vdr.RefContainer && vdr.DataTable.ContainsKey(controller.FieldName))
						{
							string sValue = vdr.DataTable[controller.FieldName];
							numPausePoints = Convert.ToInt32(sValue);
							break;
						}
					}
					if (numPausePoints <= 0)
					{
						continue;
					}
					foreach (VizDirector director in directorList)
					{
						if (!(controller.Name.ToLower() == director.Name.ToLower()))
						{
							continue;
						}
						long timeOfLastEvent = 0L;
						for (int i = director.EventList.Count - 1; i >= 0; i--)
						{
							if (numPausePoints - 1 < i)
							{
								director.EventList.RemoveAt(i);
							}
							else
							{
								timeOfLastEvent = Math.Max(timeOfLastEvent, director.EventList[i].Position);
							}
						}
						director.Duration = timeOfLastEvent + controller.TotalDurationOffset;
						Log.Info("VizScene:LoadPausePointControllers(): Loaded PausePointController Director Name={0}, Field Name={1}, Num Pause Points={2}, Adjusted Duration={3}", director.Name, controller.FieldName, numPausePoints.ToString(), director.Duration.ToString());
					}
				}
				catch (Exception ex)
				{
					Log.Error("Error processing scene {0} PausePointController {1}. Reason: {2}.", vizPath, controller.Name, ex);
				}
			}
		}

		private void ProcessDataWriters()
		{
			foreach (VizDataWriter dataWriter in dataWriters)
			{
				try
				{
					string sourceDataType = dataWriter.SourceDataType;
					string sourceDataField = dataWriter.SourceDataField;
					string targetDataType = dataWriter.TargetDataType;
					string targetDataField = dataWriter.TargetDataField;
					Log.Debug("VizScene:ProcessDataWriter(): Processing datawriter SourceType={0}, SourceField={1}, TargetType={2}, TargetField={3}", sourceDataType, sourceDataField, targetDataType, targetDataField);
					foreach (VizDataReference vdr in dataRefs)
					{
						if (dataWriter.Path == vdr.RefContainer && sourceDataType.ToLower() == vdr.Type.ToLower())
						{
							if (vdr.DataTable.ContainsKey(sourceDataField))
							{
								string sValue = vdr.DataTable[sourceDataField];
								string currTime = DateTime.UtcNow.ToString("yyyyMMddHHmmss");
								DataAccessLayer dal = new DataAccessLayer();
								XmlDocument dataRecord = new XmlDocument();
								dataRecord.InnerXml = string.Format("<Data type='{0}'><{0}><Key>{1}</Key><Value>{2}</Value><procTm>{3}</procTm></{0}></Data>", targetDataType, targetDataField, sValue, currTime);
								dal.StoreData(dataRecord);
								Log.Debug("VizScene:ProcessDataWriter(): Saved data to datastore, SourceType={0}, SourceField={1}, TargetType={2}, TargetField={3}, Record={4}", sourceDataType, sourceDataField, targetDataType, targetDataField, dataRecord.InnerXml);
							}
							break;
						}
					}
				}
				catch (Exception ex)
				{
					Log.Error("Error processing scene {0} DataWriter {1}. Reason: {2}.", vizPath, dataWriter.Path, ex);
				}
			}
		}

		private void LayoutMaps()
		{
			foreach (string roadLabelManager in roadLabelManagerList)
			{
				string cmd = $"{vizPath}*TREE*{roadLabelManager}*FUNCTION*I2RoadLabelManager*Cut INVOKE";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				DateTime timeout = DateTime.UtcNow.AddSeconds(Config.SceneAsyncOperationTimeout);
				while (true)
				{
					cmd = $"{vizPath}*TREE*{roadLabelManager}*FUNCTION*I2RoadLabelManager*Place INVOKE";
					string answer = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					if (answer != "WORKING")
					{
						break;
					}
					int left = (int)(timeout - DateTime.UtcNow).TotalMilliseconds;
					if (left <= 0)
					{
						throw new TimeoutException("I2RoadLabelManager cut timeout");
					}
				}
			}
			foreach (VizI2AutoLayout autoLayout in autoLayoutList)
			{
				double directorTimeSeconds = (double)autoLayout.LayoutFrame / 30.0;
				string cmd = $"{vizPath}*STAGE SHOW {directorTimeSeconds}";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				cmd = $"{vizPath}*TREE*{autoLayout.Path}*FUNCTION*I2DesignAutoLayout*Place INVOKE";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			}
		}

		private void InitScrollers(long duration)
		{
			foreach (VizScroller scroller in scrollerList)
			{
				string path = scroller.RefContainer;
				foreach (VizDataReference vdr in dataRefs)
				{
					if (vdr.IsTemplate && vdr.TemplateDestination == path)
					{
						scroller.AddDataElement(vdr);
					}
				}
				scroller.Duration = duration;
				string cmd = $"{vizPath}*TREE*{scroller.RefContainer}*GEOM GET";
				string resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				Match m = geomRegex.Match(resp);
				string id = m.Groups["nodeId"].Value;
				if (string.IsNullOrEmpty(id))
				{
					Log.Error($"No scroller viz node id found!! Cannot talk to Viz Scroller plugin in {vizPath} at {scroller.RefContainer}!");
				}
				else
				{
					scroller.VizNodeId = id;
				}
			}
		}

		private void LoadWarningData()
		{
			string bulletinFile = Path.Combine(Config.DataRoot, "WarningMaps\\bulletins.pvx");
			foreach (string warningPath in warningPolygons)
			{
				string cmd = $"{vizPath}*TREE*{warningPath}*FUNCTION*GeoPolygonManager*FileName SET {bulletinFile}";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				cmd = $"{vizPath}*TREE*{warningPath}*FUNCTION*GeoPolygonManager*Rebuild INVOKE";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			}
		}

		private List<VizTimedCommand> ScheduleAudioTimelineEvents(DateTimeFrames startTime, long duration)
		{
			List<VizTimedCommand> cmds = new List<VizTimedCommand>();
			foreach (VizI2Audio audio in DynamicAudioClips)
			{
				cmds.AddRange(audio.SchedulePlayback(startTime, DefaultDirector, duration));
			}
			DateTimeFrames vocalStart = new DateTimeFrames(DateTime.MinValue, 0u);
			DateTimeFrames vocalEnd = new DateTimeFrames(DateTime.MinValue, 0u);
			double mixVolume = 20.0;
			foreach (VizI2Audio audio2 in DynamicAudioClips)
			{
				if (audio2.Loaded)
				{
					DateTimeFrames nextVocalStart = audio2.StartTime(startTime, DefaultDirector, duration);
					DateTimeFrames nextVocalEnd = nextVocalStart.AddFrames((long)audio2.Duration);
					double nextMixVolume = audio2.InputVolume * 100.0;
					if (vocalStart.DateTime == DateTime.MinValue)
					{
						vocalStart = nextVocalStart;
						vocalEnd = nextVocalEnd;
						mixVolume = nextMixVolume;
					}
					else if ((nextVocalStart.DateTime - vocalEnd.DateTime).TotalSeconds > 2.0)
					{
						cmds.Add(new VizTimedCommand(vocalStart, $"T{vocalStart.Time} {VizConnection.Instance().AudioDevice}*PARAMETER*PlayUntil SET {base.ParentWindow.ParentPlaylist.Id}-{vocalEnd.Time}*{mixVolume}"));
						vocalStart = nextVocalStart;
						vocalEnd = nextVocalEnd;
					}
					else
					{
						vocalEnd = nextVocalEnd;
					}
				}
			}
			if (vocalStart.DateTime != DateTime.MinValue)
			{
				cmds.Add(new VizTimedCommand(vocalStart, $"T{vocalStart.Time} {VizConnection.Instance().AudioDevice}*PARAMETER*PlayUntil SET {base.ParentWindow.ParentPlaylist.Id}-{vocalEnd.Time}*{mixVolume}"));
			}
			return cmds;
		}

		public List<VizTimedCommand> SchedulePlaylistScrollers(DateTimeFrames startTime)
		{
			List<VizTimedCommand> cmds = new List<VizTimedCommand>();
			foreach (VizPlaylistScroller scroller in playlistScrollers)
			{
				cmds.AddRange(scroller.ScheduleCommands(startTime));
			}
			return cmds;
		}

		private List<VizTimedCommand> ScheduleMovies(DateTimeFrames startTime, long duration)
		{
			List<VizTimedCommand> cmds = new List<VizTimedCommand>();
			foreach (VizMovie movie in movies)
			{
				cmds.Add(movie.SchedulePlayback(startTime, DefaultDirector, VizPath, duration));
			}
			return cmds;
		}

		internal void ExamineTimelineBeforeScheduling(VizWindow vw, DateTimeFrames startTime)
		{
			foreach (Window w in base.ParentWindow.ParentPlaylist.WindowList)
			{
				if (!(w.Id == base.ParentWindow.ScrollWindow))
				{
					continue;
				}
				VizWindow playlistWindow = w as VizWindow;
				if (!(playlistWindow != null))
				{
					break;
				}
				{
					foreach (VizPlaylistScroller scroller in playlistScrollers)
					{
						scroller.ExamineSceneBeforeScheduling(playlistWindow, startTime);
					}
					break;
				}
			}
		}

		public List<VizTimedCommand> ScheduleTimelineEvents(DateTimeFrames startTime, long duration, out VizTimedCommand stopPoint)
		{
			List<VizTimedCommand> cmds;
			if (DefaultDirector != null)
			{
				cmds = DefaultDirector.ScheduleEvents(startTime, duration, out stopPoint);
			}
			else
			{
				cmds = new List<VizTimedCommand>();
				stopPoint = null;
			}
			cmds.AddRange(ScheduleAudioTimelineEvents(startTime, duration));
			cmds.AddRange(SchedulePlaylistScrollers(startTime));
			cmds.AddRange(ScheduleMovies(startTime, duration));
			return cmds;
		}

		public VizTimedCommand ScheduleTimelineUpdateEvent(DateTimeFrames startTime, long duration)
		{
			if (DefaultDirector != null)
			{
				return DefaultDirector.ScheduleUpdateEvent(startTime, duration);
			}
			return null;
		}

		public VizDirectorEvent FindTimelineEvent(string eventName)
		{
			foreach (VizDirector director in directorList)
			{
				VizDirectorEvent de = director.GetDirectorEvent(eventName);
				if (de != null)
				{
					return de;
				}
			}
			return null;
		}

		public List<string> ScheduleClose(DateTimeFrames startTime, long duration)
		{
			return ScheduleClose(startTime, duration, deleteScene: true);
		}

		public List<string> ScheduleClose(DateTimeFrames startTime, long duration, bool deleteScene)
		{
			List<string> cmds = new List<string>();
			string cmdTimeString = BuildVizTimeString(startTime.AddSeconds(duration).Time);
			cmds.Add($"{cmdTimeString} {vizPath} CLOSE");
			if (deleteScene)
			{
				cmds.Add($"{cmdTimeString} {vizPath} DELETE");
			}
			cmds.Add($"{cmdTimeString} SCENE INFO");
			return cmds;
		}

		public VizTimedCommand Update(DateTimeFrames startTime, long duration, Scene s, bool immediateReplace)
		{
			VizScene vs = (VizScene)s;
			dataRefs.Clear();
			dataRefs.AddRange(vs.dataRefs);
			foreach (VizDataReference vdr in dataRefs)
			{
				vdr.VizScenePath = vizPath;
				vdr.Update(immediateReplace);
			}
			foreach (VizScroller scroller in scrollerList)
			{
				string path = scroller.RefContainer;
				scroller.ClearDataElementList();
				foreach (VizDataReference vdr2 in dataRefs)
				{
					if (vdr2.IsTemplate && vdr2.TemplateDestination == path)
					{
						scroller.AddDataElement(vdr2);
					}
				}
				scroller.Update(immediateReplace);
			}
			return ScheduleTimelineUpdateEvent(startTime, duration);
		}

		public void SafeCloseScene(bool deleteScene)
		{
			try
			{
				CloseScene(deleteScene);
			}
			catch (EngineConnectionException)
			{
			}
			catch (Exception ex2)
			{
				Log.Error("Error closing scene {0}. Reason: {1}", base.Id, ex2);
			}
		}

		public void CloseScene(bool deleteScene)
		{
			CloseScene(deleteScene, noEngine: false);
		}

		public void CloseScene(bool deleteScene, bool noEngine)
		{
			try
			{
				if (base.isLoaded && !noEngine)
				{
					string cmd = $"{vizPath} CLOSE";
					VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					if (!VizConnection.Instance().IsSceneLoaded(vizPath))
					{
						base.isLoaded = false;
					}
				}
			}
			finally
			{
				if (runTimeName != null && deleteScene)
				{
					File.Delete(runTimeName);
				}
			}
		}

		public void UpdatePlaylistScroller(string scrollerPath, Window window, string scroll)
		{
			foreach (VizPlaylistScroller scroller in playlistScrollers)
			{
				if (scroller.Path == scrollerPath)
				{
					scroller.UpdatePlaylist(window, scroll);
				}
			}
		}

		public VizAudioTrack GetAudioTrack(int track)
		{
			if (audioTracks == null)
			{
				ReadTracks();
			}
			if (audioTracks.ContainsKey(track))
			{
				return audioTracks[track];
			}
			return null;
		}

		private void ReadTracks()
		{
			audioTracks = new Dictionary<int, VizAudioTrack>();
			string cmd = $"{vizPath}*STAGE*ANIMATION GET_DIRECTOR_DATA";
			string director_data = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			for (int soundOffset = director_data.IndexOf("{ SOUND "); soundOffset >= 0; soundOffset = director_data.IndexOf("{ SOUND ", soundOffset + 1))
			{
				int trackOffset = director_data.IndexOf("{ Track ", soundOffset + 1);
				if (trackOffset >= 0)
				{
					int trackNumEnd = director_data.IndexOf(' ', trackOffset + 8);
					string trackString = director_data.Substring(trackOffset + 8, trackNumEnd - trackOffset - 8);
					int trackId = int.Parse(trackString);
					VizAudioTrack track = new VizAudioTrack(trackId);
					int clipDirectorOffset = director_data.LastIndexOf("{ DIRECTOR ", soundOffset, soundOffset);
					if (clipDirectorOffset >= 0)
					{
						int clipDirectorEnd1 = director_data.IndexOf(' ', clipDirectorOffset + 11);
						if (clipDirectorEnd1 >= 0)
						{
							int clipDirectorEnd2 = director_data.IndexOf(' ', clipDirectorEnd1 + 1);
							if (clipDirectorEnd2 >= 0)
							{
								int clipDirectorEnd3 = director_data.IndexOf(' ', clipDirectorEnd2 + 1);
								if (clipDirectorEnd3 >= 0)
								{
									string directorName = director_data.Substring(clipDirectorEnd2 + 1, clipDirectorEnd3 - clipDirectorEnd2 - 1);
									track.Director = GetDirector(directorName);
									track.DirectorId = directorName;
									if (track.Director == null)
									{
										throw new ApplicationException(string.Format("Director '{0}' not found in Scene '{0}' can not read tracks.", directorName, VizShortName));
									}
								}
							}
						}
					}
					int clipOffset = director_data.IndexOf("{Clipname} #", soundOffset + 1);
					if (clipOffset >= 0)
					{
						int clipEnd = director_data.IndexOf(' ', clipOffset + 12);
						track.ClipChannel = director_data.Substring(clipOffset + 11, clipEnd - clipOffset - 11);
					}
					int volumeOffset = director_data.IndexOf("{Volume} #", soundOffset + 1);
					if (volumeOffset >= 0)
					{
						int volumeEnd = director_data.IndexOf(' ', volumeOffset + 9);
						track.VolumeChannel = director_data.Substring(volumeOffset + 8, volumeEnd - volumeOffset - 8);
					}
					int balanceOffset = director_data.IndexOf("{Balance} #", soundOffset + 1);
					if (balanceOffset >= 0)
					{
						int balanceEnd = director_data.IndexOf(' ', balanceOffset + 11);
						track.BalanceChannel = director_data.Substring(balanceOffset + 10, balanceEnd - balanceOffset - 10);
					}
					audioTracks[track.Track] = track;
				}
			}
		}

		private string BuildVizTimeString(string time)
		{
			return $"T{time}";
		}
		private const string defaultDirectorName = "Default";

		private string fullScenePath;

		private string runTimeName;

		private string vizPath;

		private string vizShortName;

		private string metaDataFile;

		private string displayName;

		private string displayBucket;

		private string displayIcon;

		private string dataGraphFile;

		private string sceneRefsFile;

		private XmlDocument dataGraph;

		private XmlDocument sceneRefs;

		private DateTime lastUpdateTime = DateTime.MinValue;

		private List<VizDataReference> dataRefs = new List<VizDataReference>();

		private string sceneType;

		private List<VizDirector> directorList = new List<VizDirector>();

		private Dictionary<string, IList<VizI2Audio>> audioClips = new Dictionary<string, IList<VizI2Audio>>();

		private List<VizI2Audio> sortedAudioClips = new List<VizI2Audio>();

		private List<VizI2AutoLayout> autoLayoutList = new List<VizI2AutoLayout>();

		private List<VizScroller> scrollerList = new List<VizScroller>();

		private List<string> roadLabelManagerList = new List<string>();

		private Dictionary<int, VizAudioTrack> audioTracks;

		private Regex geomRegex = new Regex("^GEOM\\*#(?<nodeId>[0-9]+)$");

		private List<VizPlaylistScroller> playlistScrollers = new List<VizPlaylistScroller>();

		private List<string> warningPolygons = new List<string>();

		private List<VizMovie> movies = new List<VizMovie>();

		private List<VizMinMaxController> minMaxControllers = new List<VizMinMaxController>();

		private List<VizDataWriter> dataWriters = new List<VizDataWriter>();

		private VizScenePreload scenePreload;

		private List<VizPausePointController> pausePointControllers = new List<VizPausePointController>();

		private VizSceneTransitionInfo sceneTransitionInfo = new VizSceneTransitionInfo();

		private bool hideInTransition;

		public string FullScenePath => fullScenePath;

		public string VizPath => vizPath;

		public string VizShortName => vizShortName;

		public string RunTimeName => runTimeName;

		public string DisplayName => displayName;

		public string DisplayBucket => displayBucket;

		public string DisplayIcon => displayIcon;

		public VizSceneTransitionInfo SceneTransitionInfo => sceneTransitionInfo;

		public bool HideInTransition => hideInTransition;

		public List<VizDirector> DirectorList => directorList;

		public VizDirector DefaultDirector => GetDirector("Default");

		public VizDirector GetDirector(string name)
		{
			return directorList.Find((VizDirector s) => s.Name == name);
		}

		public List<VizI2Audio> DynamicAudioClips => sortedAudioClips;

		public VizScenePreload ScenePreload => scenePreload;

		public VizScene(string displayName, string id, string path)
			: this(displayName, string.Empty, string.Empty, id, path, hideInTransition: false)
		{
		}

		public VizScene(string displayName, string displayBucket, string displayIcon, string id, string path, bool hideInTransition)
			: base(id, path)
		{
			this.displayName = displayName;
			this.displayBucket = displayBucket;
			this.displayIcon = displayIcon;
			this.hideInTransition = hideInTransition;
		}

		protected VizScene(VizScene vs)
			: base(vs)
		{
			fullScenePath = vs.fullScenePath;
			runTimeName = vs.runTimeName;
			vizPath = vs.vizPath;
			vizShortName = vs.vizShortName;
			metaDataFile = vs.metaDataFile;
			dataGraphFile = vs.dataGraphFile;
			sceneRefsFile = vs.sceneRefsFile;
			displayName = vs.displayName;
			displayBucket = vs.displayBucket;
			displayIcon = vs.displayIcon;
			lastUpdateTime = vs.lastUpdateTime;
			sceneType = vs.sceneType;
			dataGraph = vs.dataGraph;
			sceneRefs = vs.sceneRefs;
			warningPolygons = new List<string>(vs.warningPolygons);
			foreach (VizDataReference dr in vs.dataRefs)
			{
				VizDataReference clone = (VizDataReference)dr.Clone();
				clone.ParentScene = this;
				dataRefs.Add(clone);
			}
			foreach (VizI2AutoLayout al in vs.autoLayoutList)
			{
				autoLayoutList.Add((VizI2AutoLayout)al.Clone());
			}
			foreach (string roadLabelManager in vs.roadLabelManagerList)
			{
				roadLabelManagerList.Add(roadLabelManager);
			}
			foreach (VizDirector d in vs.directorList)
			{
				VizDirector clone2 = (VizDirector)d.Clone();
				clone2.ParentScene = this;
				directorList.Add(clone2);
			}
			foreach (VizI2Audio a in vs.sortedAudioClips)
			{
				VizI2Audio clone3 = (VizI2Audio)a.Clone();
				clone3.ParentScene = this;
				sortedAudioClips.Add(clone3);
			}
			foreach (VizScroller v in vs.scrollerList)
			{
				VizScroller clone4 = (VizScroller)v.Clone();
				clone4.ParentScene = this;
				scrollerList.Add(clone4);
			}
			foreach (VizPlaylistScroller ps in vs.playlistScrollers)
			{
				VizPlaylistScroller clone5 = (VizPlaylistScroller)ps.Clone();
				clone5.ParentScene = this;
				playlistScrollers.Add(clone5);
			}
			foreach (VizMovie movie in vs.movies)
			{
				movies.Add((VizMovie)movie.Clone());
			}
			foreach (string k in vs.audioClips.Keys)
			{
				List<VizI2Audio> cloneList = new List<VizI2Audio>();
				foreach (VizI2Audio audio in vs.audioClips[k])
				{
					VizI2Audio clone6 = (VizI2Audio)audio.Clone();
					clone6.ParentScene = this;
					cloneList.Add(clone6);
				}
				audioClips.Add(k, cloneList);
			}
			if (vs.audioTracks != null)
			{
				foreach (int k2 in vs.audioTracks.Keys)
				{
					audioTracks.Add(k2, (VizAudioTrack)vs.audioTracks[k2].Clone());
				}
			}
			foreach (VizMinMaxController minMaxController in vs.minMaxControllers)
			{
				minMaxControllers.Add((VizMinMaxController)minMaxController.Clone());
			}
			foreach (VizDataWriter dataWriter in vs.dataWriters)
			{
				dataWriters.Add((VizDataWriter)dataWriter.Clone());
			}
			scenePreload = (VizScenePreload)vs.scenePreload.Clone();
			foreach (VizPausePointController pausePointController in vs.pausePointControllers)
			{
				pausePointControllers.Add((VizPausePointController)pausePointController.Clone());
			}
			sceneTransitionInfo = (VizSceneTransitionInfo)vs.sceneTransitionInfo.Clone();
		}
	}
}
