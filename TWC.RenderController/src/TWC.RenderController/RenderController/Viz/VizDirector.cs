using System.Collections.Generic;
using System;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizDirector : ICloneable
	{
		public class DirectorSoundClip : ICloneable
		{

			public DirectorSoundClip(int track, long time, float clipStart, float clipEnd, string clipFilename)
			{
				this.track = track;
				this.time = time;
				this.clipStart = clipStart;
				this.clipEnd = clipEnd;
				this.clipFilename = clipFilename;
				clipVolume = 1.0;
				clipBalance = 0.0;
			}

			public object Clone()
			{
				return MemberwiseClone();
			}
			private int track;

			private long time;

			private double clipStart;

			private double clipEnd;

			private double clipVolume;

			private double clipBalance;

			private string clipFilename;

			public int Track => track;

			public long Position => time;

			public double ClipStart => clipStart;

			public double ClipEnd => clipEnd;

			public double ClipVolume => clipVolume;

			public double ClipBalance => clipBalance;

			public string ClipFilename => clipFilename;
		}

		public override string ToString()
		{
			return "VizDirector(Name=" + name + ", Duration=" + duration + ", StartFrame=" + startFrame + ", ParentScene=" + parentScene.Id;
		}

		public object Clone()
		{
			VizDirector clone = (VizDirector)MemberwiseClone();
			clone.animList = new List<string>(animList);
			clone.soundList = new List<DirectorSoundClip>();
			foreach (DirectorSoundClip clip in soundList)
			{
				clone.soundList.Add((DirectorSoundClip)clip.Clone());
			}
			clone.eventList = new List<VizDirectorEvent>();
			foreach (VizDirectorEvent de in eventList)
			{
				clone.eventList.Add((VizDirectorEvent)de.Clone());
			}
			return clone;
		}

		private string name;

		private long duration;

		private long startFrame;

		private List<VizDirectorEvent> eventList = new List<VizDirectorEvent>();

		private List<string> animList = new List<string>();

		private List<DirectorSoundClip> soundList = new List<DirectorSoundClip>();

		private VizScene parentScene;

		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		public long Duration
		{
			get
			{
				return duration;
			}
			set
			{
				duration = value;
			}
		}

		public long StartFrame
		{
			get
			{
				return startFrame;
			}
			set
			{
				startFrame = value;
			}
		}

		public IList<VizDirectorEvent> EventList => eventList;

		public IList<string> AnimationList => animList;

		public IList<DirectorSoundClip> SoundList => soundList;

		public long DefaultEventDuration
		{
			get
			{
				long total = 0L;
				foreach (VizDirectorEvent de in eventList)
				{
					total += de.DefaultDuration;
				}
				return total;
			}
		}

		public VizScene ParentScene
		{
			set
			{
				parentScene = value;
			}
		}

		public VizDirectorEvent GetDirectorEvent(string eventName)
		{
			return eventList.Find((VizDirectorEvent e) => e.Name == eventName);
		}

		public double CalcUsableTime(string eventName, long sceneDuration)
		{
			double usableTime = sceneDuration - Duration;
			if (usableTime < 0.0)
			{
				Log.Warning("In CalcUsableTime, the director is longer than product duration; the animations will not finish (Scene: {0}, Director: {1}, Scene Duration: {2}, Duration: {3}).", parentScene.VizPath, Name, sceneDuration, Duration);
				usableTime = 0.0;
			}
			long totalPauseTime = DefaultEventDuration;
			VizDirectorEvent de = GetDirectorEvent(eventName);
			if (de == null)
			{
				throw new KeyNotFoundException($"Keyframe '{eventName}' not found in director '{Name}' for Scene '{parentScene.VizPath}'. Cannot calculate usable time.");
			}
			if (de.Type != VizDirectorEvent.DirectorEventTypes.PAUSE_POINT)
			{
				throw new ApplicationException($"Keyframe '{eventName}' not of type PAUSE in director '{Name}' for Scene '{parentScene.VizPath}'. Cannot calculate usable time.");
			}
			return de.Duration(totalPauseTime, usableTime);
		}

		public double CalcAbsoluteTime(long position, long sceneDuration)
		{
			return CalcAbsoluteTime(position, sceneDuration, end: false);
		}

		public double CalcAbsoluteTime(long position, long sceneDuration, bool end)
		{
			double usableTime = sceneDuration - Duration;
			if (usableTime < 0.0)
			{
				Log.Warning("In CalcAbsoluteTime, the director is longer than product duration; the animations will not finish (Scene: {0}, Director: {1}, Scene Duration: {2}, Duration: {3}).", parentScene.VizPath, Name, sceneDuration, Duration);
				usableTime = 0.0;
			}
			long totalPauseTime = DefaultEventDuration;
			double delay = 0.0;
			foreach (VizDirectorEvent evt in EventList)
			{
				if (evt.Position < position)
				{
					delay += evt.Duration(totalPauseTime, usableTime);
				}
				else if (end && evt.Position == position)
				{
					delay += evt.Duration(totalPauseTime, usableTime);
				}
			}
			return delay + (double)position;
		}

		public double CalcEventTime(string eventName, long sceneDuration)
		{
			return CalcEventTime(eventName, sceneDuration, end: false);
		}

		public double CalcEventTime(string eventName, long sceneDuration, bool end)
		{
			VizDirectorEvent de = GetDirectorEvent(eventName);
			if (de == null)
			{
				throw new KeyNotFoundException($"Keyframe '{eventName}' not found in director '{Name}' for Scene '{parentScene.VizPath}'. Cannot calculate usable time.");
			}
			return CalcAbsoluteTime(de.Position, sceneDuration, end);
		}

		public List<VizTimedCommand> ScheduleEvents(DateTimeFrames startTime, long sceneDuration, out VizTimedCommand stopPoint)
		{
			List<VizTimedCommand> result = new List<VizTimedCommand>();
			foreach (VizDirectorEvent de in eventList)
			{
				if (de.Type == VizDirectorEvent.DirectorEventTypes.PAUSE_POINT)
				{
					double pauseDuration = CalcUsableTime(de.Name, sceneDuration);
					double pauseDurSeconds = pauseDuration / 30.0;
					string cmd = $"T{startTime.Time} {parentScene.VizPath}*STAGE*DIRECTOR*{Name}*KEY*${de.Name}*PAUSE_LENGTH SET {pauseDurSeconds}";
					result.Add(new VizTimedCommand(startTime, cmd));
				}
			}
			if (eventList.Count == 1 && eventList[0].Type == VizDirectorEvent.DirectorEventTypes.STOP_POINT)
			{
				long frames = sceneDuration - eventList[0].Position;
				DateTimeFrames continueTime = startTime.AddFrames(frames);
				VizTimedCommand tc = new VizTimedCommand(continueTime, Continue("T" + continueTime.Time));
				stopPoint = tc;
				result.Add(stopPoint);
			}
			else
			{
				stopPoint = null;
			}
			return result;
		}

		public VizTimedCommand ScheduleUpdateEvent(DateTimeFrames startTime, long sceneDuration)
		{
			if (eventList.Count == 1 && eventList[0].Type == VizDirectorEvent.DirectorEventTypes.STOP_POINT)
			{
				long frames = sceneDuration - eventList[0].Position;
				DateTimeFrames continueTime = startTime.AddFrames(frames);
				return new VizTimedCommand(continueTime, Continue("T" + continueTime.Time));
			}
			return null;
		}

		public static VizDirector CopyToScene(VizDirector from, VizScene newScene, string newDirectorName)
		{
			long duration = from?.Duration ?? 0;
			long startFrame = from?.startFrame ?? 0;
			VizDirector newDirector = new VizDirector(newDirectorName, duration, startFrame, newScene);
			string cmd = $"{newScene.VizPath}*STAGE ADD {newDirectorName}";
			VizConnection.Instance().SendGenericCmd(cmd, newScene.ConnectionSessionId);
			if (from == null)
			{
				return newDirector;
			}
			foreach (VizDirectorEvent de in from.EventList)
			{
				newDirector.AddEvent(de.Name, de.Type, de.Position, de.DefaultDuration);
			}
			return newDirector;
		}

		public VizDirectorEvent AddEvent(string name, VizDirectorEvent.DirectorEventTypes type, long eventPosition, long duration)
		{
			string evtId;
			switch (type)
			{
			case VizDirectorEvent.DirectorEventTypes.UNSUPPORTED_TYPE:
				return null;
			case VizDirectorEvent.DirectorEventTypes.STOP_POINT:
			{
				string cmd = $"{parentScene.VizPath}*STAGE*DIRECTOR*{Name} ADD {(double)eventPosition / 30.0} STOP";
				evtId = VizConnection.Instance().SendGenericCmd(cmd, parentScene.ConnectionSessionId);
				break;
			}
			default:
			{
				string cmd = $"{parentScene.VizPath}*STAGE*DIRECTOR*{Name} ADD {(double)eventPosition / 30.0} PAUSE";
				evtId = VizConnection.Instance().SendGenericCmd(cmd, parentScene.ConnectionSessionId);
				cmd = $"{evtId}*PAUSE_LENGTH SET {(double)duration / 30.0}";
				VizConnection.Instance().SendGenericCmd(cmd, parentScene.ConnectionSessionId);
				break;
			}
			}
			if (!string.IsNullOrEmpty(name))
			{
				string cmd = $"{evtId}*NAME SET {name}";
				VizConnection.Instance().SendGenericCmd(cmd, parentScene.ConnectionSessionId);
			}
			VizDirectorEvent de = new VizDirectorEvent(name, type, eventPosition, duration);
			eventList.Add(de);
			return de;
		}

		public string PlaybackSection(string cmdTimeString, string startEventName, string endEventName)
		{
			return $"{cmdTimeString} {parentScene.VizPath}*STAGE*DIRECTOR*{Name} GOTO_TRIO ${startEventName} ${endEventName}";
		}

		public string Continue(string cmdTimeString)
		{
			return $"{cmdTimeString} {parentScene.VizPath}*STAGE*DIRECTOR*{Name} CONTINUE";
		}

		public string Reset(string cmdTimeString)
		{
			return $"{cmdTimeString} {parentScene.VizPath}*STAGE*DIRECTOR*{Name} SHOW 0.0";
		}

		public string AddContainer(string id)
		{
			return $"{parentScene.VizPath}*STAGE*DIRECTOR*{Name}*OBJECT SET {id}";
		}

		public void CreateEvent(string name, string type, long time, long duration)
		{
			VizDirectorEvent.DirectorEventTypes detype;
			switch (type)
			{
			case "Stop":
				detype = VizDirectorEvent.DirectorEventTypes.STOP_POINT;
				duration = 0L;
				break;
			case "Pause":
				detype = VizDirectorEvent.DirectorEventTypes.PAUSE_POINT;
				break;
			default:
				detype = VizDirectorEvent.DirectorEventTypes.UNSUPPORTED_TYPE;
				duration = 0L;
				break;
			}
			if (detype != VizDirectorEvent.DirectorEventTypes.UNSUPPORTED_TYPE)
			{
				VizDirectorEvent de = new VizDirectorEvent(name, detype, time, duration);
				eventList.Add(de);
			}
		}

		public void CreateAnimation(string path)
		{
			animList.Add(path);
		}

		public void CreateClip(int channel, long time, float clipStart, float clipEnd, string clipFilename)
		{
			soundList.Add(new DirectorSoundClip(channel, time, clipStart, clipEnd, clipFilename));
		}

		public VizDirector(string name, long duration, long startFrame, VizScene scene)
		{
			this.name = name;
			this.duration = duration;
			this.startFrame = startFrame;
			parentScene = scene;
			if (startFrame != 0)
			{
				Log.Warning("Timeline {0} starts at frame {1}. Should = 0. Playback of scene {2} may be affected.", name, startFrame, parentScene.VizPath);
			}
		}
	}
}
