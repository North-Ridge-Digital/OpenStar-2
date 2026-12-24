using System;
using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

[Serializable]
public sealed class JobDetails
{
	public ulong Id;

	public string Name;

	public List<KeyValuePair<string, string>> Attributes;

	public bool Running;
}
