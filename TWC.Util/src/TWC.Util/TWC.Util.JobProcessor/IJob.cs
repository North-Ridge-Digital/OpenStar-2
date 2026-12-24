using System;
using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

public interface IJob : IDisposable
{
	string Name { get; set; }

	IEnumerable<KeyValuePair<string, string>> Attributes { get; }

	void Init(JobContext context);

	void Run(JobContext context);

	string Describe();
}
