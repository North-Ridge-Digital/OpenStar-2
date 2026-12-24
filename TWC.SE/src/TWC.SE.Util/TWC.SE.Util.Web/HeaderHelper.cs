namespace TWC.SE.Util.Web;

public class HeaderHelper
{
	public static string MediaTypeString(MediaType type)
	{
		return type switch
		{
			MediaType.Html => "text/html", 
			MediaType.Text => "text/plain", 
			MediaType.Xml => "text/xml", 
			MediaType.CSS => "text/css", 
			MediaType.Jpeg => "image/jpeg", 
			MediaType.Png => "image/png", 
			_ => "application/octet-stream", 
		};
	}
}
