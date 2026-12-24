using System.IO;

namespace TWC.SE.Util.Web.Applications;

public class FileWebApplication : IApplication
{
	private readonly string webRoot;

	public FileWebApplication(string webRoot)
	{
		this.webRoot = webRoot;
	}

	public Response HandleRequest(Request request)
	{
		if (request.AbsolutePath.Contains("..\\") || request.AbsolutePath.Contains("../"))
		{
			return null;
		}
		string text = Path.Combine(webRoot, request.AbsolutePath.Substring(1));
		if (Directory.Exists(text))
		{
			text = Path.Combine(text, "index.html");
			return Response.returnFile(text);
		}
		return Response.returnFile(text);
	}
}
