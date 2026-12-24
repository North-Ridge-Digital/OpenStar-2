using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using System.Xml;
using TWC.Util.JobProcessor.JobFactories;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor.Jobs;

public sealed class FuncJob : AbstractJob
{
	private MethodInfo minfo;

	private List<JobFuncFactory.FunctionParamDef> paramDefs;

	public FuncJob(MethodInfo minfo, List<JobFuncFactory.FunctionParamDef> paramDefs)
	{
		this.minfo = minfo;
		this.paramDefs = paramDefs;
	}

	public override void Init(JobContext context)
	{
		SetAttribute("WorkRequest", context.WorkRequest);
	}

	public override void Run(JobContext context)
	{
		try
		{
			base.Run(context);
			int num = paramDefs.Count + 1;
			object[] array = new object[num];
			array[0] = context;
			for (int i = 1; i < num; i++)
			{
				array[i] = GetParamValue(context, paramDefs[i - 1]);
			}
			ProcessResult(context, minfo.Invoke(null, array));
		}
		catch (Exception ex)
		{
			string result = ((ex.InnerException == null) ? ("Exception: " + ex.Message + "\r\n" + ex.StackTrace) : ("Exception: " + ex.InnerException.Message + "\r\n" + ex.InnerException.StackTrace));
			ProcessResult(context, result);
			throw;
		}
	}

	private void ProcessResult(JobContext context, object result)
	{
		if (result == null || !context.Parameters.ContainsKey("_OutFile") || string.IsNullOrEmpty(context.Parameters["_OutFile"]))
		{
			return;
		}
		string text = context.Parameters["_OutFile"];
		switch (result.GetType().Name)
		{
		case "String":
		case "Int32":
		case "UInt64":
		case "Boolean":
		case "Single":
		case "Double":
		{
			using StreamWriter streamWriter = new StreamWriter(text);
			streamWriter.Write(result);
			break;
		}
		case "XmlDocument":
		{
			XmlDocument xmlDocument = (XmlDocument)result;
			using XmlTextWriter xmlTextWriter = new XmlTextWriter(text, Encoding.UTF8);
			xmlTextWriter.Formatting = Formatting.Indented;
			xmlDocument.WriteTo(xmlTextWriter);
			break;
		}
		default:
			Log.Info("FuncJob - Unsupported result type {0}", result.GetType().Name);
			break;
		}
	}

	private object GetParamValue(JobContext context, JobFuncFactory.FunctionParamDef paramDef)
	{
		object obj = null;
		if (context.Parameters.ContainsKey(paramDef.name))
		{
			switch (paramDef.type.Name)
			{
			case "String":
				return context.Parameters[paramDef.name];
			case "Boolean":
				return Convert.ToBoolean(context.Parameters[paramDef.name]);
			case "Int32":
				return Convert.ToInt32(context.Parameters[paramDef.name]);
			case "UInt64":
				return Convert.ToUInt64(context.Parameters[paramDef.name]);
			case "Single":
				return Convert.ToDecimal(context.Parameters[paramDef.name]);
			case "Double":
				return Convert.ToDouble(context.Parameters[paramDef.name]);
			case "DateTime":
				return Convert.ToDateTime(context.Parameters[paramDef.name]);
			default:
				Log.Info("Unsupported parameter type {0}", paramDef.type.Name);
				throw new Exception("Unsupported Parameter Type");
			}
		}
		return paramDef.dflt;
	}
}
