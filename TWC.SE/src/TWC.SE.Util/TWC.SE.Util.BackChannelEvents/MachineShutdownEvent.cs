namespace TWC.SE.Util.BackChannelEvents;

public class MachineShutdownEvent : MachineEvent
{
	public MachineShutdownEvent(string who, string why)
		: base("shutdown", who, why)
	{
	}
}
