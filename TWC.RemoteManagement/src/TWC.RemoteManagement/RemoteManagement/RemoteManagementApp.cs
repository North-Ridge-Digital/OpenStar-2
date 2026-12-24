using System.IO;
using System;
using TWC.I2.JobFactory;
using TWC.I2.RemoteManagement.WebApplications;
using TWC.I2.Util;
using TWC.SE.Util.Web.Applications;
using TWC.SE.Util.Web;

namespace TWC.I2.RemoteManagement
{
	internal sealed class RemoteManagementApp : I2App
	{
		public const int STATUS_PORT = 80;

		public const int SUPPORT_PORT = 9090;

		public const int ADMIN_PORT = 9091;

		public readonly string[] SUPPORT_USERS = new string[2] { "i2Admin", "i2Support" };

		public readonly string[] ADMIN_USERS = new string[1] { "i2Admin" };

		private HttpListenerTask webserver1;

		private HttpListenerTask webserver2;

		private HttpListenerTask webserver3;

		protected override void Setup(string[] args)
		{
			base.LogFileName = "RemoteManagement";
			base.RemotingPort = "13004";
			base.Setup(args);
			string webRoot = Path.Combine(Config.RootPath, "html");
			webserver1 = new HttpListenerTask(80, Config.WebRequestDosProtect, Config.WebRequestDosRequestLimit, TimeSpan.FromMilliseconds(Config.WebRequestDosDelay));
			webserver1.AddApplication(new FileWebApplication(Path.Combine(webRoot, "Status")));
			webserver1.AddApplication(new FileWebApplication(Path.Combine(webRoot, "Common")));
			webserver1.AddApplication(new StatusWebApplication());
			webserver1.AddApplication(new ExecWebApplication(JobSecurityLevel.Status));
			webserver2 = new HttpListenerTask(9090, useAuthentication: true, SUPPORT_USERS, useSSL: true, Config.WebRequestDosProtect, Config.WebRequestDosRequestLimit, TimeSpan.FromMilliseconds(Config.WebRequestDosDelay));
			webserver2.AddApplication(new FileWebApplication(Path.Combine(webRoot, "Support")));
			webserver2.AddApplication(new FileWebApplication(Path.Combine(webRoot, "Common")));
			webserver2.AddApplication(new StatusWebApplication());
			webserver2.AddApplication(new LogWebApplication());
			webserver2.AddApplication(new ExecWebApplication(JobSecurityLevel.Support));
			webserver3 = new HttpListenerTask(9091, useAuthentication: true, ADMIN_USERS, useSSL: true, Config.WebRequestDosProtect, Config.WebRequestDosRequestLimit, TimeSpan.FromMilliseconds(Config.WebRequestDosDelay));
			webserver3.AddApplication(new FileWebApplication(Path.Combine(webRoot, "Admin")));
			webserver3.AddApplication(new FileWebApplication(Path.Combine(webRoot, "Common")));
			webserver3.AddApplication(new StatusWebApplication());
			webserver3.AddApplication(new LogWebApplication());
			webserver3.AddApplication(new ExecWebApplication(JobSecurityLevel.Admin));
			base.TaskManager.StartTask(webserver1);
			base.TaskManager.StartTask(webserver2);
			base.TaskManager.StartTask(webserver3);
		}
	}
}
