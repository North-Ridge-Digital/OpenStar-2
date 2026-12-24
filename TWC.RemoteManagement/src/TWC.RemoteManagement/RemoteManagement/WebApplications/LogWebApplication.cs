using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.SE.Util.Web;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RemoteManagement.WebApplications
{
	internal class LogWebApplication : IApplication
	{
		private List<string> processes;

		private List<FileInfo> filesToShow;

		private List<XmlNode> returnedNodes;

		private DateTime fromDt;

		private DateTime toDt;

		private string matchingBracesRegex = "^\\<.+\\>.*\\<\\/[a-zA-Z]+\\>\\s*";

		public bool CanHandleRequest(Request request)
		{
			if (request.Path == "logs" || request.Path == "logs/show")
			{
				return true;
			}
			return false;
		}

		public Response HandleRequest(Request request)
		{
			if (!CanHandleRequest(request))
			{
				return null;
			}
			string path;
			if ((path = request.Path) != null && path == "logs/show")
			{
				string processFilter = request.Parameters["ProcessFilter"];
				string FromDateTime = request.Parameters["FromDateTime"];
				string ToDateTime = request.Parameters["ToDateTime"];
				fromDt = DateTime.Parse(FromDateTime);
				if (ToDateTime.Equals("Most Current"))
				{
					toDt = DateTime.Now;
				}
				else
				{
					toDt = DateTime.Parse(ToDateTime);
				}
				filesToShow = new List<FileInfo>();
				if (!string.IsNullOrEmpty(processFilter))
				{
					processes = new List<string>(processFilter.Split(','));
				}
				else
				{
					processes = new List<string>();
				}
				if (processes.Contains("Viz") && !processes.Contains("TWC.RenderController"))
				{
					processes.Remove("Viz");
					processes.Add("TWC.RenderController");
				}
				else if (processes.Contains("Viz"))
				{
					processes.Remove("Viz");
				}
				DirectoryInfo di = new DirectoryInfo(Config.LogRoot);
				FileInfo[] files = di.GetFiles();
				foreach (FileInfo fi in files)
				{
					if (FilterProcess(fi) && fi.LastWriteTime >= fromDt && fi.LastWriteTime <= toDt + TimeSpan.FromMinutes(59.0) && !filesToShow.Contains(fi))
					{
						filesToShow.Add(fi);
					}
				}
				MergeFiles(filesToShow);
				if (returnedNodes != null)
				{
					StringBuilder sb = new StringBuilder();
					sb.Append("<log>");
					foreach (XmlNode node in returnedNodes)
					{
						sb.Append(node.OuterXml);
					}
					sb.Append("</log>");
					return Response.returnString(sb.ToString().Replace('\0', ' '), MediaType.Xml);
				}
				return Response.Error;
			}
			return Response.Error;
		}

		private void MergeFiles(IEnumerable<FileInfo> filesToShow)
		{
			Regex matchingBraces = new Regex(matchingBracesRegex);
			XmlDocument xDoc = new XmlDocument();
			xDoc.LoadXml("<root />");
			string line = "";
			string currLine = "";
			returnedNodes = new List<XmlNode>();
			foreach (FileInfo fi in filesToShow)
			{
				using StreamReader reader = new StreamReader(File.Open(fi.FullName, FileMode.Open, FileAccess.Read, FileShare.ReadWrite));
				line = "";
				currLine = "";
				while ((line = reader.ReadLine()) != null)
				{
					line = line.Trim();
					string[] lines;
					if (line.Contains("\0"))
					{
						string text = line;
						char[] separator = new char[1];
						lines = text.Split(separator);
					}
					else
					{
						lines = new string[1] { line };
					}
					string[] array = lines;
					foreach (string l in array)
					{
						if (string.IsNullOrEmpty(l))
						{
							continue;
						}
						string _line = l;
						if (l.EndsWith("\0") && l.Length > 1)
						{
							_line = l.Substring(0, l.Length - 1);
						}
						if (matchingBraces.IsMatch(_line))
						{
							AppendFragment(xDoc, _line);
							continue;
						}
						currLine += _line;
						if (currLine.EndsWith(">"))
						{
							AppendFragment(xDoc, currLine);
							currLine = "";
						}
					}
				}
				XmlNodeList nodes = xDoc.DocumentElement.ChildNodes;
				foreach (XmlNode x in nodes)
				{
					try
					{
						DateTime dateTime = DateTime.Parse(x.Attributes["dateTime"].Value);
						if (dateTime > fromDt && dateTime < toDt)
						{
							returnedNodes.Add(x);
						}
					}
					catch (Exception ex)
					{
						Log.Error(ex.ToString());
					}
				}
			}
			returnedNodes.Sort(new DateComparer());
		}

		private void AppendFragment(XmlDocument xDoc, string line)
		{
			XmlDocumentFragment validxml = MakeValidXml(xDoc, line);
			if (validxml != null)
			{
				xDoc.DocumentElement.AppendChild(validxml);
			}
		}

		private XmlDocumentFragment MakeValidXml(XmlDocument xd, string line)
		{
			try
			{
				string header = line.Substring(0, line.IndexOf(">") + 1);
				string footer = line.Substring(line.LastIndexOf("<"));
				string body = line.Substring(header.Length, line.Length - header.Length - footer.Length);
				body = body.Replace("\0", "[null]");
				body = "<![CDATA[" + body + "]]>";
				line = header + body + footer;
				XmlDocumentFragment docFrag = xd.CreateDocumentFragment();
				docFrag.InnerXml = line;
				return docFrag;
			}
			catch (Exception ex)
			{
				Log.Error(ex.Message);
			}
			return null;
		}

		private bool FilterProcess(FileInfo fi)
		{
			foreach (string filter in processes)
			{
				if (fi.Name.StartsWith(filter))
				{
					return true;
				}
			}
			return false;
		}
	}

	internal class DateComparer : IComparer<XmlNode>
	{
		public int Compare(XmlNode x, XmlNode y)
		{
			string logDateFormat = "M/dd/yyyy h:mm:ss.fff tt";
			string xStr = x.Attributes["dateTime"].InnerText;
			string yStr = y.Attributes["dateTime"].InnerText;
			DateTime xDate = Toolbox.StringToDateTime(xStr, logDateFormat, isUTC: false);
			DateTime yDate = Toolbox.StringToDateTime(yStr, logDateFormat, isUTC: false);
			if (xDate < yDate)
			{
				return -1;
			}
			if (xDate == yDate)
			{
				return 0;
			}
			return 1;
		}
	}
}
