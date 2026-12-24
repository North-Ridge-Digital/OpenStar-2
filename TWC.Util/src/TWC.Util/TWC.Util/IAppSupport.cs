using System.ServiceProcess;

namespace TWC.Util;

public interface IAppSupport
{
	void Setup();

	ServiceBase[] GetServices();

	ServiceBase GetServiceInstance();

	ServiceBase[] GetServices(string name);
}
