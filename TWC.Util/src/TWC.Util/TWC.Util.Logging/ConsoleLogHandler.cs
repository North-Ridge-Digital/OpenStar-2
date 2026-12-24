using System;
using System.Xml;

namespace TWC.Util.Logging;

public class ConsoleLogHandler : AbstractLogHandler
{
	public override void Write(XmlDocument doc)
	{
		XmlTextWriter w = new XmlTextWriter(Console.Out);
		doc.DocumentElement.WriteTo(w);
		Console.WriteLine();
	}
}
