using System.Collections.Generic;
using System.Linq;
using System.Text.RegularExpressions;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor;

internal class WorkRequestFactory
{
	private static readonly Regex workReqRegex = new Regex("^([^(]+)(\\(([^)]*)\\))?$");

	private static readonly Regex argRegex = new Regex("^([^=]+)=(.+)$");

	public static List<WorkRequest> MakeListFromReqString(string workReq, bool isParallelJob, Dictionary<string, string> propertyBag)
	{
		string[] array = workReq.Split(';');
		List<WorkRequest> list = new List<WorkRequest>();
		string[] array2 = array;
		foreach (string text in array2)
		{
			if (!string.IsNullOrEmpty(text))
			{
				WorkRequest workRequest = MakeFromReqString(text, isParallelJob, propertyBag);
				if (workRequest != null)
				{
					list.Add(workRequest);
				}
			}
		}
		return list;
	}

	public static WorkRequest MakeFromReqString(string workReqStr, bool isParallelJob, Dictionary<string, string> propertyBag)
	{
		if (string.IsNullOrEmpty(workReqStr))
		{
			return null;
		}
		Match match = workReqRegex.Match(workReqStr);
		if (!match.Groups[0].Success)
		{
			Log.Error("malformed work request string: '{0}'", workReqStr);
			return null;
		}
		WorkRequest workRequest = new WorkRequest();
		workRequest.JobName = match.Groups[1].Value.Trim().Replace('/', '\\');
		workRequest.IsParallel = isParallelJob;
		WorkRequest workRequest2 = workRequest;
		if (propertyBag != null)
		{
			foreach (KeyValuePair<string, string> item in propertyBag)
			{
				workRequest2.PropertyBag.Add(item.Key, item.Value);
			}
		}
		if (match.Groups[3].Success && !ParseWorkRequestArgs(workRequest2, workReqStr, match.Groups[3].Value))
		{
			workRequest2 = null;
		}
		return workRequest2;
	}

	public static WorkRequest Make(string jobName, string[] parameterNames, string[] parameterValues, bool isParallelJob)
	{
		if (parameterValues.Length != parameterNames.Length)
		{
			Log.Error("Parameter names and value arrays don't match in length for job '{0}'", jobName);
			return null;
		}
		WorkRequest workRequest = new WorkRequest();
		workRequest.JobName = jobName;
		workRequest.IsParallel = isParallelJob;
		WorkRequest workRequest2 = workRequest;
		for (int i = 0; i < parameterNames.Length; i++)
		{
			workRequest2.Parameters[parameterNames[i]] = parameterValues[i];
		}
		return workRequest2;
	}

	private static bool ParseWorkRequestArgs(WorkRequest wreq, string wrStr, string argsStr)
	{
		string[] source = argsStr.Split(',');
		return source.Aggregate(seed: true, (bool current, string arg) => current & ParseWorkRequestArg(wreq, wrStr, arg));
	}

	private static bool ParseWorkRequestArg(WorkRequest wreq, string wrStr, string argStr)
	{
		if (!string.IsNullOrEmpty(argStr))
		{
			Match match = argRegex.Match(argStr);
			if (!match.Groups[0].Success)
			{
				Log.Warning("malformed arg '{0}' in work request '{1}' - ignoring request", argStr, wrStr);
				return false;
			}
			string text = match.Groups[2].Value.Trim();
			if (text.StartsWith("\"") && text.EndsWith("\""))
			{
				text = text.Substring(1, text.Length - 2);
			}
			wreq.Parameters[match.Groups[1].Value.Trim()] = text;
		}
		return true;
	}
}
