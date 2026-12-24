using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using System.Xml;
using System;
using ISceneExport;
using SharpSceneExport.DataGraph;

namespace SharpSceneExport
{
	public class SharpSceneExport
	{

		public SharpSceneExport(ISceneExporter sceneExporter)
		{
			this.sceneExporter = sceneExporter;
			nextRef = 0u;
			sequences = new Dictionary<int, Sequence>();
			assets = new Dictionary<string, XmlElement>();
			refs = new Dictionary<string, XmlElement>();
			savedRefs = new Dictionary<int, XmlNode>();
			scrollers = new List<IContainer>();
			errors = new StringBuilder();
			if (!Scene.Valid)
			{
				return;
			}
			string scene_base_path = Scene.Path;
			scene_refs_path = scene_base_path + "_SceneRefs.xml";
			scene_layout_path = scene_base_path + "_SceneLayout.xml";
			scene_datagraph_path = scene_base_path + "_SceneDataGraph.xml";
			scene_preview_path = scene_base_path + "_ScenePreview.jpg";
			scene_dump_path = scene_base_path + "_SceneDump.xml";
			scene_dump_full_path = scene_base_path + "_SceneDump (Full).xml";
			if (!File.Exists(scene_refs_path))
			{
				return;
			}
			try
			{
				XmlDocument old = new XmlDocument();
				using (FileStream fs = new FileStream(scene_refs_path, FileMode.Open, FileAccess.Read, FileShare.Read))
				{
					old.Load(fs);
				}
				XmlNode el = old.SelectSingleNode("SceneRefs/@nextRef");
				if (el == null)
				{
					return;
				}
				nextRef = uint.Parse(el.Value);
				foreach (XmlNode refXmlNode in old.DocumentElement.SelectNodes("Refs/Ref"))
				{
					string name = refXmlNode.Attributes["name"].Value;
					string[] parts = name.Split('.');
					if (parts.Length == 4)
					{
						IContainer refNode = Scene.GetContainer(parts[2]);
						if (refNode != null)
						{
							savedRefs[refNode.Id] = refXmlNode;
						}
					}
				}
			}
			catch (Exception ex)
			{
				SceneExporter.Log("\a");
				SceneExporter.Log(ex.ToString());
			}
		}

		private const string LOG_NAME = "c:\\temp\\VIZRenamePaths.log";

		private Dictionary<int, Sequence> sequences;

		private Dictionary<string, XmlElement> assets;

		private ISceneExporter sceneExporter;

		private uint nextRef;

		private Dictionary<string, XmlElement> refs;

		private Dictionary<int, XmlNode> savedRefs;

		private List<IContainer> scrollers;

		private StringBuilder errors;

		private string scene_refs_path;

		private string scene_layout_path;

		private string scene_preview_path;

		private string scene_datagraph_path;

		private string scene_dump_path;

		private string scene_dump_full_path;

		private string oldPath;

		private string newPath;

		public ISceneExporter SceneExporter
		{
			get
			{
				return sceneExporter;
			}
			set
			{
				sceneExporter = value;
			}
		}

		public IScene Scene => SceneExporter.Scene;

		public string Save(string savedPath, float x, float y, float width, float height)
		{
			sequences.Clear();
			assets.Clear();
			refs.Clear();
			scrollers.Clear();
			errors.Length = 0;
			if (Scene == null || !Scene.Valid)
			{
				return null;
			}
			scene_refs_path = savedPath + "_SceneRefs.xml";
			scene_layout_path = savedPath + "_SceneLayout.xml";
			scene_datagraph_path = savedPath + "_SceneDataGraph.xml";
			scene_preview_path = savedPath + "_ScenePreview.jpg";
			scene_dump_path = savedPath + "_SceneDump.xml";
			scene_dump_full_path = savedPath + "_SceneDump (Full).xml";
			Scene.AddFile(scene_refs_path);
			Scene.AddFile(scene_layout_path);
			Scene.AddFile(scene_datagraph_path);
			XmlDocument scene_refs_document = new XmlDocument();
			XmlDocument scene_layout_document = new XmlDocument();
			XmlElement sceneRefs = scene_refs_document.CreateElement("SceneRefs");
			sceneRefs.SetAttribute("resolution", Resolution.ToString());
			scene_refs_document.AppendChild(sceneRefs);
			ExportMetadata(sceneRefs);
			XmlElement sceneLayout = scene_layout_document.CreateElement("SceneLayout");
			scene_layout_document.AppendChild(sceneLayout);
			XmlElement sceneRefList = CreateChildElement(sceneRefs, "Refs");
			XmlElement staticSceneAssetList = CreateChildElement(sceneRefs, "StaticAssets");
			XmlElement dynamicSceneAssetList = CreateChildElement(sceneRefs, "DynamicAssets");
			XmlElement windowsList = CreateChildElement(sceneLayout, "Windows");
			XmlElement designAutoLayoutsList = CreateChildElement(sceneLayout, "DesignAutoLayouts");
			XmlElement scrollersList = CreateChildElement(sceneLayout, "Scrollers");
			XmlElement audioList = CreateChildElement(sceneLayout, "Audio");
			XmlElement playlistScrollersList = CreateChildElement(sceneLayout, "PlaylistScrollers");
			XmlElement warningPolygonsList = CreateChildElement(sceneLayout, "WarningPolygons");
			XmlElement mapList = CreateChildElement(sceneLayout, "Maps");
			XmlElement movieList = CreateChildElement(sceneLayout, "Movies");
			XmlElement roadLabelManagerList = CreateChildElement(sceneLayout, "RoadLabelManagers");
			XmlElement minMaxControllersList = CreateChildElement(sceneLayout, "MinMaxControllers");
			XmlElement dataWritersList = CreateChildElement(sceneLayout, "DataWriters");
			XmlElement scenePreload = CreateChildElement(sceneLayout, "ScenePreload");
			XmlElement pausePointControllersList = CreateChildElement(sceneLayout, "PausePointControllers");
			sceneRefs.SetAttribute("version", "2.10.6");
			sceneLayout.SetAttribute("version", "1.2.18");
			sceneLayout.SetAttribute("type", "viz");
			IContainer root = Scene.Root;
			if (root != null && root.Valid)
			{
				WalkTree(ConfigDataPointSearch, sceneRefList, root);
				WalkTree(ConfigDataTextSearch, sceneRefList, root);
				WalkTree(ConfigDataImageSearch, sceneRefList, root);
				WalkTree(ConfigDataExternalImageSearch, sceneRefList, root);
				WalkTree(ConfigDataExternalPhotoSearch, sceneRefList, root);
				WalkTree(ConfigSystemSearch, sceneRefList, root);
				WalkTree(ConfigMapSearch, sceneRefList, root);
				WalkTree(ConfigImageClipSearch, sceneRefList, root);
				WalkTree(ConfigStatsSearch, sceneRefList, root);
				WalkTree(ConfigScrollerSearch, sceneRefList, root);
				WalkTree(ConfigMovieSearch, sceneRefList, root);
				WalkTree(ConfigPlaylistScrollerSearch, sceneRefList, root);
				WalkTree(ConfigDataPointDesignSearch, sceneRefList, root);
				WalkTree(ConfigDataTextDesignSearch, sceneRefList, root);
				WalkTree(ConfigDataImageDesignSearch, sceneRefList, root);
				WalkTree(ConfigDataExternalImageDesignSearch, sceneRefList, root);
				WalkTree(ConfigDataExternalPhotoDesignSearch, sceneRefList, root);
				WalkTree(ConfigDesignAutoLayoutSearch, sceneRefList, root);
				WalkTree(ConfigAudioSearch, sceneRefList, root);
				WalkTree(StaticAssetSearch, staticSceneAssetList, root);
				WalkTree(DynamicAssetSearch, dynamicSceneAssetList, root);
				WalkTree(WindowSearch, windowsList, root);
				WalkTree(DesignAutoLayoutSearch, designAutoLayoutsList, root);
				WalkTree(RoadLabelManagerSearch, roadLabelManagerList, root);
				WalkTree(AudioSearch, audioList, root);
				WalkTree(PlaylistScrollerSearch, playlistScrollersList, root);
				WalkTree(WarningPolygonsSearch, warningPolygonsList, root);
				WalkTree(MapSearch, mapList, root);
				WalkTree(MovieSearch, movieList, root);
				WalkTree(ValidateSearch, null, root, lookNext: true);
				ValidateSequences();
				WalkTree(MinMaxControllersSearch, minMaxControllersList, root);
				WalkTree(ConfigDataWriterSearch, dataWritersList, root);
				WalkTree(ScenePreloadSearch, scenePreload, root);
				WalkTree(PausePointControllersSearch, pausePointControllersList, root);
				WalkTree(SceneTransitionInfoSearch, sceneLayout, root);
			}
			string miscData = ExportGraph();
			WriteTimeline(sceneLayout, staticSceneAssetList);
			WriteScrollers(scrollersList);
			WriteBounds(sceneLayout, x, y, width, height);
			foreach (string refKey in refs.Keys)
			{
				IContainer refNode = Scene.GetContainer(refKey);
				savedRefs[refNode.Id] = GetRef(refNode).Clone();
			}
			sceneRefs.SetAttribute("nextRef", nextRef.ToString());
			sceneRefs.SetAttribute("hasErrors", (errors.Length > 0) ? "true" : "false");
			sceneLayout.SetAttribute("hasErrors", (errors.Length > 0) ? "true" : "false");
			string exportVersion = Assembly.GetExecutingAssembly().GetName().Version.ToString();
			string userName = GetUserName();
			string hostName = Environment.MachineName;
			string timestamp = DateTime.UtcNow.ToString("yyyy-MM-dd HH:mm:ss");
			XmlElement refExportList = CreateChildElement(sceneRefs, "Export");
			XmlElement layoutExportList = CreateChildElement(sceneLayout, "Export");
			refExportList.SetAttribute("version", exportVersion);
			layoutExportList.SetAttribute("version", exportVersion);
			refExportList.SetAttribute("user", userName);
			layoutExportList.SetAttribute("user", userName);
			refExportList.SetAttribute("host", hostName);
			layoutExportList.SetAttribute("host", hostName);
			refExportList.SetAttribute("timestamp", timestamp);
			layoutExportList.SetAttribute("timestamp", timestamp);
			scene_refs_document.Save(scene_refs_path);
			scene_layout_document.Save(scene_layout_path);
			if (errors.Length > 0)
			{
				Thread thread = new Thread((ThreadStart)delegate
				{
					MessageBox.Show(errors.ToString(), "I2SceneExport Errors", MessageBoxButtons.OK, MessageBoxIcon.Hand, MessageBoxDefaultButton.Button1, MessageBoxOptions.DefaultDesktopOnly);
				});
				thread.Start();
				errors.Insert(0, "Errors:");
				errors.Append("\n");
			}
			errors.Append("Misc values in use:\n");
			errors.Append(miscData);
			return errors.ToString();
		}

		private string PathName(IContainer node)
		{
			if (node.Parent != null)
			{
				return PathName(node.Parent) + "/" + node.Name;
			}
			return node.Name;
		}

		private void AddError(IContainer node, string type, string error)
		{
			errors.Append($"\t{PathName(node)} ({node.Path}) is not a valid {type}: {error}.\n");
		}

		private void AddError(string error)
		{
			errors.Append($"\t{error}\n");
		}

		public void Dump()
		{
			if (Scene != null && Scene.Valid)
			{
				XmlDocument scene_dump_document = new XmlDocument();
				XmlElement sceneDump = scene_dump_document.CreateElement("SceneDump");
				scene_dump_document.AppendChild(sceneDump);
				IContainer root = Scene.Root;
				WalkTree(Dump, sceneDump, root, lookNext: true);
				scene_dump_document.Save(scene_dump_path);
			}
		}

		public void FixTextures()
		{
			if (Scene != null && Scene.Valid)
			{
				WalkTree(FixTextureSearch, null, Scene.Root, lookNext: true);
			}
		}

		public void DumpFull()
		{
			if (Scene != null && Scene.Valid)
			{
				XmlDocument scene_dump_document = new XmlDocument();
				XmlElement sceneDump = scene_dump_document.CreateElement("SceneDump");
				scene_dump_document.AppendChild(sceneDump);
				XmlElement containers = CreateChildElement(sceneDump, "Containers");
				IContainer root = Scene.Root;
				WalkTree(PluginSearch, containers, root, lookNext: true);
				PluginSearch(sceneDump, Scene);
				scene_dump_document.Save(scene_dump_full_path);
			}
		}

