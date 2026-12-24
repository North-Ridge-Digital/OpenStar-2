using System.Xml.Serialization;

namespace TWC.ProcessMonitor;

[XmlRoot("ProcessMonitorPersistentData")]
public class PersistentData
{
	[XmlElement("ServiceMode")]
	public int ServiceMode;

	[XmlElement("AlreadyRebooted")]
	public bool AlreadyRebooted;
}
