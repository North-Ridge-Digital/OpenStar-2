using System.Xml;
using TWC.Util.Performance;

namespace TWC.Util.Logging;

internal class ErrorFloodHandler : AbstractLogHandler
{
	private string counterName;

	private string counterCategory;

	private PerformanceCounterInterface pci = new PerformanceCounterInterface();

	public ErrorFloodHandler(string counterName, string counterCategory)
	{
		this.counterName = counterName;
		this.counterCategory = counterCategory;
	}

	public override void Write(XmlDocument doc)
	{
		if (doc.DocumentElement.Name == Log.EntryType.Error.ToString())
		{
			pci.Increment(counterName, counterCategory);
		}
	}
}