		private void RenamePath(XmlElement parentNode, IContainer node)
		{
			try
			{
				string nodeName = ("Node: " + node.Name).PadRight(26);
				if (node.HasPlugin("Text"))
				{
					string font = node.FontPath.Replace("font/", "FONT*");
					font = (font.Contains(newPath) ? font : font.Replace(oldPath, newPath));
					if (node.SetPluginValue("Text", "font", font))
					{
						Log(nodeName + "   Set Text SUCCESS for " + font);
					}
					else
					{
						Log(nodeName + "   Set Text FAILED for " + font);
					}
				}
				if (node.HasPlugin("Image") || node.HasPlugin("RFXSmoke"))
				{
					object prefix = node.GetPluginValue("DataImage", "Prefix");
					if (prefix != null)
					{
						SetPrefix(node, "DataImage", nodeName, prefix);
					}
					string img = node.Texture.Image.Path;
					string tmp = (img.Contains(newPath) ? img : img.Replace(oldPath, newPath));
					tmp = tmp.Replace("image/", "IMAGE*");
					string cmd = "-1 " + Scene.Name + "*TREE*#" + node.Id + "*IMAGE SET " + tmp;
					if (node.SendCmd(cmd))
					{
						Log(nodeName + "   Set Image SUCCESS for " + cmd);
					}
					else
					{
						Log(nodeName + "   Set Image FAILED for " + cmd);
					}
				}
				if (node.GeomPlugin != "" && node.Texture != null && node.Texture.Image != null)
				{
					string img2 = node.Texture.Image.Path;
					string tmp2 = (img2.Contains(newPath) ? img2 : img2.Replace(oldPath, newPath));
					tmp2 = tmp2.Replace("image/", "IMAGE*");
					string cmd2 = "-1 " + Scene.Name + "*TREE*#" + node.Id + "*TEXTURE*IMAGE SET " + tmp2;
					if (node.SendCmd(cmd2))
					{
						Log(nodeName + "   Set Texture SUCCESS for " + cmd2);
					}
					else
					{
						Log(nodeName + "   Set Texture FAILED for " + cmd2);
					}
				}
				if (node.HasPlugin("Data3DObject"))
				{
					object prefix2 = node.GetPluginValue("Data3DObject", "Prefix");
					if (prefix2 != null)
					{
						SetPrefix(node, "Data3DObject", nodeName, prefix2);
					}
				}
			}
			catch (Exception ex)
			{
				Log("Error: " + ex);
			}
		}

		private void SetPrefix(IContainer node, string pluginName, string nodeName, object prefix)
		{
			string pre = prefix.ToString();
			pre = (pre.Contains(newPath) ? pre : pre.Replace(oldPath, newPath));
			if (node.SetPluginValue(pluginName, "Prefix", pre))
			{
				Log(nodeName + "   Set " + pluginName + " SUCCESS for " + pre);
			}
			else
			{
				Log(nodeName + "   Set " + pluginName + " FAILED for " + pre);
			}
		}

		public string SDPath(string arg_oldPath, string arg_newPath)
		{
			oldPath = arg_oldPath;
			newPath = arg_newPath;
			ResetLog();
			Log("---- STARTING TO RENAME PATHS FOR SCENE " + Scene.Name + " FROM " + arg_oldPath + " TO " + arg_newPath + " ----");
			WalkTree(RenamePath, null, Scene.Root, lookNext: true);
			return errors.ToString();
		}

		private bool NodeVisible(IContainer node)
		{
			if (node.Parent != null)
			{
				if (node.Visible)
				{
					return NodeVisible(node.Parent);
				}
				return false;
			}
			return node.Visible;
		}

		private IContainer NodeOrParentHasPlugin(IContainer node, string pluginName)
		{
			if (node.HasPlugin(pluginName))
			{
				return node;
			}
			if (node.Parent != null)
			{
				return NodeOrParentHasPlugin(node.Parent, pluginName);
			}
			return null;
		}

		private void Dump(XmlElement parentNode, IContainer node)
		{
			XmlElement xmlNode = parentNode.OwnerDocument.CreateElement("Container");
			xmlNode.SetAttribute("name", node.Name);
			xmlNode.SetAttribute("path", node.Path);
			bool valid = false;
			if (node.HasPlugin("Text") && node.HasPlugin("DataText"))
			{
				XmlElement textNode = CreateChildElement(xmlNode, "Text");
				textNode.InnerText = (string)node.GetPluginValue("Text", "text");
				valid = true;
			}
			if (!string.IsNullOrEmpty(node.ImagePath) && node.HasPlugin("DataImage"))
			{
				XmlElement imageNode = CreateChildElement(xmlNode, "Image");
				imageNode.InnerText = node.ImagePath;
				valid = true;
			}
			if (!string.IsNullOrEmpty(node.GeomPath) && node.HasPlugin("Data3DObject"))
			{
				XmlElement geomNode = CreateChildElement(xmlNode, "3DObject");
				geomNode.InnerText = node.GeomPath;
				valid = true;
			}
			if (valid && NodeVisible(node))
			{
				parentNode.AppendChild(xmlNode);
			}
		}

		private XmlElement CreateChildElement(XmlElement parentNode, string name)
		{
			XmlElement childNode = parentNode.OwnerDocument.CreateElement(name);
			parentNode.AppendChild(childNode);
			return childNode;
		}

		private void ValidateSequences()
		{
			foreach (KeyValuePair<int, Sequence> s in sequences)
			{
				if (!s.Value.numbers.Contains(0))
				{
					AddError($"Sequence Group '{s.Key}' is not valid because it is missing a Sequence Number of 1.");
					RemoveSequences(s.Key);
				}
			}
			Dictionary<int, bool> sequenceRebuild = new Dictionary<int, bool>();
			foreach (string refKey in refs.Keys)
			{
				IContainer node = Scene.GetContainer(refKey);
				string seq = GetSequence(node);
				int seqGroup = GetSequenceGroup(node);
				if (seqGroup > 0)
				{
					if (!savedRefs.ContainsKey(node.Id))
					{
						continue;
					}
					XmlNode oldRef = savedRefs[node.Id];
					int oldSeqGroup = GetSequenceGroup(oldRef);
					if (oldSeqGroup > 0)
					{
						string oldSeq = GetSequence(node);
						if (seq != oldSeq)
						{
							sequenceRebuild[seqGroup] = true;
							sequenceRebuild[oldSeqGroup] = true;
						}
					}
					else
					{
						sequenceRebuild[seqGroup] = true;
					}
				}
				else if (savedRefs.ContainsKey(node.Id))
				{
					XmlNode oldRef2 = savedRefs[node.Id];
					int oldSeqGroup2 = GetSequenceGroup(oldRef2);
					if (oldSeqGroup2 > 0)
					{
						sequenceRebuild[oldSeqGroup2] = true;
						string key = GetRefKey(oldRef2);
						refs[refKey].SetAttribute("key", GenerateNodeKey(null, null, IsKeyIndirect(key)));
					}
				}
			}
			foreach (XmlNode oldRef3 in savedRefs.Values)
			{
				string oldSeq2 = GetSequence(oldRef3);
				int oldSeqGroup3 = GetSequenceGroup(oldRef3);
				if (oldSeqGroup3 <= 0)
				{
					continue;
				}
				string key2 = GetRefKey(oldRef3);
				IContainer node2 = GetRefContainer(key2);
				if (node2 == null)
				{
					sequenceRebuild[oldSeqGroup3] = true;
					continue;
				}
				string seq2 = GetSequence(node2);
				int seqGroup2 = GetSequenceGroup(node2);
				if (seqGroup2 > 0 && seq2 != oldSeq2)
				{
					sequenceRebuild[seqGroup2] = true;
					sequenceRebuild[oldSeqGroup3] = true;
				}
			}
			foreach (string refKey2 in refs.Keys)
			{
				IContainer node3 = Scene.GetContainer(refKey2);
				int seqGroup3 = GetSequenceGroup(node3);
				if (sequenceRebuild.ContainsKey(seqGroup3))
				{
					string key3 = GetRefKey(node3);
					refs[refKey2].SetAttribute("key", GenerateNodeKey(null, null, IsKeyIndirect(key3)));
				}
			}
		}

		private void RemoveSequences(int sequenceId)
		{
			string startsWith = sequenceId.ToString() + '.';
			foreach (XmlElement sref in refs.Values)
			{
				XmlAttribute sequence = sref.Attributes["sequence"];
				if (sequence != null && sequence.Value.StartsWith(startsWith))
				{
					sref.RemoveAttribute("sequence");
				}
			}
		}

		private void WriteBounds(XmlElement parentNode, float x, float y, float width, float height)
		{
			parentNode.SetAttribute("screenBoundingBox", $"{x},{y},{width},{height}");
		}

		private void WriteTimeline(XmlElement parentNode, XmlElement parentStaticAssetNode)
		{
			IContainer root = Scene.Root;
			foreach (IDirector director in Scene.Stage.Directors)
			{
				XmlElement directorNode = CreateChildElement(parentNode, "Timeline");
				directorNode.SetAttribute("name", director.Name);
				directorNode.SetAttribute("start", director.Start.ToString());
				directorNode.SetAttribute("duration", director.Duration.ToString());
				foreach (IDirectorEvent evt in director.Events)
				{
					XmlElement eventNode = CreateChildElement(directorNode, "Event");
					eventNode.SetAttribute("type", evt.Type.ToString());
					eventNode.SetAttribute("time", evt.Frame.ToString());
					eventNode.SetAttribute("duration", evt.Duration.ToString());
					eventNode.SetAttribute("name", evt.Name.ToString());
					eventNode.SetAttribute("direction", evt.Direction.ToString());
				}
				if (root != null && root.Valid)
				{
					WalkTree(delegate(XmlElement theDirectorNode, IContainer node)
					{
						IDirector director2 = node.Director;
						if (director2 != null && director2.Name == director.Name)
						{
							XmlElement xmlElement = CreateChildElement(directorNode, "Animation");
							xmlElement.SetAttribute("path", node.Path);
						}
					}, directorNode, root, lookNext: true);
				}
				foreach (IDirectorSoundTrack track in director.Tracks)
				{
					XmlElement eventNode2 = CreateChildElement(directorNode, "Track");
					eventNode2.SetAttribute("channel", track.Channel.ToString());
					XmlElement clipsNode = CreateChildElement(eventNode2, "Clips");
					foreach (IDirectorSoundClip clip in track.Clips)
					{
						XmlElement clipNode = CreateChildElement(clipsNode, "Clip");
						clipNode.SetAttribute("time", clip.Frame.ToString());
						clipNode.SetAttribute("duration", clip.Duration.ToString());
						clipNode.SetAttribute("clipStart", clip.ClipStartOffset.ToString());
						clipNode.SetAttribute("clipEnd", clip.ClipEndOffset.ToString());
						clipNode.InnerText = clip.FileName;
						if (!string.IsNullOrEmpty(clip.FileName))
						{
							AddStaticAsset(parentStaticAssetNode, clip.FileName, null);
						}
					}
				}
			}
		}

		private void WindowSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2Window"))
			{
				XmlElement windowNode = CreateChildElement(parentNode, "Window");
				windowNode.SetAttribute("id", node.Name);
				windowNode.SetAttribute("path", node.Path);
				if (!string.IsNullOrEmpty(node.DynamicTextureScenePath))
				{
					windowNode.SetAttribute("type", "texture");
				}
			}
		}

		private void ConfigDesignAutoLayoutSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2DesignAutoLayout"))
			{
				return;
			}
			if (Scene.HasPlugin("LabelManager"))
			{
				string mapKey = null;
				for (IContainer parentMapNode = node.Parent; parentMapNode != null; parentMapNode = parentMapNode.Parent)
				{
					string parentDataType = GetRefDataType(parentMapNode);
					if (!string.IsNullOrEmpty(parentDataType) && parentDataType.ToLower() == "localmapview")
					{
						mapKey = GetRefName(parentMapNode);
						break;
					}
				}
				if (string.IsNullOrEmpty(mapKey))
				{
					AddError(node, "I2DesignAutoLayout", "must be under an I2Map");
					return;
				}
				_ = (int)node.GetPluginValue("I2DesignAutoLayout", "LayoutFrame");
				string type = "LocalMapLayout";
				string key = GenerateNodeKey(node, type);
				string name = ObjectName(node, "DesignAutoLayout", key);
				string geoRefType = GeoRefType(node);
				AddRef(parentNode, node, name, key, "Map Properties", type, noLookupRequired: false, geoRefType, null, configurable: true)?.SetAttribute("linkedMap", mapKey);
			}
			else
			{
				AddError(node, "I2DesignAutoLayout", "missing Scene LabelManager plugin");
			}
		}

		private void DesignAutoLayoutSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2DesignAutoLayout"))
			{
				string dataType = GetRefDataType(node);
				if (!string.IsNullOrEmpty(dataType) && dataType.ToLower() == "localmaplayout")
				{
					int layoutFrame = (int)node.GetPluginValue("I2DesignAutoLayout", "LayoutFrame");
					XmlElement autoLayoutNode = CreateChildElement(parentNode, "DesignAutoLayout");
					autoLayoutNode.SetAttribute("path", node.Path);
					autoLayoutNode.SetAttribute("layoutFrame", layoutFrame.ToString());
				}
			}
		}

		private void RoadLabelManagerSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2RoadLabelManager"))
			{
				if (Scene.HasPlugin("LabelManager"))
				{
					XmlElement autoLayoutNode = CreateChildElement(parentNode, "RoadLabelManager");
					autoLayoutNode.SetAttribute("path", node.Path);
				}
				else
				{
					AddError(node, "I2RoadLabelManager", "missing Scene LabelManager plugin");
				}
			}
		}

		private void ConfigAudioSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2Audio"))
			{
				string type;
				string shortType;
				switch ((int)node.GetPluginValue("I2Audio", "Mode"))
				{
				case 0:
				case 3:
					return;
				case 1:
					type = "LocalSingleClipAudio";
					shortType = "SingleClipAudio";
					break;
				default:
					type = "LocalMultipleClipAudio";
					shortType = "MultipleClipAudio";
					break;
				}
				string key = GenerateNodeKey(node, type);
				string name = ObjectName(node, shortType, key);
				string geoRefType = GeoRefType(node);
				string desc = (string)node.GetPluginValue("I2Audio", "Description");
				if (string.IsNullOrEmpty(desc))
				{
					desc = node.Name;
				}
				AddRef(parentNode, node, name, key, desc, type, noLookupRequired: true, geoRefType, null, configurable: true)?.SetAttribute("catalogRoot", "audio");
			}
		}

		private int GetDirectorIndex(string name)
		{
			int idx = Scene.Stage.Directors.Count;
			foreach (IDirector d in Scene.Stage.Directors)
			{
				if (d.Name == name)
				{
					return idx;
				}
			}
			return -1;
		}

		private IDirectorEvent GetDirectorEvent(int director, int eventIndex)
		{
			if (Scene.Stage.Directors.Count < director)
			{
				return null;
			}
			IList<IDirectorEvent> events = Scene.Stage.Directors[director].Events;
			if (events == null || events.Count < eventIndex)
			{
				return null;
			}
			return Scene.Stage.Directors[director].Events[eventIndex];
		}

		private IDirectorEvent GetDirectorEvent(int director, string eventName)
		{
			if (Scene.Stage.Directors.Count < director)
			{
				return null;
			}
			IList<IDirectorEvent> events = Scene.Stage.Directors[director].Events;
			if (events == null)
			{
				return null;
			}
			foreach (IDirectorEvent e in events)
			{
				if (e.Name == eventName)
				{
					return e;
				}
			}
			return null;
		}

		private int GetDirectorEventIndex(int director, string eventName)
		{
			if (Scene.Stage.Directors.Count < director)
			{
				return -1;
			}
			IList<IDirectorEvent> events = Scene.Stage.Directors[director].Events;
			if (events == null)
			{
				return -1;
			}
			for (int i = 0; i < events.Count; i++)
			{
				if (events[i].Name == eventName)
				{
					return i;
				}
			}
			return -1;
		}

		private void AudioSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2Audio"))
			{
				return;
			}
			int mode = (int)node.GetPluginValue("I2Audio", "Mode");
			IContainer dataPoint;
			string refName;
			switch (mode)
			{
			case 0:
				dataPoint = (IContainer)node.GetPluginValue("I2Audio", "DataPointContainer");
				if (dataPoint == null)
				{
					AddError(node, "I2Audio", "missing Data Point Container value");
					return;
				}
				if (!dataPoint.HasPlugin("I2DataPoint"))
				{
					AddError(node, "I2Audio", "Data Point Container is not an I2DataPoint");
					return;
				}
				refName = GetRefName(dataPoint);
				if (string.IsNullOrEmpty(refName))
				{
					AddError(node, "I2Audio", "Data Point Container value is not a data reference");
					return;
				}
				break;
			case 3:
				dataPoint = (IContainer)node.GetPluginValue("I2Audio", "DataPointContainer");
				if (!dataPoint.HasPlugin("DataObject"))
				{
					AddError(node, "I2Audio", "Data Container must contain DataObject for Text To Speech");
					return;
				}
				refName = GetRefName(dataPoint);
				if (string.IsNullOrEmpty(refName))
				{
					AddError(node, "I2Audio", "Data Point Container value is not a data reference");
					return;
				}
				GetRefTemplate(dataPoint);
				if (GetRefTemplate(dataPoint))
				{
					string key = GetRefKey(dataPoint);
					if (key.Length == 0)
					{
						key = "0";
					}
					refName = refName + "." + key;
				}
				break;
			default:
				dataPoint = node;
				refName = GetRefName(dataPoint);
				if (string.IsNullOrEmpty(refName))
				{
					AddError(node, "I2Audio", "I2Audio is not a data reference");
					return;
				}
				break;
			}
			string refType = GetRefDataType(dataPoint);
			if (string.IsNullOrEmpty(refType) || !refType.ToLower().EndsWith("audio"))
			{
				AddError(node, "I2Audio", "I2Audio reference is not an Audio data reference");
				return;
			}
			int whenToStart = (int)node.GetPluginValue("I2Audio", "WhenToStart");
			int whenToEndIntro = (int)node.GetPluginValue("I2Audio", "WhenToEndIntro");
			int whenToEndPause = (int)node.GetPluginValue("I2Audio", "WhenToEndPause");
			bool includeTransitionAfter = (bool)node.GetPluginValue("I2Audio", "IncludeTransitionAfter");
			int startFrame = 0;
			int endFrame = 0;
			if (whenToStart == 1)
			{
				string startEvent = (string)node.GetPluginValue("I2Audio", "PausePointName");
				if (string.IsNullOrEmpty(startEvent))
				{
					AddError(node, "I2Audio", "Start Point Name is empty");
					return;
				}
				IDirectorEvent e = GetDirectorEvent(0, startEvent);
				if (e == null)
				{
					AddError(node, "I2Audio", $"Start Point Name: {startEvent} was not found in Default director");
					return;
				}
				startFrame = (int)e.Frame;
				if (whenToEndPause == 0)
				{
					endFrame = startFrame;
				}
				else
				{
					string endEvent = (string)node.GetPluginValue("I2Audio", "EndPointName");
					if (string.IsNullOrEmpty(endEvent))
					{
						AddError(node, "I2Audio", "End Point Name is empty");
						return;
					}
					int eIdx = GetDirectorEventIndex(0, endEvent);
					if (eIdx < 0)
					{
						AddError(node, "I2Audio", $"End Point Name: {endEvent} was not found in Default director");
						return;
					}
					if (includeTransitionAfter)
					{
						e = GetDirectorEvent(0, eIdx + 1);
						endFrame = (int)((e == null) ? (Scene.Stage.Directors[0].Duration - 1) : (e.Frame - 1));
					}
					else
					{
						e = GetDirectorEvent(0, eIdx);
						endFrame = (int)e.Frame;
					}
				}
			}
			else if (whenToEndIntro == 0)
			{
				string endEvent2 = (string)node.GetPluginValue("I2Audio", "EndPointName");
				if (string.IsNullOrEmpty(endEvent2))
				{
					AddError(node, "I2Audio", "End Point Name is empty");
					return;
				}
				IDirectorEvent e2 = GetDirectorEvent(0, endEvent2);
				if (e2 == null)
				{
					AddError(node, "I2Audio", $"End Point Name: {endEvent2} was not found in Default director");
					return;
				}
				endFrame = (int)((!includeTransitionAfter) ? (e2.Frame - 1) : e2.Frame);
			}
			else
			{
				endFrame = (int)(Scene.Stage.Directors[0].Duration - 1);
				if (endFrame == -1)
				{
					endFrame = 0;
				}
			}
			int track = (int)node.GetPluginValue("I2Audio", "AudioTrack");
			int delay = (int)node.GetPluginValue("I2Audio", "InitialDelayFrames");
			int extra = (int)node.GetPluginValue("I2Audio", "ExtraLeadOutFrames");
			float level = (float)node.GetPluginValue("I2Audio", "AudioLevel");
			float balance = (float)node.GetPluginValue("I2Audio", "AudioBalance");
			float mix = (float)node.GetPluginValue("I2Audio", "InputAudioMix");
			bool allowClipTruncate = (bool)node.GetPluginValue("I2Audio", "AllowClipTruncate");
			startFrame += delay;
			endFrame -= extra;
			XmlElement audioNode = CreateChildElement(parentNode, "Audio");
			audioNode.SetAttribute("path", node.Path);
			audioNode.SetAttribute("refName", refName);
			audioNode.SetAttribute("startFrame", startFrame.ToString());
			audioNode.SetAttribute("endFrame", endFrame.ToString());
			audioNode.SetAttribute("track", track.ToString());
			audioNode.SetAttribute("level", level.ToString());
			audioNode.SetAttribute("mix", mix.ToString());
			audioNode.SetAttribute("balance", balance.ToString());
			audioNode.SetAttribute("truncate", allowClipTruncate.ToString());
			audioNode.SetAttribute("mode", mode.ToString());
		}

		private XmlElement ConfigDataObject(XmlElement parentNode, IContainer node, string pluginType, string type, bool noLookupRequired, bool canHaveAudio, bool canHaveSequence)
		{
			return ConfigDataObject(parentNode, node, pluginType, type, noLookupRequired, canHaveAudio, canHaveSequence, "DataObject", null);
		}

		private XmlElement ConfigDataObject(XmlElement parentNode, IContainer node, string pluginType, string type, bool noLookupRequired, bool canHaveAudio, bool canHaveSequence, string renderControllerType)
		{
			return ConfigDataObject(parentNode, node, pluginType, type, noLookupRequired, canHaveAudio, canHaveSequence, renderControllerType, null);
		}

		private XmlElement ConfigDataObject(XmlElement parentNode, IContainer node, string pluginType, string type, bool noLookupRequired, bool canHaveAudio, bool canHaveSequence, string renderControllerType, string key)
		{
			if (node.HasPlugin(pluginType))
			{
				if (!node.HasPlugin("DataObject"))
				{
					AddError(node, pluginType, "missing required DataObject plugin");
					return null;
				}
				if (!node.HasPlugin("ControlDPObject"))
				{
					AddError(node, pluginType, "missing required ControlDPObject plugin");
					return null;
				}
				string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
				string desc = (string)node.GetPluginValue("ControlDPObject", "description");
				bool configurable = false;
				if (string.IsNullOrEmpty(key))
				{
					configurable = true;
					key = GenerateNodeKey(node, dataType);
				}
				string name = ObjectName(node, renderControllerType, key);
				string geoRefType = GeoRefType(node);
				if (node.HasPlugin("WPoint") || dataType.ToLower() == "weatherpoint")
				{
					AddError(node, pluginType, "should not be a weather point");
					return null;
				}
				if (dataType.ToLower().EndsWith("audio"))
				{
					if (!canHaveAudio)
					{
						AddError(node, pluginType, "can not use an Audio dataType");
						return null;
					}
					IContainer i2Audio = null;
					IContainer root = Scene.Root;
					WalkTree(delegate(XmlElement nullNode, IContainer audioNode)
					{
						if (audioNode.HasPlugin("I2Audio"))
						{
							IContainer container = (IContainer)audioNode.GetPluginValue("I2Audio", "DataPointContainer");
							int num = (int)audioNode.GetPluginValue("I2Audio", "Mode");
							if ((num == 0 || num == 3) && container != null && container.Path == node.Path)
							{
								i2Audio = audioNode;
							}
						}
					}, null, root, lookNext: true);
					if (i2Audio == null)
					{
						AddError(node, pluginType, "can not use an Audio dataType without using a corresponding I2Audio plugin");
						return null;
					}
				}
				string sequence = null;
				if (canHaveSequence && (bool)node.GetPluginValue(pluginType, "UseSequence"))
				{
					int sequenceGroup = (int)node.GetPluginValue(pluginType, "SequenceGroup");
					int sequenceNum = (int)node.GetPluginValue(pluginType, "SequenceNum") - 1;
					Sequence s;
					if (sequences.ContainsKey(sequenceGroup))
					{
						s = sequences[sequenceGroup];
						if (s.dataType != dataType)
						{
							AddError(node, pluginType, "dataType doesn't match Sequence Group dataType");
							return null;
						}
					}
					else
					{
						s = new Sequence();
						s.dataType = dataType;
						sequences[sequenceGroup] = s;
					}
					if (s.numbers.Contains(sequenceNum))
					{
						AddError(node, pluginType, "Sequence Number already in use in Sequence Group");
						return null;
					}
					s.numbers.Add(sequenceNum);
					sequence = $"{sequenceGroup}.{sequenceNum}";
				}
				return AddRef(parentNode, node, name, key, desc, dataType, noLookupRequired, geoRefType, sequence, configurable);
			}
			return null;
		}

		private XmlElement ConfigDataObjectDesign(XmlElement parentNode, IContainer node, string pluginType, bool noLookupRequired)
		{
			if (node.HasPlugin(pluginType))
			{
				if (!node.HasPlugin("DataObject"))
				{
					AddError(node, pluginType, "missing required DataObject plugin");
					return null;
				}
				if (!node.HasPlugin("ControlDPObject"))
				{
					AddError(node, pluginType, "missing required ControlDPObject plugin");
					return null;
				}
				IContainer target = (IContainer)node.GetPluginValue(pluginType, "DesignTargetContainer");
				if (target == null)
				{
					AddError(node, pluginType, "missing Design Target Container value");
					return null;
				}
				string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
				string key = GenerateNodeKey(node, dataType);
				string name = ObjectName(node, "DataObject", key);
				string templateName = TemplateName(target, node);
				string geoRefType = GeoRefType(node);
				if (node.HasPlugin("WPoint") || dataType.ToLower() == "weatherpoint")
				{
					AddError(node, pluginType, "should not be a weather point");
					return null;
				}
				string desc = $"Map Design ({node.Name})";
				return AddRef(parentNode, node, name, key, desc, dataType, noLookupRequired, geoRefType, null, configurable: true, templateName);
			}
			return null;
		}

		private void ConfigDataPointSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataObject(parentNode, node, "I2DataPoint", "loc", noLookupRequired: false, canHaveAudio: true, canHaveSequence: true);
		}

		private void ConfigSystemSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataObject(parentNode, node, "I2System", "system", noLookupRequired: false, canHaveAudio: false, canHaveSequence: false, "DataObject", "system");
		}

		private void ConfigDataTextSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2Text"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2Text", "missing required DataObject plugin");
				return;
			}
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			string dtype = dataType.ToLower();
			switch (dtype)
			{
			case "localtextlabel":
			case "localsystem":
			case "localevent":
			case "localbackgroundimage":
			case "localaddealertag":
			{
				bool allowNewLine = (bool)node.GetPluginValue("I2Text", "AllowNewLine");
				ConfigDataObject(parentNode, node, "I2Text", "text", dtype != "localevent" && dtype != "localbackgroundimage" && dtype != "localaddealertag", canHaveAudio: false, canHaveSequence: false)?.SetAttribute("allowNewLine", allowNewLine ? "true" : "false");
				break;
			}
			default:
				AddError(node, "I2Text", "DataObject is not of type \"LocalTextLabel\", \"LocalSystem\", \"LocalEvent\", \"LocalBackgroundImage\", or \"LocalAdDealerTag\".");
				break;
			}
		}

		private void ConfigDataWriterSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2DataWriter"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2DataWriter", "missing required DataObject plugin");
				return;
			}
			string sourceDataType = (string)node.GetPluginValue("I2DataWriter", "SourceDataType");
			string sourceDataField = (string)node.GetPluginValue("I2DataWriter", "SourceDataField");
			string targetDataType = (string)node.GetPluginValue("I2DataWriter", "TargetDataType");
			string targetDataField = (string)node.GetPluginValue("I2DataWriter", "TargetDataField");
			if (string.IsNullOrEmpty(sourceDataType))
			{
				AddError(node, "I2DataWriter", "Source Data Type Name is empty");
				return;
			}
			if (string.IsNullOrEmpty(sourceDataField))
			{
				AddError(node, "I2DataWriter", "Source Data Field Name is empty");
				return;
			}
			if (string.IsNullOrEmpty(targetDataType))
			{
				AddError(node, "I2DataWriter", "Target Data Type Name is empty");
				return;
			}
			if (string.IsNullOrEmpty(targetDataField))
			{
				AddError(node, "I2DataWriter", "Target Data Field Name is empty");
				return;
			}
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			string dtype = dataType.ToLower();
			if (dtype != sourceDataType.ToLower())
			{
				AddError(node, "I2DataWriter", "DataObject type does not match Source Data Type Name");
				return;
			}
			XmlElement dataWriterNode = CreateChildElement(parentNode, "DataWriter");
			dataWriterNode.SetAttribute("path", node.Path);
			dataWriterNode.SetAttribute("sourceDataType", sourceDataType);
			dataWriterNode.SetAttribute("sourceDataField", sourceDataField);
			dataWriterNode.SetAttribute("targetDataType", targetDataType);
			dataWriterNode.SetAttribute("targetDataField", targetDataField);
		}

		private void ScenePreloadSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2ScenePreload"))
			{
				bool useStartTime = (bool)node.GetPluginValue("I2ScenePreload", "UseStartTime");
				XmlElement scenePreloadNode = CreateChildElement(parentNode, "ScenePreload");
				scenePreloadNode.SetAttribute("path", node.Path);
				scenePreloadNode.SetAttribute("useStartTime", useStartTime.ToString());
			}
		}

		private void ConfigStatsSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2Stats"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2Stats", "missing required DataObject plugin");
				return;
			}
			IContainer imageSeqNode = (IContainer)node.GetPluginValue("I2Stats", "ImageClipContainer");
			if (imageSeqNode == null)
			{
				AddError(node, "I2Stats", "Image Clip Container not valid");
				return;
			}
			string imageSeqKey = GetRefKey(imageSeqNode);
			string imageSeqName = GetRefName(imageSeqNode);
			if (string.IsNullOrEmpty(imageSeqKey) || string.IsNullOrEmpty(imageSeqName) || !imageSeqName.StartsWith("ImageClip"))
			{
				AddError(node, "I2Stats", "Image Clip Container is not a valid I2ImageSequence");
				return;
			}
			string seqType = (string)imageSeqNode.GetPluginValue("I2ImageSequence", "SequenceType");
			if (string.IsNullOrEmpty(seqType))
			{
				AddError(node, "I2Stats", "Image Clip Container is not a valid I2ImageSequence");
				return;
			}
			string targetType = "LocalImageSequenceStats";
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			if (dataType.ToLower() == targetType.ToLower())
			{
				ConfigDataObject(parentNode, node, "I2Stats", "stats", noLookupRequired: false, canHaveAudio: false, canHaveSequence: false, "DataObject", imageSeqKey)?.SetAttribute("subType", seqType);
			}
			else
			{
				AddError(node, "I2Stats", $"DataObject is not of type \"{targetType}\"");
			}
		}

		private void ConfigDataPointDesignSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataObjectDesign(parentNode, node, "I2DataPointDesign", noLookupRequired: false);
		}

		private void ConfigDataTextDesignSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2TextDesign"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2TextDesign", "missing required DataObject plugin");
				return;
			}
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			if (dataType.ToLower() == "localtextlabel")
			{
				bool allowNewLine = (bool)node.GetPluginValue("I2TextDesign", "AllowNewLine");
				ConfigDataObjectDesign(parentNode, node, "I2TextDesign", noLookupRequired: true)?.SetAttribute("allowNewLine", allowNewLine ? "true" : "false");
			}
			else
			{
				AddError(node, "I2TextDesign", "DataObject is not of type \"LocalTextLabel\"");
			}
		}

		private bool DataImagePluginSearch(IContainer node, bool allowData3dObject, out string catalogRoot, out string catalogDirectory)
		{
			string foundCatalogRoot = null;
			string foundCatalogDirectory = null;
			WalkTree(delegate(XmlElement childParentNode, IContainer childNode)
			{
				if (childNode.HasPlugin("DataImage"))
				{
					foundCatalogRoot = "image";
					foundCatalogDirectory = (string)childNode.GetPluginValue("DataImage", "Prefix");
				}
				else if (allowData3dObject && childNode.HasPlugin("Data3DObject"))
				{
					foundCatalogRoot = "geom";
					foundCatalogDirectory = (string)childNode.GetPluginValue("Data3DObject", "Prefix");
				}
			}, null, node, lookNext: false);
			catalogRoot = foundCatalogRoot;
			catalogDirectory = foundCatalogDirectory;
			return !string.IsNullOrEmpty(catalogRoot);
		}

		private void ConfigDataImageDesignSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2ImageDesign"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2ImageDesign", "missing required DataObject plugin");
				return;
			}
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			if (dataType.ToLower() == "localimage")
			{
				if (DataImagePluginSearch(node, allowData3dObject: true, out var catalogRoot, out var catalogDirectory))
				{
					if (string.IsNullOrEmpty(catalogDirectory) || !catalogDirectory.EndsWith("/"))
					{
						AddError(node, "I2ImageDesign", string.Format("DataImage or Data3DObject prefix '{0}' does not end with '/'", (catalogDirectory != null) ? catalogDirectory : ""));
						return;
					}
					XmlElement xmlRef = ConfigDataObjectDesign(parentNode, node, "I2ImageDesign", noLookupRequired: true);
					if (xmlRef != null)
					{
						xmlRef.SetAttribute("catalogRoot", catalogRoot);
						xmlRef.SetAttribute("catalogDirectory", catalogDirectory);
					}
				}
				else
				{
					AddError(node, "I2ImageDesign", "DataImage or Data3DObject plugins was not found on any child containers");
				}
			}
			else
			{
				AddError(node, "I2ImageDesign", "DataObject is not of type \"LocalImage\"");
			}
		}

		private void ConfigDataImageSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2Image"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2Image", "missing required DataObject plugin");
				return;
			}
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			if (dataType.ToLower() == "localimage")
			{
				if (DataImagePluginSearch(node, allowData3dObject: true, out var catalogRoot, out var catalogDirectory))
				{
					if (string.IsNullOrEmpty(catalogDirectory) || !catalogDirectory.EndsWith("/"))
					{
						AddError(node, "I2Image", string.Format("DataImage or Data3DObject prefix '{0}' does not end with '/'", (catalogDirectory != null) ? catalogDirectory : ""));
						return;
					}
					XmlElement xmlRef = ConfigDataObject(parentNode, node, "I2Image", "image", noLookupRequired: true, canHaveAudio: false, canHaveSequence: false);
					if (xmlRef != null)
					{
						xmlRef.SetAttribute("catalogRoot", catalogRoot);
						xmlRef.SetAttribute("catalogDirectory", catalogDirectory);
					}
				}
				else
				{
					AddError(node, "I2Image", "DataImage or Data3DObject plugins was not found on any child containers");
				}
			}
			else if (!(dataType.ToLower() == "localevent"))
			{
				AddError(node, "I2Image", "DataObject is not of type \"LocalImage\" or type \"LocalEvent\"");
			}
		}

		private void ConfigDataExternalImageSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataBaseExternalImageSearch(parentNode, node, "I2ExternalImage", "LocalExternalImage", "externalimage", noLookupRequired: true);
		}

		private void ConfigDataExternalPhotoSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataBaseExternalImageSearch(parentNode, node, "I2ExternalPhoto", "LocalExternalPhoto", "externalphoto", noLookupRequired: false);
		}

		private void ConfigDataBaseExternalImageSearch(XmlElement parentNode, IContainer node, string type, string dataType, string key, bool noLookupRequired)
		{
			if (!node.HasPlugin(type))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, type, "missing required DataObject plugin");
				return;
			}
			int maxWidth = (int)node.GetPluginValue(type, "MaxWidth");
			int maxHeight = (int)node.GetPluginValue(type, "MaxHeight");
			int minWidth = (int)node.GetPluginValue(type, "MinWidth");
			int minHeight = (int)node.GetPluginValue(type, "MinHeight");
			string dataObjectType = (string)node.GetPluginValue("DataObject", "TypeStr");
			if (dataObjectType.ToLower() == dataType.ToLower())
			{
				if (DataImagePluginSearch(node, allowData3dObject: false, out var _, out var catalogDirectory))
				{
					if (!string.IsNullOrEmpty(catalogDirectory))
					{
						AddError(node, type, "DataImage prefix should be empty");
						return;
					}
					XmlElement xmlRef = ConfigDataObject(parentNode, node, type, key, noLookupRequired, canHaveAudio: false, canHaveSequence: false, "ExternalImage");
					if (xmlRef != null)
					{
						xmlRef.SetAttribute("maxSize", $"{maxWidth},{maxHeight}");
						xmlRef.SetAttribute("minSize", $"{minWidth},{minHeight}");
						xmlRef.SetAttribute("catalogRoot", "externalimage");
					}
				}
				else
				{
					AddError(node, type, "DataImage plugin was not found on any child containers");
				}
			}
			else
			{
				AddError(node, type, "DataObject is not of type \"" + dataType + "\"");
			}
		}

		private void ConfigDataExternalImageDesignSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataBaseExternalImageDesignSearch(parentNode, node, "I2ExternalImageDesign", "LocalExternalImage", "externalimage");
		}

		private void ConfigDataExternalPhotoDesignSearch(XmlElement parentNode, IContainer node)
		{
			ConfigDataBaseExternalImageDesignSearch(parentNode, node, "I2ExternalPhotoDesign", "LocalExternalPhoto", "externalphoto");
		}

		private void ConfigDataBaseExternalImageDesignSearch(XmlElement parentNode, IContainer node, string type, string dataType, string key)
		{
			if (!node.HasPlugin(type))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, type, "missing required DataObject plugin");
				return;
			}
			int maxWidth = (int)node.GetPluginValue(type, "MaxWidth");
			int maxHeight = (int)node.GetPluginValue(type, "MaxHeight");
			int minWidth = (int)node.GetPluginValue(type, "MinWidth");
			int minHeight = (int)node.GetPluginValue(type, "MinHeight");
			string dataObjectType = (string)node.GetPluginValue("DataObject", "TypeStr");
			if (dataObjectType.ToLower() == dataType.ToLower())
			{
				if (DataImagePluginSearch(node, allowData3dObject: false, out var _, out var catalogDirectory))
				{
					if (!string.IsNullOrEmpty(catalogDirectory))
					{
						AddError(node, type, "DataImage prefix should be empty");
						return;
					}
					XmlElement xmlRef = ConfigDataObjectDesign(parentNode, node, type, noLookupRequired: true);
					if (xmlRef != null)
					{
						xmlRef.SetAttribute("maxSize", $"{maxWidth},{maxHeight}");
						xmlRef.SetAttribute("minSize", $"{minWidth},{minHeight}");
						xmlRef.SetAttribute("catalogRoot", "externalimage");
					}
				}
				else
				{
					AddError(node, type, "DataImage plugin was not found on any child containers");
				}
			}
			else
			{
				AddError(node, type, "DataObject is not of type \"" + dataType + "\"");
			}
		}

		private void ConfigScrollerSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2Scroller"))
			{
				return;
			}
			if (!node.HasPlugin("Scroller"))
			{
				AddError(node, "I2Scroller", "missing required Scroller plugin");
				return;
			}
			IContainer scrollElementDesign = (IContainer)node.GetPluginValue("I2Scroller", "ScrollElementDesignContainer");
			IContainer linkedObject = (IContainer)node.GetPluginValue("I2Scroller", "LinkedObjectContainer");
			IContainer ttsObject = (IContainer)node.GetPluginValue("I2Scroller", "TextToSpeechObjectContainer");
			if (scrollElementDesign == null)
			{
				AddError(node, "I2Scroller", "missing Scroll Element Design Container value");
				return;
			}
			if (!scrollElementDesign.HasPlugin("I2ScrollElementDesign"))
			{
				AddError(scrollElementDesign, "I2ScrollElementDesign", "missing I2ScrollElementDesign plugin");
				return;
			}
			if (!scrollElementDesign.HasPlugin("DataObject"))
			{
				AddError(scrollElementDesign, "I2ScrollElementDesign", "missing DataObject plugin");
				return;
			}
			string fieldName = (string)scrollElementDesign.GetPluginValue("DataObject", "FieldName");
			if (!string.IsNullOrEmpty(fieldName))
			{
				AddError(scrollElementDesign, "I2ScrollElementDesign", "DataObject fieldName should be empty");
				return;
			}
			string typeStr = (string)scrollElementDesign.GetPluginValue("DataObject", "TypeStr");
			if (string.IsNullOrEmpty(typeStr))
			{
				AddError(scrollElementDesign, "I2ScrollElementDesign", "missing DataObject TypeStr value");
				return;
			}
			IContainer dataTable = (IContainer)scrollElementDesign.GetPluginValue("I2ScrollElementDesign", "DataTableContainer");
			if (dataTable == null)
			{
				AddError(scrollElementDesign, "I2ScrollElementDesign", "missing Data Table Container value");
				return;
			}
			string tableName = (string)dataTable.GetPluginValue("DataTable", "TableName");
			string tableTypeStr = (string)dataTable.GetPluginValue("DataTable", "TypeStr");
			if (string.IsNullOrEmpty(tableName))
			{
				AddError(dataTable, "DataTable", "missing TableName value");
				return;
			}
			if (string.IsNullOrEmpty(tableTypeStr))
			{
				AddError(dataTable, "DataTable", "missing TypeStr value");
				return;
			}
			if (typeStr != tableTypeStr)
			{
				AddError(scrollElementDesign, "I2ScrollElementDesign", $"DataObject TypeStr '{typeStr}' and DataTable TypeStr '{tableTypeStr}' don't match");
				return;
			}
			if (linkedObject != null)
			{
				IContainer linkedObjectDataTable = (IContainer)linkedObject.GetPluginValue("I2ScrollerLinkedObject", "DataTableContainer");
				if (linkedObjectDataTable == null)
				{
					AddError(linkedObject, "I2ScrollerLinkedObject", "missing Data Table Container value");
					return;
				}
				string linkedObjectTypeStr = (string)linkedObject.GetPluginValue("DataObject", "TypeStr");
				if (string.IsNullOrEmpty(linkedObjectTypeStr))
				{
					AddError(linkedObject, "I2ScrollerLinkedObject", "missing DataObject TypeStr value");
					return;
				}
				if (typeStr != linkedObjectTypeStr)
				{
					AddError(linkedObject, "I2ScrollerLinkedObject", $"DataObject TypeStr '{typeStr}' and LinkedObject TypeStr '{linkedObjectTypeStr}' don't match");
					return;
				}
				if (dataTable.Path != linkedObjectDataTable.Path)
				{
					AddError(linkedObject, "I2ScrollerLinkedObject", "I2ScrollElementDesign and I2ScrollerLinkedObject DataTables don't match");
					return;
				}
			}
			if (ttsObject != null)
			{
				if (!ttsObject.HasPlugin("I2Audio"))
				{
					AddError(ttsObject, "TextToSpeechObject", "TextToSpeechObject must have an I2Audio");
					return;
				}
				int ttsAudioMode = (int)ttsObject.GetPluginValue("I2Audio", "Mode");
				if (ttsAudioMode != 3)
				{
					AddError(ttsObject, "TextToSpeechObject", "I2Audio must be set to Text To Speech");
					return;
				}
			}
			string refTemplateName = TemplateName(node, scrollElementDesign);
			string refName = string.Format("{0}.{1}.{2}.{3}", "DataTable", tableName, scrollElementDesign.Path, scrollElementDesign.Name);
			string refKey = string.Empty;
			bool configurable = false;
			bool noLookupRequired = false;
			if (typeStr != "LocalBulletinCrawl" && typeStr != "LocalBulletinCrawlAudio")
			{
				refKey = GenerateNodeKey(scrollElementDesign, typeStr);
				configurable = true;
				noLookupRequired = typeStr == "LocalTextLabel" || typeStr == "LocalImage";
			}
			string maxItems = "-1";
			if (typeStr == "LocalEvent")
			{
				maxItems = "1";
			}
			AddRef(parentNode, scrollElementDesign, refName, refKey, scrollElementDesign.Name, typeStr, noLookupRequired, null, null, configurable, refTemplateName, null, maxItems);
			if (linkedObject != null)
			{
				XmlElement linkedXmlRef = AddRef(parentNode, linkedObject, refName, refKey, linkedObject.Name, typeStr, noLookupRequired, null, null, configurable, refTemplateName, null, maxItems);
				linkedXmlRef.ParentNode.RemoveChild(linkedXmlRef);
			}
			scrollers.Add(node);
		}

		private void WriteScrollers(XmlElement parentNode)
		{
			foreach (IContainer node in scrollers)
			{
				IContainer scrollElementDesign = (IContainer)node.GetPluginValue("I2Scroller", "ScrollElementDesignContainer");
				IContainer linkedObject = (IContainer)node.GetPluginValue("I2Scroller", "LinkedObjectContainer");
				IContainer ttsObject = (IContainer)node.GetPluginValue("I2Scroller", "TextToSpeechObjectContainer");
				if (scrollElementDesign == null)
				{
					continue;
				}
				string typeStr = (string)scrollElementDesign.GetPluginValue("DataObject", "TypeStr");
				if (!string.IsNullOrEmpty(typeStr))
				{
					int imode = (int)node.GetPluginValue("Scroller", "mode");
					int imode2 = (int)node.GetPluginValue("I2Scroller", "Mode");
					string mode = ((imode == 0) ? "Scroll" : "Flip");
					string mode2 = ((imode2 == 1) ? "Single" : "Multi");
					string name = $"Scroller.{mode}.{node.Path}.{node.Name}";
					string key = GetRefKey(scrollElementDesign);
					XmlElement scrollerNode = CreateChildElement(parentNode, "Scroller");
					scrollerNode.SetAttribute("name", name);
					scrollerNode.SetAttribute("type", typeStr);
					scrollerNode.SetAttribute("mode", mode2);
					if (string.IsNullOrEmpty(key))
					{
						scrollerNode.SetAttribute("key", "");
					}
					else
					{
						scrollerNode.SetAttribute("key", "{" + key + "}");
					}
					if (linkedObject != null)
					{
						scrollerNode.SetAttribute("linkedObject", linkedObject.Name);
					}
					if (ttsObject != null)
					{
						string audioDirector = (string)ttsObject.GetPluginValue("I2Audio", "TTSAudioDirector");
						scrollerNode.SetAttribute("ttsAudioDirector", audioDirector);
						string ttsAudioPath = ttsObject.Path;
						scrollerNode.SetAttribute("ttsAudioPath", ttsAudioPath);
					}
				}
			}
		}

		private void ConfigPlaylistScrollerSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2PlaylistScroller"))
			{
				string type = "LocalPlaylistScroller";
				string key = GenerateNodeKey(node, type);
				string name = ObjectName(node, "PlaylistScroller", key);
				string geoRefType = GeoRefType(node);
				int scrollType = (int)node.GetPluginValue("I2PlaylistScroller", "Type");
				string scrollTypeString = "";
				switch (scrollType)
				{
				case 0:
					scrollTypeString = "text";
					break;
				case 1:
					scrollTypeString = "image";
					break;
				case 2:
					scrollTypeString = "progressbar";
					break;
				}
				AddRef(parentNode, node, name, key, node.Name, type, noLookupRequired: false, geoRefType, null, configurable: true)?.SetAttribute("scrollType", scrollTypeString);
			}
		}

		private void PlaylistScrollerSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2PlaylistScroller"))
			{
				return;
			}
			string refName = GetRefName(node);
			if (string.IsNullOrEmpty(refName))
			{
				AddError(node, "I2PlaylistScroller", "Playlist scroller is not a data reference");
				return;
			}
			string directorName = (string)node.GetPluginValue("I2PlaylistScroller", "DirectorName");
			if (string.IsNullOrEmpty(directorName))
			{
				AddError(node, "I2PlaylistScroller", "Director Name value is empty");
				return;
			}
			IDirector director = Scene.Stage.FindDirector(directorName);
			if (director == null)
			{
				AddError(node, "I2PlaylistScroller", $"'{directorName}' is not a director");
				return;
			}
			float playOffset = (float)node.GetPluginValue("I2PlaylistScroller", "PlayOffset");
			int offset = (int)((double)playOffset * 30.0);
			int scrollType = (int)node.GetPluginValue("I2PlaylistScroller", "Type");
			string scrollTypeString = "";
			switch (scrollType)
			{
			case 0:
				scrollTypeString = "text";
				break;
			case 1:
				scrollTypeString = "image";
				break;
			case 2:
				scrollTypeString = "progressbar";
				break;
			}
			int delay = (int)node.GetPluginValue("I2PlaylistScroller", "InitialDelay");
			float delayOffsetSeconds = (float)node.GetPluginValue("I2PlaylistScroller", "DelayOffset");
			int delayOffset = (int)((double)delayOffsetSeconds * 30.0);
			if (delay == 0 && delayOffset < 0)
			{
				AddError(node, "I2PlaylistScroller", "Delay Offset cannot be < 0 if no products are skipped (Initial Delay = 0)");
				return;
			}
			int leadOutDelayProducts = (int)node.GetPluginValue("I2PlaylistScroller", "LeadOutDelay");
			float leadOutDelaySeconds = (float)node.GetPluginValue("I2PlaylistScroller", "LeadOutDelayOffset");
			int leadOutDelayFrames = (int)((double)leadOutDelaySeconds * 30.0);
			if (leadOutDelayProducts == 0 && leadOutDelayFrames < 0)
			{
				AddError(node, "I2PlaylistScroller", "LeadOutDelayOffset cannot be less than zero if no products are skipped at the end (LeadOutDelay = 0)");
				return;
			}
			if ((delay > 0 || delayOffset != 0) && scrollType != 2)
			{
				bool found = false;
				foreach (IDirectorEvent e in director.Events)
				{
					if (e.Name == "Delay" && e.Type == DirectorEventType.Pause && e.Frame == 0)
					{
						found = true;
						break;
					}
				}
				if (!found)
				{
					AddError(node, "I2PlaylistScroller", $"Director '{directorName}' requires a Pause Point named 'Delay' on frame 0 when using the delay settings");
					return;
				}
			}
			int delayVisibilityFrames = (int)node.GetPluginValue("I2PlaylistScroller", "DelayVisibilityFrames");
			int initialTransitionFrames = (int)node.GetPluginValue("I2PlaylistScroller", "InitialTransitionFrames");
			int finalTruncatedFrames = (int)node.GetPluginValue("I2PlaylistScroller", "FinalTruncatedFrames");
			int repeatedItemCount = (int)node.GetPluginValue("I2PlaylistScroller", "RepeatedItemCount");
			bool failed = false;
			List<IContainer> children = new List<IContainer>();
			WalkChildren(delegate(XmlElement childParentNode, IContainer childNode)
			{
				if (childNode.HasPlugin("I2PlaylistScrollElementDesign"))
				{
					IContainer container = (IContainer)childNode.GetPluginValue("I2PlaylistScrollElementDesign", "TargetScrollerContainer");
					if (container == null)
					{
						AddError(childNode, "I2PlaylistScrollElementDesign", "missing Target Scroller Container");
						failed = true;
					}
					else if (container.Path == node.Path)
					{
						children.Add(childNode);
					}
				}
			}, null, node);
			if (failed)
			{
				return;
			}
			if (children.Count == 0)
			{
				AddError(node, "I2PlaylistScroller", "has no I2PlaylistScrollElementDesign children");
				return;
			}
			if (children.Count > 1 && scrollType == 2)
			{
				AddError(node, "I2PlaylistScroller", "cannot have more than one I2PlaylistScrollElementDesign child when using ProgressBar mode");
				return;
			}
			string tableName = null;
			string typeStr = null;
			foreach (IContainer child in children)
			{
				if (!child.HasPlugin("DataObject"))
				{
					AddError(child, "I2PlaylistScrollElementDesign", "missing DataObject plugin");
					return;
				}
				if (!child.HasPlugin("ControlDPObject"))
				{
					AddError(child, "I2PlaylistScrollElementDesign", "missing ControlDPObject plugin");
					return;
				}
				string childTypeStr = (string)child.GetPluginValue("DataObject", "TypeStr");
				if (string.IsNullOrEmpty(childTypeStr))
				{
					AddError(child, "I2PlaylistScrollElementDesign", "missing DataObject TypeStr value");
					return;
				}
				if ((int)child.GetPluginValue("ControlDPObject", "type") != 0)
				{
					AddError(child, "I2PlaylistScrollElementDesign", "ControlDPObject type not set to \"Object to COPY\"");
					return;
				}
				if (!(bool)child.GetPluginValue("ControlDPObject", "isTable"))
				{
					AddError(child, "I2PlaylistScrollElementDesign", "ControlDPObject value is from table should be 'on'");
					return;
				}
				string childTableName = (string)child.GetPluginValue("ControlDPObject", "tableName");
				if (string.IsNullOrEmpty(childTableName))
				{
					AddError(child, "I2PlaylistScrollElementDesign", "ControlDPObject missing Table Name value");
					return;
				}
				string description = (string)child.GetPluginValue("ControlDPObject", "description");
				if (!string.IsNullOrEmpty(description))
				{
					try
					{
						int childOffset = int.Parse(description);
						if (childOffset < 0 || childOffset.ToString() != description)
						{
							throw new Exception();
						}
					}
					catch (Exception)
					{
						AddError(child, "I2PlaylistScrollElementDesign", "ControlDPObject Description must be a whole number and >= 0");
						return;
					}
					if (tableName == null || typeStr == null)
					{
						tableName = childTableName;
						typeStr = childTypeStr;
						continue;
					}
					if (typeStr != childTypeStr)
					{
						AddError(child, "I2PlaylistScrollElementDesign", $"DataObject TypeStr '{typeStr}' doesn't match '{childTypeStr}'");
						return;
					}
					if (!(tableName != childTableName))
					{
						continue;
					}
					AddError(child, "I2PlaylistScrollElementDesign", $"ControlDPObject Table Name '{tableName}' doesn't match '{childTableName}'");
					return;
				}
				AddError(child, "I2PlaylistScrollElementDesign", "ControlDPObject Description must be a whole number and >= 0");
				return;
			}
			XmlElement scrollerNode = CreateChildElement(parentNode, "PlaylistScroller");
			scrollerNode.SetAttribute("path", node.Path);
			scrollerNode.SetAttribute("timeline", directorName);
			scrollerNode.SetAttribute("dataTable", tableName);
			scrollerNode.SetAttribute("dataType", typeStr);
			scrollerNode.SetAttribute("scrollType", scrollTypeString);
			scrollerNode.SetAttribute("offset", offset.ToString());
			scrollerNode.SetAttribute("delay", delay.ToString());
			scrollerNode.SetAttribute("delayOffset", delayOffset.ToString());
			scrollerNode.SetAttribute("leadOutDelay", leadOutDelayProducts.ToString());
			scrollerNode.SetAttribute("leadOutDelayOffset", leadOutDelayFrames.ToString());
			scrollerNode.SetAttribute("delayVisibilityFrames", delayVisibilityFrames.ToString());
			scrollerNode.SetAttribute("initialTransitionFrames", initialTransitionFrames.ToString());
			scrollerNode.SetAttribute("finalTruncatedFrames", finalTruncatedFrames.ToString());
			scrollerNode.SetAttribute("repeatedItemCount", repeatedItemCount.ToString());
			foreach (IContainer child2 in children)
			{
				string offsetStr = (string)child2.GetPluginValue("ControlDPObject", "description");
				XmlElement containerNode = CreateChildElement(scrollerNode, "Container");
				containerNode.SetAttribute("path", child2.Path);
				containerNode.SetAttribute("offset", offsetStr);
			}
		}

		private void WarningPolygonsSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2WarningPolygons"))
			{
				return;
			}
			if (!node.HasPlugin("GeoPolygonManager"))
			{
				AddError(node, "I2WarningPolygons", "missing required GeoPolygonManager plugin");
				return;
			}
			IContainer target = (IContainer)node.GetPluginValue("GeoPolygonManager", "DesignTargetContainer");
			if (target == null)
			{
				AddError(node, "GeoPolygonManager", "missing Design Target Container value");
				return;
			}
			XmlElement warningPolygonsNode = CreateChildElement(parentNode, "WarningPolygons");
			warningPolygonsNode.SetAttribute("path", node.Path);
		}

		private void MapSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("CWMClient"))
			{
				string cmrPath = (string)node.GetPluginValue("CWMClient", "CMR");
				if (!string.IsNullOrEmpty(cmrPath))
				{
					XmlElement mapNode = CreateChildElement(parentNode, "Map");
					mapNode.SetAttribute("path", node.Path);
					mapNode.SetAttribute("type", "CWMClient");
					mapNode.SetAttribute("fileName", Path.GetFileName(cmrPath));
				}
			}
		}

		private void ValidateSearch(XmlElement parentNode, IContainer node)
		{
			if (!string.IsNullOrEmpty(node.DynamicTextureScenePath))
			{
				AddError(node, "IMAGE", "Texture Optimization should be set to Quality");
			}
			if (!string.IsNullOrEmpty(node.ImageAlphaPath))
			{
				AddError(node, "IMAGE", "Combining an Alpha texture is not allowed");
			}
			if (!string.IsNullOrEmpty(node.ImageBlendPath))
			{
				AddError(node, "IMAGE", "Combining a Blend texture is not allowed");
			}
		}

		private bool IsPowOf2(int v)
		{
			if (v == 0)
			{
				return false;
			}
			return (v & (v - 1)) == 0;
		}

		private void FixTextureSearch(XmlElement parentNode, IContainer node)
		{
		}

		private void MinMaxControllersSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2MinMaxController"))
			{
				return;
			}
			int sequenceGroup = (int)node.GetPluginValue("I2MinMaxController", "SequenceGroup");
			if (!sequences.ContainsKey(sequenceGroup))
			{
				AddError(node, "I2MinMaxController", $"Sequence Group '{sequenceGroup}' does not exists");
				return;
			}
			string fieldName = (string)node.GetPluginValue("I2MinMaxController", "FieldName");
			if (string.IsNullOrEmpty(fieldName))
			{
				AddError(node, "I2MinMaxController", "Field Name is empty");
				return;
			}
			string[] types = new string[3] { "fixed max", "fixed min", "full range" };
			int mode = (int)node.GetPluginValue("I2MinMaxController", "Mode");
			float dataRange = 0f;
			if (mode < 2)
			{
				dataRange = (float)node.GetPluginValue("I2MinMaxController", "DataRange");
			}
			XmlElement minMaxNode = CreateChildElement(parentNode, "MinMaxController");
			minMaxNode.SetAttribute("path", node.Path);
			minMaxNode.SetAttribute("fieldName", fieldName);
			minMaxNode.SetAttribute("sequenceGroup", sequenceGroup.ToString());
			minMaxNode.SetAttribute("type", types[mode]);
			minMaxNode.SetAttribute("dataRange", dataRange.ToString());
		}

		private void PausePointControllersSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2PausePointController"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2PausePointController", "missing required DataObject plugin");
				return;
			}
			string fieldName = (string)node.GetPluginValue("I2PausePointController", "FieldName");
			if (string.IsNullOrEmpty(fieldName))
			{
				AddError(node, "I2PausePointController", "Field Name is empty");
				return;
			}
			string name = (string)node.GetPluginValue("I2PausePointController", "Name");
			if (string.IsNullOrEmpty(name))
			{
				AddError(node, "I2PausePointController", "Director Name is empty");
				return;
			}
			int totalDurationOffset = (int)node.GetPluginValue("I2PausePointController", "TotalDurationOffset");
			XmlElement controllerNode = CreateChildElement(parentNode, "PausePointController");
			controllerNode.SetAttribute("path", node.Path);
			controllerNode.SetAttribute("fieldName", fieldName);
			controllerNode.SetAttribute("name", name);
			controllerNode.SetAttribute("totalDurationOffset", totalDurationOffset.ToString());
		}

		private void SceneTransitionInfoSearch(XmlElement parentNode, IContainer node)
		{
			if (node.HasPlugin("I2SceneTransitionInfo"))
			{
				string initialPausePoint = (string)node.GetPluginValue("I2SceneTransitionInfo", "InitialPausePointName");
				if (string.IsNullOrEmpty(initialPausePoint))
				{
					AddError(node, "I2SceneTransitionInfo", "Initial Pause Point Name is empty");
					return;
				}
				int initialOffsetFrames = (int)node.GetPluginValue("I2SceneTransitionInfo", "InitialOffsetFrames");
				XmlElement element = CreateChildElement(parentNode, "SceneTransitionInfo");
				element.SetAttribute("initialPausePoint", initialPausePoint);
				element.SetAttribute("initialOffsetFrames", initialOffsetFrames.ToString());
			}
		}

		private void MovieSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2MovieClip"))
			{
				return;
			}
			string refName = GetRefName(node);
			if (string.IsNullOrEmpty(refName))
			{
				return;
			}
			string refType = GetRefDataType(node);
			if (string.IsNullOrEmpty(refType) || refType.ToLower() != "localmovieclip")
			{
				return;
			}
			string pausePoint = (string)node.GetPluginValue("I2MovieClip", "PausePointName");
			if (string.IsNullOrEmpty(pausePoint))
			{
				AddError(node, "I2MovieClip", "Pause Point Name is empty");
				return;
			}
			IContainer movieNode = (IContainer)node.GetPluginValue("I2MovieClip", "MovieContainer");
			if (movieNode == null)
			{
				AddError(node, "I2MovieClip", "missing Movie Container value");
				return;
			}
			int delay = (int)node.GetPluginValue("I2MovieClip", "InitialDelayFrames");
			XmlElement audioNode = CreateChildElement(parentNode, "Movie");
			audioNode.SetAttribute("path", movieNode.Path);
			audioNode.SetAttribute("refName", refName);
			audioNode.SetAttribute("event", pausePoint);
			audioNode.SetAttribute("start", delay.ToString());
		}

		private void ConfigImageClipSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2ImageSequence"))
			{
				return;
			}
			if (!node.HasPlugin("imageClip"))
			{
				AddError(node, "I2ImageSequence", "missing required imageClip plugin");
				return;
			}
			if (!(bool)node.GetPluginValue("imageClip", "m_iGeoRef"))
			{
				AddError(node, "I2ImageSequence", "imageClip must have Geo Ref option on");
				return;
			}
			int iMemoryType = (int)node.GetPluginValue("imageClip", "iMemoryType");
			if (iMemoryType != 2)
			{
				AddError(node, "I2ImageSequence", "imageClip Memory Type option must be set to 'Thread'");
				return;
			}
			string seqType = (string)node.GetPluginValue("I2ImageSequence", "SequenceType");
			if (string.IsNullOrEmpty(seqType))
			{
				AddError(node, "I2ImageSequence", "missing Sequence Type value");
				return;
			}
			string mapKey = null;
			IContainer parentMapNode;
			for (parentMapNode = node.Parent; parentMapNode != null; parentMapNode = parentMapNode.Parent)
			{
				string parentDataType = GetRefDataType(parentMapNode);
				if (!string.IsNullOrEmpty(parentDataType) && parentDataType.ToLower() == "localmapview")
				{
					mapKey = GetRefKey(parentMapNode);
					break;
				}
			}
			if (string.IsNullOrEmpty(mapKey))
			{
				AddError(node, "I2ImageSequence", "must be under an I2Map");
				return;
			}
			string dataType = "LocalImageSequence";
			string key = mapKey;
			string type = seqType;
			string name = ObjectName(node, "ImageClip", key);
			string geoRefType = GeoRefType(node);
			GetRef(parentMapNode)?.RemoveAttribute("configurable");
			XmlElement xmlRef = AddRef(parentNode, node, name, key, "Map", dataType, noLookupRequired: false, geoRefType, null, configurable: true, null, type);
			if (xmlRef != null)
			{
				string mapSize = GetRefAttribute(parentMapNode, "mapSize");
				if (mapSize != null)
				{
					xmlRef.SetAttribute("mapSize", mapSize);
				}
			}
		}

		private void ConfigMapSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2Map"))
			{
				return;
			}
			string key = null;
			string name = null;
			int width = 0;
			int height = 0;
			if (node.HasPlugin("CWMClient"))
			{
				if (!(bool)node.GetPluginValue("CWMClient", "UseCmr"))
				{
					AddError(node, "I2Map", "CWMClient Use CMR is not set");
					return;
				}
				if ((int)node.GetPluginValue("CWMClient", "texCompress") != 0)
				{
					AddError(node, "I2Map", "CWMClient Texture Compression must be set to None");
					return;
				}
				if (!Scene.HasPlugin("3DMapSetting"))
				{
					AddError(node, "I2Map", "3DMapSetting Scene plugin required");
					return;
				}
				if ((int)Scene.GetPluginValue("3DMapSetting", "windowMode") != 0)
				{
					AddError(node, "I2Map", "3DMapSetting Scene plugin Window Mode must be set to Manual");
					return;
				}
				if ((int)Scene.GetPluginValue("3DMapSetting", "windowUnits") != 0)
				{
					AddError(node, "I2Map", "3DMapSetting Scene plugin Window Units must be set to Percents");
					return;
				}
				if ((int)Scene.GetPluginValue("3DMapSetting", "PolygonQuality") != 3)
				{
					AddError(node, "I2Map", "3DMapSetting Scene plugin Polygon Quality must be set to Auto");
					return;
				}
				if ((float)Scene.GetPluginValue("3DMapSetting", "PolygonQualityFactor") != 20f)
				{
					AddError(node, "I2Map", "3DMapSetting Scene plugin Polygon Quality Factor (%) must be set to 20.0");
					return;
				}
				bool errors = false;
				WalkTree(delegate(XmlElement childParentNode, IContainer childNode)
				{
					if (childNode.HasPlugin("3DBorder") && (int)childNode.GetPluginValue("3DBorder", "BorderQuality") != 0)
					{
						AddError(childNode, "3DBorder", "3DBorder Border Quality must be set to Controlled");
						errors = true;
					}
				}, null, node, lookNext: false);
				if (!errors)
				{
					float screenWidth = 0f;
					float screenHeight = 0f;
					if (Resolution == 0)
					{
						screenWidth = 1920f;
						screenHeight = 1080f;
					}
					else
					{
						screenWidth = 720f;
						screenHeight = 540f;
					}
					width = (int)((float)Scene.GetPluginValue("3DMapSetting", "windowWidthPercents") * screenWidth / 100f);
					height = (int)((float)Scene.GetPluginValue("3DMapSetting", "windowHeightPercents") * screenHeight / 100f);
					key = GenerateNodeKey(node, "LocalMapView");
					name = ObjectName(node, "CWMClient", key);
					string subType = null;
					switch ((int)node.GetPluginValue("I2Map", "imageryType"))
					{
					case 0:
						subType = "Topo";
						break;
					case 1:
						subType = "Satellite";
						break;
					case 2:
						subType = "Enhanced";
						break;
					}
					string geoRefType = GeoRefType(node);
					AddRef(parentNode, node, name, key, "Map", "LocalMapView", noLookupRequired: false, geoRefType, null, configurable: true, null, subType)?.SetAttribute("mapSize", $"{width},{height}");
				}
			}
			else
			{
				AddError(node, "I2Map", "missing CWMClient plugins");
			}
		}

		private void ConfigMovieSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("I2MovieClip"))
			{
				return;
			}
			if (!node.HasPlugin("DataObject"))
			{
				AddError(node, "I2MovieClip", "missing required DataObject plugin");
				return;
			}
			if (!node.HasPlugin("ControlDPObject"))
			{
				AddError(node, "I2MovieClip", "missing required ControlDPObject plugin");
				return;
			}
			IContainer movieNode = (IContainer)node.GetPluginValue("I2MovieClip", "MovieContainer");
			if (movieNode == null)
			{
				AddError(node, "I2MovieClip", "missing Movie Container value");
				return;
			}
			if (!movieNode.HasPlugin("MoViz"))
			{
				AddError(node, "I2MovieClip", "Movie Container missing MoViz plugin");
				return;
			}
			string dataType = (string)node.GetPluginValue("DataObject", "TypeStr");
			string desc = (string)node.GetPluginValue("ControlDPObject", "description");
			if (node.HasPlugin("WPoint") || dataType.ToLower() == "weatherpoint")
			{
				AddError(node, "I2MovieClip", "should not be a weather point");
			}
			else if (dataType.ToLower() == "localmovieclip")
			{
				string key = GenerateNodeKey(node, dataType);
				string name = string.Format("{0}.{1}.{2}.{3}", "MoViz", movieNode.Path, node.Path, key);
				string geoRefType = GeoRefType(node);
				AddRef(parentNode, node, name, key, desc, dataType, noLookupRequired: false, geoRefType, null, configurable: true)?.SetAttribute("catalogRoot", "movieclip");
			}
			else
			{
				AddError(node, "I2MovieClip", "DataObject is not of type \"LocalMovieClip\"");
			}
		}

		private string ExportGraph()
		{
			DataGraphExporter exporter = new DataGraphExporter(this);
			DataGraphOutput o = exporter.Save(scene_datagraph_path);
			Dictionary<string, List<string>> miscFields = new Dictionary<string, List<string>>();
			DataGraphNode[] dataGraphNode = o.DataGraphNode;
			foreach (DataGraphNode n in dataGraphNode)
			{
				foreach (DataGraphNode.DataField f in n.OutputFields)
				{
					if (f.key != null && f.dataType == DataGraphNode.DataField.DataType.DataPool)
					{
						if (!miscFields.ContainsKey(f.key))
						{
							miscFields[f.key] = new List<string>();
						}
						if (f.fieldName[0] == '#' && !miscFields[f.key].Contains(f.fieldName))
						{
							miscFields[f.key].Add(f.fieldName);
						}
					}
				}
			}
			StringBuilder miscText = new StringBuilder();
			foreach (KeyValuePair<string, List<string>> miscKey in miscFields)
			{
				IContainer node = GetRefContainer(miscKey.Key);
				if (node != null)
				{
					miscText.Append($"\t{PathName(node)} ({node.Path}): ");
					bool first = true;
					foreach (string fieldName in miscKey.Value)
					{
						if (!first)
						{
							miscText.Append(", ");
						}
						miscText.Append(fieldName);
						first = false;
					}
					if (first)
					{
						miscText.Append("(none)");
					}
					miscText.Append("\n");
				}
				else
				{
					if (!miscKey.Key.Contains("/"))
					{
						continue;
					}
					int slash = miscKey.Key.IndexOf('/');
					string key = miscKey.Key.Substring(0, slash);
					string left = miscKey.Key.Substring(slash + 1);
					node = GetRefContainer(key);
					if (node == null)
					{
						continue;
					}
					miscText.Append($"\t{PathName(node)} ({node.Path})-{left}: ");
					bool first2 = true;
					foreach (string fieldName2 in miscKey.Value)
					{
						if (!first2)
						{
							miscText.Append(", ");
						}
						miscText.Append(fieldName2);
						first2 = false;
					}
					if (first2)
					{
						miscText.Append("(none)");
					}
					miscText.Append("\n");
				}
			}
			return miscText.ToString();
		}

		private XmlElement AddRef(XmlElement parentNode, IContainer node, string name, string key, string desc, string dataType, bool noLookupRequired, string geoRefType, string sequence, bool configurable)
		{
			return AddRef(parentNode, node, name, key, desc, dataType, noLookupRequired, geoRefType, sequence, configurable, null, null);
		}

		private XmlElement AddRef(XmlElement parentNode, IContainer node, string name, string key, string desc, string dataType, bool noLookupRequired, string geoRefType, string sequence, bool configurable, string templateName)
		{
			return AddRef(parentNode, node, name, key, desc, dataType, noLookupRequired, geoRefType, sequence, configurable, templateName, null);
		}

		private XmlElement AddRef(XmlElement parentNode, IContainer node, string name, string key, string desc, string dataType, bool noLookupRequired, string geoRefType, string sequence, bool configurable, string templateName, string subType)
		{
			return AddRef(parentNode, node, name, key, desc, dataType, noLookupRequired, geoRefType, sequence, configurable, templateName, subType, null);
		}

		private XmlElement AddRef(XmlElement parentNode, IContainer node, string name, string key, string desc, string dataType, bool noLookupRequired, string geoRefType, string sequence, bool configurable, string templateName, string subType, string maxItems)
		{
			XmlElement xmlNode = CreateChildElement(parentNode, "Ref");
			xmlNode.SetAttribute("name", name);
			if (string.IsNullOrEmpty(key))
			{
				xmlNode.SetAttribute("key", "");
			}
			else
			{
				xmlNode.SetAttribute("key", key);
			}
			xmlNode.SetAttribute("dataType", dataType);
			if (!string.IsNullOrEmpty(templateName))
			{
				xmlNode.SetAttribute("template", templateName);
				if (!string.IsNullOrEmpty(maxItems))
				{
					xmlNode.SetAttribute("maxItems", maxItems);
				}
				else
				{
					xmlNode.SetAttribute("maxItems", "-1");
				}
			}
			if (!string.IsNullOrEmpty(subType))
			{
				xmlNode.SetAttribute("subType", subType);
			}
			if (!string.IsNullOrEmpty(desc))
			{
				xmlNode.SetAttribute("desc", desc);
			}
			if (!string.IsNullOrEmpty(geoRefType))
			{
				xmlNode.SetAttribute("geoRefType", geoRefType);
			}
			if (!string.IsNullOrEmpty(sequence))
			{
				xmlNode.SetAttribute("sequence", sequence);
			}
			if (configurable)
			{
				xmlNode.SetAttribute("configurable", "true");
			}
			if (noLookupRequired)
			{
				xmlNode.SetAttribute("noLookupRequired", "true");
			}
			refs[node.Path] = xmlNode;
			return xmlNode;
		}

		private string ObjectName(IContainer node, string type, string name)
		{
			if (node.Parent != null)
			{
				return $"{type}.{node.Parent.Path}.{node.Path}.";
			}
			return $"{type}..{node.Path}.";
		}

		private string ObjectName(IContainer node, string type)
		{
			return ObjectName(node, type, (node.Name != null) ? node.Name : "");
		}

		private string TemplateName(IContainer target, IContainer node)
		{
			return $"{target.Path}.{node.Name}";
		}

		internal void WalkTree(VisitFunction visitFunction, XmlElement rootNode, IContainer node)
		{
			WalkTree(visitFunction, rootNode, node, lookNext: true);
		}

		internal void WalkTree(VisitFunction visitFunction, XmlElement rootNode, IContainer node, bool lookNext)
		{
			visitFunction(rootNode, node);
			IContainer firstChild = node.FirstChild;
			if (firstChild != null && node.FirstChild.Valid)
			{
				WalkTree(visitFunction, rootNode, firstChild);
			}
			IContainer nextSibling = node.NextSibling;
			if (nextSibling != null && node.NextSibling.Valid && lookNext)
			{
				WalkTree(visitFunction, rootNode, node.NextSibling);
			}
		}

		private void WalkChildren(VisitFunction visitFunction, XmlElement rootNode, IContainer node)
		{
			foreach (IContainer child in node.Children)
			{
				visitFunction(rootNode, child);
			}
		}

		private void StaticAssetSearch(XmlElement parentNode, IContainer node)
		{
			string image = node.ImagePath;
			if (!string.IsNullOrEmpty(image) && !node.HasPlugin("DataImage"))
			{
				AddStaticAsset(parentNode, image + ".peak", node);
			}
			image = node.ImageAlphaPath;
			if (!string.IsNullOrEmpty(image))
			{
				AddStaticAsset(parentNode, image + ".peak", node);
			}
			image = node.ImageBlendPath;
			if (!string.IsNullOrEmpty(image))
			{
				AddStaticAsset(parentNode, image + ".peak", node);
			}
			if (node.HasPlugin("Reference") && !node.HasPlugin("Data3DObject"))
			{
				AddStaticAsset(parentNode, node.GeomPath + ".peak", node);
			}
			string font = node.FontPath;
			if (!string.IsNullOrEmpty(font))
			{
				AddStaticAsset(parentNode, font + ".peak", node);
			}
			string key = GetRefKey(node);
			if (key != null)
			{
				return;
			}
			if (node.HasPlugin("MoViz"))
			{
				string clipPath = (string)node.GetPluginValue("MoViz", "ClipURI");
				if (!string.IsNullOrEmpty(clipPath))
				{
					int indexOf = clipPath.IndexOf("\\data\\movieClip");
					if (indexOf >= 0)
					{
						clipPath = clipPath.Substring(indexOf + 6);
					}
					AddStaticAsset(parentNode, clipPath, node);
				}
			}
			if (node.HasPlugin("CWMClient"))
			{
				string cmrPath = (string)node.GetPluginValue("CWMClient", "CMR");
				if (!string.IsNullOrEmpty(cmrPath))
				{
					AddStaticAsset(parentNode, cmrPath, node);
				}
			}
		}

		private void DynamicAssetSearch(XmlElement parentNode, IContainer node)
		{
			string key = GetRefKey(node);
			if (key != null && node.HasPlugin("MoViz"))
			{
				AddDynamicAsset(parentNode, "movieClip/", "", key, "value", template: false, node);
			}
			if (node.Parent == null)
			{
				return;
			}
			IContainer dataObjectNode = NodeOrParentHasPlugin(node.Parent, "DataObject");
			if (dataObjectNode == null)
			{
				return;
			}
			key = GetRefKey(dataObjectNode);
			if (key != null && !key.StartsWith("external"))
			{
				bool template = GetRefTemplate(dataObjectNode);
				if (node.HasPlugin("DataImage"))
				{
					string fieldName = (string)node.GetPluginValue("DataImage", "FieldName");
					string prefix = "image/" + (string)node.GetPluginValue("DataImage", "Prefix");
					string suffix = (string)node.GetPluginValue("DataImage", "Suffix") + ".peak";
					AddDynamicAsset(parentNode, prefix, suffix, key, fieldName, template, node);
				}
				if (node.HasPlugin("Reference") && node.HasPlugin("Data3DObject"))
				{
					string fieldName2 = (string)node.GetPluginValue("Data3DObject", "FieldName");
					string prefix2 = "geom/" + (string)node.GetPluginValue("Data3DObject", "Prefix");
					string suffix2 = (string)node.GetPluginValue("Data3DObject", "Suffix") + ".peak";
					AddDynamicAsset(parentNode, prefix2, suffix2, key, fieldName2, template, node);
				}
			}
		}

		private void AddStaticAsset(XmlElement parentNode, string path, IContainer node)
		{
			path = path.Replace('\\', '/');
			XmlElement xmlNode = null;
			if (!assets.ContainsKey(path))
			{
				xmlNode = CreateChildElement(parentNode, "StaticAsset");
				xmlNode.SetAttribute("path", path);
				assets.Add(path, xmlNode);
			}
			else
			{
				xmlNode = assets[path];
			}
			if (node != null)
			{
				XmlElement usedByNode = CreateChildElement(xmlNode, "UsedBy");
				usedByNode.InnerText = node.Path;
			}
		}

		private void AddDynamicAsset(XmlElement parentNode, string prefix, string suffix, string key, string fieldName, bool template, IContainer node)
		{
			prefix = prefix.Replace('\\', '/');
			string assetKey = prefix;
			XmlElement xmlNode = null;
			if (!assets.ContainsKey(assetKey))
			{
				xmlNode = CreateChildElement(parentNode, "DynamicAsset");
				xmlNode.SetAttribute("path", prefix);
				assets.Add(assetKey, xmlNode);
			}
			else
			{
				xmlNode = assets[assetKey];
			}
			XmlElement usedByNode = CreateChildElement(xmlNode, "UsedBy");
			usedByNode.InnerText = node.Path;
		}

		private string GeoRefType(IContainer node)
		{
			if (node.HasPlugin("WPosition"))
			{
				return "WPosition";
			}
			return null;
		}

		private string GenerateNodeKey(IContainer node, string dataType)
		{
			return GenerateNodeKey(node, dataType, indirect: true);
		}

		private string GenerateNodeKey(IContainer node, string dataType, bool indirect)
		{
			if (node != null && !string.IsNullOrEmpty(dataType) && savedRefs.ContainsKey(node.Id) && dataType == GetRefDataType(savedRefs[node.Id]) && IsKeyIndirect(GetRefKey(savedRefs[node.Id])) == indirect)
			{
				return GetRefKey(savedRefs[node.Id]);
			}
			string key = "ref_" + nextRef++;
			if (indirect)
			{
				return '{' + key + '}';
			}
			return key;
		}

		private bool IsKeyIndirect(string key)
		{
			if (key.StartsWith("{"))
			{
				return key.EndsWith("}");
			}
			return false;
		}

		private void PluginSearch(XmlElement parentNode, IContainer node)
		{
			XmlElement xmlNode = CreateChildElement(parentNode, "Container");
			xmlNode.SetAttribute("path", node.Path);
			xmlNode.SetAttribute("name", node.Name);
			xmlNode.SetAttribute("image", node.ImagePath);
			xmlNode.SetAttribute("alphaImage", node.ImageAlphaPath);
			xmlNode.SetAttribute("blendImage", node.ImageBlendPath);
			xmlNode.SetAttribute("geom", node.GeomPath);
			xmlNode.SetAttribute("visible", node.Visible.ToString());
			PluginObjects.PluginObject[] objects = PluginObjects.Objects;
			for (int i = 0; i < objects.Length; i++)
			{
				PluginObjects.PluginObject pluginObject = objects[i];
				if (!node.HasPlugin(pluginObject.Name))
				{
					continue;
				}
				XmlElement pluginNode = CreateChildElement(xmlNode, "Plugin");
				pluginNode.SetAttribute("name", pluginObject.Name);
				PluginObjects.PluginParam[] array = pluginObject.Params;
				for (int j = 0; j < array.Length; j++)
				{
					PluginObjects.PluginParam pluginParam = array[j];
					object paramValue = node.GetPluginValue(pluginObject.Name, pluginParam.Name);
					XmlElement parameterNode = CreateChildElement(pluginNode, "Parameter");
					if (paramValue != null)
					{
						parameterNode.InnerText = paramValue.ToString();
					}
					parameterNode.SetAttribute("name", pluginParam.Name);
					parameterNode.SetAttribute("type", pluginParam.Type);
				}
			}
		}

		private void PluginSearch(XmlElement parentNode, IScene scene)
		{
			XmlElement xmlNode = CreateChildElement(parentNode, "Scene");
			xmlNode.SetAttribute("name", scene.Name);
			xmlNode.SetAttribute("path", scene.Path);
			XmlElement stageNode = CreateChildElement(xmlNode, "Stage");
			foreach (IDirector director in scene.Stage.Directors)
			{
				XmlElement directorNode = CreateChildElement(stageNode, "Director");
				directorNode.SetAttribute("name", director.Name);
				directorNode.SetAttribute("start", director.Start.ToString());
				directorNode.SetAttribute("duration", director.Duration.ToString());
				foreach (IDirectorEvent evt in director.Events)
				{
					XmlElement eventNode = CreateChildElement(directorNode, "Event");
					eventNode.SetAttribute("type", evt.Type.ToString());
					eventNode.SetAttribute("time", evt.Frame.ToString());
					eventNode.SetAttribute("duration", evt.Duration.ToString());
					eventNode.SetAttribute("name", evt.Name.ToString());
					eventNode.SetAttribute("direction", evt.Direction.ToString());
				}
			}
			PluginObjects.PluginObject[] objects = PluginObjects.Objects;
			for (int i = 0; i < objects.Length; i++)
			{
				PluginObjects.PluginObject pluginObject = objects[i];
				if (!scene.HasPlugin(pluginObject.Name))
				{
					continue;
				}
				XmlElement pluginNode = CreateChildElement(xmlNode, "Plugin");
				pluginNode.SetAttribute("name", pluginObject.Name);
				PluginObjects.PluginParam[] array = pluginObject.Params;
				for (int j = 0; j < array.Length; j++)
				{
					PluginObjects.PluginParam pluginParam = array[j];
					object paramValue = scene.GetPluginValue(pluginObject.Name, pluginParam.Name);
					XmlElement parameterNode = CreateChildElement(pluginNode, "Parameter");
					if (paramValue != null)
					{
						parameterNode.InnerText = paramValue.ToString();
					}
					parameterNode.SetAttribute("name", pluginParam.Name);
					parameterNode.SetAttribute("type", pluginParam.Type);
				}
			}
		}

		private XmlElement GetRef(IContainer node)
		{
			string nodePath = node.Path;
			if (refs.ContainsKey(nodePath))
			{
				return refs[nodePath];
			}
			return null;
		}

		private IContainer GetRefContainer(string key)
		{
			foreach (KeyValuePair<string, XmlElement> p in refs)
			{
				string refKey = GetRefKey(p.Value);
				if (!string.IsNullOrEmpty(refKey) && refKey == key)
				{
					return Scene.GetContainer(p.Key);
				}
			}
			return null;
		}

		public string GetRefKey(IContainer node)
		{
			XmlElement xmlRefNode = GetRef(node);
			if (xmlRefNode == null)
			{
				return null;
			}
			return GetRefKey(xmlRefNode);
		}

		private string GetRefKey(XmlNode xmlRefNode)
		{
			return GetRefAttribute(xmlRefNode, "key");
		}

		public string GetRefName(IContainer node)
		{
			return GetRefAttribute(node, "name");
		}

		public string GetRefDesc(IContainer node)
		{
			return GetRefAttribute(node, "desc");
		}

		public string GetRefDataType(IContainer node)
		{
			return GetRefAttribute(node, "dataType");
		}

		private string GetRefDataType(XmlNode xmlRefNode)
		{
			return GetRefAttribute(xmlRefNode, "dataType");
		}

		public bool GetRefTemplate(IContainer node)
		{
			return !string.IsNullOrEmpty(GetRefAttribute(node, "template"));
		}

		public string GetSequence(IContainer node)
		{
			return GetRefAttribute(node, "sequence");
		}

		private string GetSequence(XmlNode xmlRefNode)
		{
			return GetRefAttribute(xmlRefNode, "sequence");
		}

		private int GetSequenceGroup(IContainer node)
		{
			XmlElement xmlRefNode = GetRef(node);
			return GetSequenceGroup(xmlRefNode);
		}

		private int GetSequenceGroup(XmlNode xmlRefNode)
		{
			string seq = GetRefAttribute(xmlRefNode, "sequence");
			if (string.IsNullOrEmpty(seq))
			{
				return 0;
			}
			string[] num = seq.Split('.');
			if (num.Length != 2)
			{
				return 0;
			}
			return int.Parse(num[0]);
		}

		public string GetRefAttribute(IContainer node, string attrib)
		{
			XmlElement xmlRefNode = GetRef(node);
			return GetRefAttribute(xmlRefNode, attrib);
		}

		private string GetRefAttribute(XmlNode xmlRefNode, string attrib)
		{
			return xmlRefNode?.Attributes[attrib]?.Value;
		}

		private string GetUserName()
		{
			StringBuilder sb = new StringBuilder();
			try
			{
				if (string.IsNullOrEmpty(Environment.UserDomainName))
				{
					sb.Append(Environment.UserDomainName);
					sb.Append('\\');
				}
			}
			catch (PlatformNotSupportedException)
			{
			}
			catch (InvalidOperationException)
			{
			}
			sb.Append(Environment.UserName);
			return sb.ToString();
		}
		internal delegate void VisitFunction(XmlElement parentNode, IContainer node);

		private class Sequence
		{
			public string dataType;

			public List<int> numbers = new List<int>();
		}

		private static void ResetLog()
		{
			File.WriteAllText("c:\\temp\\VIZRenamePaths.log", "");
		}

		private static void Log(string msg)
		{
			if (!Directory.Exists("C:\\Temp"))
			{
				Directory.CreateDirectory("C:\\Temp");
			}
			File.AppendAllText("c:\\temp\\VIZRenamePaths.log", DateTime.Now.ToString("MM/dd/yy H:mm:ss") + " : " + msg + Environment.NewLine);
		}

		public int Resolution => (int)Scene.GetPluginValue("I2SceneExport", "Resolution");

		public string GetMetadata()
		{
			if (Scene == null)
			{
				return "error = SharpSceneExport.Scene is null";
			}
			string metadata = (string)Scene.GetPluginValue("I2SceneExport", "Metadata");
			if (metadata == null)
			{
				return "error = SharpSceneExport.Scene.GetPluginValue() returned null";
			}
			return metadata;
		}

		private void ExportMetadata(XmlElement parentElement)
		{
			try
			{
				string metadata = GetMetadata();
				bool hasSlashSemicolon = metadata.Contains("/;");
				if (hasSlashSemicolon)
				{
					metadata = metadata.Replace("/;", "REPLACEMENT-FOR-SLASH-SEMICOLON");
				}
				string[] items = metadata.Split(';');
				if (hasSlashSemicolon)
				{
					for (int i = 0; i < items.Length; i++)
					{
						items[i] = items[i].Replace("REPLACEMENT-FOR-SLASH-SEMICOLON", ";");
					}
				}
				XmlElement metadataElement = CreateChildElement(parentElement, "Metadata");
				string[] array = items;
				foreach (string item in array)
				{
					if (string.IsNullOrEmpty(item.Trim()))
					{
						continue;
					}
					int equals = item.IndexOf('=');
					if (equals < 0)
					{
						AddError("The scene's metadata has no '=' in '" + item + "'");
						continue;
					}
					if (equals == 0)
					{
						AddError("The scene's metadata has no name before '" + item + "'");
						continue;
					}
					string name = item.Substring(0, equals).Trim();
					if (name.Length == 0)
					{
						AddError("The scene's metadata has no name before '" + item + "'");
						continue;
					}
					string value = ((equals == item.Length - 1) ? string.Empty : item.Substring(equals + 1));
					XmlElement itemElement = CreateChildElement(metadataElement, "Item");
					itemElement.SetAttribute("name", name);
					itemElement.SetAttribute("value", value);
				}
			}
			catch (Exception ex)
			{
				AddError("Unexpected exception in metadata: " + ex.ToString());
			}
		}
	}
}
