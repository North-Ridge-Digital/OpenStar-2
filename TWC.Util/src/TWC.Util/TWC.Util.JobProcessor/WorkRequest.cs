using System.Collections.Generic;
using System.Text;

namespace TWC.Util.JobProcessor;

public class WorkRequest
{
	public string JobName { get; set; }

	public bool IsParallel { get; set; }

	public Dictionary<string, string> Parameters { get; private set; }

	public Dictionary<string, string> PropertyBag { get; private set; }

	public WorkRequest()
	{
		Parameters = new Dictionary<string, string>();
		PropertyBag = new Dictionary<string, string>();
	}

	public override string ToString()
	{
		StringBuilder stringBuilder = new StringBuilder();
		stringBuilder.Append(JobName);
		stringBuilder.Append('(');
		foreach (KeyValuePair<string, string> parameter in Parameters)
		{
			stringBuilder.AppendFormat("{0}={1},", parameter.Key, parameter.Value);
		}
		if (Parameters.Count > 0)
		{
			stringBuilder.Remove(stringBuilder.Length - 1, 1);
		}
		stringBuilder.Append(')');
		return stringBuilder.ToString();
	}
}
