using System.Collections.Generic;
using System.Linq;
using System.Threading;
using System.Xml;
using System;
using TWC.I2.PlaylistManagement;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.RenderController.Viz;
using TWC.I2.Util;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController
{
	public class PlaylistManager
	{

		public static PlaylistManager Init(IRenderingEngine engine)
		{
			if (plm != null)
			{
				return plm;
			}
			plm = new PlaylistManager(engine);
			if (Config.TimeCodeDisplayEnabled)
			{
				try
				{
					engine.ForceConnect();
				}
				catch
				{
				}
			}
			return plm;
		}

		public static PlaylistManager Instance()
		{
			if (plm != null)
			{
				return plm;
			}
			throw new ApplicationException("Must initialize PlaylistManger first with Init()");
		}

		public static bool IsConnected()
		{
			lock (plm)
			{
				return engineConnected;
			}
		}
		private const int CANCEL_COMMAND_LEAD_TIME_SECONDS = 0;

		private static PlaylistManager plm = null;

		private static bool engineConnected = true;

		private IRenderingEngine engine;

		private object playlistsLock = new object();

		private Dictionary<string, TWC.I2.RenderController.RenderingEngines.Playlist> playlists = new Dictionary<string, TWC.I2.RenderController.RenderingEngines.Playlist>();

		private Dictionary<string, Scene> tempSceneMap = new Dictionary<string, Scene>();

		private Dictionary<string, int> tempSceneCount = new Dictionary<string, int>();

		public bool EngineConnected
		{
			get
			{
				lock (plm)
				{
					return engineConnected;
				}
			}
			set
			{
				lock (plm)
				{
					engineConnected = value;
				}
			}
		}

		public IRenderingEngine Engine => engine;

		public void LoadPlaylist(string id, XmlElement element, bool noRenderingEngine)
		{
			Log.Info("Processing LoadPlaylist XML tag for playlist {0}", id);
			int totalDuration = Convert.ToInt32(XmlUtil.GetAttr(element, "totalDuration"));
			TWC.I2.RenderController.RenderingEngines.Playlist p = engine.PlaylistFactory(id, totalDuration, engine.ConnectionSessionId);
			p.PlaylistParameters = new PlaylistParameters(element);
			p.PlaylistParameters.ActualDuration = totalDuration;
			foreach (XmlElement e in element.SelectNodes("Window"))
			{
				Window w = ProcessWindow(e);
				p.AddWindow(w);
			}
			bool playlistUpdate = false;
			List<KeyValuePair<string, TWC.I2.RenderController.RenderingEngines.Playlist>> pls = new List<KeyValuePair<string, TWC.I2.RenderController.RenderingEngines.Playlist>>();
			bool lockTaken = false;
			object obj = default(object);
			try
			{
				Monitor.Enter(obj = playlistsLock, ref lockTaken);
				string prefix = id + "_";
				pls.AddRange(playlists.Where((KeyValuePair<string, TWC.I2.RenderController.RenderingEngines.Playlist> kvp) => kvp.Key == id || kvp.Key.StartsWith(prefix)));
			}
			finally
			{
				if (lockTaken)
				{
					Monitor.Exit(obj);
				}
			}
			foreach (KeyValuePair<string, TWC.I2.RenderController.RenderingEngines.Playlist> item in pls)
			{
				TWC.I2.RenderController.RenderingEngines.Playlist pl = item.Value;
				if (pl.IsOnAir && engine.IsUpdateAllowed(pl, p))
				{
					if (noRenderingEngine)
					{
						Log.Warning("Skipping playlist update! RenderingEngine disabled!");
						return;
					}
					playlistUpdate = true;
					DateTimeFrames startTime = TSIIBoard.Instance.RenderTime;
					pl.Update(startTime, p);
					if (pl.UnloadTimer != null)
					{
						pl.UnloadTimer.Stop();
					}
					if (pl.PlaylistExpirationTimer != null)
					{
						pl.PlaylistExpirationTimer.Stop();
					}
					if (pl.PlaylistReloadTimer != null)
					{
						pl.PlaylistReloadTimer.Stop();
					}
					if (pl.PlaylistRerunTimer != null)
					{
						pl.PlaylistRerunTimer.Stop();
					}
				}
				else
				{
					CancelPlaylist(pl.Id, success: true);
				}
			}
			if (!playlistUpdate)
			{
				lock (playlistsLock)
				{
					playlists.Add(id, p);
				}
				if (noRenderingEngine)
				{
					Log.Warning("Skipping playlist load! RenderingEngine disabled!");
					QueueExpirationCallback(p, TSIIBoard.Instance.CurrentTime.AddSeconds(Config.PlaylistLoadTimeout));
				}
				else
				{
					LoadPlaylist(id);
				}
			}
		}

		public void RunPlaylist(string id, XmlElement element, bool noRenderingEngine)
		{
			Log.Info("Processing RunPlaylist XML tag for playlist {0}", id);
			DateTimeFrames startTime = DateTimeFrames.Parse(XmlUtil.GetAttr(element, "startTime"));
			RunPlaylist(id, startTime, noRenderingEngine);
		}

		public void CancelPlaylist(string id, XmlElement element)
		{
			Log.Info("Processing CancelPlaylist XML tag for playlist {0}", id);
			DateTimeFrames now = TSIIBoard.Instance.RenderTime;
			DateTimeFrames cancelTime = ((element == null) ? now : DateTimeFrames.Parse(XmlUtil.GetAttr(element, "startTime", now.ToString())));
			List<string> list = new List<string>();
			list.Add(id);
			List<string> ids = list;
			if (playlists != null && id != null)
			{
				string lcid = id.ToLower();
				if (lcid.Equals("ldl"))
				{
					ids.AddRange(playlists.Keys.Where((string k) => k.ToLower().StartsWith(lcid)));
				}
				else if (lcid.Equals("sidebar"))
				{
					ids.AddRange(playlists.Keys.Where((string k) => k.ToLower().StartsWith(lcid)));
				}
				else
				{
					ids.AddRange(playlists.Keys.Where((string k) => k.ToLower().StartsWith(lcid + "_")));
				}
			}
			if (cancelTime <= now)
			{
				ids.ForEach(delegate(string i)
				{
					CancelPlaylist(i, success: true);
				});
			}
			else
			{
				ids.ForEach(delegate(string i)
				{
					CancelPlaylist(i, cancelTime);
				});
			}
		}

		public void UnloadPlaylist(string id, XmlElement element)
		{
			Log.Info("Processing UnloadPlaylist XML tag for playlist {0}", id);
			UnloadPlaylist(id);
		}

		public bool PlaylistActive(string id)
		{
			return playlists.ContainsKey(id);
		}

		public void UpdateVizDpFiles(string id, XmlElement element)
		{
			Log.Info("Processing UpdateVizDpFiles XML tag for playlist {0}", id);
			List<string> files = new List<string>();
			foreach (XmlElement e in element.SelectNodes("DpFile"))
			{
				string path = XmlUtil.GetAttr(e, "path");
				files.Add(path);
			}
			VizDpFileManager.Instance().UpdateDpFiles(files);
		}

		public void Reset()
		{
			EngineConnected = false;
			try
			{
				Log.Warning("Lost connection to {0}. Resetting Playlist Manager!", engine.Name);
				lock (playlistsLock)
				{
					foreach (TWC.I2.RenderController.RenderingEngines.Playlist p in playlists.Values)
					{
						try
						{
							AdAuditRecord.LogEvent(p.Id, success: false, "Reset of rendering engine");
							p.Reset();
							EventLogger.LogEvent(new PlaylistVizEndEvent(p.Id, success: false));
						}
						catch (Exception ex)
						{
							Log.Error("Error resetting playlist {0}. Reason: {1}", p.Id, ex);
						}
					}
				}
				playlists.Clear();
			}
			catch (Exception ex2)
			{
				Log.Error("Error resetting playlists, {0}", ex2);
			}
			finally
			{
				EngineConnected = true;
			}
		}

		public TWC.I2.RenderController.RenderingEngines.Playlist GetPlaylist(string id)
		{
			TWC.I2.RenderController.RenderingEngines.Playlist p = null;
			try
			{
				return playlists[id];
			}
			catch
			{
				throw new ApplicationException($"Error getting playlist {id}.");
			}
		}

		public bool PlaylistRunning
		{
			get
			{
				foreach (TWC.I2.RenderController.RenderingEngines.Playlist p in playlists.Values)
				{
					if (p.IsRunning)
					{
						return true;
					}
				}
				return false;
			}
		}

		private void LoadPlaylist(string id)
		{
			Log.Info("Loading playlist {0} in {1}", id, engine.Name);
			try
			{
				TWC.I2.RenderController.RenderingEngines.Playlist p = playlists[id];
				engine.LoadPlaylist(p);
				QueueExpirationCallback(p, TSIIBoard.Instance.CurrentTime.AddSeconds(Config.PlaylistLoadTimeout));
			}
			catch (EngineConnectionException)
			{
				Reset();
				throw;
			}
			catch (Exception ex2)
			{
				Log.Error("Error loading playlist {0}. Reason: {1}", id, ex2);
				CancelPlaylist(id, success: false);
				throw;
			}
		}

		private void RunPlaylist(string id, DateTimeFrames startTime, bool noRenderingEngine)
		{
			Log.Info("Running playlist {0} at {1} in {2}", id, startTime, engine.Name);
			EventLogger.LogEvent(new PlaylistVizBeginEvent(id));
			if (!playlists.ContainsKey(id))
			{
				if (AdAuditRecord.IsACopySplit(id))
				{
					EventLogger.LogEvent(new PlaylistVizEndEvent(id, success: true));
					return;
				}
				Log.Warning("Could not find a playlist with id {0}. Cannot run! Did we miss the LOAD?", id);
				EventLogger.LogEvent(new PlaylistVizEndEvent(id, success: false));
				return;
			}
			try
			{
				DateTimeFrames now = TSIIBoard.Instance.RenderTime;
				long startDelay = 0L;
				if (now > startTime)
				{
					long frames = now - startTime;
					Log.Warning("Late trigger: Requested start time has already passed! Requested: {0} UTC; Now: {1} UTC; Late: {2} frames", startTime, now, frames);
					Log.Info("Late trigger: Adjusting playlist start time to be: {0}", now);
					startTime = now;
					startDelay = frames;
				}
				TWC.I2.RenderController.RenderingEngines.Playlist p = playlists[id];
				if (p.IsRunning)
				{
					if (p.PlaylistExpirationTimer != null)
					{
						p.PlaylistExpirationTimer.Stop();
					}
				}
				else
				{
					if (noRenderingEngine && p.UnloadTimer != null)
					{
						return;
					}
					p.PlaylistExpirationTimer.Stop();
					long unloadInterval = p.Duration;
					QueueUnloadCallback(p, startTime.AddSeconds(unloadInterval / 30 + Config.PlaylistCleanupDelay));
					if (!noRenderingEngine)
					{
						engine.RunPlaylist(p, startTime, startDelay);
						if (p.PlaylistParameters.ReloadAndRepeat)
						{
							p.QueueReloadAndRepeatCallback();
						}
					}
				}
			}
			catch (EngineConnectionException ex)
			{
				Reset();
				throw ex;
			}
			catch (Exception ex2)
			{
				string errString = "Error running playlist " + id + ". Reason: " + ex2;
				Log.Error(errString);
				AdAuditRecord.LogEvent(id, success: false, errString);
				EventLogger.LogEvent(new PlaylistVizEndEvent(id, success: false));
				CancelPlaylist(id, success: false);
				throw ex2;
			}
		}

		private string BuildUnloadPlaylistFile(string playlistId)
		{
			string unloadPlaylistFile = Toolbox.GetTempFileName(Config.RenderControlDocsRoot, "UnloadPlaylist" + playlistId, ".xml");
			XmlDocument doc = new XmlDocument();
			XmlElement renderControl = doc.CreateElement("RenderControl");
			doc.AppendChild(renderControl);
			XmlElement unloadPlaylistNode = doc.CreateElement("UnloadPlaylist");
			unloadPlaylistNode.SetAttribute("id", playlistId.ToString());
			renderControl.AppendChild(unloadPlaylistNode);
			doc.Save(unloadPlaylistFile);
			return unloadPlaylistFile;
		}

		private void QueueUnloadCallback(TWC.I2.RenderController.RenderingEngines.Playlist p, DateTimeFrames unloadTime)
		{
			if (p.UnloadTimer != null)
			{
				p.UnloadTimer.Stop();
			}
			string xmlFile = BuildUnloadPlaylistFile(p.Id);
			p.UnloadTimer = new RenderControllerTimer(unloadTime);
			p.UnloadTimer.Elapsed += delegate
			{
				lock (RenderControl.Locker)
				{
					if (RenderControl.Instance != null)
					{
						RenderControl.Instance.EnqueueDoc(xmlFile);
					}
				}
			};
			p.UnloadTimer.Start();
		}

		private void QueueExpirationCallback(TWC.I2.RenderController.RenderingEngines.Playlist p, DateTimeFrames expireTime)
		{
			if (p.PlaylistExpirationTimer != null)
			{
				p.PlaylistExpirationTimer.Stop();
			}
			string xmlFile = BuildUnloadPlaylistFile(p.Id);
			p.PlaylistExpirationTimer = new RenderControllerTimer(expireTime);
			p.PlaylistExpirationTimer.Elapsed += delegate
			{
				lock (RenderControl.Locker)
				{
					if (RenderControl.Instance != null)
					{
						RenderControl.Instance.EnqueueDoc(xmlFile);
					}
				}
			};
			p.PlaylistExpirationTimer.Start();
		}

		private void CancelPlaylist(string id, bool success)
		{
			Log.Info("Now cancelling playlist {0} in {1}", id, engine.Name);
			if (!playlists.ContainsKey(id))
			{
				Log.Debug("CancelPlaylist - playlists[] does not contain key {0}.", id);
				return;
			}
			try
			{
				TWC.I2.RenderController.RenderingEngines.Playlist p = playlists[id];
				if (p.UnloadTimer != null)
				{
					p.UnloadTimer.Stop();
				}
				if (p.PlaylistExpirationTimer != null)
				{
					p.PlaylistExpirationTimer.Stop();
				}
				if (p.PlaylistRerunTimer != null)
				{
					p.PlaylistRerunTimer.Stop();
				}
				if (p.PlaylistReloadTimer != null)
				{
					p.PlaylistReloadTimer.Stop();
				}
				EventLogger.LogEvent(new PlaylistVizEndEvent(id, success));
				AdAuditRecord.LogEvent(id, success: false, "Playlist cancelled.");
				engine.CancelPlaylist(p);
			}
			catch (EngineConnectionException)
			{
				Reset();
				throw;
			}
			catch (Exception ex2)
			{
				Log.Error("Error cancelling playlist {0}. Reason: {1}", id, ex2);
				throw;
			}
			finally
			{
				lock (playlistsLock)
				{
					playlists.Remove(id);
				}
			}
		}

		private void CancelPlaylist(string id, DateTimeFrames cancelTime)
		{
			Log.Info("Scheduling cancel of playlist {0} at {1} in {2}", id, cancelTime, engine.Name);
			if (!playlists.ContainsKey(id))
			{
				Log.Debug("Cannot cancel playlist - playlists[] does not contain key {0}.", id);
				return;
			}
			try
			{
				TWC.I2.RenderController.RenderingEngines.Playlist p = playlists[id];
				if (p.PlaylistParameters.ReloadAndRepeat)
				{
					if (p.PlaylistRerunTimer != null && cancelTime < p.PlaylistRerunTimer.DateTimeToRun)
					{
						p.PlaylistRerunTimer.Stop();
						p.PlaylistRerunTimer = null;
						if (p.PlaylistReloadTimer != null)
						{
							p.PlaylistReloadTimer.Stop();
							p.PlaylistReloadTimer = null;
						}
						QueueUnloadCallback(p, cancelTime.AddSeconds(Config.PlaylistCleanupDelay));
						engine.CancelPlaylist(p, cancelTime);
						return;
					}
					if (p.UnloadTimer != null)
					{
						p.UnloadTimer.Stop();
						p.UnloadTimer = null;
					}
					if (p.PlaylistCancellationTimer == null)
					{
						string cancelCommand = p.PlaylistParameters.CreateCancelCommand(cancelTime);
						DateTimeFrames cancelCommandTime = cancelTime.AddSeconds(0L);
						DateTimeFrames cutoff = TSIIBoard.Instance.RenderTime;
						if (cancelCommandTime <= cutoff)
						{
							TWC.I2.RenderController.RenderingEngines.Playlist.SendCommandToExecutioner(async: false, cancelCommand);
						}
						else
						{
							p.PlaylistCancellationTimer = TWC.I2.RenderController.RenderingEngines.Playlist.SendCommandToExecutioner(cancelCommandTime, async: true, cancelCommand);
						}
					}
					else
					{
						p.PlaylistCancellationTimer.Stop();
						p.PlaylistCancellationTimer = null;
						engine.CancelPlaylist(p, cancelTime);
					}
				}
				else if (!p.IsRunning)
				{
					Log.Error("Cannot schedule a playlist cancel in the future! Playlist {0} is not running yet.", id);
				}
				else
				{
					QueueUnloadCallback(p, cancelTime.AddSeconds(Config.PlaylistCleanupDelay));
					engine.CancelPlaylist(p, cancelTime);
				}
			}
			catch (EngineConnectionException)
			{
				Reset();
				throw;
			}
			catch (Exception ex2)
			{
				Log.Error("Error scheduling cancellation of playlist {0}. Reason: {1}", id, ex2);
				throw;
			}
		}

		private void UnloadPlaylist(string id)
		{
			Log.Info("Unloading playlist {0} in {1}", id, engine.Name);
			if (!playlists.ContainsKey(id))
			{
				Log.Debug("UnloadPlaylist - playlists[] does not contain key {0}.", id);
				return;
			}
			try
			{
				TWC.I2.RenderController.RenderingEngines.Playlist p = playlists[id];
				bool success = true;
				string errString = "";
				foreach (Window window in p.WindowList)
				{
					if (!window.AllLoaded)
					{
						success = false;
						errString = "All products were not loaded.";
						break;
					}
				}
				if (!AdAuditRecord.IsACopySplit(id))
				{
					AdAuditRecord.LogEvent(id, success, errString);
				}
				EventLogger.LogEvent(new PlaylistVizEndEvent(id, success));
				engine.UnloadPlaylist(p);
			}
			catch (EngineConnectionException ex)
			{
				Reset();
				throw ex;
			}
			catch (Exception ex2)
			{
				Log.Error("Error unloading playlist {0}. Reason: {1}", id, ex2);
				throw ex2;
			}
			finally
			{
				lock (playlistsLock)
				{
					playlists.Remove(id);
				}
			}
		}

		private Window ProcessWindow(XmlElement element)
		{
			string id = XmlUtil.GetAttr(element, "id");
			string transition = XmlUtil.GetAttr(element, "transition", "");
			string scrollWindow = XmlUtil.GetAttr(element, "scrollWindow", "");
			bool immediateReplace = Convert.ToBoolean(XmlUtil.GetAttr(element, "immediateReplace", "True"));
			Window w = engine.WindowFactory(id, transition, scrollWindow, immediateReplace);
			tempSceneMap.Clear();
			foreach (XmlElement def in element.SelectNodes("Scenes/Scene"))
			{
				ProcessSceneDefinition(def);
			}
			List<SceneRef> sceneSequence = new List<SceneRef>();
			XmlElement sequence = (XmlElement)element.SelectSingleNode("SceneSequence");
			if (sequence == null)
			{
				throw new ApplicationException($"Invalid Playlist Error: No Sequence Blocks Defined for window {id}");
			}
			tempSceneCount.Clear();
			ProcessSequence(w, sequence, sceneSequence);
			w.SceneSequence = sceneSequence;
			return w;
		}

		private void ProcessSceneDefinition(XmlElement element)
		{
			string id = XmlUtil.GetAttr(element, "id");
			string path = XmlUtil.GetAttr(element, "path");
			string name = XmlUtil.GetAttr(element, "name", "");
			string displayBucket = XmlUtil.GetAttr(element, "displayBucket", "");
			string displayIcon = XmlUtil.GetAttr(element, "displayIcon", "");
			bool hideInTransition = XmlUtil.GetAttr(element, "hideInTransition", "false").ToLower() == "true";
			if (string.IsNullOrEmpty(name))
			{
				name = ((!path.Contains("\\")) ? path : path.Substring(path.LastIndexOf("\\") + 1));
			}
			Scene s = engine.SceneFactory(id, path, name, displayBucket, displayIcon, hideInTransition);
			foreach (XmlElement e in element.SelectNodes("Refs/Ref"))
			{
				s.AddDataReference(ProcessRefs(e));
			}
			tempSceneMap.Add(id, s);
		}

		private void ProcessSequence(Window w, XmlElement element, List<SceneRef> sl)
		{
			int repeat = Convert.ToInt32(XmlUtil.GetAttr(element, "repeat", "0"));
			do
			{
				foreach (object node in element.ChildNodes)
				{
					if (!(node is XmlElement e))
					{
						continue;
					}
					if (e.Name == "SceneRef")
					{
						string id = XmlUtil.GetAttr(e, "sceneId");
						long duration = Convert.ToInt32(XmlUtil.GetAttr(e, "duration"));
						Scene scene = tempSceneMap[id];
						Scene newScene;
						if (!tempSceneCount.ContainsKey(id))
						{
							tempSceneCount[id] = 1;
							newScene = scene;
						}
						else
						{
							tempSceneCount[id]++;
							newScene = (Scene)scene.Clone();
						}
						string newId = $"{id}-{tempSceneCount[id]}";
						sl.Add(new SceneRef(newId, duration));
						newScene.Id = newId;
						w.AddScene(newScene);
					}
					if (e.Name == "SceneSequence")
					{
						ProcessSequence(w, e, sl);
					}
				}
			}
			while (repeat-- > 0);
		}

		private DataReference ProcessRefs(XmlElement element)
		{
			string name = XmlUtil.GetAttr(element, "name");
			string type = XmlUtil.GetAttr(element, "type");
			string key = XmlUtil.GetAttr(element, "resolvedKey");
			string template = XmlUtil.GetAttr(element, "template", null);
			DataReference dr = engine.DataReferenceFactory(name, type, key, template);
			XmlNode node = element.SelectSingleNode(type);
			foreach (XmlNode n in node.ChildNodes)
			{
				if (n.NodeType == XmlNodeType.Element)
				{
					dr.AddDataElement(n.Name, n.InnerText);
				}
			}
			return dr;
		}

		public PlaylistManager(IRenderingEngine engine)
		{
			this.engine = engine;
		}
	}
}
