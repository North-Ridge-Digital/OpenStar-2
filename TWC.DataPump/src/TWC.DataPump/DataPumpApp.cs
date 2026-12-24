using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.ServiceModel;
using System.Threading;
using System;
using TWC.I2.Common;
using TWC.I2.DataPump.DataSinks;
using TWC.I2.DataPump.DataSources;
using TWC.I2.DataPump.WCF;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.I2.DataPump
{
	public class DataPumpApp : I2App
	{

		private const bool UseT2Sink = true;

		private const int MaxConnectAttemptsT2Sink = 3;

		private WCFTask wcf;

		private static DataPumpTask dptask;

		private static Dictionary<ulong, string> filesToSend;

		private static Queue<string> filesToAbort;

		private static Semaphore enqueueFileSema4;

		private static Semaphore dequeueFileSema4;

		public static void Trace(string msg)
		{
			System.Diagnostics.Trace.WriteLine("DataPump: " + msg);
		}

		public static void EnqueueFile(string fileName, ulong id)
		{
			Log.Info("DataPump.EnqueueFile('{0}', Id={1})", fileName, id);
			lock (filesToSend)
			{
				if (!filesToSend.ContainsKey(id))
				{
					filesToSend.Add(id, fileName);
					enqueueFileSema4.Release();
					return;
				}
				Log.Error("file with id {0}, already exists in send Q (q file={1}) (requested file={2})", id, filesToSend[id], fileName);
			}
		}

		public static void DequeueFile(string fileName)
		{
			Log.Info("DataPump.DequeueFile('{0}')", fileName);
			lock (filesToAbort)
			{
				filesToAbort.Enqueue(fileName);
				dequeueFileSema4.Release();
			}
		}

		public static FileNameEntry WaitForFile()
		{
			string retval = string.Empty;
			ulong retid = 0uL;
			while (string.IsNullOrEmpty(retval))
			{
				enqueueFileSema4.WaitOne();
				lock (filesToSend)
				{
					if (filesToSend.Count > 0)
					{
						KeyValuePair<ulong, string> file = filesToSend.First();
						retval = file.Value;
						retid = file.Key;
						filesToSend.Remove(file.Key);
					}
				}
			}
			return new FileNameEntry(retid, retval);
		}

		public static string WaitForFlush()
		{
			string retval = string.Empty;
			while (string.IsNullOrEmpty(retval))
			{
				dequeueFileSema4.WaitOne();
				lock (filesToSend)
				{
					lock (filesToAbort)
					{
						if (filesToAbort.Count <= 0)
						{
							continue;
						}
						string fname = filesToAbort.Dequeue();
						if (!dptask.Flush(fname) && filesToSend.ContainsValue(fname))
						{
							filesToSend.Remove(filesToSend.First((KeyValuePair<ulong, string> f) => f.Value == fname).Key);
						}
					}
				}
			}
			return retval;
		}

		protected override void Setup(string[] args)
		{
			base.LogFileName = "DataPump";
			base.RemotingPort = "13002";
			base.Setup(args);
			dequeueFileSema4 = new Semaphore(0, int.MaxValue);
			enqueueFileSema4 = new Semaphore(0, int.MaxValue);
			filesToSend = new Dictionary<ulong, string>();
			filesToAbort = new Queue<string>();
			FileDataSource fileDataSource = new FileDataSource();
			fileDataSource.BlockSize = 8387996;
			IDataSource dataSource = fileDataSource;
			dataSource.Setup();
			IDataSink dataSink = SelectDataSink();
			if (dataSink == null)
			{
				Log.Info("using to NullDataSink");
				dataSink = new NullDataSink();
			}
			DataPumpTask dataPumpTask = new DataPumpTask();
			dataPumpTask.Source = dataSource;
			dataPumpTask.Sink = dataSink;
			dptask = dataPumpTask;
			base.TaskManager.StartTask(dptask);
			wcf = new WCFTask(typeof(DataPumpWCFService), typeof(IDataPump), Config.DataPump.RemotingUri, new NetTcpBinding
			{
				ReceiveTimeout = TimeSpan.MaxValue
			});
			base.TaskManager.StartTask(wcf);
		}

		private static IDataSink SelectDataSink()
		{
			IDataSink dataSink = null;
			for (int i = 0; i < 3; i++)
			{
				try
				{
					Log.Info("Connecting to T2 card - " + (SafeBoard.UseFilePlayer ? "file player" : "offline decoder"));
					IDataSink sink = ((!SafeBoard.UseFilePlayer) ? ((IDataSink)new T2DataSink()) : ((IDataSink)new T2FilePlayerSink()));
					sink.Setup();
					dataSink = sink;
				}
				catch (Exception ex)
				{
					Log.Error("Failed to connect to T2 card:\n {0}", ex);
					Thread.Sleep(2);
					continue;
				}
				break;
			}
			return dataSink;
		}
		public struct FileNameEntry
		{
			public readonly ulong Id;

			public readonly string FileName;

			public FileNameEntry(ulong id, string filename)
			{
				Id = id;
				FileName = filename;
			}
		}
	}
}
