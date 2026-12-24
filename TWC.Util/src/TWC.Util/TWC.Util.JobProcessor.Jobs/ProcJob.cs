namespace TWC.Util.JobProcessor.Jobs;

public sealed class ProcJob : AbstractJob
{
	private string workRequest;

	public string WorkRequest
	{
		get
		{
			return workRequest;
		}
		set
		{
			workRequest = value;
			SetAttribute("WorkRequest", workRequest);
		}
	}

	public ProcJob()
	{
		WorkRequest = null;
	}

	public override void Run(JobContext context)
	{
		base.Run(context);
		context.Processor.EnqueueJob(workRequest);
	}
}
