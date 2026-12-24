using System.ComponentModel;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Keeps a count of error messages. Used in conjunction with a Host Monitor Watch Task.")]
public class ErrorFloodHandler : LogHandler
{
	private string counterName;

	private string counterCategory;

	[Description("The name of the performance counter being written to.")]
	public string CounterName
	{
		get
		{
			return counterName;
		}
		set
		{
			counterName = value;
		}
	}

	[Description("The category of the performance counter being written to.")]
	public string CounterCategory
	{
		get
		{
			return counterCategory;
		}
		set
		{
			counterCategory = value;
		}
	}

	public override Log.IHandler Make()
	{
		return Make(new TWC.Util.Logging.ErrorFloodHandler(counterName, counterCategory));
	}
}
