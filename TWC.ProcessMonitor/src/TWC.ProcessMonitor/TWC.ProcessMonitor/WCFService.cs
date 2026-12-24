using System;
using System.Diagnostics;
using System.Globalization;
using TWC.Util.Logging;

namespace TWC.ProcessMonitor;

public class WCFService : II2Process
{
	public bool Ping()
	{
		Log.Debug("Returning successful ping from {0}", Process.GetCurrentProcess().ProcessName);
		return true;
	}

	public void SendRefreshCachedCultureInfo()
	{
		Monitor.Instance.SendRefreshCachedCultureInfo();
	}

	public void ReceiveRefreshCachedCultureInfo()
	{
		CultureInfo.CurrentCulture.ClearCachedData();
		TimeZoneInfo.ClearCachedData();
	}
}
