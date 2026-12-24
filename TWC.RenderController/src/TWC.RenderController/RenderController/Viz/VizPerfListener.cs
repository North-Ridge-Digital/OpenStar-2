using System.Net.Sockets;
using System.Net;
using System;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.I2.RenderController.Viz
{
	internal class VizPerfListener : AbstractTask
	{
		private uint lastFrame;

		private ulong lastTime;

		private object lockObject = new object();

		private DateTime lastFrameTime;

		private readonly int port;

		private SocketIOTask ioTask;

		private static readonly int SocketRecvBuffSize = 1048576;

		public TimeSpan TimeFromLastFrame
		{
			get
			{
				lock (lockObject)
				{
					return DateTime.UtcNow - lastFrameTime;
				}
			}
		}

		public override void Start()
		{
			IPEndPoint iep = new IPEndPoint(IPAddress.Any, port);
			Socket recvSocket = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp);
			recvSocket.Bind(iep);
			lastFrameTime = DateTime.UtcNow;
			ioTask = SocketIOTask.CreateWithReader(recvSocket, SocketRecvBuffSize, 0, 0, ProcessMessage, "\0", keepSeparator: false);
			ioTask.Start();
			base.Start();
			SignalStart();
		}

		public override void Stop()
		{
			if (ioTask != null)
			{
				ioTask.Stop();
				ioTask = null;
				base.Stop();
				SignalStop();
			}
		}

		public void ProcessMessage(string line)
		{
			try
			{
				if (line.StartsWith("FN"))
				{
					string[] values = line.Split(' ');
					if (values.Length < 4)
					{
						return;
					}
					uint frameNumber = uint.Parse(values[1]);
					ulong time = ulong.Parse(values[3]);
					if (frameNumber == lastFrame)
					{
						return;
					}
					if (lastFrame != 0)
					{
						TimeSpan frameTime = new TimeSpan(0, 0, 0, 0, (int)(time - lastTime));
						if (frameTime > TimeSpan.FromSeconds(1.0 / 28.0))
						{
							Log.Error("Frame: {0}, took: {1}", lastFrame, frameTime.ToString());
						}
						TimeSpan preRoll = TSIIBoard.Instance.CurrentPreroll;
						if (preRoll <= TimeSpan.FromSeconds(0.5))
						{
							Log.Error("Frame: {0}, pre-roll buffer ({1}) low", lastFrame, preRoll);
						}
					}
					lastFrame = frameNumber;
					lastTime = time;
					lock (lockObject)
					{
						lastFrameTime = DateTime.UtcNow;
						return;
					}
				}
				if (line.StartsWith("Func") || line.StartsWith("Texture"))
				{
					Log.Info(line);
				}
			}
			catch (OverflowException)
			{
			}
			catch (Exception ex2)
			{
				Log.Error("Exception in VizPerfListener::ProcessMessage", ex2);
			}
		}

		public VizPerfListener(int port)
		{
			this.port = port;
		}
	}
}
