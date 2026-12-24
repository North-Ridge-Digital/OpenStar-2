using System.Timers;

namespace TWC.Util.Timers;

public abstract class AbstractTimer
{
	private bool reschedulable;

	private Timer timer = new Timer();

	private string description;

	private object lockObject = new object();

	private bool isStopped;

	public string Description
	{
		get
		{
			return description;
		}
		protected set
		{
			description = value;
		}
	}

	public double Interval
	{
		get
		{
			return timer.Interval;
		}
		protected set
		{
			timer.Interval = value;
		}
	}

	protected bool Reschedulable
	{
		get
		{
			return reschedulable;
		}
		set
		{
			reschedulable = value;
		}
	}

	public event ElapsedEventHandler Elapsed;

	public AbstractTimer()
	{
		timer.AutoReset = false;
		timer.Elapsed += timer_Elapsed;
	}

	private void timer_Elapsed(object sender, ElapsedEventArgs e)
	{
		timer.Enabled = false;
		if (this.Elapsed != null)
		{
			lock (lockObject)
			{
				this.Elapsed(this, e);
			}
		}
		if (Reschedulable && !isStopped)
		{
			Schedule();
			timer.Enabled = true;
		}
	}

	public void Start()
	{
		timer.Enabled = false;
		Schedule();
		isStopped = false;
		timer.Enabled = true;
	}

	public void Stop()
	{
		timer.Enabled = false;
		isStopped = true;
	}

	protected abstract void Schedule();
}
