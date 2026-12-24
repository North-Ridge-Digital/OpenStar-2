using System.ComponentModel;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Sends log to System.Diagnostics.Debug.  This usually shows up in Visual Studio's immediate window.  This is useful for developer debugging/testing.")]
public class DebugLogHandler : LogHandler
{
	public override Log.IHandler Make()
	{
		return Make(new TWC.Util.Logging.DebugLogHandler());
	}
}
