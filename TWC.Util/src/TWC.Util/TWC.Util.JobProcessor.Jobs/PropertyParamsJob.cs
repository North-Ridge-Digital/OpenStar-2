namespace TWC.Util.JobProcessor.Jobs;

public abstract class PropertyParamsJob : AbstractJob
{
	public override void Init(JobContext context)
	{
		SetAttribute("WorkRequest", context.WorkRequest);
		context.ApplyParameters(this);
	}
}
