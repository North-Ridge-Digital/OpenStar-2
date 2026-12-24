using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml;
using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.Util;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizWindow : Window
	{

		public static bool operator ==(VizWindow w1, VizWindow w2)
		{
			if (object.ReferenceEquals(w1, w2))
			{
				return true;
			}
			if ((object)w1 == null || (object)w2 == null)
			{
				return false;
			}
			if (w1.Id != w2.Id)
			{
				return false;
			}
			if (w1.SceneSequence.Count != w2.SceneSequence.Count)
			{
				return false;
			}
			for (int ii = 0; ii < w1.SceneSequence.Count; ii++)
			{
				if (w1.SceneSequence[ii].Id != w2.SceneSequence[ii].Id)
				{
					return false;
				}
				if (w1.SceneSequence[ii].Duration != w2.SceneSequence[ii].Duration)
				{
					return false;
				}
				VizScene s1 = (VizScene)w1.GetScene(w1.SceneSequence[ii].Id);
				VizScene s2 = (VizScene)w2.GetScene(w2.SceneSequence[ii].Id);
				if (s1 != s2)
				{
					return false;
				}
			}
			return true;
		}

		public static bool operator !=(VizWindow w1, VizWindow w2)
		{
			return !(w1 == w2);
		}

		public override int GetHashCode()
		{
			return base.GetHashCode();
		}

		public override bool Equals(object o)
		{
			return this == (VizWindow)o;
		}
		public class TransitionInfo
		{
			public string path;

			public int duration;
		}

		private int vizLayer;

		private TransitionInfo vizTransition;

		private string clearLayerCmdNumber;

		private string transitionMapPath;

		private Stopwatch stopwatch = new Stopwatch();

		private Dictionary<string, TransitionInfo> transitionMap = new Dictionary<string, TransitionInfo>();

		private Regex r = new Regex("^T[0-9]+:[0-9]+:[0-9]+:[0-9]+ +(?<cmdNumber>[0-9]*) *.*$");

		private long initialHiddenFrames;

		public int VizLayer => vizLayer;

		public TransitionInfo VizTransition => vizTransition;

		public string ClearLayerCmdNumber => clearLayerCmdNumber;

		public long InitialHiddenFrames => initialHiddenFrames;

		public override void Load()
		{
			long lookAhead = base.SceneLoadPreRoll * 30;
			long timeIndex = 0L;
			foreach (SceneRef e in base.SceneSequence)
			{
				DateTime begin = DateTime.UtcNow;
				VizScene vs = (VizScene)GetScene(e.Id);
				vs.LoadScene(base.ParentPlaylist, loadAudio: true, base.SceneDurationMap[e.Id]);
				timeIndex += base.SceneDurationMap[e.Id];
				DateTime end1 = DateTime.UtcNow;
				TimeSpan d = end1 - begin;
				Log.Debug("LOADING: Background Load Time = {0}  in Load", d.ToString());
				if (timeIndex > lookAhead)
				{
					break;
				}
			}
		}

		public void LoadAndScheduleScenes(List<VizTimedCommand> timedCommands, DateTimeFrames? endCmdTime)
		{
			if (!PlaylistManager.IsConnected() || base.ParentPlaylist.IsCancelled)
			{
				return;
			}
			bool lookAhead = true;
			bool moreProducts = true;
			DateTimeFrames startTime = nextToRun.Current.StartTime;
			DateTimeFrames lookAheadTime = startTime.AddSeconds(base.SceneLoadPreRoll);
			while (lookAhead)
			{
				stopwatch.Reset();
				stopwatch.Start();
				VizScene vs = (VizScene)GetScene(nextToRun.Current.Id);
				if (vs.LoadScene(base.ParentPlaylist, loadAudio: true, base.SceneDurationMap[nextToRun.Current.Id]))
				{
					Log.Debug("LOADING: Background Load Time = {0} in LoadAndScheduleScenes", stopwatch.Elapsed);
				}
				DateTimeFrames now = TSIIBoard.Instance.RenderTime;
				if (now > startTime)
				{
					Log.Warning("LOADING: PRE-ROLL EXCEEDED! LOAD time too long for {0}. Start supposed to be: {1}, but Board Render Time is: {2}.", vs.VizPath, startTime, now);
				}
				long duration = nextToRun.Current.Duration;
				Log.Debug("LOADING: {0} Duration = {1}", vs.VizPath, duration);
				DateTimeFrames endTime = startTime.AddFrames((uint)duration);
				if (now >= endTime)
				{
					HandleMissedPlayback(vs, now, endTime);
				}
				else
				{
					GenTimedCmds(timedCommands, startTime, vs, duration);
				}
				stopwatch.Stop();
				Log.Debug("LOADING: Complete Load Time = {0}", stopwatch.Elapsed);
				if (base.ParentPlaylist.IsCancelled)
				{
					vs.SafeCloseScene(deleteScene: true);
					return;
				}
				if (nextToRun.MoveNext())
				{
					startTime = nextToRun.Current.StartTime;
					if (startTime > lookAheadTime)
					{
						lookAhead = false;
					}
				}
				else
				{
					lookAhead = false;
					moreProducts = false;
					base.AllLoaded = true;
				}
			}
			if (moreProducts)
			{
				SchedulePreRollCallback(timedCommands);
			}
		}

		private void GenTimedCmds(List<VizTimedCommand> timedCommands, DateTimeFrames startTime, VizScene vs, long duration)
		{
			EventLogger.LogEvent(new PlaylistSceneVizLoadEvent(base.ParentPlaylist.Id, base.Id, vs.ScenePath, success: true));
			vs.ExamineTimelineBeforeScheduling(this, startTime);
			startTime = startTime.AddFrames(vs.ExtraDelayFrames);
			List<VizTimedCommand> timelineEvents = ScheduleScenePlayback(vs, startTime);
			timelineEvents.AddRange(vs.ScheduleTimelineEvents(startTime, duration, out var stopPoint));
			if (stopPoint != null && !string.IsNullOrEmpty(stopPoint.Cmd))
			{
				VizPlaylist vp = (VizPlaylist)base.ParentPlaylist;
				vp.StopPointCmd = stopPoint.Cmd;
			}
			if (timedCommands != null)
			{
				timedCommands.AddRange(timelineEvents);
			}
			else
			{
				SendTimedCmds(timelineEvents);
			}
		}

		private void HandleMissedPlayback(VizScene vs, DateTimeFrames now, DateTimeFrames endTime)
		{
			EventLogger.LogEvent(new PlaylistSceneVizLoadEvent(base.ParentPlaylist.Id, base.Id, vs.ScenePath, success: false));
			Log.Error("LOADING: LOAD time failure! Skipping Product Playback of {0}! End Supposed to be: {1}, but Board Render Time is {2}", vs.VizPath, endTime, now);
			Log.Debug("LOADING: Product {0} loaded too late. Load completed {1} frames after product was supposed to end!", vs.VizPath, now - endTime);
			vs.SafeCloseScene(deleteScene: true);
		}

		private void SchedulePreRollCallback(List<VizTimedCommand> timedCommands)
		{
			DateTimeFrames fireTime = nextToRun.Current.StartTime.AddSeconds(-base.SceneLoadPreRoll);
			int currentSceneIndex = base.SceneIndexMap[nextToRun.Current.Id];
			if (currentSceneIndex > 0 && currentSceneIndex < base.SceneSequence.Count)
			{
				VizScene vs = (VizScene)GetScene(base.SceneSequence[currentSceneIndex - 1].Id);
				if (vs.ScenePreload != null && vs.ScenePreload.UseStartTime)
				{
					fireTime = base.SceneSequence[currentSceneIndex - 1].StartTime;
					Log.Debug("LOADING: {0} use start time to load the next scene - fireTime = {1}", vs.ScenePath, fireTime);
				}
			}
			DateTimeFrames nowTime = TSIIBoard.Instance.RenderTime;
			if (nowTime > fireTime)
			{
				fireTime = nowTime;
			}
			try
			{
				preRollTimer = new RenderControllerTimer(fireTime);
				preRollTimer.Elapsed += delegate
				{
					try
					{
						Log.Debug("LOADING: Firing Pre-Roll Timer");
						LoadAndScheduleScenes(null, null);
					}
					catch (EngineConnectionException)
					{
						Log.Debug("Pre-Roll Timer CallBack: EngineConnectionException occured while calling LoadAndScheduleScenes. Will call Reset.");
						PlaylistManager.Instance().Reset();
					}
					catch (Exception ex3)
					{
						Log.Error("Pre-Roll Timer CallBack: Error while calling LoadAndScheduleScenes. Will call CancelPlaylist. Exception: {0}", ex3.ToString());
						PlaylistManager.Instance().CancelPlaylist(base.ParentPlaylist.Id, null);
					}
				};
				preRollTimer.Start();
			}
			catch (ArgumentException)
			{
				Log.Warning("LOADING: Late pre-roll timer! Executing scheduling loop NOW! Supposed to run at: {0}", fireTime.ToString());
				LoadAndScheduleScenes(timedCommands, null);
			}
		}

		public override void Run(DateTimeFrames scheduledStartTime, long startDelay)
		{
			DateTimeFrames endCmdTime = scheduledStartTime.AddFrames(-startDelay);
			foreach (SceneRef e in base.SceneSequence)
			{
				e.StartTime = endCmdTime;
				endCmdTime = endCmdTime.AddFrames((uint)e.Duration);
			}
			if (!base.ParentPlaylist.PlaylistParameters.ReloadAndRepeat)
			{
				Clear(endCmdTime);
			}
			VizPlaylist vp = (VizPlaylist)base.ParentPlaylist;
			nextToRun = base.SceneSequence.GetEnumerator();
			if (nextToRun.MoveNext())
			{
				LoadAndScheduleScenes(vp.InitalTimedCommands, endCmdTime);
			}
		}

		public override void Update(DateTimeFrames startTime, Window w)
		{
			DateTimeFrames cmdTime = startTime;
			VizWindow vw = (VizWindow)w;
			foreach (SceneRef e in vw.SceneSequence)
			{
				e.StartTime = cmdTime;
				VizScene vs = (VizScene)GetScene(e.Id);
				VizTimedCommand stopPoint = vs.Update(cmdTime, e.Duration, w.GetScene(e.Id), w.ImmediateReplace);
				if (stopPoint != null && !string.IsNullOrEmpty(stopPoint.Cmd))
				{
					VizPlaylist vp = (VizPlaylist)base.ParentPlaylist;
					vp.StopPointCmd = stopPoint.Cmd;
					SendTimedCmd(stopPoint);
				}
				cmdTime = cmdTime.AddFrames((uint)e.Duration);
			}
			if (!base.ParentPlaylist.PlaylistParameters.ReloadAndRepeat)
			{
				Clear(cmdTime);
			}
		}

		public override void Unload()
		{
			string runningScene = string.Empty;
			if (base.ParentPlaylist.IsRunning)
			{
				runningScene = VizConnection.Instance().SendGenericCmd($"REND*{vizLayer} GET_OBJECT", base.ConnectionSessionId);
			}
			foreach (SceneRef e in base.SceneSequence)
			{
				VizScene vs = (VizScene)GetScene(e.Id);
				if (runningScene == vs.VizPath)
				{
					VizConnection.Instance().SendGenericCmd($"REND*{vizLayer} SET_OBJECT", base.ConnectionSessionId);
				}
			}
			CloseAllScenes(deleteFromDisk: true);
		}

		public override void Clear()
		{
			VizConnection.Instance().SendGenericCmd(BuildClearLayerString(), base.ConnectionSessionId);
		}

		public override void Clear(DateTimeFrames actualClearTime)
		{
			CancelPendingClear();
			string cmd = $"T{actualClearTime.Time} REND*{VizLayer} SET_OBJECT";
			VizTimedCommand tc = new VizTimedCommand(actualClearTime, cmd);
			string cmdNumber = null;
			string resp = VizConnection.Instance().SendTimedCmd(tc, base.ConnectionSessionId);
			Match m = r.Match(resp);
			if (m != null)
			{
				cmdNumber = m.Groups["cmdNumber"].Value;
			}
			clearLayerCmdNumber = cmdNumber;
		}

		public override void CancelPendingClear()
		{
			if (!string.IsNullOrEmpty(clearLayerCmdNumber))
			{
				CancelTimedCmd(clearLayerCmdNumber);
			}
			clearLayerCmdNumber = string.Empty;
		}

		public override void Reset()
		{
			ClearCallbackTimer();
			CancelPendingClear();
			CloseAllScenes(deleteFromDisk: true);
		}

		private void CloseAllScenes(bool deleteFromDisk)
		{
			if (PlaylistManager.IsConnected())
			{
				Dictionary<string, VizScene> scenes = new Dictionary<string, VizScene>();
				foreach (SceneRef scene in base.SceneSequence)
				{
					VizScene vs = (VizScene)GetScene(scene.Id);
					if (!(vs == null) && !string.IsNullOrWhiteSpace(vs.VizPath) && vs.isLoaded)
					{
						string v = vs.VizPath.Substring(6);
						scenes.Add(v, vs);
					}
				}
				List<string> cmds = new List<string>(scenes.Count + 1);
				foreach (VizScene scene2 in scenes.Values)
				{
					cmds.Add($"{scene2.VizPath} CLOSE");
				}
				cmds.Add("SCENE INFO");
				List<string> responses;
				try
				{
					responses = VizConnection.Instance().SendGenericCmds(cmds, base.ConnectionSessionId);
				}
				catch (Exception ex)
				{
					responses = null;
					Log.Error(ex.ToString());
				}
				if (responses != null && responses.Count > 0)
				{
					HashSet<string> unloadedScenes = new HashSet<string>(scenes.Keys);
					string sceneInfo = responses[responses.Count - 1];
					MatchCollection matches = VizConnection.Instance().InfoRegEx.Matches(sceneInfo);
					foreach (Match match in matches)
					{
						string sceneName = match.Groups["NAME"].Value;
						unloadedScenes.Remove(sceneName);
					}
					foreach (KeyValuePair<string, VizScene> kvp in scenes)
					{
						if (unloadedScenes.Contains(kvp.Key))
						{
							kvp.Value.isLoaded = false;
						}
					}
				}
			}
			if (!deleteFromDisk)
			{
				return;
			}
			foreach (SceneRef scene3 in base.SceneSequence)
			{
				VizScene vs2 = (VizScene)GetScene(scene3.Id);
				if (vs2 != null && vs2.RunTimeName != null)
				{
					try
					{
						File.Delete(vs2.RunTimeName);
					}
					catch (Exception ex2)
					{
						Log.Warning(ex2.ToString());
					}
				}
			}
		}

		private int GetVizLayer(string windowId)
		{
			try
			{
				int layerDepth = Convert.ToInt32(windowId);
				if (layerDepth < 1 || layerDepth > 11)
				{
					throw new ApplicationException($"Unknown window id {windowId}. Cannot load playlist.");
				}
				return layerDepth + 1;
			}
			catch
			{
				throw new ApplicationException($"Unknown window id {windowId}. Cannot load playlist.");
			}
		}

		private TransitionInfo GetVizTransition(string vt)
		{
			if (vt.Length == 0)
			{
				return null;
			}
			try
			{
				XmlDocument doc = new XmlDocument();
				doc.Load(transitionMapPath);
				foreach (XmlElement e in doc.SelectNodes("/Transitions/Transition"))
				{
					string name = e.GetAttribute("name");
					TransitionInfo t = new TransitionInfo();
					t.path = string.Format("SCENE*{0}", e.GetAttribute("scene"));
					t.duration = Convert.ToInt32(e.GetAttribute("duration"));
					transitionMap.Add(name, t);
				}
			}
			catch (Exception)
			{
				throw new ApplicationException($"Error loading transition map {transitionMapPath}. Cannot load playlist.");
			}
			if (transitionMap.ContainsKey(vt))
			{
				return transitionMap[vt];
			}
			throw new ApplicationException($"Unknown transition {vt}. Cannot load playlist");
		}

		private void LoadTransition()
		{
			if (vizTransition != null)
			{
				if (vizLayer != 2)
				{
					Log.Warning("Transitions other than CUT in the {0} are not supported.", vizLayer);
				}
				else
				{
					VizConnection.Instance().SendBackgroundLoad(vizTransition.path, base.ConnectionSessionId);
				}
			}
		}

		private List<VizTimedCommand> ScheduleScenePlayback(VizScene vs, DateTimeFrames startTime)
		{
			string scene = vs.VizPath;
			List<VizTimedCommand> cmdList = new List<VizTimedCommand>();
			if (vizTransition != null && vizLayer == 2)
			{
				cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} PLAY*MAIN_LAYER SET BACK"));
				cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} PLAY*SCENE*NAME SET {scene}"));
				cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} PLAY*SCENE*SWITCH SET {VizTransition.path}"));
				cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} PLAY*SCENE*DURATION*ACTIVE SET ON"));
				cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} PLAY*SCENE*DURATION*TIME SET {VizTransition.duration}"));
				cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} PLAY TAKE"));
			}
			else
			{
				initialHiddenFrames = 0L;
				if (vs.HideInTransition)
				{
					if (vs.SceneTransitionInfo == null)
					{
						Log.Debug("In VizWindow.ScheduleScenePlayback 672 vs.SceneTransitionInfo is null");
					}
					else
					{
						if (!string.IsNullOrWhiteSpace(vs.SceneTransitionInfo.InitialPausePoint))
						{
							VizDirectorEvent de = vs.FindTimelineEvent(vs.SceneTransitionInfo.InitialPausePoint);
							if (de != null)
							{
								initialHiddenFrames += de.Position;
							}
							else
							{
								Log.Error("The scene " + vs.ScenePath + " does not have an event named " + vs.SceneTransitionInfo.InitialPausePoint);
							}
						}
						initialHiddenFrames += vs.SceneTransitionInfo.InitialOffsetFrames;
					}
				}
				if (initialHiddenFrames == 0)
				{
					cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} {scene}*STAGE SHOW 0.0"));
					cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} REND*{vizLayer} SET_OBJECT_ONCE {scene}"));
					cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} {scene}*STAGE START"));
				}
				else
				{
					DateTimeFrames revealTime = startTime;
					startTime = startTime.AddFrames(-initialHiddenFrames);
					cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} {scene}*STAGE SHOW 0.0"));
					cmdList.Add(new VizTimedCommand(startTime, $"T{startTime.Time} {scene}*STAGE START"));
					cmdList.Add(new VizTimedCommand(revealTime, $"T{revealTime.Time} REND*{vizLayer} SET_OBJECT_ONCE {scene}"));
				}
			}
			return cmdList;
		}

		private string BuildClearLayerString()
		{
			return $"REND*{VizLayer} SET_OBJECT";
		}

		private string SendTimedCmd(VizTimedCommand cmd)
		{
			VizPlaylist vp = (VizPlaylist)base.ParentPlaylist;
			return vp.SendTimedCmd(cmd);
		}

		private void SendTimedCmds(IEnumerable<VizTimedCommand> cmds)
		{
			VizPlaylist vp = (VizPlaylist)base.ParentPlaylist;
			vp.SendTimedCmds(cmds);
		}

		private void CancelTimedCmd(string cmdNumber)
		{
			VizPlaylist vp = (VizPlaylist)base.ParentPlaylist;
			vp.CancelTimedCmd(cmdNumber);
		}

		public VizWindow(string id, string transition, string scrollWindow, bool immediateReplace)
			: base(id, transition, scrollWindow, immediateReplace)
		{
			transitionMapPath = Path.Combine(Config.ManagedConfigRoot, "TransitionMap.xml");
			vizLayer = GetVizLayer(id);
			vizTransition = GetVizTransition(transition);
		}
	}
}
