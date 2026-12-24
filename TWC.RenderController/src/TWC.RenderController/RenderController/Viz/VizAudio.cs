using System.Collections.Generic;
using System.IO;
using System;
using TWC.I2.Util;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public abstract class VizAudio : ICloneable
	{
		public class VizAudioComparer : IComparer<VizAudio>
		{
			public virtual int Compare(VizAudio x, VizAudio y)
			{
				return x.StartFrame - y.StartFrame;
			}
		}

		private static VizAudioComparer comparer = new VizAudioComparer();

		private int startFrame;

		private int endFrame;

		private double volume;

		private double balance;

		private double clipStart;

		private string startStopPoint;

		private string endStopPoint;

		private int track;

		private double inputVolume;

		private VizAudioTrack audioTrack;

		private string clipKeyFrame;

		private string[] volumeKeyFrame;

		private string[] balanceKeyFrame;

		private VizScene scene;

		private bool loaded;

		protected string audioClip;

		protected double duration;

		private int mode;

		public static VizAudioComparer Comparer => comparer;

		public VizAudio(double volume, double balance, int startFrame, int endFrame, int track, double inputVolume, VizScene scene, int mode)
			: this(volume, balance, startFrame, endFrame, track, inputVolume, scene, null, 0.0, 0.0, mode)
		{
		}

		public VizAudio(double volume, double balance, int startFrame, int endFrame, int track, double inputVolume, VizScene scene, string audioClip, double clipStart, double duration, int mode)
		{
			this.scene = scene;
			startStopPoint = startFrame + "_S";
			endStopPoint = endFrame + "_E";
			this.startFrame = startFrame;
			this.endFrame = endFrame;
			this.track = track;
			this.inputVolume = inputVolume;
			this.audioClip = audioClip;
			this.duration = duration;
			this.clipStart = clipStart;
			this.volume = volume;
			this.balance = balance;
			loaded = false;
			this.mode = mode;
			audioTrack = null;
			clipKeyFrame = null;
			volumeKeyFrame = new string[2];
			balanceKeyFrame = new string[2];
		}

		public object Clone()
		{
			VizAudio clone = (VizAudio)MemberwiseClone();
			clone.audioTrack = (VizAudioTrack)audioTrack.Clone();
			return clone;
		}

		public double LoadAudioClip(double offset)
		{
			loaded = false;
			LoadAudioTrack();
			DeleteKeyFrames();
			if (!string.IsNullOrEmpty(audioClip) && duration > 0.0)
			{
				return CreateKeyFrames(offset);
			}
			return 0.0;
		}

		public DateTimeFrames StartTime(DateTimeFrames cmdTimeFrames, VizDirector director, long sceneDuration)
		{
			double absoluteStart = director.CalcAbsoluteTime(StartFrame, sceneDuration);
			return cmdTimeFrames.AddFrames((uint)absoluteStart);
		}

		public IEnumerable<VizTimedCommand> SchedulePlayback(DateTimeFrames cmdTimeFrames, VizDirector director, long sceneDuration)
		{
			if (Loaded)
			{
				cmdTimeFrames = StartTime(cmdTimeFrames, director, sceneDuration);
				string cmdTimeString = "T" + cmdTimeFrames.Time;
				yield return new VizTimedCommand(cmdTimeFrames, audioTrack.Director.PlaybackSection(cmdTimeString, StartStopPoint, EndStopPoint));
			}
		}

		private void LoadAudioTrack()
		{
			if (audioTrack == null)
			{
				audioTrack = scene.GetAudioTrack(track);
				if (audioTrack == null)
				{
					throw new ApplicationException(string.Format("Track '{0}' not found in Scene '{0}' can not add audio KeyFrame.", track, scene.VizShortName));
				}
				if (string.IsNullOrEmpty(audioTrack.ClipChannel))
				{
					throw new ApplicationException(string.Format("Track '{0}' clipname Channel not found in Scene '{0}' can not add audio KeyFrame.", track, scene.VizShortName));
				}
				if (audioTrack.Director == null)
				{
					throw new ApplicationException(string.Format("Track '{0}' director not found in Scene '{0}' can not add audio KeyFrame.", track, scene.VizShortName));
				}
			}
		}

		private void DeleteKeyFrame(string channel, ref string keyframe)
		{
			if (!string.IsNullOrEmpty(keyframe))
			{
				string cmd = $"{channel}*KEY*{keyframe} DELETE";
				VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
			}
			keyframe = null;
		}

		private void DeleteKeyFrames()
		{
			DeleteKeyFrame(audioTrack.ClipChannel, ref clipKeyFrame);
			DeleteKeyFrame(audioTrack.VolumeChannel, ref volumeKeyFrame[0]);
			DeleteKeyFrame(audioTrack.VolumeChannel, ref volumeKeyFrame[1]);
			DeleteKeyFrame(audioTrack.BalanceChannel, ref balanceKeyFrame[0]);
			DeleteKeyFrame(audioTrack.BalanceChannel, ref balanceKeyFrame[1]);
		}

		private double CreateKeyFrames(double offset)
		{
			audioTrack.Director.AddEvent(StartStopPoint, VizDirectorEvent.DirectorEventTypes.STOP_POINT, (long)offset, 0L);
			double directorTimeSeconds = offset / 30.0;
			string cmd = $"{audioTrack.ClipChannel} ADD {directorTimeSeconds}";
			string resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
			if (resp.Length > 0 && resp[0] == '#')
			{
				clipKeyFrame = resp;
			}
			if (audioTrack.VolumeChannel != null)
			{
				cmd = $"{audioTrack.VolumeChannel} ADD {directorTimeSeconds}";
				resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				if (resp.Length > 0 && resp[0] == '#')
				{
					volumeKeyFrame[0] = resp;
					cmd = $"{volumeKeyFrame[0]}*VALUE SET {Volume * 100.0}";
					VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				}
			}
			if (audioTrack.BalanceChannel != null)
			{
				cmd = $"{audioTrack.BalanceChannel} ADD {directorTimeSeconds}";
				resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				if (resp.Length > 0 && resp[0] == '#')
				{
					balanceKeyFrame[0] = resp;
					cmd = $"{balanceKeyFrame[0]}*VALUE SET {Balance * 100.0}";
					VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				}
			}
			directorTimeSeconds = (offset + duration) / 30.0;
			if (audioTrack.VolumeChannel != null)
			{
				cmd = $"{audioTrack.VolumeChannel} ADD {directorTimeSeconds}";
				resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				if (resp.Length > 0 && resp[0] == '#')
				{
					volumeKeyFrame[1] = resp;
					cmd = $"{volumeKeyFrame[1]}*VALUE SET {Volume * 100.0}";
					VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				}
			}
			if (audioTrack.BalanceChannel != null)
			{
				cmd = $"{audioTrack.BalanceChannel} ADD {directorTimeSeconds}";
				resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				if (resp.Length > 0 && resp[0] == '#')
				{
					balanceKeyFrame[1] = resp;
					cmd = $"{balanceKeyFrame[1]}*VALUE SET {Balance * 100.0}";
					VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				}
			}
			offset += duration + 2.0;
			audioTrack.Director.AddEvent(EndStopPoint, VizDirectorEvent.DirectorEventTypes.STOP_POINT, (long)offset, 0L);
			string filename = audioClip;
			if (!Path.IsPathRooted(audioClip))
			{
				filename = Path.Combine(Config.VizDataRoot, audioClip);
			}
			if (File.Exists(filename))
			{
				if (mode != 3)
				{
					cmd = $"{clipKeyFrame}*CLIPNAME SET {filename}";
					VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				}
				cmd = $"{clipKeyFrame}*START SET {clipStart / 30.0}";
				resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				cmd = $"{clipKeyFrame}*END SET {(clipStart + duration) / 30.0}";
				resp = VizConnection.Instance().SendGenericCmd(cmd, scene.ConnectionSessionId);
				loaded = true;
			}
			return offset + 2.0;
		}

		protected int StartFrame => startFrame;

		protected int EndFrame => endFrame;

		protected int Track => track;

		public double Duration => duration;

		protected double ClipStart => clipStart;

		protected string StartStopPoint => startStopPoint;

		public string EndStopPoint => endStopPoint;

		protected double Volume => volume;

		public double InputVolume => inputVolume;

		protected double Balance => balance;

		public VizScene ParentScene
		{
			set
			{
				scene = value;
			}
		}

		public bool Loaded => loaded;

		public string ClipKeyFrame => clipKeyFrame;
	}
}
