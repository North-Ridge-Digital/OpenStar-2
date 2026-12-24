using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.ServiceModel;
using System.Text.RegularExpressions;
using System.Xml.Xsl;
using System.Xml;
using System;
using TWC.I2.JobFactory;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util;

namespace exec
{
	internal class Program
	{
		private static Mode mode = Mode.Exec;

		private static bool stackTrace = false;

		private static bool async = false;

		private static string cmd = null;

		private static string xslFile;

		private static string cfgFile;

		private static Stream xsltStream = null;

		private static void ParseArgs(string[] args)
		{
			if (args.Length == 0)
			{
				mode = Mode.Usage;
				return;
			}
			Formatter fmt = Formatter.Text;
			for (int i = 0; i < args.Length; i++)
			{
				string arg = args[i];
				switch (arg)
				{
				case "-trace":
					stackTrace = true;
					continue;
				case "-async":
					async = true;
					continue;
				case "-help":
					mode = Mode.Help;
					continue;
				case "-xml":
					fmt = Formatter.Xml;
					continue;
				case "-text":
					fmt = Formatter.Text;
					continue;
				case "-xsl:":
					fmt = Formatter.User;
					xslFile = args[++i];
					continue;
				}
				if (arg.StartsWith("-config:", ignoreCase: true, null))
				{
					string[] split = arg.Split(new char[1] { ':' }, 2);
					cfgFile = ((split.Length < 2 || string.IsNullOrEmpty(split[1])) ? args[++i] : split[1]);
				}
				else
				{
					cmd = arg;
				}
			}
			if (mode == Mode.Help)
			{
				switch (fmt)
				{
				case Formatter.Text:
					xsltStream = Assembly.GetExecutingAssembly().GetManifestResourceStream("exec.jobsText.xslt");
					break;
				case Formatter.User:
					xsltStream = File.OpenRead(xslFile);
					break;
				}
			}
		}

		private static XmlDocument GetJobInfo()
		{
			List<string> assemblyList = new List<string>();
			assemblyList.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "TWC.Executioner.exe"));
			assemblyList.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "TWC.I2FSharpLib.dll"));
			return JobFactoryReflection.Document(assemblyList, cmd, JobSecurityLevel.Admin);
		}

		private static void FormatDoc(XmlDocument doc)
		{
			XmlTextWriter wtr = new XmlTextWriter(Console.Out);
			wtr.Formatting = Formatting.Indented;
			if (xsltStream != null)
			{
				XslCompiledTransform xslt = new XslCompiledTransform();
				xslt.Load(new XmlTextReader(xsltStream));
				xslt.Transform(doc, wtr);
			}
			else
			{
				doc.DocumentElement.WriteTo(wtr);
			}
			Console.WriteLine();
		}

		private static void DoUsage()
		{
			Console.WriteLine("exec -help [-xml | -text | -xsl: <xsl-file> ] [<regex-filter>] [-config: <config-file>]");
			Console.WriteLine("exec [-async] <work-request>[(params)], e.g. loadPres(Flavor=K) [-config: <config-file>]");
			Console.WriteLine();
		}

		private static void DoHelp()
		{
			XmlDocument doc = GetJobInfo();
			FormatDoc(doc);
		}

		private static string Exec(string arg)
		{
			ChannelFactory<IExecutioner> factory = new ChannelFactory<IExecutioner>(new NetTcpBinding(), new EndpointAddress(new Uri(Config.Executioner.RemotingUri)));
			IExecutioner executioner = factory.CreateChannel();
			string res = "";
			if (async)
			{
				executioner.ExecuteAsync(arg);
				res = $"job {arg} enqueued...";
			}
			else
			{
				Regex regex = new Regex("\\w*\\(([^\\)]*)\\)");
				string tempFile = Toolbox.GetTempFileName(Config.VolatileRoot, "exec");
				try
				{
					Match m = regex.Match(arg);
					string cmd;
					if (!m.Success)
					{
						cmd = $"{arg}(_OutFile={tempFile})";
					}
					else
					{
						Group g = m.Groups[1];
						string pre = arg.Substring(0, g.Index - 1);
						string a = arg.Substring(g.Index, g.Length);
						cmd = $"{pre}(_OutFile={tempFile}, {a})";
					}
					executioner.Execute(cmd);
					res = File.ReadAllText(tempFile);
				}
				finally
				{
					File.Delete(tempFile);
				}
			}
			return res;
		}

		private static void DoExec()
		{
			if (!string.IsNullOrEmpty(cfgFile))
			{
				Config.LoadConfigFile(cfgFile);
			}
			string res = Exec(cmd);
			if (res.Length > 0)
			{
				Console.WriteLine();
				Console.WriteLine(res);
				Console.WriteLine();
			}
		}

		private static int Main(string[] args)
		{
			int rc = 0;
			try
			{
				ParseArgs(args);
				switch (mode)
				{
				case Mode.Usage:
					DoUsage();
					break;
				case Mode.Help:
					DoHelp();
					break;
				case Mode.Exec:
					DoExec();
					break;
				}
			}
			catch (Exception ex)
			{
				rc = -1;
				if (!stackTrace)
				{
					Console.WriteLine(ex.Message);
				}
				else
				{
					Console.WriteLine(ex);
				}
				Console.WriteLine();
			}
			return rc;
		}
	}
}
