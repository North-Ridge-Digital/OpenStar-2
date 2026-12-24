using System;
using System.Collections.Generic;
using System.Linq;

namespace TWC.Util.JobProcessor.JobFactories;

public sealed class JobTypeFactory : IJobFactory
{
	private class JobInfo
	{
		public string queue;

		public Type type;

		public object[] args;
	}

	private readonly List<JobInfo> factories = new List<JobInfo>();

	public void AddClassFactory(string queue, Type type, params object[] ctorParams)
	{
		JobInfo jobInfo = new JobInfo();
		jobInfo.queue = queue;
		jobInfo.type = type;
		jobInfo.args = ctorParams;
		JobInfo item = jobInfo;
		factories.Add(item);
	}

	public IEnumerable<JobSpecification> Make(string workRequest)
	{
		List<JobSpecification> list = new List<JobSpecification>(factories.Count);
		list.AddRange(factories.Select((JobInfo ji) => new JobSpecification
		{
			JobQueue = ji.queue,
			Job = (IJob)Activator.CreateInstance(ji.type, ji.args)
		}));
		return list;
	}
}
