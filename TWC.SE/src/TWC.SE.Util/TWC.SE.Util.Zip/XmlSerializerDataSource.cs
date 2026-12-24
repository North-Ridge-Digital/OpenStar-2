using System.IO;
using System.Xml;
using System.Xml.Serialization;
using ICSharpCode.SharpZipLib.Zip;

namespace TWC.SE.Util.Zip;

public class XmlSerializerDataSource<T> : IStaticDataSource
{
	private T instance;

	public XmlSerializerDataSource(T instance)
	{
		this.instance = instance;
	}

	public Stream GetSource()
	{
		MemoryStream memoryStream = new MemoryStream();
		using (XmlWriter xmlWriter = XmlWriter.Create(memoryStream))
		{
			XmlSerializer xmlSerializer = new XmlSerializer(typeof(T));
			xmlSerializer.Serialize(xmlWriter, instance);
		}
		memoryStream.Seek(0L, SeekOrigin.Begin);
		return memoryStream;
	}
}
