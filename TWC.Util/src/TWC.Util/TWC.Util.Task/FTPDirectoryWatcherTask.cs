using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Timers;
using TWC.Util.Logging;
using TWC.Util.Timers;

namespace TWC.Util.Task;

public sealed class FTPDirectoryWatcherTask : DirectoryWatcherTask
{
	private NetworkCredential myCred;

	private string url;

	private string destDir;

	private AbstractTimer timer;

	private string prevFileInfo;

	public FTPDirectoryWatcherTask(string user, string passwd, string url, string destDir, AbstractTimer timer)
		: base(url, "")
	{
		SetDetails($"FTPDirectoryWatcherTask({user}, {passwd}, {url}, {destDir}, {timer})");
		myCred = new NetworkCredential(user, passwd);
		this.url = url;
		this.destDir = Toolbox.GetFilePath(destDir);
		this.timer = timer;
		prevFileInfo = "";
		ElapsedEventHandler value = delegate
		{
			Run();
		};
		timer.Elapsed += value;
	}

	public override void Start()
	{
		base.Start();
		timer.Start();
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		timer.Stop();
		SignalStop();
	}

	private void Run()
	{
		try
		{
			Run_();
		}
		catch (Exception ex)
		{
			Log.Error($"Unhandled Exception: {ex}");
			SignalException(ex);
		}
	}

	private void Run_()
	{
		Stream stream = null;
		FileStream fileStream = null;
		List<string> list = new List<string>();
		List<string> list2 = new List<string>();
		List<string> deletedFiles = new List<string>();
		string remoteFileInfo = GetRemoteFileInfo();
		if ((remoteFileInfo.Length > 0) & (remoteFileInfo != prevFileInfo))
		{
			FtpWebRequest ftpWebRequest = (FtpWebRequest)WebRequest.Create(url);
			ftpWebRequest.Credentials = myCred;
			ftpWebRequest.Method = "RETR";
			FtpWebResponse ftpWebResponse = (FtpWebResponse)ftpWebRequest.GetResponse();
			stream = ftpWebResponse.GetResponseStream();
			string fileName = System.IO.Path.GetFileName(ftpWebRequest.RequestUri.AbsolutePath);
			if (fileName.Length > 0)
			{
				string item = destDir + "\\" + fileName;
				try
				{
					fileStream = File.Create(item);
					byte[] array = new byte[4096];
					while (true)
					{
						int num = stream.Read(array, 0, array.Length);
						if (num != 0)
						{
							fileStream.Write(array, 0, num);
							continue;
						}
						break;
					}
				}
				finally
				{
					stream?.Close();
					if (fileStream != null)
					{
						fileStream.Close();
						if (prevFileInfo.Length == 0)
						{
							list.Add(item);
						}
						else
						{
							list2.Add(item);
						}
					}
				}
			}
		}
		prevFileInfo = remoteFileInfo;
		OnFilesChanged(list, list2, deletedFiles);
	}

	private string GetRemoteFileInfo()
	{
		string result = "";
		FtpWebRequest ftpWebRequest = (FtpWebRequest)WebRequest.Create(url);
		ftpWebRequest.Method = "LIST";
		ftpWebRequest.Credentials = myCred;
		FtpWebResponse ftpWebResponse;
		try
		{
			ftpWebResponse = (FtpWebResponse)ftpWebRequest.GetResponse();
		}
		catch (Exception ex)
		{
			Log.Error("Error trying to access FTP Url {0}: {1}", url, ex.Message);
			return result;
		}
		StreamReader streamReader = new StreamReader(ftpWebResponse.GetResponseStream());
		result = streamReader.ReadToEnd();
		streamReader?.Close();
		return result;
	}
}
