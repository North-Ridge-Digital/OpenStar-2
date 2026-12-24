using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Xml;
using System.Xml.XPath;
using System.Xml.Xsl;
using TWC.Util;

namespace TWC.SE.Util.Web;

public class Response
{
	private readonly ResponseCode result;

	private readonly MediaType type;

	private readonly Stream data;

	private static Response error = new Response(ResponseCode.Error, MediaType.Text, null);

	private static Response notFound = new Response(ResponseCode.NotFound, MediaType.Text, null);

	private static Response success = new Response(ResponseCode.Success, MediaType.Text, null);

	public static Response Error => error;

	public static Response NotFound => notFound;

	public static Response Success => success;

	public ResponseCode Result => result;

	public MediaType Type => type;

	public Stream Data => data;

	public Response(ResponseCode result, MediaType type, Stream data)
	{
		this.result = result;
		this.type = type;
		this.data = data;
	}

	public static Response returnTransformedXml(Stream xsltStream, IXPathNavigable xmlInput, MediaType type)
	{
		XslCompiledTransform xslCompiledTransform = new XslCompiledTransform();
		xslCompiledTransform.Load(new XmlTextReader(xsltStream), new XsltSettings(enableDocumentFunction: false, enableScript: true), new XmlUrlResolver());
		MemoryStream memoryStream = new MemoryStream();
		XmlTextWriter xmlTextWriter = new XmlTextWriter(memoryStream, Encoding.UTF8);
		xslCompiledTransform.Transform(xmlInput, xmlTextWriter);
		xmlTextWriter.Flush();
		memoryStream.Seek(0L, SeekOrigin.Begin);
		return new Response(ResponseCode.Success, type, memoryStream);
	}

	public static Response returnString(string value)
	{
		return returnString(value, MediaType.Text);
	}

	public static Response returnString(string value, MediaType type)
	{
		MemoryStream memoryStream = new MemoryStream();
		TextWriter textWriter = new StreamWriter(memoryStream, Encoding.UTF8);
		textWriter.Write(value);
		textWriter.Flush();
		memoryStream.Seek(0L, SeekOrigin.Begin);
		return new Response(ResponseCode.Success, type, memoryStream);
	}

	public static Response returnFile(string path, MediaType type)
	{
		if (!File.Exists(path))
		{
			return null;
		}
		using FileStream fileStream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite);
		MemoryStream memoryStream = new MemoryStream((int)fileStream.Length);
		Toolbox.CopyStream(fileStream, memoryStream);
		memoryStream.Seek(0L, SeekOrigin.Begin);
		return new Response(ResponseCode.Success, type, memoryStream);
	}

	public static Response returnFile(string path)
	{
		return returnFile(path, DetermineType(path));
	}

	private static MediaType DetermineType(string path)
	{
		switch (Path.GetExtension(path))
		{
		case ".htm":
		case ".html":
			return MediaType.Html;
		case ".txt":
			return MediaType.Text;
		case ".jpg":
		case ".jpeg":
			return MediaType.Jpeg;
		case ".png":
			return MediaType.Png;
		case ".xml":
			return MediaType.Xml;
		case ".css":
			return MediaType.CSS;
		default:
		{
			if (File.Exists(path) && FindMimeFromData(0u, path, null, 0u, null, 0u, out var ppwzMimeOut, 0u) == 0)
			{
				IntPtr ptr = new IntPtr(ppwzMimeOut);
				string text = Marshal.PtrToStringUni(ptr);
				Marshal.FreeCoTaskMem(ptr);
				return MediaTypeEnum(text);
			}
			return MediaType.Unknown;
		}
		}
	}

	[DllImport("urlmon.dll", CharSet = CharSet.Auto)]
	private static extern uint FindMimeFromData(uint pBC, [MarshalAs(UnmanagedType.LPStr)] string pwzUrl, [MarshalAs(UnmanagedType.LPArray)] byte[] pBuffer, uint cbSize, [MarshalAs(UnmanagedType.LPStr)] string pwzMimeProposed, uint dwMimeFlags, out uint ppwzMimeOut, uint dwReserved);

	private static MediaType MediaTypeEnum(string type)
	{
		switch (type)
		{
		case "text/html":
			return MediaType.Html;
		case "text/plain":
			return MediaType.Text;
		case "text/xml":
			return MediaType.Xml;
		case "text/css":
			return MediaType.CSS;
		case "image/pjpeg":
		case "image/jpeg":
			return MediaType.Jpeg;
		case "image/x-png":
		case "image/png":
			return MediaType.Png;
		default:
			return MediaType.Unknown;
		}
	}
}
