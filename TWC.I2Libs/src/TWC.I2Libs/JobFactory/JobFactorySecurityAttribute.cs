using System;

namespace TWC.I2.JobFactory
{
	[AttributeUsage(AttributeTargets.Class | AttributeTargets.Method, AllowMultiple = false, Inherited = true)]
	public class JobFactorySecurityAttribute : Attribute
	{

		public JobFactorySecurityAttribute(JobSecurityLevel security, bool appearsOnWebPage)
		{
			this.security = security;
			this.appearsOnWebPage = appearsOnWebPage;
		}

		public JobFactorySecurityAttribute(JobSecurityLevel security)
			: this(security, appearsOnWebPage: true)
		{
		}
		private JobSecurityLevel security;

		private bool appearsOnWebPage;

		public JobSecurityLevel Security => security;

		public bool AppearsOnWebPage => appearsOnWebPage;
	}
}
