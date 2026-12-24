using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Web;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.SE.Util.Web;

public sealed class Server : AbstractTask
{
	private readonly int port;

	private readonly bool dosProtect;

	private readonly int dosRequestLimit;

	private readonly TimeSpan dosDelay;

	private TcpListener tcpListener;

	private Thread acceptClientsThread;

	private List<IApplication> apps;

	public Server(int port, bool dosProtect, int dosRequestLimit, TimeSpan dosDelay)
	{
		this.port = port;
		this.dosProtect = dosProtect;
		this.dosRequestLimit = dosRequestLimit;
		this.dosDelay = dosDelay;
		apps = new List<IApplication>();
		tcpListener = new TcpListener(IPAddress.Any, port);
		acceptClientsThread = new Thread(AcceptClients);
	}

	public Server(int port)
		: this(port, dosProtect: false, 0, TimeSpan.MinValue)
	{
	}

	public Server()
		: this(80, dosProtect: false, 0, TimeSpan.MinValue)
	{
	}

	public void AddApplication(IApplication app)
	{
		apps.Add(app);
	}

	public override void Stop()
	{
		base.Stop();
		acceptClientsThread.Abort();
		tcpListener.Stop();
		SignalStop();
	}

	public override void Start()
	{
		base.Start();
		tcpListener.Start();
		acceptClientsThread.Start();
		SignalStart();
	}

	public void ProcessClient(object state)
	{
		byte[] sig = new byte[4] { 13, 10, 13, 10 };
		Socket socket = (Socket)state;
		using (socket)
		{
			try
			{
				if (!socket.Connected)
				{
					return;
				}
				byte[] message = new byte[8192];
				try
				{
					if (!Recieve(socket, ref message, sig))
					{
						return;
					}
				}
				catch (SocketException)
				{
					return;
				}
				string text = Encoding.UTF8.GetString(message);
				string[] array = text.Split(new string[1] { "\r\n" }, StringSplitOptions.None);
				if (array.Length == 0)
				{
					socket.Close();
					return;
				}
				string[] array2 = array[0].Split(' ');
				if (array2[0] != "GET")
				{
					socket.Close();
					return;
				}
				Uri uri = new Uri("http://localhost" + array2[1]);
				Request request = new Request();
				request.AbsolutePath = uri.AbsolutePath;
				request.Parameters = HttpUtility.ParseQueryString(uri.Query);
				for (int i = 1; i < array.Length; i++)
				{
					int num = array[i].IndexOf(": ");
					if (num > 0)
					{
						request.Headers.Add(array[i].Substring(0, num), array[i].Substring(num + 2));
					}
				}
				Log.Debug("Thread {0}: '{1}'.", Thread.CurrentThread.ManagedThreadId, uri.PathAndQuery);
				Response response = Response.Error;
				try
				{
					response = handleRequest(request);
				}
				catch (Exception ex2)
				{
					Log.Error("Exception in handleRequest: " + ex2.Message);
				}
				StringBuilder stringBuilder = new StringBuilder();
				stringBuilder.AppendLine(array2[2] + " " + ErrorCodeString(response.Result));
				stringBuilder.AppendLine("Server: RemoteManagement");
				stringBuilder.AppendLine("Content-Type: " + HeaderHelper.MediaTypeString(response.Type));
				stringBuilder.AppendLine("Pragma: no-cache");
				stringBuilder.AppendLine("Accept-Ranges: bytes");
				stringBuilder.AppendLine("Content-Length: " + ((response.Data != null) ? response.Data.Length : 0));
				stringBuilder.AppendLine();
				byte[] bytes = Encoding.UTF8.GetBytes(stringBuilder.ToString());
				try
				{
					Send(socket, bytes, bytes.Length);
					if (response.Data != null)
					{
						Send(socket, response.Data);
					}
					socket.Close();
				}
				catch (SocketException)
				{
				}
				finally
				{
					if (response.Data != null)
					{
						response.Data.Dispose();
					}
				}
			}
			catch (Exception ex4)
			{
				Log.Error("Exception in ProcessClient: " + ex4.Message);
			}
		}
	}

	public void AcceptClients()
	{
		DOSTracker<IPAddress> dOSTracker = new DOSTracker<IPAddress>(dosRequestLimit, dosDelay);
		while (true)
		{
			try
			{
				while (true)
				{
					Socket socket = tcpListener.AcceptSocket();
					IPAddress address = ((IPEndPoint)socket.RemoteEndPoint).Address;
					if (!dosProtect || dOSTracker.CanHandleRequest(address))
					{
						ThreadPool.QueueUserWorkItem(ProcessClient, socket);
						continue;
					}
					using (socket)
					{
						try
						{
							socket.Close();
						}
						catch (SocketException)
						{
						}
					}
				}
			}
			catch (Exception ex2)
			{
				Log.Error("Exception in AcceptClients: " + ex2.Message);
			}
		}
	}

	private bool Recieve(Socket client, ref byte[] message, byte[] sig)
	{
		int num = 0;
		int num2 = 0;
		while (client.Connected && num < message.Length)
		{
			num += client.Receive(message, num, message.Length - num, SocketFlags.None);
			num2++;
			if (num > sig.Length)
			{
				bool flag = true;
				int num3 = 0;
				while (flag && num3 < sig.Length)
				{
					if (message[num - sig.Length + num3] != sig[num3])
					{
						flag = false;
					}
					num3++;
				}
				if (flag)
				{
					return true;
				}
			}
			if (num2 > 1024)
			{
				return false;
			}
		}
		return false;
	}

	private void Send(Socket client, byte[] message, int length)
	{
		int num = 0;
		while (client.Connected && num < length)
		{
			num += client.Send(message, num, length - num, SocketFlags.None);
		}
	}

	private void Send(Socket client, Stream message)
	{
		byte[] array = new byte[15360];
		while (true)
		{
			int num = message.Read(array, 0, array.Length);
			if (num == 0)
			{
				break;
			}
			Send(client, array, num);
		}
	}

	private Response handleRequest(Request request)
	{
		foreach (IApplication app in apps)
		{
			Response response = app.HandleRequest(request);
			if (response != null)
			{
				return response;
			}
		}
		return Response.NotFound;
	}

	private static string ErrorCodeString(ResponseCode code)
	{
		return code switch
		{
			ResponseCode.Success => "200", 
			ResponseCode.NotFound => "404", 
			_ => "500", 
		};
	}
}
