using System.ComponentModel;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Sends log messages to the console.")]
public class ConsoleLogHandler : LogHandler
{
	public override Log.IHandler Make()
	{
		return Make(new TWC.Util.Logging.ConsoleLogHandler());
	}
}
