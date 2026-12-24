using System.Net;
using System;
using prov;

namespace TWC.I2.Util
{
	internal class Ftp
	{
		internal static bool DownloadFile(string src, string dest, bool required)
		{
			Logger.Info("Starting download of {0} to {1}", src, dest);
			WebClient client = new WebClient();
			try
			{
				client.DownloadFile(Uri.EscapeUriString(src), dest);
				Logger.Debug("Download of {0} to {1} completed", src, dest);
				return true;
			}
			catch (WebException ex)
			{
				if (ex.Response != null && ex.Response is FtpWebResponse)
				{
					FtpWebResponse ftpResponse = (FtpWebResponse)ex.Response;
					if (!required && ftpResponse.StatusCode == FtpStatusCode.ActionNotTakenFileUnavailable)
					{
						Logger.Debug("Download of {0} to {1} failed; file is not available.", src, dest);
						return false;
					}
				}
				throw ex;
			}
		}
	}
}
