using System.Collections.Generic;
using System.IO;
using System.Xml;
using System.Xml.Xsl;

namespace TWC.SE.Util;

public class XmlDocumentCompilerLoader : CompilerLoaderBase<XmlDocument>
{
	private string xslFile;

	private ICollection<string> xsdFiles;

	private XslCompiledTransform xsl;

	private XsltArgumentList xsltParams = new XsltArgumentList();

	public XmlDocumentCompilerLoader(string xslFile)
		: this(xslFile, null, null, ignoreMe: true)
	{
	}

	public XmlDocumentCompilerLoader(string xslFile, string xsdFile)
		: this(xslFile, xsdFile, null)
	{
	}

	public XmlDocumentCompilerLoader(string xslFile, ICollection<string> xsdFiles)
		: this(xslFile, xsdFiles, null)
	{
	}

	public XmlDocumentCompilerLoader(string xslFile, IDictionary<string, object> xslParams)
		: this(xslFile, null, xslParams, ignoreMe: true)
	{
	}

	public XmlDocumentCompilerLoader(string xslFile, string xsdFile, IDictionary<string, object> xslParams)
		: this(xslFile, new string[1] { xsdFile }, xslParams, ignoreMe: true)
	{
	}

	public XmlDocumentCompilerLoader(string xslFile, ICollection<string> xsdFiles, IDictionary<string, object> xslParams)
		: this(xslFile, xsdFiles, xslParams, ignoreMe: true)
	{
	}

	private XmlDocumentCompilerLoader(string xslFile, ICollection<string> xsdFiles, IDictionary<string, object> xslParams, bool ignoreMe)
	{
		this.xslFile = xslFile;
		this.xsdFiles = xsdFiles;
		xsl = new XslCompiledTransform();
		xsl.Load(xslFile);
		if (xslParams == null)
		{
			return;
		}
		foreach (KeyValuePair<string, object> xslParam in xslParams)
		{
			xsltParams.AddParam(xslParam.Key, "", xslParam.Value);
		}
	}

	protected override void Compile(string srcFile, string outFile)
	{
		XmlDocument input = LoadXmlDocument(srcFile);
		using XmlTextWriter xmlTextWriter = new XmlTextWriter(new StreamWriter(outFile));
		xmlTextWriter.Formatting = Formatting.Indented;
		xsl.Transform(input, xsltParams, xmlTextWriter);
	}

	protected override XmlDocument Load(string fname)
	{
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.Load(fname);
		return xmlDocument;
	}

	private XmlDocument LoadXmlDocument(string fname)
	{
		XmlDocument xmlDocument = null;
		if (xsdFiles == null)
		{
			xmlDocument = new XmlDocument();
			xmlDocument.Load(fname);
		}
		else
		{
			xmlDocument = SETools.LoadXmlDocument(fname, xsdFiles);
		}
		return xmlDocument;
	}
}
