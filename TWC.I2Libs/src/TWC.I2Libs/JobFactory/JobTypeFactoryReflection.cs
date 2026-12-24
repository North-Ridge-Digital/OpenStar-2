using System.Collections.Generic;
using System.Reflection;
using System;
using TWC.Util.JobProcessor.JobFactories;
using TWC.Util.JobProcessor;

namespace TWC.I2.JobFactory
{
	public class JobTypeFactoryReflection : IJobFactory
	{

		public IEnumerable<JobSpecification> Make(string workRequest)
		{
			if (!jobs.ContainsKey(workRequest))
			{
				return emptyList;
			}
			return jobs[workRequest].Make(workRequest);
		}
		private static readonly List<JobSpecification> emptyList = new List<JobSpecification>(0);

		private Dictionary<string, JobTypeFactory> jobs = new Dictionary<string, JobTypeFactory>();

		public JobTypeFactoryReflection(List<string> assemblyList)
		{
			List<Assembly> aList = new List<Assembly>();
			foreach (string assembly in assemblyList)
			{
				aList.Add(Assembly.LoadFile(assembly));
			}
			foreach (Assembly a in aList)
			{
				Type[] types = a.GetTypes();
				foreach (Type t in types)
				{
					object[] customAttributes = t.GetCustomAttributes(typeof(JobFactoryAttribute), inherit: false);
					foreach (object attribute in customAttributes)
					{
						JobFactoryAttribute jfa = (JobFactoryAttribute)attribute;
						JobTypeFactory jtf = new JobTypeFactory();
						jtf.AddClassFactory(jfa.JobQueue.ToString(), t);
						jobs.Add(jfa.JobName, jtf);
					}
				}
			}
		}
	}
}
