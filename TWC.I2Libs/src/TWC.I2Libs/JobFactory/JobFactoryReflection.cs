using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml;
using System;

namespace TWC.I2.JobFactory
{
	public class JobFactoryReflection
	{
		public static XmlDocument Document(List<string> assemblyList)
		{
			return Document(assemblyList, null, JobSecurityLevel.Admin);
		}

		public static XmlDocument Document(List<string> assemblyList, string filter, JobSecurityLevel securityLevel)
		{
			Regex regEx = null;
			if (filter != null && filter.Length > 0)
			{
				regEx = new Regex(filter, RegexOptions.IgnoreCase);
			}
			List<Assembly> aList = new List<Assembly>();
			foreach (string assembly in assemblyList)
			{
				aList.Add(Assembly.LoadFile(assembly));
			}
			XmlDocument doc = new XmlDocument();
			XmlElement rootNode = doc.CreateElement("assembly");
			doc.AppendChild(rootNode);
			XmlElement namedNode = doc.CreateElement("name");
			namedNode.InnerText = aList[0].GetName().Name;
			rootNode.AppendChild(namedNode);
			namedNode.SetAttribute("path", assemblyList[0]);
			XmlElement jobsNode = doc.CreateElement("jobs");
			rootNode.AppendChild(jobsNode);
			foreach (Assembly assembly2 in aList)
			{
				Type[] types = assembly2.GetTypes();
				foreach (Type type in types)
				{
					MethodInfo[] methods = type.GetMethods();
					foreach (MethodInfo m in methods)
					{
						JobFactoryAttribute[] workRequests1 = (JobFactoryAttribute[])m.GetCustomAttributes(typeof(JobFactoryAttribute), inherit: false);
						if (workRequests1.Length <= 0)
						{
							continue;
						}
						JobFactorySummaryAttribute[] summaries = (JobFactorySummaryAttribute[])m.GetCustomAttributes(typeof(JobFactorySummaryAttribute), inherit: false);
						JobFactorySummaryAttribute summary = ((summaries.Length > 0) ? summaries[0] : null);
						object[] attributes = m.GetCustomAttributes(typeof(JobFactorySecurityAttribute), inherit: true);
						int securityValue = GetSecurityLevel(attributes);
						if (securityValue < (int)securityLevel || !AppearsOnWebPage(attributes) || !CheckForMatches(regEx, workRequests1))
						{
							continue;
						}
						XmlElement jobNode = AddJobNode(doc, jobsNode, securityValue, summary);
						ParameterInfo[] parameters = m.GetParameters();
						foreach (ParameterInfo p in parameters)
						{
							object[] customAttributes = p.GetCustomAttributes(typeof(JobFuncParameterAttribute), inherit: true);
							for (int l = 0; l < customAttributes.Length; l++)
							{
								JobFuncParameterAttribute paramSummary = (JobFuncParameterAttribute)customAttributes[l];
								XmlElement paramNode = doc.CreateElement("param");
								paramNode.InnerText = paramSummary.Summary;
								paramNode.SetAttribute("name", char.ToUpper(p.Name[0]) + p.Name.Substring(1));
								paramNode.SetAttribute("type", p.ParameterType.Name);
								if (!string.IsNullOrWhiteSpace(paramSummary.InputMethod))
								{
									ConfigureAlternateEntryMethod(doc, paramNode, paramSummary.InputMethod);
								}
								jobNode.PrependChild(paramNode);
							}
						}
						AddWorkRequests(doc, jobNode, regEx, workRequests1);
					}
					JobFactoryAttribute[] workRequests2 = (JobFactoryAttribute[])type.GetCustomAttributes(typeof(JobFactoryAttribute), inherit: false);
					if (workRequests2.Length <= 0)
					{
						continue;
					}
					JobFactorySummaryAttribute[] summaries2 = (JobFactorySummaryAttribute[])type.GetCustomAttributes(typeof(JobFactorySummaryAttribute), inherit: false);
					JobFactorySummaryAttribute summary2 = ((summaries2.Length > 0) ? summaries2[0] : null);
					object[] attributes2 = type.GetCustomAttributes(typeof(JobFactorySecurityAttribute), inherit: true);
					int securityValue2 = GetSecurityLevel(attributes2);
					if (securityValue2 < (int)securityLevel || !AppearsOnWebPage(attributes2) || !CheckForMatches(regEx, workRequests2))
					{
						continue;
					}
					XmlElement jobNode2 = AddJobNode(doc, jobsNode, securityValue2, summary2);
					PropertyInfo[] properties = type.GetProperties();
					foreach (PropertyInfo propery in properties)
					{
						JobFactoryParameterAttribute[] paramSummaries = (JobFactoryParameterAttribute[])propery.GetCustomAttributes(typeof(JobFactoryParameterAttribute), inherit: true);
						JobFactoryParameterAttribute paramSummary2 = ((paramSummaries.Length > 0) ? paramSummaries[0] : null);
						if (paramSummary2 != null)
						{
							XmlElement paramNode2 = doc.CreateElement("param");
							paramNode2.InnerText = paramSummary2.Summary;
							paramNode2.SetAttribute("name", propery.Name);
							paramNode2.SetAttribute("type", propery.PropertyType.Name);
							jobNode2.PrependChild(paramNode2);
						}
					}
					AddWorkRequests(doc, jobNode2, regEx, workRequests2);
				}
			}
			return doc;
		}

