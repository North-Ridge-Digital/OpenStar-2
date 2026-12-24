using System.Threading.Tasks;
using System.Threading;
using System.Timers;
using System;
using TWC.I2.DataPump.DataSources;
using TWC.I2.Util;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.I2.DataPump
{
	internal class DataPumpTask : AbstractTask
	{
		private readonly AutoResetEvent taskStopEvent = new AutoResetEvent(initialState: false);

		public IDataSource Source { get; set; }

		public IDataSink Sink { get; set; }

		public override void Start()
		{
			base.Start();
			SignalStart();
			new Thread(ThreadProc).Start();
			new Thread(FlushProc).Start();
		}

		public override void Stop()
		{
			Log.Info("DataPump shutdown detected. Switching back to online decoder now.");
			DataPumpInterface dpi = new DataPumpInterface();
			dpi.ForceInputSwitch();
			base.Stop();
			taskStopEvent.WaitOne();
		}

		public bool Flush(string targetFilename)
		{
			bool retval = false;
			if (Source is FileDataSource fds && string.Compare(targetFilename, fds.Filename, ignoreCase: false) == 0)
			{
				fds.ResetFile();
				try
				{
					DataPumpInterface dpi = new DataPumpInterface();
					dpi.FlushInputSwitch();
					retval = true;
				}
				catch (Exception ex)
				{
					Log.Error("DataPumpTask.Flush - {0}", ex.Message);
				}
			}
			return retval;
		}

		private void FlushProc()
		{
			try
			{
				while (!base.IsStopCalled)
				{
					DataPumpApp.Trace("Wait for Flush");
					string filename = DataPumpApp.WaitForFlush();
					Log.Info("flushed source file: {0}", filename);
				}
			}
			catch (Exception ex)
			{
				Log.Error("DataPumpTask:FlushProc {0}", ex.InnerException);
			}
			finally
			{
				SignalStop();
				taskStopEvent.Set();
			}
		}

		private void FlushWriteTimerElapsed(object sender, ElapsedEventArgs e)
		{
			if (Source is FileDataSource fds)
			{
				Log.Warning("DataPump: Flushing File - {0}", fds.Filename);
				DataPumpApp.DequeueFile(fds.Filename);
			}
		}

		private void ThreadProc()
		{
			FileDataSource fds = Source as FileDataSource;
			System.Timers.Timer timer = new System.Timers.Timer();
			timer.Enabled = false;
			timer.Interval = Config.AbortPumpBlockSecs * 1000;
			timer.AutoReset = false;
			System.Timers.Timer flushWriteTimer = timer;
			flushWriteTimer.Elapsed += FlushWriteTimerElapsed;
			try
			{
				while (!base.IsStopCalled)
				{
					DataPumpApp.Trace("Read source");
					Data data = Source.ReadData();
					if (data == null)
					{
						flushWriteTimer.Enabled = false;
						base.Stop();
						break;
					}
					DataPumpApp.Trace("Write data");
					if (fds == null)
					{
						Sink.WriteData(data.Id, data.Bytes);
						continue;
					}
					Task writeTask = Task.Factory.StartNew(delegate
					{
						Sink.WriteData(data.Id, data.Bytes);
					});
					flushWriteTimer.Enabled = true;
					writeTask.Wait();
					flushWriteTimer.Enabled = false;
				}
			}
			catch (Exception ex)
			{
				Log.Error("DataPumpTask:ThreadProc {0}", ex.InnerException);
			}
			finally
			{
				flushWriteTimer.Enabled = false;
				SignalStop();
				taskStopEvent.Set();
			}
		}
	}
}
