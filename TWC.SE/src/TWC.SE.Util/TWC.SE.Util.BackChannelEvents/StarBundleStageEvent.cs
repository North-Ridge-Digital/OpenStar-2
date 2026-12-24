namespace TWC.SE.Util.BackChannelEvents;

public class StarBundleStageEvent : StarBundleEvent
{
	public StarBundleStageEvent(string name, string version)
		: base("bundle-stage", name, version)
	{
	}
}
