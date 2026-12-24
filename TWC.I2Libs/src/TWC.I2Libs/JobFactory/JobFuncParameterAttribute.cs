using System;

namespace TWC.I2.JobFactory
{
	[AttributeUsage(AttributeTargets.Parameter, AllowMultiple = true, Inherited = false)]
	public class JobFuncParameterAttribute : Attribute
	{

		public string InputMethod { get; protected set; }

		public JobFuncParameterAttribute()
			: this("", "", hidden: false, "")
		{
		}

		public JobFuncParameterAttribute(string summary, object defaultValue)
			: this(summary, defaultValue, hidden: false, "")
		{
		}

		public JobFuncParameterAttribute(string summary, object defaultValue, bool hidden)
			: this(summary, defaultValue, hidden, "")
		{
		}

		public JobFuncParameterAttribute(string summary, object defaultValue, bool hidden, string inputMethod)
		{
			this.summary = summary;
			this.defaultValue = defaultValue;
			this.hidden = hidden;
			InputMethod = inputMethod;
		}
		private string summary;

		private object defaultValue;

		private bool hidden;

		public string Summary => summary;

		public object Default => defaultValue;

		public bool Hidden => hidden;
	}
}
