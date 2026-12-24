using System;
using System.Collections.Specialized;
using System.IO;
using System.Web;
using System.Xml;
using System.Xml.Xsl;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

namespace TWC.SE.Build;

public class Xslt : Task
{
	private string xsltFile;

	private string sourceXmlFile;

	private string targetXmlFile;

	private string xsltVariables = string.Empty;

	[Required]
	public string XsltFile
	{
		get
		{
			return xsltFile;
		}
		set
		{
			xsltFile = value;
		}
	}

	[Required]
	public string SourceXmlFile
	{
		get
		{
			return sourceXmlFile;
		}
		set
		{
			sourceXmlFile = value;
		}
	}

	[Required]
	public string TargetXmlFile
	{
		get
		{
			return targetXmlFile;
		}
		set
		{
			targetXmlFile = value;
		}
	}

	public string XsltVariables
	{
		get
		{
			return xsltVariables;
		}
		set
		{
			xsltVariables = value;
		}
	}

	protected NameValueCollection XsltVariablesCollection => HttpUtility.ParseQueryString(xsltVariables);

	public override bool Execute()
	{
		bool result = true;
		base.Log.LogMessage("Transforming from {0} to {1} using {2}({3})", SourceXmlFile, TargetXmlFile, XsltFile, XsltVariables);
		try
		{
			XslCompiledTransform xslTransform = GetXslTransform(XsltFile);
			using XmlReader input = GetXmlReader(SourceXmlFile);
			using XmlWriter results = GetXmlWriter(TargetXmlFile);
			XsltArgumentList xsltArgumentList = new XsltArgumentList();
			NameValueCollection xsltVariablesCollection = XsltVariablesCollection;
			foreach (string item in xsltVariablesCollection)
			{
				xsltArgumentList.AddParam(item, "", xsltVariablesCollection[item]);
			}
			xslTransform.Transform(input, xsltArgumentList, results);
		}
		catch (Exception exception)
		{
			base.Log.LogErrorFromException(exception);
			result = false;
		}
		return result;
	}

	private XslCompiledTransform GetXslTransform(string file)
	{
		XslCompiledTransform xslCompiledTransform = new XslCompiledTransform();
		xslCompiledTransform.Load(GetXmlReader(file));
		return xslCompiledTransform;
	}

	private XmlReader GetXmlReader(string file)
	{
		return new XmlTextReader(GetTextReader(file));
	}

	private XmlWriter GetXmlWriter(string file)
	{
		TextWriter w = new StreamWriter(file);
		return new XmlTextWriter(w);
	}

	private TextReader GetTextReader(string file)
	{
		return new StreamReader(file);
	}
}
