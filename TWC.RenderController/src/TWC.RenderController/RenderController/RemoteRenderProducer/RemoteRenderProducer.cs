using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Net;
using System.Threading;
using System.Xml;
using System;
using ICSharpCode.SharpZipLib.Zip;
using TWC.SE.Util.Zip;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.RemoteRenderProducer
{
	internal class RemoteRenderProducer
	{
		private class ThreadStart
		{
			public XmlDocument doc;

			public DateTime queueTime;

			public bool doCleanup;

			public ThreadStart(XmlDocument doc, DateTime queueTime, bool doCleanup)
			{
				this.doc = doc;
				this.queueTime = queueTime;
				this.doCleanup = doCleanup;
			}
		}

		private readonly string remoteAddr;

		private readonly string remoteUser;

		private readonly string remotePass;

		private DateTime lastCleanup;

		private static readonly string DATETIME_FORMAT = "yyyy-MM-dd HH-mm-ss ffff";

		public RemoteRenderProducer(XmlNode configNode)
		{
			remoteAddr = configNode.SelectSingleNode("RemoteAddr").InnerText;
			remoteUser = configNode.SelectSingleNode("RemoteUser").InnerText;
			remotePass = configNode.SelectSingleNode("RemotePass").InnerText;
			lastCleanup = DateTime.UtcNow;
		}

		public void ProcessDoc(object threadStart)
		{
			try
			{
				ThreadStart data = (ThreadStart)threadStart;
				string remoteFile = $"{data.queueTime.ToString(DATETIME_FORMAT)}.zip";
				MemoryStream zipFileStream = new MemoryStream();
				using (ZipOutputStream zipFile = new ZipOutputStream(zipFileStream))
				{
					FtpWebRequest request = (FtpWebRequest)WebRequest.Create(remoteAddr + "/" + remoteFile);
					request.Method = "STOR";
					request.Credentials = new NetworkCredential(remoteUser, remotePass);
					ZipEntry e = new ZipEntry("playlist.xml");
					zipFile.PutNextEntry(e);
					Toolbox.CopyStream(new XmlNodeDataSource(data.doc.DocumentElement).GetSource(), zipFile);
					List<string> files = new List<string>();
					foreach (XmlNode node in data.doc.SelectNodes("//text()|//@*"))
					{
						if (node.NodeType == XmlNodeType.Comment)
						{
							continue;
						}
						string fileName = node.InnerText;
						if (fileName.ToLower().StartsWith("c:\\") && !files.Contains(fileName))
						{
							files.Add(fileName);
							e = new ZipEntry(fileName.Substring(3));
							FileInfo f = new FileInfo(fileName);
							if (f.Exists)
							{
								e.Size = f.Length;
								zipFile.PutNextEntry(e);
								Toolbox.CopyStream(File.OpenRead(fileName), zipFile);
							}
							else
							{
								e.Size = 0L;
								zipFile.PutNextEntry(e);
							}
						}
					}
					zipFile.Finish();
					zipFileStream.Seek(0L, SeekOrigin.Begin);
					request.ContentLength = zipFileStream.Length;
					using (Stream requestStream = request.GetRequestStream())
					{
						Toolbox.CopyStream(zipFileStream, requestStream);
						requestStream.Close();
					}
					using FtpWebResponse response = (FtpWebResponse)request.GetResponse();
					Log.Debug("Upload of {0} complete, status {1}", remoteFile, response.StatusDescription);
					response.Close();
				}
				if (data.doCleanup)
				{
					CleanUpFiles();
				}
			}
			catch (Exception ex)
			{
				Log.Error($"Error processing playlist: {ex.Message}", ex);
			}
		}

		public void ProcessDoc(XmlDocument doc, DateTime queueTime)
		{
			bool doCleanup = false;
			if ((DateTime.UtcNow - lastCleanup).TotalHours >= 1.0)
			{
				doCleanup = true;
				lastCleanup = DateTime.UtcNow;
			}
			Thread t = new Thread(ProcessDoc);
			t.Start(new ThreadStart(doc, queueTime, doCleanup));
		}

		private DateTime ConvertToDateTime(string remoteFile)
		{
			if (remoteFile.Length < 28)
			{
				return DateTime.MinValue;
			}
			return DateTime.ParseExact(remoteFile.Substring(0, 24), DATETIME_FORMAT, null, DateTimeStyles.AssumeUniversal).ToUniversalTime();
		}

		private void CleanUpFiles()
		{
			try
			{
				FtpWebRequest request = (FtpWebRequest)WebRequest.Create(remoteAddr + "/");
				request.Method = "NLST";
				request.Credentials = new NetworkCredential(remoteUser, remotePass);
				request.KeepAlive = false;
				using FtpWebResponse response = (FtpWebResponse)request.GetResponse();
				using (Stream responseStream = response.GetResponseStream())
				{
					StreamReader reader = new StreamReader(responseStream);
					while (!reader.EndOfStream)
					{
						string remoteFile = reader.ReadLine();
						DateTime remoteTime = ConvertToDateTime(remoteFile);
						if ((DateTime.UtcNow - remoteTime).TotalDays > 2.0)
						{
							DeleteRemoteFile(remoteFile);
						}
					}
					Log.Info("ListDirectory Complete, status {0}", response.StatusDescription);
				}
				response.Close();
			}
			catch (Exception ex)
			{
				Log.Error($"ListDirectory failed: {ex.Message}", ex);
			}
		}

		private void DeleteRemoteFile(string file)
		{
			try
			{
				FtpWebRequest request = (FtpWebRequest)WebRequest.Create(remoteAddr + "/" + file);
				request.Method = "DELE";
				request.Credentials = new NetworkCredential(remoteUser, remotePass);
				request.KeepAlive = false;
				using FtpWebResponse response = (FtpWebResponse)request.GetResponse();
				Log.Debug("DeleteFile complete, status {0}", response.StatusDescription);
				response.Close();
			}
			catch (Exception ex)
			{
				Log.Error($"DeleteFile failed: {ex.Message}", ex);
			}
		}
	}
}
