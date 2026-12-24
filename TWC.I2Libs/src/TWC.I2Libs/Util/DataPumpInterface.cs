using System.IO;
using System.ServiceModel;
using System;
using TWC.I2.Common;
using TWC.I2.WCF;
using TWC.Tsii;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	public class DataPumpInterface
	{
		private const int OnlineVpid = 208;

		private const int OnlineApid = 210;

		private const int OfflineVpid = 841;

		private const int OfflineApid = 842;

		private const int FlushInputSource = 4;

		private const int FlushVpid = 0;

		private const int FlushApid = 0;

		private const string DpPropName = "RunCopysplitJob.DataPump";

		public void LoadCopySplit(string uri, string movie)
		{
			IDataPump dp = GetDataPumpByUri(uri);
			if (dp != null)
			{
				string fileName = movie;
				if (!Path.IsPathRooted(fileName))
				{
					fileName = GetMovieFileName(movie);
				}
				long id = DateTime.UtcNow.Ticks;
				Log.Info("Enqueing TEST file {0}, id = {1}", fileName, id);
				dp.EnqueueFile(fileName, (ulong)id);
			}
		}

		public void LoadCopySplit(JobContext context, string movie, string id)
		{
			IDataPump dp = GetDataPump(context);
			try
			{
				if (dp != null)
				{
					string fileName = movie;
					if (!Path.IsPathRooted(fileName))
					{
						fileName = GetMovieFileName(movie);
					}
					uint.TryParse(id, out var fileId);
					Log.Info("Enqueing file {0}, fileId = {1}", fileName, fileId);
					dp.EnqueueFile(fileName, fileId);
				}
				else
				{
					AdAuditRecord.LogEvent(id, success: false, "LoadCopySplit: DataPump not available.");
				}
			}
			catch (Exception ex)
			{
				string errorString = "LoadCopySplit: " + ex.Message;
				AdAuditRecord.LogEvent(id, success: false, errorString);
				Log.Error("Exception in LoadCopySplit: {0}", ex.ToString());
			}
		}

		public IDataPump GetDataPump(JobContext context)
		{
			if (context.QueueProperties.TryGetValue("RunCopysplitJob.DataPump", out var o))
			{
				if (o is IContextChannel oContext && (oContext.State == CommunicationState.Faulted || oContext.State == CommunicationState.Closed))
				{
					return GenerateProxy(context);
				}
				return (IDataPump)o;
			}
			return GenerateProxy(context);
		}

		public IDataPump GetDataPumpByUri(string uri)
		{
			ChannelFactory<IDataPump> factory = new ChannelFactory<IDataPump>(new NetTcpBinding(), uri);
			return factory.CreateChannel();
		}

		private static IDataPump GenerateProxy(JobContext context)
		{
			Log.Info("establishing connection to DataPump...");
			ChannelFactory<IDataPump> factory = new ChannelFactory<IDataPump>(new NetTcpBinding(), Config.DataPump.RemotingUri);
			IDataPump dp = factory.CreateChannel();
			context.QueueProperties["RunCopysplitJob.DataPump"] = dp;
			return dp;
		}

		public void SetupInputSwitch(JobContext context, string startTimeParameter, int startFrame, int durationSeconds, int durationFrames, string loadFileId, long videoPid = -1L, long audioPid = -1L)
		{
			try
			{
				DateTime startTime = (string.IsNullOrEmpty(startTimeParameter) ? (DateTime.UtcNow + TimeSpan.FromMilliseconds(500.0)) : DateTime.Parse(startTimeParameter));
				VideoTimeCode start = new VideoTimeCode
				{
					hour = (byte)startTime.Hour,
					minute = (byte)startTime.Minute,
					second = (byte)startTime.Second,
					frame = (byte)startFrame
				};
				DateTime endTime = (startTime + TimeSpan.FromSeconds(durationSeconds)).AddSeconds((double)(startFrame + durationFrames) / 30.0);
				int endFrame = (startFrame + durationFrames) % 30;
				VideoTimeCode end = new VideoTimeCode
				{
					hour = (byte)endTime.Hour,
					minute = (byte)endTime.Minute,
					second = (byte)endTime.Second,
					frame = (byte)endFrame
				};
				if (videoPid < 0)
				{
					videoPid = Config.DefaultVideoPid;
					if (videoPid < 0)
					{
						videoPid = 841L;
					}
				}
				if (audioPid < 0)
				{
					audioPid = Config.DefaultAudioPid;
					if (audioPid < 0)
					{
						audioPid = 842L;
					}
				}
				Log.Info("switch input src to offline decoder @ {0}.{1} thru {2}.{3} for {4}", startTime.ToString("MM/dd/yyyy HH:mm:ss"), startFrame, endTime.ToString("MM/dd/yyyy HH:mm:ss"), endFrame, loadFileId);
				using (SafeBoard board = new SafeBoard())
				{
					using Switcher switcher = new Switcher(board, Permissions.Control);
					uint.TryParse(loadFileId, out var fileId);
					switcher.SwitchInputById(start, end, InputSource.OfflineDecoder, (uint)videoPid, (uint)audioPid, fileId);
				}
				AdAuditRecord.LogEvent(loadFileId, success: true, "");
			}
			catch (Exception ex)
			{
				Log.Error("Exception switching input src: {0}", ex.ToString());
				string errorString = "Exception switching input src: " + ex.Message;
				AdAuditRecord.LogEvent(loadFileId, success: false, errorString);
			}
		}

		public void ForceInputSwitch()
		{
			Log.Info("forcing input src to online decoder now");
			using SafeBoard board = new SafeBoard(Permissions.Status);
			using Switcher switcher = new Switcher(board, Permissions.Control);
			switcher.ForceSwitch(InputSource.OnlineDecoder, 208u, 210u);
		}

		public void FlushInputSwitch()
		{
			Log.Info("flushing input src");
			using SafeBoard board = new SafeBoard(Permissions.Status);
			using Switcher switcher = new Switcher(board, Permissions.Control);
			switcher.ForceSwitch(InputSource.OfflineDecoderFlush, 0u, 0u);
		}

		public static string GetMovieFileName(string movie)
		{
			return Path.Combine(Config.VizDataRoot, movie);
		}
	}
}
