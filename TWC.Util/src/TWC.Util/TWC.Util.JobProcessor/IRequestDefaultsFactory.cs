using System.Collections.Generic;

namespace TWC.Util.JobProcessor;

public interface IRequestDefaultsFactory
{
	Dictionary<string, string> Get(string request);
}
