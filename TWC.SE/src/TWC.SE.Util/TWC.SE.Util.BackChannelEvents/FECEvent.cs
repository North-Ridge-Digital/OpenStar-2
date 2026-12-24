using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class FECEvent : FileEvent
{
	private bool hadLoss;

	private int recoveredUnits;

	private int missingUnits;

	public FECEvent(string file, bool success, bool hadLoss, int recoveredUnits, int missingUnits)
		: base("fec", file, success)
	{
		this.hadLoss = hadLoss;
		this.recoveredUnits = recoveredUnits;
		this.missingUnits = missingUnits;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("had-loss", Convert.ToString(hadLoss));
			AppendAttribute("recovered-units", Convert.ToString(recoveredUnits));
			AppendAttribute("missing-units", Convert.ToString(missingUnits));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
