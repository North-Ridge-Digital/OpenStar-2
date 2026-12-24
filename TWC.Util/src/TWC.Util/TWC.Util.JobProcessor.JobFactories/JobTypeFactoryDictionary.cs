using System;
using System.Collections.Generic;

namespace TWC.Util.JobProcessor.JobFactories;

public class JobTypeFactoryDictionary : Dictionary<string, JobTypeFactory>, IJobFactory
{
	private static readonly List<JobSpecification> emptyList = new List<JobSpecification>(0);

	public void Add(string workRequest, string queue, Type jobType, params object[] constructorParams)
	{
		JobTypeFactory jobTypeFactory = new JobTypeFactory();
		jobTypeFactory.AddClassFactory(queue, jobType, constructorParams);
		Add(workRequest, jobTypeFactory);
	}

	public IEnumerable<JobSpecification> Make(string workRequest)
	{
		if (!ContainsKey(workRequest))
		{
			return emptyList;
		}
		return base[workRequest].Make(workRequest);
	}
}
