using System;
using System.Net;
using System.Net.Sockets;

namespace TWC.Util.Task;

public class ClientSocketTask : AbstractTask
{
	public delegate void ConnectionDelegate(Socket s);

	private string address;

	private int port;

	private bool running;

	public event ConnectionDelegate ConnectionComplete;

	public ClientSocketTask(string ipAddress, int Port)
	{
		address = ipAddress;
		port = Port;
		SetDetails($"ClientSocketTask({ipAddress}, {port})");
	}

	public override void Start()
	{
		base.Start();
		SignalStart();
		running = true;
		ConnectAgain();
	}

	public override void Stop()
	{
		base.Stop();
		if (running)
		{
			running = false;
			SignalStop();
		}
	}

	public void ConnectAgain()
	{
		if (running)
		{
			IPAddress iPAddress = Dns.GetHostAddresses(address)[0];
			Socket socket = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
			socket.BeginConnect(new IPEndPoint(iPAddress, port), OnConnect, socket);
		}
	}

	public void OnConnect(IAsyncResult res)
	{
		Socket socket = (Socket)res.AsyncState;
		try
		{
			socket.EndConnect(res);
		}
		catch (Exception e)
		{
			SignalException(e);
			Stop();
			SignalConnectionComplete(null);
			return;
		}
		if (!running)
		{
			socket.Close();
			return;
		}
		try
		{
			SignalConnectionComplete(socket);
		}
		catch (Exception e2)
		{
			SignalException(e2);
			Stop();
		}
	}

	private void SignalConnectionComplete(Socket s)
	{
		if (this.ConnectionComplete != null)
		{
			this.ConnectionComplete(s);
		}
	}
}
