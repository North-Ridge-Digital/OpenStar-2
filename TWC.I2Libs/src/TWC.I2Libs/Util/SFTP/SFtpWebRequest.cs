using System.Diagnostics;
using System.IO;
using System.Net;
using System.Text;
using System.Threading;
using System;
using TWC.Util;
using prov;

namespace TWC.I2.Util.SFTP
{
	public class SFtpWebRequest : WebRequest
	{
		private class SFtpRequestStream : FileStream
		{
			private SFtpWebRequest req;

			private bool closed;

			public SFtpRequestStream(SFtpWebRequest req, string file)
				: base(file, FileMode.Open)
			{
				this.req = req;
				closed = false;
			}

			public override void Close()
			{
				if (closed)
				{
					Logger.Debug("SFtpRequestStream.Close already CLOSED");
					return;
				}
				base.Close();
				try
				{
					Logger.Debug("SFtpRequestStream.Close calling SendFile for {0}", base.Name);
					req.SendFile(base.Name);
				}
				catch (WebException ex)
				{
					if (ex.Response != null && ex.Response is SFtpWebResponse)
					{
						SFtpWebResponse sftpResponse = (SFtpWebResponse)ex.Response;
						if (sftpResponse.StatusCode == FtpStatusCode.ConnectionClosed)
						{
							Logger.Error("SFtpRequestStream.Close Connection was closed.");
						}
						else if (sftpResponse.StatusCode == FtpStatusCode.ServiceTemporarilyNotAvailable)
						{
							Logger.Error("SFtpRequestStream.Close timeout ServiceTemporarilyNotAvailable.");
						}
						else if (sftpResponse.StatusCode == FtpStatusCode.Undefined)
						{
							Logger.Error("SFtpRequestStream.Close Undefined exception.");
						}
						else
						{
							Logger.Error("SFtpRequestStream.Close unknown error.");
						}
					}
				}
				finally
				{
					Logger.Debug("SFtpRequestStream.Close Deleting tmp file {0}", base.Name);
					File.Delete(base.Name);
					closed = true;
				}
			}
		}

		public SFtpWebRequest(string uri)
			: this(new Uri(uri))
		{
		}

		public SFtpWebRequest(Uri uri)
		{
			if (uri.Scheme != "sftp")
			{
				throw new Exception("Only sftp connections allowed");
			}
			if (uri.AbsolutePath.Length == 0)
			{
				throw new Exception("Uri path required");
			}
			this.uri = uri;
		}

		private Uri uri;

		private ICredentials credentials;

		private string method = "RETR";

		private FtpStatusCode statusCode;

		private string statusDescription = string.Empty;

		private int timeout = -1;

		private Process psftp;

		private StringBuilder output = new StringBuilder();

		private StringBuilder error = new StringBuilder();

		private AutoResetEvent data = new AutoResetEvent(initialState: false);

		private object locker = new object();

		public override ICredentials Credentials
		{
			get
			{
				return credentials;
			}
			set
			{
				credentials = value;
			}
		}

		public override int Timeout
		{
			get
			{
				return timeout;
			}
			set
			{
				timeout = value;
			}
		}

		public override string Method
		{
			get
			{
				return method;
			}
			set
			{
				if (value != "STOR")
				{
					throw new Exception("Only WebRequestMethods.Ftp.UploadFile supported");
				}
				method = value;
			}
		}

		public override Stream GetRequestStream()
		{
			if (method != "STOR" && method != "STOU" && method != "APPE")
			{
				throw new ProtocolViolationException();
			}
			string file = Toolbox.GetTempFileName(Config.VolatileRoot, "UploadFile", ".bin");
			return new SFtpRequestStream(this, file);
		}

		public override WebResponse GetResponse()
		{
			return new SFtpWebResponse(uri, method, statusCode, statusDescription);
		}

		private void SendFile(string fileName)
		{
			if (Credentials == null)
			{
				throw new Exception("Credentials required");
			}
			NetworkCredential cred = Credentials.GetCredential(uri, "SSH");
			string passwordFile = Path.Combine(Config.ManagedConfigRoot, cred.Password);
			ProcessStartInfo psi = new ProcessStartInfo();
			psi.Arguments = $" {uri.Host} -l \"{cred.UserName}\" -i \"{passwordFile}\" ";
			psi.FileName = Path.Combine(Config.RootPath, "psftp.exe");
			psi.CreateNoWindow = true;
			psi.ErrorDialog = false;
			psi.UseShellExecute = false;
			psi.RedirectStandardInput = true;
			psi.RedirectStandardOutput = true;
			psi.RedirectStandardError = true;
			psftp = Process.Start(psi);
			psftp.StandardInput.AutoFlush = true;
			psftp.EnableRaisingEvents = true;
			psftp.Exited += psftp_Exited;
			Thread read = new Thread(psftp_OutputData);
			Thread write = new Thread(psftp_ErrorData);
			read.Start();
			write.Start();
			try
			{
				Logger.Debug("Trying to connect for SendFile {0}", fileName);
				if (Connect())
				{
					if (ChangeDirectory())
					{
						PutFile(fileName);
					}
					ExecuteCommand("quit");
				}
			}
			finally
			{
				Logger.Debug("finally for SendFile {0}", fileName);
				if (!psftp.HasExited)
				{
					try
					{
						psftp.Kill();
					}
					catch (Exception)
					{
						Logger.Debug("Sendfile caught exception");
					}
				}
			}
		}

		private void psftp_Exited(object sender, EventArgs e)
		{
			data.Set();
		}

