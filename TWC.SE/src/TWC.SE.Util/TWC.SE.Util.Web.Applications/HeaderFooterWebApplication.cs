using System.IO;

namespace TWC.SE.Util.Web.Applications;

public class HeaderFooterWebApplication : IApplication
{
	private IApplication next;

	private string header = "";

	private string footer = "";

	private MediaType mediaType;

	private string url;

	public string Header
	{
		get
		{
			return header;
		}
		set
		{
			header = value;
		}
	}

	public string Footer
	{
		get
		{
			return footer;
		}
		set
		{
			footer = value;
		}
	}

	public HeaderFooterWebApplication(IApplication next, MediaType mediaType, string url)
	{
		this.next = next;
		this.mediaType = mediaType;
		this.url = url;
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
		Response response = next.HandleRequest(request);
		if (response == null)
		{
			return null;
		}
		StreamReader streamReader = new StreamReader(response.Data);
		string value = $"{header}{streamReader.ReadToEnd()}{footer}";
		streamReader.Dispose();
		return Response.returnString(value, mediaType);
	}
}
