using System.Threading;
using System;
using TWC.I2.Util;
using TWC.Tsii;
using TWC.Util;

namespace TWC.I2.Common
{
	public class BoardInstance : Disposable
	{
		private static BoardInstance _instance;

		private static Board _board;

		private static readonly object SyncRoot = new object();

		public static BoardInstance Instance
		{
			get
			{
				if (_instance == null)
				{
					lock (SyncRoot)
					{
						if (_instance == null)
						{
							_instance = new BoardInstance();
						}
					}
				}
				return _instance;
			}
		}

		public Board TsiiBoard { get; private set; }

		public static void DisposeInstance()
		{
			Interlocked.Exchange(ref _instance, null)?.Dispose();
		}

		private BoardInstance()
		{
			if (Config.UseTsiiBoard && _board == null)
			{
				_board = new Board(Permissions.Status);
			}
			TsiiBoard = _board;
		}

		protected override void DisposeManaged()
		{
			TsiiBoard = null;
		}
	}

	public class SafeBoard : IDisposable
	{

		public SafeBoard(Permissions p = Permissions.Control)
		{
		}

		public void Dispose()
		{
		}
		private static bool? useFilePlayer;

		public static bool UseFilePlayer
		{
			get
			{
				if (!useFilePlayer.HasValue)
				{
					using BoardInfo info = new BoardInfo(BoardInstance.Instance.TsiiBoard);
					useFilePlayer = info.useFilePlayer();
				}
				return useFilePlayer.Value;
			}
		}

		public static implicit operator Board(SafeBoard tb)
		{
			return BoardInstance.Instance.TsiiBoard;
		}

		public void CancelTimeCode(VideoTimeCode tc, IntPtr handle, TimeSource tSrc)
		{
			BoardInstance.Instance.TsiiBoard.CancelTimeCode(tc, handle, tSrc);
		}

		public bool DownloadFirmware(string buff, uint offset, uint length)
		{
			return BoardInstance.Instance.TsiiBoard.DownloadFirmware(buff, offset, length);
		}

		public string GetFirmwareVersion()
		{
			return BoardInstance.Instance.TsiiBoard.GetFirmwareVersion();
		}

		public string GetHealth()
		{
			return BoardInstance.Instance.TsiiBoard.GetHealth();
		}

		public void ListenForHealthEvents(IntPtr handle)
		{
			BoardInstance.Instance.TsiiBoard.ListenForHealthEvents(handle);
		}

		public void PersistentConfigAdd(string key, string value)
		{
			BoardInstance.Instance.TsiiBoard.PersistentConfigAdd(key, value);
		}

		public void PersistentConfigComplete()
		{
			BoardInstance.Instance.TsiiBoard.PersistentConfigComplete();
		}

		public void PersistentConfigInit(string key, string value)
		{
			BoardInstance.Instance.TsiiBoard.PersistentConfigInit(key, value);
		}

		public void PersistentConfigRemove(string key, string value)
		{
			BoardInstance.Instance.TsiiBoard.PersistentConfigRemove(key, value);
		}

		public void PersistentConfigUpdate(string key, string value)
		{
			BoardInstance.Instance.TsiiBoard.PersistentConfigUpdate(key, value);
		}

		public void QueryPerformance(ref PerformanceStats ps)
		{
			BoardInstance.Instance.TsiiBoard.QueryPerformance(ref ps);
		}

		public PerformanceStats QueryPerformance()
		{
			PerformanceStats ps = default(PerformanceStats);
			BoardInstance.Instance.TsiiBoard.QueryPerformance(ref ps);
			return ps;
		}

		public void QueryTimeCode(out VideoTimeCode vizTimeCode, out VideoTimeCode currentTimeCode)
		{
			vizTimeCode = default(VideoTimeCode);
			currentTimeCode = default(VideoTimeCode);
			BoardInstance.Instance.TsiiBoard.QueryTimeCode(ref vizTimeCode, ref currentTimeCode);
		}

		public VideoTimeCode QueryCurrentTimeCode()
		{
			VideoTimeCode vizTimeCode = default(VideoTimeCode);
			VideoTimeCode currentTimeCode = default(VideoTimeCode);
			BoardInstance.Instance.TsiiBoard.QueryTimeCode(ref vizTimeCode, ref currentTimeCode);
			return currentTimeCode;
		}

		public void SignalAtTimeCode(VideoTimeCode tc, IntPtr handle, TimeSource tSrc)
		{
			BoardInstance.Instance.TsiiBoard.SignalAtTimeCode(tc, handle, tSrc);
		}

		public void SignalInFrames(uint frames, IntPtr wh, TimeSource tSrc)
		{
			BoardInstance.Instance.TsiiBoard.SignalInFrames(frames, wh, tSrc);
		}

		public void UpdateTime(uint currTime, bool isDst)
		{
			BoardInstance.Instance.TsiiBoard.UpdateTime(currTime, isDst);
		}

		public bool UploadFirmware(string buff, uint offset, uint length)
		{
			return BoardInstance.Instance.TsiiBoard.UploadFirmware(buff, offset, length);
		}
	}
}
