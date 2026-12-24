using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

public interface IJobProcessor
{
	IJobQueue GetQueue(string name);

	List<IJobQueue> GetQueues();

	void EnqueueJob(string workRequest, bool enableParallelJobs = false, Dictionary<string, string> propertyBag = null);

	void EnqueueJobAndWait(string workRequest, bool enableParallelJobs = false, Dictionary<string, string> propertyBag = null);
}
