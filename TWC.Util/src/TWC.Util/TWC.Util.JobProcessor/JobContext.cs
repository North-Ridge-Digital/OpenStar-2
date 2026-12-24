using System;
using System.Collections.Generic;
using System.Reflection;
using System.Threading;

namespace TWC.Util.JobProcessor;

public sealed class JobContext
{
	private const string LocalOcmQueueName = "LocalOCM";

	private const string SplitQueueToken = "/";

	internal IJob Job;

	internal bool Running;

	internal AutoResetEvent CompletedSignal;

	private JobQueue targetQueue;

	public ulong Id { get; internal set; }

	public string WorkRequest { get; internal set; }

	public string Description { get; internal set; }

	public bool IsLocalOcmJobQueue => JobQueueName(includeSpecification: false) == "LocalOCM";

	public bool IsParallel { get; set; }

	public JobProcessor Processor { get; internal set; }

	public Dictionary<string, object> QueueProperties => targetQueue.Properties;

	public Dictionary<string, string> Parameters { get; set; }

	public string JobQueueName(bool includeSpecification = true)
	{
		string text = ((targetQueue != null) ? targetQueue.Name : string.Empty);
		if (includeSpecification && targetQueue != null && Parameters.ContainsKey(targetQueue.Name))
		{
			string text2 = Parameters[targetQueue.Name].Trim();
			if (!string.IsNullOrEmpty(text2))
			{
				text = text + "/" + text2;
			}
		}
		return text;
	}

	public static string CreateLocalOcmQueueName(string market)
	{
		return "LocalOCM/" + market;
	}

	public void SetQueue(JobQueue q)
	{
		targetQueue = q;
	}

	public void SetJobSpecification(JobSpecification jspec)
	{
		if (jspec == null)
		{
			return;
		}
		if (jspec.Job == null)
		{
			if (!Parameters.ContainsKey("LocalOCM"))
			{
				Parameters.Add("LocalOCM", string.Empty);
			}
			Parameters["LocalOCM"] = jspec.JobQueue;
			return;
		}
		if (!string.IsNullOrEmpty(jspec.JobQueue.Trim()))
		{
			string[] array = jspec.JobQueue.Split(new string[1] { "/" }, StringSplitOptions.RemoveEmptyEntries);
			if (array.Length == 2)
			{
				jspec.JobQueue = array[0];
				jspec.Parameters.Add("LocalOCM", array[1]);
			}
		}
		Parameters = jspec.Parameters;
	}

	public void ApplyParameters(IJob job)
	{
		Type type = job.GetType();
		foreach (KeyValuePair<string, string> parameter in Parameters)
		{
			PropertyInfo property = type.GetProperty(parameter.Key);
			if (property != null)
			{
				PropertyLoader.SetValue(job, property, parameter.Value);
			}
		}
	}
}
