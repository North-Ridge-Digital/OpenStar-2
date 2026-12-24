using System.Collections.Generic;
using System.Threading;

namespace TWC.Util.JobProcessor;

public interface IJobQueue
{
	string Name { get; }

	ThreadPriority Priority { get; }

	List<JobDetails> GetJobDetails();

	void Remove(ulong id);

	void Remove(IList<ulong> ids);
}