		private static int GetSecurityLevel(object[] objs)
		{
			JobFactorySecurityAttribute[] securities = (JobFactorySecurityAttribute[])objs;
			return (int)(((securities.Length > 0) ? securities[0] : null)?.Security ?? JobSecurityLevel.Admin);
		}

		private static bool AppearsOnWebPage(object[] objs)
		{
			JobFactorySecurityAttribute[] securities = (JobFactorySecurityAttribute[])objs;
			return ((securities.Length > 0) ? securities[0] : null)?.AppearsOnWebPage ?? true;
		}

		private static bool CheckForMatches(Regex regEx, JobFactoryAttribute[] workRequests)
		{
			bool anyMatches = false;
			foreach (JobFactoryAttribute workRequest in workRequests)
			{
				if (regEx == null || regEx.IsMatch(workRequest.JobName))
				{
					anyMatches = true;
					break;
				}
			}
			return anyMatches;
		}

		private static XmlElement AddJobNode(XmlDocument doc, XmlElement jobsNode, int securityValue, JobFactorySummaryAttribute summary)
		{
			XmlElement jobNode = doc.CreateElement("job");
			jobNode.SetAttribute("security", securityValue.ToString());
			if (summary != null)
			{
				jobNode.SetAttribute("name", summary.DisplayName);
				jobNode.SetAttribute("summary", summary.Summary);
				if (summary.JobCategory != JobCategory.Undefined)
				{
					jobNode.SetAttribute("category", summary.JobCategory.ToString());
				}
			}
			jobsNode.AppendChild(jobNode);
			return jobNode;
		}

		private static void AddWorkRequests(XmlDocument doc, XmlElement jobNode, Regex regEx, JobFactoryAttribute[] workRequests)
		{
			foreach (JobFactoryAttribute workRequest in workRequests)
			{
				if (regEx == null || regEx.IsMatch(workRequest.JobName))
				{
					XmlElement workRequestNode = doc.CreateElement("workRequest");
					workRequestNode.SetAttribute("name", workRequest.JobName);
					workRequestNode.SetAttribute("queue", workRequest.JobQueue.ToString());
					jobNode.AppendChild(workRequestNode);
				}
			}
		}

		private static void ConfigureAlternateEntryMethod(XmlDocument doc, XmlElement paramNode, string inputMethod)
		{
			try
			{
				string[] fields = inputMethod.Split(':');
				if (fields[0].ToUpper() == "SELECTFILE" && fields.Length > 1)
				{
					paramNode.SetAttribute("inputMethod", "select");
					string[] currentDirectories = fields[1].Split(';');
					string[] specs = ((fields.Length > 2) ? fields[2].Split(';') : null);
					string runtimeDirectory = ".\\";
					if (fields.Length > 3 && !string.IsNullOrWhiteSpace(fields[3]))
					{
						string f3 = fields[3].Trim();
						if (!f3.EndsWith("\\"))
						{
							f3 += "\\";
						}
						runtimeDirectory = (f3.StartsWith(".\\") ? f3 : (".\\" + f3));
					}
					List<string> filenames = new List<string>();
					string[] array = currentDirectories;
					foreach (string cd in array)
					{
						if (string.IsNullOrWhiteSpace(cd))
						{
							continue;
						}
						string currentDirectory = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, cd.Trim());
						if (!Directory.Exists(currentDirectory))
						{
							continue;
						}
						if (specs == null)
						{
							filenames.AddRange(Directory.GetFiles(currentDirectory));
							continue;
						}
						string[] array2 = specs;
						foreach (string spec in array2)
						{
							if (!string.IsNullOrWhiteSpace(spec))
							{
								filenames.AddRange(Directory.GetFiles(currentDirectory, spec.Trim()));
							}
						}
					}
					StringBuilder b = new StringBuilder();
					foreach (string filename in filenames)
					{
						string fn = Path.GetFileName(filename);
						string pretty = Path.GetFileNameWithoutExtension(fn);
						string ext = Path.GetExtension(fn).ToUpper();
						if (ext == ".BAT" || ext == ".PS1")
						{
							using StreamReader s = File.OpenText(filename);
							string firstLine = s.ReadLine();
							if (firstLine.StartsWith("REM", StringComparison.CurrentCultureIgnoreCase))
							{
								string remark = firstLine.Substring(4).Trim();
								if (remark.Length > 0)
								{
									pretty = remark;
								}
							}
						}
						if (b.Length > 0)
						{
							b.Append(";");
						}
						b.Append(pretty).Append("=").Append(runtimeDirectory + fn);
					}
					fields = new string[2]
					{
						"select",
						b.ToString()
					};
				}
				if (fields[0].ToUpper() == "SELECT" && fields.Length > 1)
				{
					paramNode.SetAttribute("inputMethod", "select");
					string[] options = fields[1].Split(';');
					string[] array3 = options;
					foreach (string option in array3)
					{
						if (!string.IsNullOrWhiteSpace(option))
						{
							int eq = option.IndexOf('=');
							XmlElement optionNode = doc.CreateElement("option");
							if (eq < 0)
							{
								optionNode.SetAttribute("text", option);
								optionNode.SetAttribute("value", option);
							}
							else
							{
								optionNode.SetAttribute("text", option.Substring(0, eq));
								optionNode.SetAttribute("value", option.Substring(eq + 1));
							}
							paramNode.AppendChild(optionNode);
						}
					}
				}
				else
				{
					paramNode.SetAttribute("inputMethod", inputMethod);
				}
			}
			catch (Exception)
			{
				paramNode.SetAttribute("inputMethod", inputMethod);
			}
		}
	}
}
