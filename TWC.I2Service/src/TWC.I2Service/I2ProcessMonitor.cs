using System.IO;
using TWC.I2.Util;
using TWC.ProcessMonitor;

namespace TWC.I2.I2Service
{
	internal class I2ProcessMonitor : Monitor
	{

		public I2ProcessMonitor(RestartMachine restartMachine)
			: base(restartMachine)
		{
		}

		public int GetServiceMode()
		{
			return base.ServiceMode;
		}
		protected override string ConfigPath => Path.Combine(TWC.I2.Util.Config.ConfigRoot, "I2ServiceConfig.xml");

		protected override string ConfigSchemaPath => Path.Combine(TWC.I2.Util.Config.XmlSchemaRoot, "I2ServiceConfig.xsd");

		protected override string PersistentDataPath => Path.Combine(TWC.I2.Util.Config.ConfigRoot, "I2ServicePersistentData.xml");
	}
}
