using System;
using System.Net;
using System.Net.Sockets;
using System.Text.RegularExpressions;
using TWC.Util.Logging;

namespace TWC.Util.Task;

public class ServerSocketTask : DisposableAbstractTask
{
	public delegate void ConnectionDelegate(ServerSocketTask sender, Socket s);

	private Regex ipRegex;

	[DisposableItem]
	private Socket listener;

	public event ConnectionDelegate OnConnection;

	public ServerSocketTask(int port, string ipPattern, int listenDepth)
	{
		ipRegex = new Regex(ipPattern);
		IPEndPoint iPEndPoint = new IPEndPoint(IPAddress.Any, port);
		listener = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
		listener.Bind(iPEndPoint);
		listener.Listen(listenDepth);
		base.Description = $"ServerSocketTask({iPEndPoint.ToString()}, {ipPattern})";
	}

	public override void Start()
	{
		base.Start();
		SignalStart();
		StartIO();
	}

	public override void Stop()
	{
		base.Stop();
		listener.Close();
		SignalStop();
	}

	private void StartIO()
	{
		listener.BeginAccept(OnAccept, null);
	}

	private void OnAccept(IAsyncResult result)
	{
		try
		{
			if (base.IsStopCalled)
			{
				return;
			}
			Socket socket = listener.EndAccept(result);
			string input = ((IPEndPoint)socket.RemoteEndPoint).Address.ToString();
			if (!ipRegex.IsMatch(input))
			{
				socket.Close();
				return;
			}
			if (this.OnConnection == null)
			{
				socket.Close();
			}
			else
			{
				this.OnConnection(this, socket);
			}
			StartIO();
		}
		catch (Exception ex)
		{
			Log.Error("{0}: {1}", base.Name, ex);
			SignalException(ex);
			Stop();
		}
	}
}
