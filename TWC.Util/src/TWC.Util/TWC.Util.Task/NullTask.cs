namespace TWC.Util.Task;

public class NullTask : AbstractTask
{
	public NullTask()
	{
		SetDetails("NullTask()");
	}

	public override void Start()
	{
		base.Start();
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		SignalStop();
	}
}
