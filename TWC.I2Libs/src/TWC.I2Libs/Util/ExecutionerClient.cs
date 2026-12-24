using System.Collections.Specialized;
using System.IO;
using System.ServiceModel;
using System.Text;
using System.Threading;
using System.Xml;
using System;
using TWC.I2.WCF;
using TWC.Util;

namespace TWC.I2.Util
{
	public class ExecutionerClient : IDisposable
	{

		public ExecutionerClient(string job)
			: this(job, new NameValueCollection(), async: true)
		{
		}

		public ExecutionerClient(string job, NameValueCollection parameters, bool async)
			: this(job, parameters, async, usesOutfile: false)
		{
		}

		public ExecutionerClient(string job, NameValueCollection parameters, bool async, bool usesOutfile)
		{
			if (usesOutfile)
			{
				tempFile = Toolbox.GetTempFileName(Config.VolatileRoot, "exec");
				info = new FileInfo(tempFile);
				startTime = info.LastWriteTimeUtc;
				parameters.Add("_OutFile", tempFile);
			}
			parameters.Add("_r", RandomToken());
			ExecuteRequest(job, parameters, async);
		}

		public void Dispose()
		{
			if (!string.IsNullOrEmpty(tempFile))
			{
				if (File.Exists(tempFile))
				{
					File.Delete(tempFile);
				}
				tempFile = null;
			}
		}
		private readonly string chars = "abcdefghijklmnopqrstuvwxyz0123456789";

		private FileInfo info;

		private DateTime startTime;

		private string workRequest;

		private string tempFile;

		private bool done;

		[ThreadStatic]
		private static ChannelFactory<IExecutioner> _factory;

		[ThreadStatic]
		private static IExecutioner _executioner;

		public bool IsDone => done;

		public string OutputFileName => tempFile;

		public bool WaitForRequest()
		{
			return WaitForRequest(2000);
		}

		public bool WaitForRequest(int milli)
		{
			if (IsDone)
			{
				return false;
			}
			if (!string.IsNullOrEmpty(OutputFileName))
			{
				info.Refresh();
				if (info.LastWriteTimeUtc > startTime)
				{
					done = true;
					return false;
				}
				if (milli > 0)
				{
					string dir = Path.GetDirectoryName(OutputFileName);
					string file = Path.GetFileName(OutputFileName);
					using FileSystemWatcher fsw = new FileSystemWatcher(dir, file);
					fsw.NotifyFilter = NotifyFilters.Attributes;
					fsw.EnableRaisingEvents = true;
					if (!fsw.WaitForChanged(WatcherChangeTypes.Changed, milli).TimedOut)
					{
						done = true;
					}
				}
			}
			else
			{
				Thread.Sleep(milli);
			}
			if (!done && !IsJobRunning())
			{
				done = true;
			}
			return !done;
		}

		private static IExecutioner Executioner
		{
			get
			{
				if (_factory != null && (_factory.State == CommunicationState.Closed || _factory.State == CommunicationState.Closing || _factory.State == CommunicationState.Faulted))
				{
					_factory = null;
					_executioner = null;
				}
				if (_factory == null)
				{
					_factory = new ChannelFactory<IExecutioner>(new NetTcpBinding(), new EndpointAddress(new Uri(Config.Executioner.RemotingUri)));
				}
				if (_executioner == null)
				{
					_executioner = _factory.CreateChannel();
				}
				return _executioner;
			}
		}

		private void ExecuteRequest(string request, NameValueCollection parameters, bool async)
		{
			StringBuilder sb = new StringBuilder();
			sb.AppendFormat("{0}(", request);
			bool first = true;
			string[] allKeys = parameters.AllKeys;
			foreach (string param in allKeys)
			{
				if (parameters[param].Length != 0)
				{
					if (first)
					{
						sb.AppendFormat("{0}={1}", param, parameters[param]);
						first = false;
					}
					else
					{
						sb.AppendFormat(",{0}={1}", param, parameters[param]);
					}
				}
			}
			sb.AppendFormat(")");
			workRequest = sb.ToString();
			if (async)
			{
				Executioner.ExecuteAsync(workRequest);
				return;
			}
			Executioner.Execute(workRequest);
			done = true;
		}

		private bool IsJobRunning()
		{
			using ExecutionerClient client = new ExecutionerClient("getQueueStatus", new NameValueCollection(), async: false, usesOutfile: true);
			XmlDocument status = new XmlDocument();
			status.Load(client.OutputFileName);
			XmlNode requestNode = status.SelectSingleNode("/Queues/Queue/Job[@workRequest='" + workRequest + "']");
			return requestNode != null;
		}

		private string RandomToken()
		{
			Random random = new Random(Guid.NewGuid().GetHashCode());
			StringBuilder sb = new StringBuilder(32);
			for (int i = 0; i < 32; i++)
			{
				sb.Append(chars[random.Next(chars.Length - 1)]);
			}
			return sb.ToString();
		}
	}
}
