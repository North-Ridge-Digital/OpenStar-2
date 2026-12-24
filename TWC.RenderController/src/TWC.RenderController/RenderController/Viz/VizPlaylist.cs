using System.Collections.Generic;
using System.Text.RegularExpressions;
using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizPlaylist : Playlist
	{

		public static bool operator ==(VizPlaylist p1, VizPlaylist p2)
		{
			if (object.ReferenceEquals(p1, p2))
			{
				return true;
			}
			if ((object)p1 == null || (object)p2 == null)
			{
				return false;
			}
			if (p1.Id != p2.Id)
			{
				return false;
			}
			if (p1.WindowList.Count != p2.WindowList.Count)
			{
				return false;
			}
			for (int ii = 0; ii < p1.WindowList.Count; ii++)
			{
				VizWindow vw1 = (VizWindow)p1.WindowList[ii];
				VizWindow vw2 = (VizWindow)p1.WindowList[ii];
				if (vw1 != vw2)
				{
					return false;
				}
			}
			return true;
		}

		public static bool operator !=(VizPlaylist p1, VizPlaylist p2)
		{
			return !(p1 == p2);
		}

		public override int GetHashCode()
		{
			return base.GetHashCode();
		}

		public override bool Equals(object o)
		{
			return this == (VizPlaylist)o;
		}
		private Regex r = new Regex("^T[0-9]+:[0-9]+:[0-9]+:[0-9]+ +(?<cmdNumber>[0-9]*) *.*$");

		private List<VizTimedCommand> initalTimedCommands = new List<VizTimedCommand>();

		private string stopPointCmd;

		private string stopPointCommandNumber;

		public List<VizTimedCommand> InitalTimedCommands => initalTimedCommands;

		public string StopPointCmd
		{
			get
			{
				return stopPointCmd;
			}
			set
			{
				stopPointCmd = value;
			}
		}

		public override void Load()
		{
			VizDpFileManager.Instance().SendUpdatedDPFiles();
			foreach (Window vw in base.WindowList)
			{
				vw.Load();
			}
		}

		public override void Run(DateTimeFrames startTime, long startDelay)
		{
			VizCommandLog.Instance.AddPlaylist(base.Id);
			lock (lockObject)
			{
				if (isCancelled)
				{
					return;
				}
				isRunning = true;
				base.startTime = startTime;
				foreach (VizWindow vw in base.WindowList)
				{
					long realDuration = base.Duration - startDelay - vw.InitialHiddenFrames;
					vw.EndTime = startTime.AddFrames(realDuration);
					vw.Run(startTime, startDelay);
					if (startDelay > 0)
					{
						Log.Info("Late Trigger: Trimming EndTime by delay frames: {0}", startDelay);
						Log.Info("Late Trigger: Each Window Start Time: {0}, Requested End Time: {1}, Actual End Time: {2}", startTime, startTime.AddFrames((uint)base.Duration), vw.EndTime);
					}
				}
				SendTimedCmds(initalTimedCommands);
				initalTimedCommands.Clear();
			}
		}

		public override void Cancel()
		{
			if (base.PlaylistCancellationTimer != null)
			{
				base.PlaylistCancellationTimer.Stop();
				base.PlaylistCancellationTimer = null;
			}
			lock (lockObject)
			{
				isCancelled = true;
				CancelPendingCommands();
				if (isRunning)
				{
					ClearAllWindows();
				}
				isRunning = false;
			}
		}

		public override void Cancel(DateTimeFrames cancelTime)
		{
			lock (lockObject)
			{
				base.cancelTime = cancelTime;
				isCancelPending = true;
				CancelPendingCommands(cancelTime);
				ClearAllWindows(cancelTime);
				if (base.PlaylistCancellationTimer != null)
				{
					base.PlaylistCancellationTimer.Stop();
				}
				try
				{
					base.PlaylistCancellationTimer = new RenderControllerTimer(cancelTime);
					base.PlaylistCancellationTimer.Elapsed += delegate
					{
						lock (lockObject)
						{
							isCancelled = true;
							isCancelPending = false;
						}
					};
					base.PlaylistCancellationTimer.Start();
				}
				catch (ArgumentException)
				{
					Log.Warning("Cancel time of {0} has passed. Can't set timer. Cancelling now at {1}", cancelTime, TSIIBoard.Instance.RenderTime);
					lock (lockObject)
					{
						isCancelled = true;
						isCancelPending = false;
					}
				}
			}
		}

		public override void Update(DateTimeFrames startTime, Playlist p)
		{
			lock (lockObject)
			{
				base.startTime = startTime;
				duration = p.Duration;
				foreach (Window w in base.WindowList)
				{
					w.Update(startTime, p.GetWindow(w.Id));
				}
			}
		}

		public override void Unload()
		{
			try
			{
				foreach (Window vw in base.WindowList)
				{
					vw.Unload();
				}
				VizCommandLog.Instance.RemovePlaylist(base.Id);
			}
			finally
			{
				isRunning = false;
			}
		}

		public override void Reset()
		{
			lock (lockObject)
			{
				isCancelled = true;
			}
			if (base.UnloadTimer != null)
			{
				base.UnloadTimer.Stop();
				base.UnloadTimer = null;
			}
			if (base.PlaylistExpirationTimer != null)
			{
				base.PlaylistExpirationTimer.Stop();
				base.PlaylistExpirationTimer = null;
			}
			if (base.PlaylistCancellationTimer != null)
			{
				base.PlaylistCancellationTimer.Stop();
				base.PlaylistCancellationTimer = null;
			}
			if (base.PlaylistRerunTimer != null)
			{
				base.PlaylistRerunTimer.Stop();
				base.PlaylistRerunTimer = null;
			}
			if (base.PlaylistReloadTimer != null)
			{
				base.PlaylistReloadTimer.Stop();
				base.PlaylistReloadTimer = null;
			}
			VizCommandLog.Instance.RemovePlaylist(base.Id);
			foreach (Window w in base.WindowList)
			{
				try
				{
					w.Reset();
				}
				catch (Exception ex)
				{
					Log.Error("Error resetting window {0}. Reason: {1}", w.Id, ex);
				}
			}
			initalTimedCommands.Clear();
		}

		public void SendTimedCmds(IEnumerable<VizTimedCommand> cmds)
		{
			List<VizTimedCommand> commandList = new List<VizTimedCommand>();
			commandList.AddRange(cmds);
			lock (lockObject)
			{
				if (isCancelled)
				{
					return;
				}
				if (isCancelPending)
				{
					commandList = FilterCanceledCommands(commandList);
					if (commandList.Count == 0)
					{
						return;
					}
				}
				List<string> resps = VizConnection.Instance().SendTimedCmds(commandList, base.ConnectionSessionId);
				int i = 0;
				foreach (VizTimedCommand cmd in commandList)
				{
					string resp = resps[i];
					string cmdNumber = null;
					Match m = r.Match(resp);
					if (m != null)
					{
						cmdNumber = (cmd.Id = m.Groups["cmdNumber"].Value);
						VizCommandLog.Instance.Include(base.Id, cmd);
					}
					if (stopPointCmd == cmd.Cmd)
					{
						if (!string.IsNullOrEmpty(stopPointCommandNumber))
						{
							CancelTimedCmd(stopPointCommandNumber);
						}
						stopPointCommandNumber = cmdNumber;
					}
					i++;
				}
			}
		}

		public string SendTimedCmd(VizTimedCommand cmd)
		{
			lock (lockObject)
			{
				if (isCancelled)
				{
					return null;
				}
				if (isCancelPending)
				{
					cmd = FilterCanceledCommands(cmd);
					if (string.IsNullOrEmpty(cmd.Cmd))
					{
						return null;
					}
				}
				string resp = VizConnection.Instance().SendTimedCmd(cmd, base.ConnectionSessionId);
				string cmdNumber = null;
				Match m = r.Match(resp);
				if (m != null)
				{
					cmdNumber = (cmd.Id = m.Groups["cmdNumber"].Value);
					VizCommandLog.Instance.Include(base.Id, cmd);
				}
				if (stopPointCmd == cmd.Cmd)
				{
					if (!string.IsNullOrEmpty(stopPointCommandNumber))
					{
						CancelTimedCmd(stopPointCommandNumber);
					}
					stopPointCommandNumber = cmdNumber;
				}
				return cmdNumber;
			}
		}

		public void CancelTimedCmd(string cmdNumber)
		{
			VizConnection.Instance().SendGenericCmdWOResponse("MAIN*GLOBAL*TIMED_COMMAND DELETE " + cmdNumber, base.ConnectionSessionId);
		}

		private void ClearAllWindows()
		{
			foreach (Window vw in base.WindowList)
			{
				vw.Clear();
			}
		}

		private void ClearAllWindows(DateTimeFrames clearTime)
		{
			foreach (Window vw in base.WindowList)
			{
				vw.Clear(clearTime);
			}
		}

		private VizTimedCommand FilterCanceledCommands(VizTimedCommand cmd)
		{
			VizTimedCommand empty = new VizTimedCommand(default(DateTimeFrames), string.Empty);
			if (cmd.ExecuteTime < base.CancelTime)
			{
				return cmd;
			}
			return empty;
		}

		private List<VizTimedCommand> FilterCanceledCommands(IEnumerable<VizTimedCommand> cmds)
		{
			List<VizTimedCommand> filtered = new List<VizTimedCommand>();
			foreach (VizTimedCommand cmd in cmds)
			{
				if (cmd.ExecuteTime < base.CancelTime)
				{
					filtered.Add(cmd);
				}
			}
			return filtered;
		}

		private void CancelPendingCommands()
		{
			IEnumerable<VizTimedCommand> commands = VizCommandLog.Instance.PlaylistCommands(base.Id);
			List<string> cmds = new List<string>();
			foreach (VizTimedCommand command in commands)
			{
				cmds.Add("MAIN*GLOBAL*TIMED_COMMAND DELETE " + command.Id);
			}
			if (cmds.Count > 0)
			{
				cmds.Add($"{VizConnection.Instance().AudioDevice}*PARAMETER*CancelPlaylist SET {base.Id}");
				VizConnection.Instance().SendGenericCmdsWOResponse(cmds, base.ConnectionSessionId);
			}
			foreach (Window w in base.WindowList)
			{
				w.CancelPendingClear();
			}
		}

		private void CancelPendingCommands(DateTimeFrames cancelTime)
		{
			IEnumerable<VizTimedCommand> commands = VizCommandLog.Instance.PlaylistCommands(base.Id);
			List<string> cmds = new List<string>();
			foreach (VizTimedCommand command in commands)
			{
				if (command.ExecuteTime >= cancelTime)
				{
					cmds.Add("MAIN*GLOBAL*TIMED_COMMAND DELETE " + command.Id);
				}
			}
			if (cmds.Count > 0)
			{
				VizConnection.Instance().SendGenericCmdsWOResponse(cmds, base.ConnectionSessionId);
			}
		}

		public VizPlaylist(string id, long duration, ulong sessionId)
			: base(id, duration, sessionId)
		{
		}
	}
}