		private void psftp_OutputData()
		{
			do
			{
				char[] buffer = new char[1024];
				int read = psftp.StandardOutput.Read(buffer, 0, 1024);
				lock (locker)
				{
					if (read > 0)
					{
						output.Append(buffer, 0, read);
					}
				}
				data.Set();
			}
			while (!psftp.WaitForExit(1000));
		}

		private void psftp_ErrorData()
		{
			do
			{
				char[] buffer = new char[1024];
				int read = psftp.StandardError.Read(buffer, 0, 1024);
				lock (locker)
				{
					if (read > 0)
					{
						error.Append(buffer, 0, read);
					}
				}
				data.Set();
			}
			while (!psftp.WaitForExit(1000));
		}

		private bool Connect()
		{
			string resp = ExecuteCommand(null);
			if (resp.Contains("Host does not exist"))
			{
				throw new WebException("Host does not exist", null, WebExceptionStatus.NameResolutionFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.Undefined, string.Empty));
			}
			if (resp.Contains("No route to host"))
			{
				throw new WebException("No route to host", null, WebExceptionStatus.ConnectFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.Undefined, string.Empty));
			}
			if (resp.Contains("connection abort") || resp.Contains("Server unexpectedly closed network connection"))
			{
				throw new WebException("The underlying connection was closed: An unexpected error occurred on a send.", null, WebExceptionStatus.SendFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.ConnectionClosed, string.Empty));
			}
			if (resp.Contains("Fatal:"))
			{
				throw new WebException("Fatal error", null, WebExceptionStatus.UnknownError, new SFtpWebResponse(uri, Method, FtpStatusCode.Undefined, string.Empty));
			}
			return true;
		}

		private bool ChangeDirectory()
		{
			string remoteFile = Path.GetFileName(uri.AbsolutePath);
			string remotePath = uri.AbsolutePath.Substring(0, uri.AbsolutePath.Length - remoteFile.Length);
			string cmd = "cd " + remotePath;
			string resp = ExecuteCommand(cmd);
			if (resp.Contains("connection abort") || resp.Contains("Server unexpectedly closed network connection"))
			{
				throw new WebException("The underlying connection was closed: An unexpected error occurred on a send.", null, WebExceptionStatus.SendFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.ConnectionClosed, string.Empty));
			}
			if (resp.Contains("no such file or directory"))
			{
				statusCode = FtpStatusCode.ActionNotTakenFileUnavailable;
				statusDescription = "Failed to change directory";
				return false;
			}
			if (resp.Contains("directory is now"))
			{
				statusCode = FtpStatusCode.CommandOK;
				statusDescription = "Directory successfully changed";
				return true;
			}
			if (resp.Contains("Fatal:"))
			{
				throw new WebException("Fatal error", null, WebExceptionStatus.UnknownError, new SFtpWebResponse(uri, Method, FtpStatusCode.Undefined, string.Empty));
			}
			throw new ProtocolViolationException($"unknown resp: '{resp}'");
		}

		private bool PutFile(string fileName)
		{
			string remoteFile = Path.GetFileName(uri.AbsolutePath);
			uri.AbsolutePath.Substring(0, uri.AbsolutePath.Length - remoteFile.Length);
			string localFile = Path.GetFullPath(fileName);
			string cmd = "put \"" + localFile + "\" " + remoteFile;
			string resp = ExecuteCommand(cmd);
			if (resp.Contains("connection abort") || resp.Contains("Server unexpectedly closed network connection"))
			{
				throw new WebException("The underlying connection was closed: An unexpected error occurred on a send.", null, WebExceptionStatus.SendFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.ConnectionClosed, string.Empty));
			}
			if (resp.Contains("permission denied"))
			{
				statusCode = FtpStatusCode.ActionNotTakenFilenameNotAllowed;
				statusDescription = "Could not create file";
				return false;
			}
			if (resp.StartsWith("local:"))
			{
				statusCode = FtpStatusCode.ClosingData;
				statusDescription = "File receive OK";
				return true;
			}
			if (resp.Contains("Fatal:"))
			{
				throw new WebException("Fatal error", null, WebExceptionStatus.UnknownError, new SFtpWebResponse(uri, Method, FtpStatusCode.Undefined, string.Empty));
			}
			throw new ProtocolViolationException($"unknown resp: '{resp}'");
		}

		private string ExecuteCommand(string cmd)
		{
			if (!string.IsNullOrEmpty(cmd))
			{
				psftp.StandardInput.WriteLine(cmd);
			}
			while (!psftp.HasExited)
			{
				if (!data.WaitOne(Timeout, exitContext: false))
				{
					throw new WebException("Timeout waiting for response", null, WebExceptionStatus.ReceiveFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.ServiceTemporarilyNotAvailable, string.Empty));
				}
				lock (locker)
				{
					string outputString = output.ToString();
					string errorString = error.ToString();
					if (errorString.EndsWith("Store key in cache? (y/n) "))
					{
						error.Length = 0;
						output.Length = 0;
						psftp.StandardInput.WriteLine("n");
						continue;
					}
					if (outputString.EndsWith("\r\npsftp> "))
					{
						error.Length = 0;
						output.Length = 0;
						return outputString.Substring(0, outputString.Length - 9);
					}
					if (errorString.Contains("Unable to use key file"))
					{
						throw new WebException("Unable to use key file", null, WebExceptionStatus.ConnectFailure, new SFtpWebResponse(uri, Method, FtpStatusCode.Undefined, string.Empty));
					}
				}
			}
			return error.ToString();
		}
	}
}
