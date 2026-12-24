using System.Collections.Generic;
using System.ServiceModel;
using System;
using TWC.I2.PlaylistManagement;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.RenderingEngines
{
	public abstract class Playlist
	{
		private string id;

		private RenderControllerTimer unloadTimer;

		private RenderControllerTimer playlistExpirationTimer;

		private RenderControllerTimer playlistCancellationTimer;

		private RenderControllerTimer playlistReloadTimer;

		private RenderControllerTimer playlistRerunTimer;

		private ulong connectionSessionId;

		private PlaylistParameters playlistParameters;

		protected long duration;

		private List<Window> wl = new List<Window>();

		protected bool isRunning;

		protected bool isCancelled;

		protected bool isCancelPending;

		protected DateTimeFrames cancelTime = new DateTimeFrames(DateTime.MaxValue);

		protected DateTimeFrames startTime = new DateTimeFrames(DateTime.MaxValue);

		protected object lockObject = new object();

		public string Id => id;

		public RenderControllerTimer UnloadTimer
		{
			get
			{
				return unloadTimer;
			}
			set
			{
				unloadTimer = value;
			}
		}

		public RenderControllerTimer PlaylistExpirationTimer
		{
			get
			{
				return playlistExpirationTimer;
			}
			set
			{
				playlistExpirationTimer = value;
			}
		}

		public RenderControllerTimer PlaylistCancellationTimer
		{
			get
			{
				return playlistCancellationTimer;
			}
			set
			{
				playlistCancellationTimer = value;
			}
		}

		public RenderControllerTimer PlaylistReloadTimer
		{
			get
			{
				return playlistReloadTimer;
			}
			set
			{
				playlistReloadTimer = value;
			}
		}

		public RenderControllerTimer PlaylistRerunTimer
		{
			get
			{
				return playlistRerunTimer;
			}
			set
			{
				playlistRerunTimer = value;
			}
		}

		public IList<Window> WindowList => wl;

		public long Duration => duration;

		public DateTimeFrames StartTime => startTime;

		public DateTimeFrames EndTime => startTime.AddFrames(duration);

		public DateTimeFrames CancelTime => cancelTime;

		public bool IsRunning
		{
			get
			{
				lock (lockObject)
				{
					return isRunning;
				}
			}
		}

		public bool IsOnAir
		{
			get
			{
				lock (lockObject)
				{
					if (isRunning)
					{
						DateTimeFrames now = TSIIBoard.Instance.RenderTime;
						return EndTime >= now;
					}
					return false;
				}
			}
		}

		public bool IsCancelled
		{
			get
			{
				lock (lockObject)
				{
					return isCancelled;
				}
			}
		}

		public bool IsCancelPending
		{
			get
			{
				lock (lockObject)
				{
					return isCancelPending;
				}
			}
		}

		public ulong ConnectionSessionId => connectionSessionId;

		public PlaylistParameters PlaylistParameters
		{
			get
			{
				return playlistParameters;
			}
			set
			{
				playlistParameters = value;
			}
		}

		public virtual void AddWindow(Window w)
		{
			wl.Add(w);
			w.ParentPlaylist = this;
		}

		public Window GetWindow(string id)
		{
			foreach (Window w in WindowList)
			{
				if (w.Id == id)
				{
					return w;
				}
			}
			return null;
		}

		public void QueueReloadAndRepeatCallback()
		{
			if (PlaylistRerunTimer != null)
			{
				PlaylistRerunTimer.Stop();
			}
			if (PlaylistReloadTimer != null)
			{
				PlaylistReloadTimer.Stop();
			}
			DateTimeFrames replayTime = EndTime;
			DateTimeFrames replayCommandTime = replayTime.AddSeconds(-Config.SceneLoadPreRoll);
			DateTimeFrames reloadCommandTime = replayCommandTime.AddSeconds(-2 * Config.SceneLoadPreRoll);
			PlaylistParameters nextParameters = playlistParameters.CreateNextIterationParameters();
			Log.Debug("Scheduling reload and rerun for playlist " + Id);
			Log.Debug("    Current iteration start time = " + StartTime);
			Log.Debug("    Current iteration duration = " + Duration);
			Log.Debug("    Current iteration end time = " + EndTime);
			Log.Debug("    Next iteration load time = " + reloadCommandTime);
			Log.Debug("    Next iteration play time = " + replayCommandTime);
			string loadCommand = nextParameters.CreateLoadCommand();
			DateTimeFrames now = TSIIBoard.Instance.RenderTime;
			if (reloadCommandTime <= now)
			{
				SendCommandToExecutioner(async: true, loadCommand);
			}
			else
			{
				PlaylistReloadTimer = SendCommandToExecutioner(reloadCommandTime, async: true, loadCommand);
			}
			string runCommand = nextParameters.CreateRunCommand(replayTime);
			if (replayCommandTime <= now)
			{
				SendCommandToExecutioner(async: true, runCommand);
			}
			else
			{
				PlaylistRerunTimer = SendCommandToExecutioner(replayCommandTime, async: true, runCommand);
			}
		}

		public static RenderControllerTimer SendCommandToExecutioner(DateTimeFrames due, bool async, string command)
		{
			RenderControllerTimer timer = new RenderControllerTimer(due);
			timer.Elapsed += delegate
			{
				SendCommandToExecutioner(async, command);
			};
			timer.Start();
			return timer;
		}

		public static bool SendCommandToExecutioner(bool async, string command)
		{
			Log.Info("Sending command to Executioner:" + command);
			IExecutioner executioner;
			try
			{
				ChannelFactory<IExecutioner> factory = new ChannelFactory<IExecutioner>(new NetTcpBinding(), Config.Executioner.RemotingUri);
				executioner = factory.CreateChannel();
			}
			catch (Exception ex)
			{
				Log.Error("Connecting to Executioner: " + ex.ToString());
				return false;
			}
			try
			{
				if (async)
				{
					executioner.ExecuteAsync(command);
				}
				else
				{
					executioner.Execute(command);
				}
			}
			catch (Exception ex2)
			{
				Log.Error("Error sending commands to executioner: " + ex2.ToString());
				return false;
			}
			return true;
		}

		public Playlist(string id, long duration, ulong sessionId)
		{
			this.id = id;
			this.duration = duration;
			connectionSessionId = sessionId;
		}

		public abstract void Load();

		public abstract void Run(DateTimeFrames startTime, long startDelay);

		public abstract void Cancel();

		public abstract void Cancel(DateTimeFrames cancelTime);

		public abstract void Unload();

		public abstract void Reset();

		public abstract void Update(DateTimeFrames startTime, Playlist p);
	}
}
