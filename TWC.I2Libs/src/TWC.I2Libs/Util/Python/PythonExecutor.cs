using System.IO;
using System.Xml;
using System;
using IronPython.Hosting;
using IronPython.Runtime.Calls;
using TWC.Util.Logging;

namespace TWC.I2.Util.Python
{
	internal class PythonExecutor : MarshalByRefObject
	{
		internal static object RunScriptWithoutLeaking(string filename, params object[] args)
		{
			AppDomain appDomain = null;
			object result = null;
			try
			{
				string appDomainName = "PythonDomain-" + Guid.NewGuid();
				string logFolder = GetRootTempFolder();
				if (!Directory.Exists(logFolder))
				{
					Directory.CreateDirectory(logFolder);
				}
				string logFile = Path.Combine(logFolder, appDomainName + ".log.txt");
				if (File.Exists(logFile))
				{
					File.Delete(logFile);
				}
				appDomain = AppDomain.CreateDomain(appDomainName, AppDomain.CurrentDomain.Evidence, AppDomain.CurrentDomain.SetupInformation);
				Type type = typeof(PythonExecutor);
				PythonExecutor value = (PythonExecutor)appDomain.CreateInstanceAndUnwrap(type.Assembly.FullName, type.FullName);
				Log.Debug("Running script: " + filename);
				object[] copy = CopyArgs(appDomainName, args);
				result = value.RunFile(filename, copy);
				CopyArgs(appDomainName, copy, args);
				if (File.Exists(logFile))
				{
					string[] log = File.ReadAllLines(logFile);
					string[] array = log;
					foreach (string line in array)
					{
						string[] parts = line.Split('|');
						if (parts.Length == 3)
						{
							if (Enum.TryParse<Log.EntryType>(parts[1], out var logType))
							{
								Log.Write(logType, parts[2]);
							}
							else
							{
								Log.Warning("Unintelligible log line: " + line);
							}
						}
						else
						{
							Log.Warning("Unintelligible log line: " + line);
						}
					}
				}
				Log.Debug("Script completed: " + filename);
			}
			catch (Exception ex)
			{
				Log.Debug("Exception in RunScriptWithoutLeaking:" + ex);
			}
			finally
			{
				if (appDomain != null)
				{
					AppDomain.Unload(appDomain);
					appDomain = null;
					GC.Collect();
				}
			}
			return result;
		}

		public object RunFile(string filename, object[] args)
		{
			object result = null;
			try
			{
				Debug(null, "In PythonExecutor, running " + filename + " in " + AppDomain.CurrentDomain.FriendlyName);
				using PythonRunner pr = new PythonRunner(filename);
				pr.AddReference("System.Xml");
				pr.AddImportStatement("System.Xml.XmlDocument");
				PythonContext pc = new PythonContext();
				EngineModule module = pr.RunScript(pc);
				if (module != null)
				{
					if (module.Globals["Run"] is PythonFunction func)
					{
						object[] copy = CopyArgs(AppDomain.CurrentDomain.FriendlyName, args);
						result = func.Call(copy);
						CopyArgs(AppDomain.CurrentDomain.FriendlyName, copy, args);
						module.Globals.Clear();
					}
					else
					{
						string msg = $"Evaluation of system status script {filename} did not produce a Run function";
						Warning(null, msg);
						result = msg;
					}
				}
				else
				{
					string msg2 = $"Evaluation of system status script {filename} failed";
					Warning(null, msg2);
					result = msg2;
				}
				if (pc.Props != null)
				{
					pc.Props.Clear();
				}
			}
			catch (Exception ex)
			{
				string msg3 = "Exception during evaluation of system status script " + filename;
				Error(null, msg3 + "\n" + ex);
				result = msg3;
			}
			if (result == null)
			{
				Debug(null, "In PythonExecutor, done running " + filename + " result is null");
			}
			else
			{
				Debug(null, "In PythonExecutor, done running " + filename + " result is " + result.GetType().FullName + " = " + result.ToString());
			}
			return result;
		}

		internal static void WriteToLog(Log.EntryType type, string appDomain, string msg)
		{
			DateTime now = DateTime.Now;
			string line = string.Format("{0:4} {01:D2}/{02:D2} {03:D2}:{04:D2}:{05:D2}.{06:D3} | {7} | {8}", now.Year, now.Month, now.Day, now.Hour, now.Minute, now.Second, now.Millisecond, type, msg ?? "");
			if (appDomain == null)
			{
				appDomain = AppDomain.CurrentDomain.FriendlyName;
			}
			string filename = GetRootTempFolder() + "\\" + appDomain + ".log.txt";
			File.AppendAllLines(filename, line.Split(new char[2] { '\n', '\r' }, StringSplitOptions.RemoveEmptyEntries));
		}

		internal static void Debug(string appDomain, string msg)
		{
			WriteToLog(Log.EntryType.Debug, appDomain, msg);
		}

		internal static void Info(string appDomain, string msg)
		{
			WriteToLog(Log.EntryType.Info, appDomain, msg);
		}

		internal static void Warning(string appDomain, string msg)
		{
			WriteToLog(Log.EntryType.Warning, appDomain, msg);
		}

		internal static void Error(string appDomain, string msg)
		{
			WriteToLog(Log.EntryType.Error, appDomain, msg);
		}

		public static object[] CopyArgs(string appDomainName, object[] args, object[] copy = null)
		{
			if (args == null)
			{
				return copy ?? new object[0];
			}
			if (copy == null || copy.Length != args.Length)
			{
				copy = new object[args.Length];
			}
			for (int i = 0; i < args.Length; i++)
			{
				if (args[i] is XmlDocument)
				{
					XmlDocument x = (XmlDocument)args[i];
					PythonSerializedXmlDocument s = (copy[i] as PythonSerializedXmlDocument) ?? new PythonSerializedXmlDocument(appDomainName, i.ToString());
					s.Serialize(x);
					Debug(appDomainName, "Serialized XmlDocument to " + s.Filename);
					copy[i] = s;
				}
				else if (args[i] is PythonSerializedXmlDocument)
				{
					PythonSerializedXmlDocument s2 = (PythonSerializedXmlDocument)args[i];
					XmlDocument x2 = s2.Deserialize(copy[i] as XmlDocument);
					Debug(appDomainName, "Deserialized XmlDocument from " + s2.Filename);
					copy[i] = x2;
				}
				else
				{
					copy[i] = args[i];
				}
			}
			return copy;
		}

		public static string GetRootTempFolder()
		{
			return "C:/Program Files/TWC/I2/Volatile/PythonExecutor/";
		}
	}
}
