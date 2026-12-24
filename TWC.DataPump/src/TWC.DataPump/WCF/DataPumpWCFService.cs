using System;
using TWC.I2.WCF;
using TWC.Util.Logging;

namespace TWC.I2.DataPump.WCF
{
	public class DataPumpWCFService : IDataPump
	{
		public void EnqueueFile(string fileName, ulong id)
		{
			try
			{
				DataPumpApp.EnqueueFile(fileName, id);
			}
			catch (Exception ex)
			{
				Log.Error("unhandled exception while performing EnqueueFile:\n{0}", ex.Message);
			}
		}

		public void DequeueFile(string fileName)
		{
			try
			{
				DataPumpApp.DequeueFile(fileName);
			}
			catch (Exception ex)
			{
				Log.Error("unhandled exception while performing DequeueFile:\n{0}", ex.Message);
			}
		}
	}
}
