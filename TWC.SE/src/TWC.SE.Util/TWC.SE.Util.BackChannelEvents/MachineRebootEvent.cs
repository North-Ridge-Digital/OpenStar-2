namespace TWC.SE.Util.BackChannelEvents;

public class MachineRebootEvent : MachineEvent
{
	public MachineRebootEvent(string who, string why)
		: base("reboot", who, why)
	{
	}
}
