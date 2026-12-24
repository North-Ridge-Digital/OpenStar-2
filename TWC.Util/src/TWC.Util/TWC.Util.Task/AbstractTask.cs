using System;

namespace TWC.Util.Task;

public abstract class AbstractTask : MarshalByRefObject, ITask, IDescribable
{
	private string name;

	private string description;

	private string details;

	private bool startCalled;

	private bool stopCalled;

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

	public string Description
	{
		get
		{
			return description;
		}
		set
		{
			description = value;
		}
	}

	public string Details => details;

	public bool IsStopCalled
	{
		get
		{
			return stopCalled;
		}
		set
		{
			stopCalled = value;
		}
	}

	public event TaskEvent Started;

	public event TaskEvent Stopped;

	public event ExceptionEvent Exception;

	public virtual void Start()
	{
		if (startCalled)
		{
			throw new ApplicationException("Bug: You cannot start a task more than once, even after it has stopped!");
		}
		startCalled = true;
	}

	public virtual void Stop()
	{
		if (stopCalled)
		{
			throw new ApplicationException("Bug: You cannot stop a task more than once, even after it has started!");
		}
		stopCalled = true;
	}

	protected void SignalStart()
	{
		if (this.Started != null)
		{
			this.Started(this);
		}
	}

	protected void SignalStop()
	{
		if (this.Stopped != null)
		{
			this.Stopped(this);
		}
	}

	protected void SignalException(Exception e)
	{
		if (this.Exception != null)
		{
			this.Exception(this, e);
		}
	}

	protected void SetDetails(string details)
	{
		this.details = details;
	}
}
