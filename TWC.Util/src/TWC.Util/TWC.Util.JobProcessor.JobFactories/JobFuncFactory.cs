using System;
using System.Collections.Generic;
using System.Reflection;
using TWC.Util.JobProcessor.Jobs;

namespace TWC.Util.JobProcessor.JobFactories;

public sealed class JobFuncFactory : IJobFactory
{
	private class JobInfo
	{
		public string queue;

		public MethodInfo minfo;

		public List<FunctionParamDef> paramDefs;
	}

	public class FunctionParamDef
	{
		public string name;

		public Type type;

		public object dflt;
	}

	private readonly List<JobInfo> factories = new List<JobInfo>();

	public void AddClassFactory(string queue, MethodInfo minfo, List<FunctionParamDef> paramDefs)
	{
		JobInfo jobInfo = new JobInfo();
		jobInfo.queue = queue;
		jobInfo.minfo = minfo;
		jobInfo.paramDefs = paramDefs;
		factories.Add(jobInfo);
	}

	public IEnumerable<JobSpecification> Make(string workRequest)
	{
		List<JobSpecification> list = new List<JobSpecification>(factories.Count);
		foreach (JobInfo factory in factories)
		{
			JobSpecification jobSpecification = new JobSpecification();
			jobSpecification.JobQueue = factory.queue;
			jobSpecification.Job = new FuncJob(factory.minfo, factory.paramDefs);
			list.Add(jobSpecification);
		}
		return list;
	}
}
