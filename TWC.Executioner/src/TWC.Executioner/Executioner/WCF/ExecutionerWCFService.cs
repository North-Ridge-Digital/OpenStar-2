using TWC.I2.WCF;
using TWC.Util.Logging;

namespace TWC.I2.Executioner.WCF
{
	public class ExecutionerWCFService : IExecutioner
	{
		public void ExecuteAsync(string workRequest)
		{
			Log.Debug("Executioner.ExecuteAsync(\"{0}\")", workRequest);
			ExecutionerApp.Instance.Processor.EnqueueJob(workRequest);
		}

		public void Execute(string workRequest)
		{
			Log.Debug("Executioner.Execute(\"{0}\")", workRequest);
			ExecutionerApp.Instance.Processor.EnqueueJobAndWait(workRequest);
		}
	}
}
