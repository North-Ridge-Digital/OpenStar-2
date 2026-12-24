using System;

namespace TWC.I2.JobFactory
{
	[AttributeUsage(AttributeTargets.Class | AttributeTargets.Method, AllowMultiple = false, Inherited = false)]
	public class JobFactorySummaryAttribute : Attribute
	{

		public JobFactorySummaryAttribute(string displayName, string summary)
			: this(displayName, summary, JobCategory.Undefined)
		{
		}

		public JobFactorySummaryAttribute(string displayName, string summary, JobCategory jobCategory)
		{
			this.displayName = displayName;
			this.summary = summary;
			this.jobCategory = jobCategory;
		}
		private string displayName;

		private string summary;

		private JobCategory jobCategory;

		public string DisplayName => displayName;

		public string Summary => summary;

		public JobCategory JobCategory => jobCategory;
	}
}
