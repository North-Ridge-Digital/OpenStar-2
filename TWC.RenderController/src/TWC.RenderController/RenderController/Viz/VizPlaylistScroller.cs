using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Text;
using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	internal class VizPlaylistScroller : ICloneable
	{

		public VizPlaylistScroller(VizScene scene, string path, VizDirector director, string dataTable, int playOffset, PLAYLIST_SCROLLER_TYPE type)
			: this(scene, path, director, dataTable, playOffset, type, 0, 0, 0, 0, 0, 0, 0, 0)
		{
		}

		[Conditional("DEBUG")]
		private void OverrideSettings()
		{
			try
			{
				string filename = "C:\\Program Files\\TWC\\I2\\Config\\PlaylistScrollers.txt";
				if (!File.Exists(filename))
				{
					return;
				}
				string[] lines = File.ReadAllLines(filename);
				string[] array = lines;
				foreach (string rawLine in array)
				{
					string line = (string.IsNullOrWhiteSpace(rawLine) ? string.Empty : rawLine.Trim());
					if (line.Length == 0 || line[0] == '#')
					{
						continue;
					}
					int equals = line.IndexOf('=');
					if (equals < 0)
					{
						continue;
					}
					string left = line.Substring(0, equals).Trim().ToLower();
					int dot = left.IndexOf(".");
					if (dot >= 0)
					{
						string leftType = left.Substring(0, dot).Trim().ToLower();
						if (leftType != type.ToString().ToLower())
						{
							continue;
						}
						left = left.Substring(dot + 1).Trim();
					}
					string right = line.Substring(equals + 1).Trim().ToLower();
					Log.Debug("Overriding {0} = {1}", left, right);
					switch (left)
					{
					case "introproducts":
						introProducts = int.Parse(right);
						break;
					case "introframes":
						introFrames = int.Parse(right);
						break;
					case "outroproducts":
						outroProducts = int.Parse(right);
						break;
					case "outroframes":
						outroFrames = int.Parse(right);
						break;
					case "delayvisibilityframes":
						delayVisibilityFrames = int.Parse(right);
						break;
					case "initialtransitionframes":
						initialTransitionFrames = long.Parse(right);
						break;
					case "finaltruncatedframes":
						finalTruncatedFrames = long.Parse(right);
						break;
					}
				}
			}
			catch (Exception ex)
			{
				Log.Debug("Exception while processing override file: " + ex.Message);
			}
		}

		public object Clone()
		{
			VizPlaylistScroller clone = (VizPlaylistScroller)MemberwiseClone();
			clone.director = (VizDirector)director.Clone();
			foreach (VizPlaylistScrollerContainer c in containers)
			{
				clone.containers.Add((VizPlaylistScrollerContainer)c.Clone());
			}
			foreach (VizPlaylistItem i in items)
			{
				clone.items.Add((VizPlaylistItem)i.Clone());
			}
			return clone;
		}

		private VizScene scene;

		private string path;

		private Playlist playlist;

		private VizDirector director;

		private string dataTable;

		private int playOffset;

		private List<VizPlaylistScrollerContainer> containers;

		private List<VizPlaylistItem> items;

		private PLAYLIST_SCROLLER_TYPE type;

		private int introProducts;

		private int introFrames;

		private int outroProducts;

		private int outroFrames;

		private int delayVisibilityFrames;

		private long initialHiddenFrames = -1L;

		private long finalHiddenFrames = -1L;

		private long initialTransitionFrames;

		private long finalTruncatedFrames;

		private int repeatedItemCount;

		public string Path => path;

		public VizScene ParentScene
		{
			set
			{
				scene = value;
			}
		}

		public void CreateContainer(string path, int offset)
		{
			containers.Add(new VizPlaylistScrollerContainer(path, offset));
		}

		public void UpdatePlaylist(Window playlistWindow, string scroll)
		{
			items.Clear();
			playlist = scene.ParentWindow.ParentPlaylist;
			scroll = scroll.ToLower();
			string name = null;
			uint duration = 0u;
			if (playlistWindow == null)
			{
				return;
			}
			foreach (SceneRef e in playlistWindow.SceneSequence)
			{
				VizScene vs = (VizScene)playlistWindow.GetScene(e.Id);
				string value = string.Empty;
				if (type == PLAYLIST_SCROLLER_TYPE.TEXT || type == PLAYLIST_SCROLLER_TYPE.PROGRESS_BAR)
				{
					switch (scroll)
					{
					case "displayproduct":
					case "displayname":
					case "name":
						value = vs.DisplayName;
						break;
					case "displaybucket":
					case "bucketname":
					case "bucket":
						value = vs.DisplayBucket;
						break;
					default:
						value = string.Empty;
						break;
					}
				}
				else if (type == PLAYLIST_SCROLLER_TYPE.IMAGE)
				{
					value = vs.DisplayIcon;
				}
				if (value == name)
				{
					duration += (uint)(int)e.Duration;
					continue;
				}
				if (name != null)
				{
					items.Add(new VizPlaylistItem(name, duration));
				}
				name = value;
				duration = (uint)e.Duration;
			}
			if (name != null)
			{
				items.Add(new VizPlaylistItem(name, duration));
			}
		}

		internal void ExamineSceneBeforeScheduling(VizWindow playlistWindow, DateTimeFrames startTime)
		{
			for (int i = 0; i < items.Count; i++)
			{
				Log.Debug("VizPlaylistScroller: {0} has VizPlaylistItem[{1}] = {2}", type, i, items[i]);
				if (items[i].Name.Length == 0)
				{
					Log.Warning("VizPlaylistItem: Playlist item {0} has an empty name. This will cause problems with the display of the playlist scroller. The buckets should be refreshed in IBOSS.", i);
				}
			}
			CalculateIntroAndOutroDurations(playlistWindow);
			if (introProducts > 0 || introFrames > 0 || outroProducts > 0 || outroFrames > 0)
			{
				for (int j = 0; j < items.Count; j++)
				{
					Log.Debug("VizPlaylistScroller: after intro/outro {0} has VizPlaylistItem[{1}] = {2}", type, j, items[j]);
				}
			}
			UpdateDataTable();
		}

		public IEnumerable<VizTimedCommand> ScheduleCommands(DateTimeFrames sceneStartTime)
		{
			DateTimeFrames cmdTime = sceneStartTime.AddFrames(-scene.ExtraDelayFrames);
			List<VizTimedCommand> cmds = new List<VizTimedCommand>();
			if (playlist == null)
			{
				return cmds;
			}
			Log.Debug("VizPlaylistScroller: Scroller Type is {0}. Playlist items count is: {1}, playOffset is: {2}", type, items.Count, playOffset);
			if (type == PLAYLIST_SCROLLER_TYPE.PROGRESS_BAR)
			{
				int index = 1;
				foreach (VizPlaylistItem item in items)
				{
					DateTimeFrames afterIntroTime = cmdTime.AddFrames(item.IntroFrames);
					string cmdString = $"T{afterIntroTime.Time} {scene.VizPath}*TREE*{containers[0].Path}*FUNCTION*ControlDPObject*input SET {playlist.Id}_{index}";
					cmds.Add(new VizTimedCommand(afterIntroTime, cmdString));
					string cmd2 = director.Reset($"T{afterIntroTime.Time}");
					cmds.Add(new VizTimedCommand(afterIntroTime, cmd2));
					cmd2 = director.Continue($"T{afterIntroTime.Time}");
					cmds.Add(new VizTimedCommand(afterIntroTime, cmd2));
					DateTimeFrames itemStart = cmdTime;
					DateTimeFrames nextTime = itemStart.AddFrames(item.Duration);
					long addAmt = Math.Max(item.Duration + playOffset, 0L);
					cmdTime = itemStart.AddFrames((uint)addAmt);
					Log.Debug("VizPlaylistItem: PROGRESS BAR {0} for {1} frames ({2} to {3})", item.Name, addAmt, itemStart, cmdTime);
					cmdTime = nextTime;
					index++;
				}
			}
			else
			{
				int index2 = 0;
				foreach (VizPlaylistItem item2 in items)
				{
					if (index2 == 0)
					{
						foreach (VizPlaylistScrollerContainer container in containers)
						{
							int offset = 0;
							if (index2 + container.Offset < items.Count + repeatedItemCount)
							{
								offset = (index2 + container.Offset) % items.Count + 1;
							}
							string cmdString2 = $"T{cmdTime.Time} {scene.VizPath}*TREE*{container.Path}*FUNCTION*ControlDPObject*input SET {playlist.Id}_{offset}";
							cmds.Add(new VizTimedCommand(cmdTime, cmdString2));
						}
					}
					DateTimeFrames itemStart2 = cmdTime;
					DateTimeFrames nextTime2 = itemStart2.AddFrames(item2.Duration);
					long addAmt2 = Math.Max(item2.Duration + playOffset, 0L);
					cmdTime = itemStart2.AddFrames((uint)addAmt2);
					Log.Debug("VizPlaylistItem: {0} for {1} frames ({2} to {3})", item2.Name, addAmt2, itemStart2, cmdTime);
					foreach (VizPlaylistScrollerContainer container2 in containers)
					{
						int offset2 = 0;
						if (index2 + container2.Offset < items.Count + repeatedItemCount)
						{
							offset2 = (index2 + container2.Offset) % items.Count + 1;
						}
						string cmdString3 = $"T{cmdTime.Time} {scene.VizPath}*TREE*{container2.Path}*FUNCTION*ControlDPObject*input SET {playlist.Id}_{offset2}";
						cmds.Add(new VizTimedCommand(cmdTime, cmdString3));
					}
					string cmd3 = director.PlaybackSection($"T{cmdTime.Time}", "Start", "End");
					cmds.Add(new VizTimedCommand(cmdTime, cmd3));
					cmdTime = nextTime2;
					index2++;
				}
				if (items.Count == 0)
				{
					foreach (VizPlaylistScrollerContainer container3 in containers)
					{
						int offset3 = 0;
						string cmd4 = $"{cmdTime.Time} {scene.VizPath}*TREE*{container3.Path}*FUNCTION*ControlDPObject*input SET {playlist.Id}_{offset3}";
						cmds.Add(new VizTimedCommand(cmdTime, cmd4));
					}
				}
			}
			if (finalHiddenFrames > 0)
			{
				cmds.Add(MakeHideCommand(cmdTime, -finalHiddenFrames));
			}
			return cmds;
		}

		private void UpdateDataTable()
		{
			StringBuilder sb = new StringBuilder();
			sb.Append(string.Format("{0}*PARAMETER*Data SET {1}[{2}_{3}] = {4}", VizConnection.Instance().DataDevice, dataTable, playlist.Id, "0", "{{"));
			sb.Append("value = \"\"\"\";");
			sb.AppendLine("}};");
			int index = 1;
			foreach (VizPlaylistItem item in items)
			{
				sb.Append(string.Format("{1}[{2}_{3}] = {4}", VizConnection.Instance().DataDevice, dataTable, playlist.Id, index, "{{"));
				sb.Append("value = \"\"" + item.Name + "\"\";");
				sb.Append("duration = \"\"" + item.VisibleDuration + "\"\";");
				sb.AppendLine("}};");
				index++;
			}
			VizConnection.Instance().SendGenericCmd(sb.ToString(), scene.ConnectionSessionId);
		}

		private void CalculateIntroAndOutroDurations(Window playlistWindow)
		{
			initialHiddenFrames = introFrames;
			for (int i = 0; i < introProducts && i < playlistWindow.SceneSequence.Count; i++)
			{
				initialHiddenFrames += playlistWindow.SceneSequence[i].Duration;
			}
			if (initialHiddenFrames > 0)
			{
				Log.Debug("VizPlaylistScroller {0}: hiding {1} intro frames", type, initialHiddenFrames);
				uint framesRemaining = (uint)initialHiddenFrames;
				for (int j = 0; j < items.Count; j++)
				{
					VizPlaylistItem item = items[j];
					uint f = Math.Min(item.Duration, framesRemaining);
					items[j] = new VizPlaylistItem(item.Name, item.Duration, f);
					framesRemaining -= f;
					if (framesRemaining == 0)
					{
						break;
					}
				}
				if (framesRemaining != 0)
				{
					Log.Warning("The scene isn't long enough for the amount of intro time assigned to it.");
				}
				scene.ExtraDelayFrames = Math.Max(0L, initialHiddenFrames - initialTransitionFrames);
				Log.Debug("VizPlaylistScroller: scene.ExtraDelayFrames = {0}", scene.ExtraDelayFrames);
			}
			finalHiddenFrames = outroFrames;
			int sceneIndex = playlistWindow.SceneSequence.Count - 1;
			for (int k = 0; k < outroProducts; k++)
			{
				finalHiddenFrames += playlistWindow.SceneSequence[sceneIndex].Duration;
				if (--sceneIndex < 0)
				{
					break;
				}
			}
			if (finalHiddenFrames > 0)
			{
				finalHiddenFrames += finalTruncatedFrames;
				Log.Info("VizPlaylistScroller {0}: hiding {1} outro frames", type, finalHiddenFrames);
				uint framesRemaining2 = (uint)finalHiddenFrames;
				int itemIndex = items.Count - 1;
				for (int l = 0; l < items.Count; l++)
				{
					VizPlaylistItem item2 = items[itemIndex];
					uint f2 = Math.Min(item2.Duration, framesRemaining2);
					items[itemIndex] = new VizPlaylistItem(item2.Name, item2.Duration, item2.IntroFrames, f2);
					framesRemaining2 -= f2;
					if (framesRemaining2 == 0)
					{
						break;
					}
					itemIndex--;
				}
				if (framesRemaining2 != 0)
				{
					Log.Warning("The scene isn't long enough for the amount of intro and outro time assigned to it.");
				}
			}
			int lastItemIndex = items.Count - 1;
			while (lastItemIndex >= 0 && items[lastItemIndex].VisibleDuration == 0)
			{
				items.RemoveAt(lastItemIndex--);
			}
		}

		private VizTimedCommand MakeHideCommand(DateTimeFrames when, long additionalFrames = 0L)
		{
			DateTimeFrames cmdTime = when.AddFrames(additionalFrames);
			Log.Debug("VizPlaylistScroller: Scheduling scroller {0} to be hidden at {1}", type, cmdTime);
			string cmd = $"T{cmdTime.Time} {scene.VizPath}*TREE*{path}*ACTIVE SET 0";
			return new VizTimedCommand(cmdTime, cmd);
		}

		private VizTimedCommand MakeShowCommand(DateTimeFrames when, long additionalFrames = 0L)
		{
			DateTimeFrames cmdTime = when.AddFrames(additionalFrames);
			Log.Info("VizPlaylistScroller: Scheduling scroller {0} to be un-hidden at {1}", type, cmdTime);
			string cmd = $"T{cmdTime.Time} {scene.VizPath}*TREE*{path}*ACTIVE SET 1";
			return new VizTimedCommand(cmdTime, cmd);
		}
		public enum PLAYLIST_SCROLLER_TYPE
		{
			TEXT,
			IMAGE,
			PROGRESS_BAR
		}

		private class VizPlaylistItem : ICloneable
		{

			public VizPlaylistItem(string name, uint duration, uint introFrames = 0u, uint outroFrames = 0u)
			{
				this.name = name;
				this.duration = duration;
				this.introFrames = 0u;
				this.outroFrames = 0u;
				if ((ulong)((long)introFrames + (long)outroFrames) > (ulong)this.duration)
				{
					Log.Warning("Invalid value for intro/outro frames was specified: {0} intro frames, {1} outro frames, {2} total frames", introFrames, outroFrames, this.duration);
				}
				else
				{
					this.introFrames = Math.Min(this.duration, introFrames);
					this.outroFrames = Math.Min(this.duration - this.introFrames, outroFrames);
				}
			}

			public object Clone()
			{
				return MemberwiseClone();
			}
			private string name;

			private uint duration;

			private readonly uint introFrames;

			private readonly uint outroFrames;

			public string Name => name;

			public uint Duration => duration;

			public uint IntroFrames => introFrames;

			public uint OutroFrames => outroFrames;

			public uint VisibleDuration => duration - (introFrames + outroFrames);

			public override string ToString()
			{
				return $"{name} duration={duration}, intro={introFrames}, outro={outroFrames}";
			}
		}

		private class VizPlaylistScrollerContainer : ICloneable
		{

			public VizPlaylistScrollerContainer(string path, int offset)
			{
				this.path = path;
				this.offset = offset;
			}

			public object Clone()
			{
				return MemberwiseClone();
			}
			private string path;

			private int offset;

			public string Path => path;

			public int Offset => offset;
		}

		public VizPlaylistScroller(VizScene scene, string path, VizDirector director, string dataTable, int playOffset, PLAYLIST_SCROLLER_TYPE type, int introProducts, int introFrames, int outroProducts, int outroFrames, int delayVisibilityFrames, int initialTransitionFrames, int finalTruncatedFrames, int repeatedItemCount)
		{
			this.scene = scene;
			this.path = path;
			playlist = null;
			this.director = director;
			this.dataTable = dataTable;
			this.playOffset = playOffset;
			containers = new List<VizPlaylistScrollerContainer>();
			items = new List<VizPlaylistItem>();
			this.type = type;
			this.introProducts = introProducts;
			this.introFrames = introFrames;
			this.outroProducts = outroProducts;
			this.outroFrames = outroFrames;
			this.delayVisibilityFrames = delayVisibilityFrames;
			this.initialTransitionFrames = initialTransitionFrames;
			this.finalTruncatedFrames = finalTruncatedFrames;
			this.repeatedItemCount = repeatedItemCount;
			if (this.repeatedItemCount > 0 && (this.introProducts != 0 || this.introFrames != 0 || this.outroProducts != 0 || this.outroFrames != 0))
			{
				Log.Info("For a scroller with a non-zero repeated item count, the intro and outro products/frames are ignored.");
				this.introProducts = (this.introFrames = (this.outroProducts = (this.outroFrames = 0)));
			}
		}
	}
}
