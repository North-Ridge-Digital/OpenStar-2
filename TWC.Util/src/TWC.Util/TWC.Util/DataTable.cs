using System.IO;
using System.Xml;
using System.Xml.Xsl;

namespace TWC.Util;

public abstract class DataTable : Disposable
{
	protected bool hasXsl;

	protected string fullPathname;

	protected string uriPath;

	protected Stream CreateDataStream()
	{
		Stream stream;
		if (hasXsl)
		{
			stream = new MemoryStream();
			XslCompiledTransform xslCompiledTransform = new XslCompiledTransform();
			XsltSettings xsltSettings = new XsltSettings();
			xsltSettings.EnableScript = true;
			xslCompiledTransform.Load(uriPath, xsltSettings, new XmlUrlResolver());
			XsltArgumentList arguments = new XsltArgumentList();
			xslCompiledTransform.Transform(fullPathname, arguments, stream);
		}
		else
		{
			stream = File.OpenRead(fullPathname);
		}
		return stream;
	}

	public abstract int Count();

	public abstract void ReLoad();
}
