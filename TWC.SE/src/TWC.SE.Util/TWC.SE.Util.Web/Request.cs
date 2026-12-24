using System.Collections.Specialized;

namespace TWC.SE.Util.Web;

public class Request
{
	public int Port;

	public string AbsolutePath;

	public NameValueCollection Parameters = new NameValueCollection();

	public NameValueCollection Headers = new NameValueCollection();

	public string Path => AbsolutePath.Trim('/');
}
