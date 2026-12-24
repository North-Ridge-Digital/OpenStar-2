using System;
using System.Collections.Generic;
using System.IO;
using System.Xml;

namespace TWC.SE.Util.Web.Applications;

public class DirectoryListWebApplication : IApplication
{
	private class FileInfoComparer : IComparer<FileInfo>
	{
		public virtual int Compare(FileInfo x, FileInfo y)
		{
			return DateTime.Compare(y.LastWriteTime, x.LastWriteTime);
		}
	}

	private string url;

	private DirectoryInfo directory;

	private string pattern;

	public DirectoryListWebApplication(string url, string dir, string pattern)
	{
		if (Directory.Exists(dir))
		{
			directory = new DirectoryInfo(dir);
		}
		else
		{
			directory = null;
		}
		this.url = url;
		this.pattern = pattern;
	}

	public Response HandleRequest(Request request)
	{
		if (request.AbsolutePath.Contains("..\\") || request.AbsolutePath.Contains("../"))
		{
			return null;
		}
		if (request.Path != url)
		{
			return null;
		}
		if (directory == null)
		{
			return null;
		}
		List<FileInfo> list = new List<FileInfo>(directory.GetFiles(pattern));
		list.Sort(new FileInfoComparer());
		XmlDocument xmlDocument = new XmlDocument();
		XmlElement xmlElement = xmlDocument.CreateElement("Files");
		xmlDocument.AppendChild(xmlElement);
		foreach (FileInfo item in list)
		{
			XmlElement xmlElement2 = xmlDocument.CreateElement("File");
			xmlElement2.SetAttribute("fileName", item.Name);
			xmlElement.AppendChild(xmlElement2);
		}
		return Response.returnString(xmlDocument.InnerXml, MediaType.Xml);
	}
}
