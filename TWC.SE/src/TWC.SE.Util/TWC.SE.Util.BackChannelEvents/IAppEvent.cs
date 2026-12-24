using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public interface IAppEvent
{
	XmlDocument GenerateEventInfo();
}
