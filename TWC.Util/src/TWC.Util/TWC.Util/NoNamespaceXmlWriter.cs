using System.IO;
using System.Text;
using System.Xml;

namespace TWC.Util;

public class NoNamespaceXmlWriter : XmlTextWriter
{
	private bool skip;

	public NoNamespaceXmlWriter(TextWriter w)
		: base(w)
	{
	}

	public NoNamespaceXmlWriter(Stream w, Encoding encoding)
		: base(w, encoding)
	{
	}

	public NoNamespaceXmlWriter(string filename, Encoding encoding)
		: base(filename, encoding)
	{
	}

	public override void WriteDocType(string name, string pubid, string sysid, string subset)
	{
	}

	public override void WriteStartDocument()
	{
	}

	public override void WriteStartAttribute(string prefix, string localName, string ns)
	{
		if (prefix == "xmlns")
		{
			skip = true;
		}
		else
		{
			base.WriteStartAttribute(prefix, localName, ns);
		}
	}

	public override void WriteString(string text)
	{
		if (!skip)
		{
			base.WriteString(text);
		}
	}

	public override void WriteEndAttribute()
	{
		if (skip)
		{
			skip = false;
		}
		else
		{
			base.WriteEndAttribute();
		}
	}
}
