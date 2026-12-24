namespace TWC.SE.Util.BackChannelEvents;

public class StarBundleApplyEvent : StarBundleEvent
{
	public StarBundleApplyEvent(string name, string version)
		: base("bundle-apply", name, version)
	{
	}
}
