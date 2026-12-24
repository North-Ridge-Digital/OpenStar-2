using System.Collections.Generic;
using System.Text;
using System.Text.RegularExpressions;
using System.Xml;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class ExecMsgEncodeStep : IMsgEncodeStep
{
	private string workRequest;

	private Dictionary<string, string> parameters;

	private readonly Regex workReqRegex = new Regex("^([^(]+)(\\(([^)]*)\\))?$");

	private readonly Regex argRegex = new Regex("^([^=]+)=(.+)$");

	public string Tag => "Exec";

	public ExecMsgEncodeStep(string workRequest)
	{
		WorkRequest workRequest2 = MakeFromReqString(workRequest);
		this.workRequest = workRequest2.JobName;
		parameters = workRequest2.Parameters;
	}

	public ExecMsgEncodeStep(string workRequest, IDictionary<string, string> arg_ps)
	{
		WorkRequest workRequest2 = MakeFromReqString(workRequest);
		this.workRequest = workRequest2.JobName;
		parameters = workRequest2.Parameters;
		if (arg_ps == null)
		{
			return;
		}
		foreach (KeyValuePair<string, string> arg_p in arg_ps)
		{
			parameters.Add(arg_p.Key, arg_p.Value);
		}
	}

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		StringBuilder stringBuilder = new StringBuilder(workRequest);
		stringBuilder.Append("(File={0}");
		foreach (KeyValuePair<string, string> parameter in parameters)
		{
			stringBuilder.Append($",{parameter.Key}={parameter.Value}");
		}
		stringBuilder.Append(")");
		descriptor.SetAttribute("workRequest", stringBuilder.ToString());
		return payloadFile;
	}

	private WorkRequest MakeFromReqString(string workReqStr)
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
		workRequest.JobName = match.Groups[1].Value.Trim();
		workRequest.JobName = workRequest.JobName.Replace('/', '\\');
		if (match.Groups[3].Success && !ParseWorkRequestArgs(workRequest, workReqStr, match.Groups[3].Value))
		{
			workRequest = null;
		}
		return workRequest;
	}

	private bool ParseWorkRequestArgs(WorkRequest wreq, string wrStr, string argsStr)
	{
		bool result = true;
		string[] array = argsStr.Split(',');
		string[] array2 = array;
		foreach (string argStr in array2)
		{
			if (!ParseWorkRequestArg(wreq, wrStr, argStr))
			{
				result = false;
			}
		}
		return result;
	}

	private bool ParseWorkRequestArg(WorkRequest wreq, string wrStr, string argStr)
	{
		if (string.IsNullOrEmpty(argStr))
		{
			return true;
		}
		Match match = argRegex.Match(argStr);
		if (!match.Groups[0].Success)
		{
			Log.Error("malformed arg '{0}' in work request '{1}'", argStr, wrStr);
			return false;
		}
		string text = match.Groups[2].Value.Trim();
		if (text.StartsWith("\"") && text.EndsWith("\""))
		{
			text = text.Substring(1, text.Length - 2);
		}
		wreq.Parameters[match.Groups[1].Value.Trim()] = text;
		return true;
	}
}
