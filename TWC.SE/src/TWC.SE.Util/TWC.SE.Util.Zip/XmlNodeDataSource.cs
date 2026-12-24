using System.IO;
using System.Xml;
using ICSharpCode.SharpZipLib.Zip;

namespace TWC.SE.Util.Zip;

public class XmlNodeDataSource : IStaticDataSource
{
	private XmlNode node;

	public XmlNodeDataSource(XmlNode node)
	{
		this.node = node;
	}

	public Stream GetSource()
	{
		MemoryStream memoryStream = new MemoryStream();
		using (XmlWriter w = XmlWriter.Create(memoryStream))
		{
			node.WriteTo(w);
		}
		memoryStream.Seek(0L, SeekOrigin.Begin);
		return memoryStream;
	}
}
