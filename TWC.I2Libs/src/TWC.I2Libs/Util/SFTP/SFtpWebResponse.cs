using System.IO;
using System.Net;
using System;

namespace TWC.I2.Util.SFTP
{
	public class SFtpWebResponse : WebResponse
	{

		internal SFtpWebResponse(Uri uri, string method, FtpStatusCode statusCode, string statusDescription)
			: this(uri, method, statusCode, statusDescription, null)
		{
		}

		internal SFtpWebResponse(Uri uri, string method, FtpStatusCode statusCode, string statusDescription, Stream stream)
			: this(uri, method, statusCode, statusDescription, stream, DateTime.MinValue)
		{
		}

		internal SFtpWebResponse(Uri uri, string method, FtpStatusCode statusCode, string statusDescription, Stream stream, DateTime lastModified)
		{
			this.uri = uri;
			this.method = method;
			this.statusCode = statusCode;
			this.statusDescription = statusDescription;
			this.lastModified = lastModified;
			if (stream != null)
			{
				contentLength = stream.Length;
			}
			else
			{
				contentLength = -1L;
			}
		}
		private Uri uri;

		private string method;

		private FtpStatusCode statusCode;

		private string statusDescription;

		private DateTime lastModified;

		private Stream stream;

		private long contentLength;

		public override long ContentLength => contentLength;

		public override WebHeaderCollection Headers => new WebHeaderCollection();

		public override Uri ResponseUri => uri;

		public DateTime LastModified => lastModified;

		public FtpStatusCode StatusCode => statusCode;

		public string StatusDescription => statusDescription;

		public override void Close()
		{
			if (stream != null)
			{
				stream.Close();
			}
			stream = null;
		}

		public override Stream GetResponseStream()
		{
			return stream;
		}
	}
}
