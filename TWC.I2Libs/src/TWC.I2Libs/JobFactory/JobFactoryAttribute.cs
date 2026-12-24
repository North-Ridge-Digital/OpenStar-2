using System;

namespace TWC.I2.JobFactory
{
	[AttributeUsage(AttributeTargets.Class | AttributeTargets.Method, AllowMultiple = true, Inherited = false)]
	public class JobFactoryAttribute : Attribute
	{

		public JobFactoryAttribute(string jobName, JobQueue jobQueue)
		{
			this.jobName = jobName;
			queueName = jobQueue;
		}
		private JobQueue queueName;

		private string jobName;

		public string JobName => jobName;

		public JobQueue JobQueue => queueName;
	}
}
