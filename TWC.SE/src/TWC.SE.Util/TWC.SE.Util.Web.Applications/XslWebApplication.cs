using System.IO;
using System.Xml;
using TWC.Util;

namespace TWC.SE.Util.Web.Applications;

public class XslWebApplication : IApplication
{
	private IApplication next;

	private string xsltPath;

	private readonly MediaType type;

	public XslWebApplication(IApplication next, string xsltPath, MediaType type)
	{
		this.next = next;
		this.xsltPath = xsltPath;
		this.type = type;
	}

	public Response HandleRequest(Request request)
	{
		if (request.AbsolutePath.Contains("..\\") || request.AbsolutePath.Contains("../"))
		{
			return null;
		}
		Response response = next.HandleRequest(request);
		if (response == null)
		{
			return null;
		}
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.Load(response.Data);
		using FileStream fileStream = new FileStream(xsltPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite);
		MemoryStream memoryStream = new MemoryStream((int)fileStream.Length);
		Toolbox.CopyStream(fileStream, memoryStream);
		memoryStream.Seek(0L, SeekOrigin.Begin);
		return Response.returnTransformedXml(memoryStream, xmlDocument, type);
	}
}
