using System.Threading;
using System.Timers;
using TWC.I2.Util;
using TWC.Util.Timers;
using TWC.Util;

namespace TWC.I2.RenderController
{
	public class RenderControllerTimer
	{

		public event ElapsedEventHandler Elapsed;

		public RenderControllerTimer(DateTimeFrames DateTimeToRun)
			: this(DateTimeToRun, useWindows: false)
		{
		}

		public RenderControllerTimer(DateTimeFrames DateTimeToRun, bool useWindows)
		{
			this.DateTimeToRun = DateTimeToRun;
			mustReleaseEvent = false;
			if (useWindows || !Config.RenderTsiiTimers || !TSIIBoard.Instance.Valid)
			{
				WindowsTimer = new SingleFireTimer(DateTimeToRun.DateTime.ToLocalTime());
				WindowsTimer.Elapsed += WindowsTimer_Elapsed;
			}
		}

		public override string ToString()
		{
			return string.Concat("RenderControllerTimer(", DateTimeToRun, ")");
		}

		public void Start()
		{
			if (WindowsTimer != null)
			{
				WindowsTimer.Start();
			}
			else
			{
				TSIIBoard.Instance.ScheduleCallback(DateTimeToRun, this);
			}
		}

		public void Stop()
		{
			if (WindowsTimer != null)
			{
				WindowsTimer.Stop();
			}
			else
			{
				TSIIBoard.Instance.CancelCallback(DateTimeToRun, this);
			}
		}

		public void Fire()
		{
			this.Elapsed(this, null);
		}
		private ManualResetEvent e;

		private bool mustReleaseEvent;

		private SingleFireTimer WindowsTimer;

		public readonly DateTimeFrames DateTimeToRun;

		public ManualResetEvent Event
		{
			get
			{
				return e;
			}
			set
			{
				e = value;
			}
		}

		public bool MustReleaseEvent
		{
			get
			{
				return mustReleaseEvent;
			}
			set
			{
				mustReleaseEvent = value;
			}
		}

		private void WindowsTimer_Elapsed(object sender, ElapsedEventArgs e)
		{
			Fire();
		}
	}
}
