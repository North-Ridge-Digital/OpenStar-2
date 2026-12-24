using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

internal class NoDefaultsFactory : IRequestDefaultsFactory
{
	public Dictionary<string, string> Get(string request)
	{
		return new Dictionary<string, string>();
	}
}
