using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

public interface IJobFactory
{
	IEnumerable<JobSpecification> Make(string workRequest);
}
