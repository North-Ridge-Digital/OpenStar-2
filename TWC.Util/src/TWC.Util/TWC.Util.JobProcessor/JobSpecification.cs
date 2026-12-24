using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

public sealed class JobSpecification
{
	public string JobQueue { get; set; }

	public IJob Job { get; set; }

	public Dictionary<string, string> Parameters { get; set; }

	public JobSpecification()
		: this(string.Empty, null)
	{
	}

	public JobSpecification(string queue, IJob job)
	{
		JobQueue = queue;
		Job = job;
		Parameters = new Dictionary<string, string>();
	}
}
