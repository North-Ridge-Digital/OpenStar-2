using System.ServiceProcess;

namespace i2JrLEDManager;

internal static class Program
{
	private static void Main()
	{
		ServiceBase[] services = new ServiceBase[1]
		{
			new ManagerService(isService: true)
		};
		ServiceBase.Run(services);
	}
}
