namespace TWC.Util.Performance;

public class AverageRate : ItemCounter
{
	public AverageRate(string counterName, string counterCategory)
		: this(counterName, counterCategory, "", isReadOnly: false)
	{
	}

	public AverageRate(string counterName, string counterCategory, string instanceName, bool isReadOnly)
		: base(counterName, counterCategory, instanceName, isReadOnly)
	{
	}
}
