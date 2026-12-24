using System.Collections.Generic;
using System.Text;
using System.Xml;
using System;
using TWC.I2.Common;
using TWC.I2.PlaylistManagement;
using TWC.I2.Rulesets;
using TWC.I2.Util.DataAccess;
using TWC.SE.Util;
using TWC.Util;

namespace rseval
{
	internal class Program
	{
		private static string resultName = "Result";

		private static bool debug = false;

		private static XmlWriterSettings xmlSettings = new XmlWriterSettings();

		private static string[] xsds;

		private static void Main(string[] args)
		{
			Run(args);
		}

		private static void Run(string[] args)
		{
			List<string> fnames = ParseArgs(args);
			if (fnames == null)
			{
				PrintUsage();
				return;
			}
			Init();
			foreach (string fname in fnames)
			{
				ProcessFile(fname);
			}
		}

		private static void ProcessFile(string fname)
		{
			try
			{
				Process(fname);
			}
			catch (Exception ex)
			{
				Console.WriteLine(ex.Message);
				Debug("\n{0}\n", ex);
			}
			Console.WriteLine();
		}

		private static void Process(string fname)
		{
			Console.WriteLine("{0}:", fname);
			XmlDocument doc = SETools.LoadXmlDocument(fname, xsds);
			string resultXpath = "//Ruleset/Rule/" + resultName;
			if (doc.DocumentElement.SelectSingleNode(resultXpath) == null)
			{
				Console.WriteLine("'{0}' is not a valid result element tag name", resultName);
				PrintUsage();
				Error("");
			}
			DataAccessLayer dal = new DataAccessLayer();
			ProductConfig cfg = ProductConfig.LoadConfig(new List<string>(), DataViewTimes.BuildDataViewTimes(), dal);
			Dictionary<string, XmlDocument> data = LoadData(doc, cfg, dal);
			using IRuleset<XmlElement> rs = XmlParser.parseRulesetXmlDoc(doc, resultName, (XmlNode node) => node as XmlElement);
			XmlElement result = rs.Evaluate(data);
			if (result == null)
			{
				Console.WriteLine("no rules evaluate to true");
			}
			else
			{
				Console.WriteLine(PrintXml(result));
			}
		}

		private static List<string> ParseArgs(string[] arguments)
		{
			if (arguments.Length == 0)
			{
				return null;
			}
			List<string> args = new List<string>(arguments);
			List<string> flags = args.FindAll((string e) => e.StartsWith("-"));
			List<string> fnames = args.FindAll((string e) => !e.StartsWith("-"));
			if (!ProcessFlags(flags))
			{
				return null;
			}
			return fnames;
		}

		private static bool ProcessFlags(List<string> flags)
		{
			foreach (string f in flags)
			{
				string[] ps = f.Split(':');
				string flag = ps[0];
				if (ps.Length > 1)
				{
					_ = ps[1];
				}
				if (flag == "-dbg")
				{
					Console.WriteLine();
					debug = true;
					continue;
				}
				if (flag == "-result")
				{
					resultName = ps[1];
					continue;
				}
				Console.WriteLine("invald flag {0}", flag);
				return false;
			}
			return true;
		}

		private static void Init()
		{
			Toolbox.SetRoot("c:\\Program Files\\TWC\\I2\\");
			xmlSettings.Indent = true;
			xmlSettings.OmitXmlDeclaration = true;
			xsds = new string[0];
		}

		private static void PrintUsage()
		{
			Console.WriteLine();
			Console.WriteLine("USAGE: rseval <rule-set-path> [<result-tag-name>]");
		}

		private static Dictionary<string, XmlDocument> LoadData(XmlDocument doc, ProductConfig cfg, DataAccessLayer dal)
		{
			Dictionary<string, XmlDocument> data = new Dictionary<string, XmlDocument>();
			XmlNodeList refs = doc.DocumentElement.SelectNodes("//DataRefs/Ref");
			if (refs == null)
			{
				return data;
			}
			List<DataRef> ruleDataRefs = new List<DataRef>();
			foreach (XmlNode r in refs)
			{
				ruleDataRefs.Add(DataRef.CreateFromNode(r));
			}
			foreach (DataRef d in ruleDataRefs)
			{
				cfg.LoadData(d, dal);
				Debug("data: {0} = {1}", d.Key, PrintXml(d.Data.DocumentElement));
				data[d.Name] = d.Data;
			}
			return data;
		}

		private static void Debug(string fmt, params object[] args)
		{
			if (debug)
			{
				Console.WriteLine(fmt, args);
				Console.WriteLine();
			}
		}

		private static void Error(string fmt, params object[] args)
		{
			Console.WriteLine(fmt, args);
			Console.WriteLine();
			Environment.Exit(-1);
		}

		private static string PrintXml(XmlElement elem)
		{
			StringBuilder sb = new StringBuilder();
			using (XmlWriter wtr = XmlWriter.Create(sb, xmlSettings))
			{
				elem.WriteTo(wtr);
			}
			return sb.ToString();
		}
	}
}
