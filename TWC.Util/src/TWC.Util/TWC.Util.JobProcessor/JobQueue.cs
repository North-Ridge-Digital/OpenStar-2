using System;
using System.Collections.Generic;
using System.Threading;

namespace TWC.Util.JobProcessor;

public sealed class JobQueue : MarshalByRefObject, IJobQueue
{
	public string Name { get; private set; }

	public ThreadPriority Priority { get; private set; }

	public JobRunner JobRunner { get; private set; }

	public Dictionary<string, object> Properties { get; private set; }

	public JobQueue(string name, ThreadPriority priority = ThreadPriority.Normal, bool useQGrouping = false)
	{
		Properties = new Dictionary<string, object>();
		Name = name;
		Priority = priority;
		JobRunner = new JobRunner(name, useQGrouping)
		{
			Priority = priority
		};
	}

	public List<JobDetails> GetJobDetails()
	{
		return JobRunner.GetJobs().ConvertAll<JobDetails>(GetDetails);
	}

	public void Remove(ulong id)
	{
		Remove(new ulong[1] { id });
	}

	public void Remove(IList<ulong> ids)
	{
		JobRunner.RemoveAll((JobContext j) => ids.Contains(j.Id));
	}

	internal void Enqueue(JobContext jinfo)
	{
		JobRunner.Enqueue(jinfo);
	}

	internal void EnqueueAndWait(JobContext jinfo)
	{
		JobRunner.EnqueueAndWait(jinfo);
	}

	public override object InitializeLifetimeService()
	{
		return null;
	}

	private static JobDetails GetDetails(JobContext jinfo)
	{
		JobDetails jobDetails = new JobDetails();
		jobDetails.Id = jinfo.Id;
		jobDetails.Name = jinfo.Job.Name;
		jobDetails.Attributes = new List<KeyValuePair<string, string>>(jinfo.Job.Attributes);
		jobDetails.Running = jinfo.Running;
		return jobDetails;
	}
}
