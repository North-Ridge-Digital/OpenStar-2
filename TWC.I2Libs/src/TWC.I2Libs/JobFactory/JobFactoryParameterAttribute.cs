using System;

namespace TWC.I2.JobFactory
{
	[AttributeUsage(AttributeTargets.Property, AllowMultiple = false, Inherited = true)]
	public class JobFactoryParameterAttribute : Attribute
	{

		public JobFactoryParameterAttribute()
			: this("")
		{
		}

		public JobFactoryParameterAttribute(string summary)
		{
			this.summary = summary;
		}
		private string summary;

		public string Summary => summary;
	}
}
