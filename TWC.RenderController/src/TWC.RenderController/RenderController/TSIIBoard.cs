using System.Collections.Generic;
using System.Threading;
using System;
using TWC.I2.Util;
using TWC.Tsii;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController
{
	internal class TSIIBoard
	{
		public delegate void Callback();

		private static TSIIBoard s_Instance = new TSIIBoard();

		private Board board;

		private Thread timerThread;

		private AutoResetEvent eventNotifications;

		private Dictionary<ManualResetEvent, RenderControllerTimer> events;

		public static TSIIBoard Instance => s_Instance;

		private TSIIBoard()
		{
			OpenBoard();
			events = new Dictionary<ManualResetEvent, RenderControllerTimer>();
			eventNotifications = new AutoResetEvent(initialState: false);
			timerThread = new Thread(s_timerThread);
			timerThread.Start(this);
		}

		private static void s_timerThread(object parameter)
		{
			TSIIBoard This = (TSIIBoard)parameter;
			while (true)
			{
				int index = WaitHandle.WaitAny(This.WaitHandles);
				if (index <= 0)
				{
					continue;
				}
				List<RenderControllerTimer> toCall = new List<RenderControllerTimer>();
				List<ManualResetEvent> toRemove = new List<ManualResetEvent>();
				lock (This.events)
				{
					foreach (KeyValuePair<ManualResetEvent, RenderControllerTimer> pair in This.events)
					{
						if (pair.Key.WaitOne(0, exitContext: false))
						{
							toCall.Add(pair.Value);
							toRemove.Add(pair.Key);
						}
					}
					foreach (ManualResetEvent e in toRemove)
					{
						This.events.Remove(e);
					}
				}
				foreach (RenderControllerTimer c in toCall)
				{
					if (c.Event != null)
					{
						Log.Debug("TSIIBoard Fire for timer {0}!", c.Event.SafeWaitHandle.DangerousGetHandle());
						if (c.MustReleaseEvent)
						{
							c.Event.SafeWaitHandle.DangerousRelease();
						}
						c.Event = null;
					}
					c.Fire();
				}
			}
		}

		private void OpenBoard()
		{
			if (board != null)
			{
				board.Dispose();
			}
			try
			{
				board = new Board(Permissions.Status);
			}
			catch (Exception ex)
			{
				Log.Error("{0}", ex);
			}
			Log.Info("Board is: {0}", (board == null) ? "Null" : board.ToString());
		}

		private WaitHandle[] WaitHandles
		{
			get
			{
				lock (events)
				{
					WaitHandle[] handles = new WaitHandle[events.Count + 1];
					int i = 0;
					handles[i++] = eventNotifications;
					foreach (ManualResetEvent w in events.Keys)
					{
						handles[i++] = w;
					}
					return handles;
				}
			}
		}

		public bool Valid => board != null;

		public DateTimeFrames RenderTime
		{
			get
			{
				DateTimeFrames render = default(DateTimeFrames);
				DateTimeFrames source = default(DateTimeFrames);
				QueryTimeCode(ref render, ref source);
				return render;
			}
		}

		public DateTimeFrames CurrentTime
		{
			get
			{
				DateTimeFrames render = default(DateTimeFrames);
				DateTimeFrames source = default(DateTimeFrames);
				QueryTimeCode(ref render, ref source);
				return source;
			}
		}

		public TimeSpan CurrentPreroll
		{
			get
			{
				DateTimeFrames render = default(DateTimeFrames);
				DateTimeFrames source = default(DateTimeFrames);
				QueryTimeCode(ref render, ref source);
				return render.DateTime - source.DateTime;
			}
		}

		public void ScheduleCallback(DateTimeFrames when, RenderControllerTimer c)
		{
			lock (events)
			{
				if (when.DateTime <= RenderTime.DateTime)
				{
					throw new ArgumentException($"The date provided, {when}, has already passed");
				}
				ManualResetEvent e = new ManualResetEvent(initialState: false);
				VideoTimeCode tc = default(VideoTimeCode);
				DateTime utc = when.DateTime.ToUniversalTime();
				tc.hour = (byte)utc.Hour;
				tc.minute = (byte)utc.Minute;
				tc.second = (byte)utc.Second;
				tc.frame = (byte)when.Frames;
				c.Event = e;
				events.Add(e, c);
				bool mustRelease = false;
				e.SafeWaitHandle.DangerousAddRef(ref mustRelease);
				c.MustReleaseEvent = mustRelease;
				Log.Debug("TSIIBoard Schedule timer {0} for {1:D2}:{2:D2}:{3:D2}:{4:D2}", e.SafeWaitHandle.DangerousGetHandle(), tc.hour, tc.minute, tc.second, tc.frame);
				board.SignalAtTimeCode(tc, e.SafeWaitHandle.DangerousGetHandle(), TimeSource.RenderTime);
				eventNotifications.Set();
			}
		}

		public void CancelCallback(DateTimeFrames when, RenderControllerTimer c)
		{
			lock (events)
			{
				VideoTimeCode tc = default(VideoTimeCode);
				DateTime utc = when.DateTime.ToUniversalTime();
				tc.hour = (byte)utc.Hour;
				tc.minute = (byte)utc.Minute;
				tc.second = (byte)utc.Second;
				tc.frame = (byte)when.Frames;
				ManualResetEvent e = c.Event;
				if (e != null)
				{
					Log.Debug("TSIIBoard Cancel timer {0} (was for {1:D2}:{2:D2}:{3:D2}:{4:D2})", e.SafeWaitHandle.DangerousGetHandle(), tc.hour, tc.minute, tc.second, tc.frame);
					try
					{
						board.CancelTimeCode(tc, e.SafeWaitHandle.DangerousGetHandle(), TimeSource.RenderTime);
					}
					catch (Exception ex)
					{
						Log.Warning("Exception canceling timer: {0}", ex);
					}
					if (c.MustReleaseEvent)
					{
						e.SafeWaitHandle.DangerousRelease();
					}
					c.Event = null;
					events.Remove(e);
					eventNotifications.Set();
				}
			}
		}

		private void QueryTimeCode(ref DateTimeFrames render, ref DateTimeFrames source)
		{
			VideoTimeCode t1 = default(VideoTimeCode);
			VideoTimeCode t2 = default(VideoTimeCode);
			bool gotTime = false;
			try
			{
				if (board != null)
				{
					board.QueryTimeCode(ref t1, ref t2);
					gotTime = true;
				}
			}
			catch (Exception ex)
			{
				Log.Error("Exception in query time code: {0}", ex);
				OpenBoard();
			}
			if (!gotTime || !Config.RenderTsiiTimers)
			{
				source = new DateTimeFrames(DateTime.UtcNow);
				render = source.AddSeconds(2L);
			}
			else
			{
				source = ConvertTime(t2);
				render = ConvertTime(t1);
			}
		}

		public void Shutdown()
		{
			if (timerThread != null)
			{
				timerThread.Abort();
				timerThread = null;
			}
			if (board != null)
			{
				board.Dispose();
				board = null;
			}
		}

		private DateTimeFrames ConvertTime(VideoTimeCode tc)
		{
			DateTime now = DateTime.UtcNow;
			DateTime startOfToday = now.Date;
			DateTime startOfYesterday = startOfToday.Add(new TimeSpan(-1, 0, 0, 0));
			DateTime startOfTomorrow = startOfToday.Add(new TimeSpan(1, 0, 0, 0));
			TimeSpan tcSpan = new TimeSpan(tc.hour, tc.minute, tc.second);
			DateTime timeToday = startOfToday.Add(tcSpan);
			DateTime timeYesterday = startOfYesterday.Add(tcSpan);
			DateTime timeTomorrow = startOfTomorrow.Add(tcSpan);
			TimeSpan diffToday = (now - timeToday).Duration();
			TimeSpan diffYesterday = (now - timeYesterday).Duration();
			TimeSpan diffTommorrow = (now - timeTomorrow).Duration();
			if (diffToday < diffYesterday && diffToday < diffTommorrow)
			{
				return new DateTimeFrames(timeToday, tc.frame);
			}
			if (diffYesterday < diffTommorrow)
			{
				return new DateTimeFrames(timeYesterday, tc.frame);
			}
			return new DateTimeFrames(timeTomorrow, tc.frame);
		}
	}
}
