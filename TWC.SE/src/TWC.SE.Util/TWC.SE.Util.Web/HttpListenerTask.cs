using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Text;
using System.Web;
using TWC.Util;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.SE.Util.Web;

public sealed class HttpListenerTask : AbstractTask
{
	private readonly HttpListener httpListener;

	private readonly IEnumerable<string> allowedUsers;

	private List<IApplication> apps;

	private readonly DOSTracker<IPAddress> tracker;

	private readonly object locker = new object();

	private readonly bool dosProtect;

	public HttpListenerTask(int port, bool useAuthentication, IEnumerable<string> allowedUsers, bool useSSL, bool dosProtect, int dosRequestLimit, TimeSpan dosDelay)
	{
		this.dosProtect = dosProtect;
		tracker = new DOSTracker<IPAddress>(dosRequestLimit, dosDelay);
		if (!HttpListener.IsSupported)
		{
			throw new NotSupportedException("The HttpListener class is not supported on this operating system.");
		}
		httpListener = new HttpListener();
		if (useSSL)
		{
			httpListener.Prefixes.Add($"https://*:{port}/");
		}
		else
		{
			httpListener.Prefixes.Add($"http://*:{port}/");
		}
		if (useAuthentication)
		{
			httpListener.AuthenticationSchemes = AuthenticationSchemes.Ntlm;
			this.allowedUsers = allowedUsers;
		}
		apps = new List<IApplication>();
		base.Description = $"HttpListenerTask: {httpListener.Prefixes.First()} with SSL={useSSL} and Authentication={useAuthentication})";
	}

	public HttpListenerTask(int port, bool useAuthentication, bool useSSL, bool dosProtect, int dosRequestLimit, TimeSpan dosDelay)
		: this(port, useAuthentication: false, null, useSSL: false, dosProtect: false, 0, TimeSpan.MinValue)
	{
	}

	public HttpListenerTask(int port, bool dosProtect, int dosRequestLimit, TimeSpan dosDelay)
		: this(port, useAuthentication: false, useSSL: false, dosProtect: false, 0, TimeSpan.MinValue)
	{
	}

	public HttpListenerTask(int port)
		: this(port, dosProtect: false, 0, TimeSpan.MinValue)
	{
	}

	public HttpListenerTask()
		: this(80)
	{
	}

	public override void Start()
	{
		base.Start();
		httpListener.Start();
		httpListener.BeginGetContext(WebRequestCallback, null);
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		httpListener.Stop();
		SignalStop();
	}

	public void AddApplication(IApplication app)
	{
		apps.Add(app);
	}

	private void WebRequestCallback(IAsyncResult result)
	{
		if (httpListener.IsListening)
		{
			HttpListenerContext context = httpListener.EndGetContext(result);
			httpListener.BeginGetContext(WebRequestCallback, null);
			if (IsDosTrackerValid(context))
			{
				ProcessRequest(context);
			}
		}
	}

	private bool IsDosTrackerValid(HttpListenerContext context)
	{
		bool result = false;
		lock (locker)
		{
			IPAddress address = context.Request.RemoteEndPoint.Address;
			if (!dosProtect || tracker.CanHandleRequest(address))
			{
				result = true;
			}
			else
			{
				SendAccessDeniedResponse(context);
			}
		}
		return result;
	}

	private void ProcessRequest(HttpListenerContext context)
	{
		try
		{
			if (IsUserAuthorized(context))
			{
				Request requestParameters = GetRequestParameters(context);
				Response response = GenerateResponse(requestParameters);
				SetContextResponseHeaders(context, response);
				Send(context, response);
			}
		}
		catch (Exception ex)
		{
			Log.Error("Exception in ProcessRequest: " + ex.Message);
		}
	}

	private bool IsUserAuthorized(HttpListenerContext context)
	{
		bool result = true;
		if (httpListener.AuthenticationSchemes != AuthenticationSchemes.Anonymous)
		{
			string text = context.User.Identity.Name;
			text = ((text.IndexOf("\\") > 0) ? text.Substring(text.IndexOf("\\") + 1) : text);
			if (allowedUsers != null && !allowedUsers.Contains(text.ToLower(), StringComparer.InvariantCultureIgnoreCase))
			{
				SendAccessDeniedResponse(context);
				result = false;
			}
		}
		return result;
	}

	private Request GetRequestParameters(HttpListenerContext context)
	{
		Request request = new Request();
		Uri url = context.Request.Url;
		request.AbsolutePath = url.AbsolutePath;
		request.Parameters = HttpUtility.ParseQueryString(url.Query);
		request.Headers = context.Request.Headers;
		return request;
	}

	private Response GenerateResponse(Request request)
	{
		Response result = Response.Error;
		try
		{
			result = HandleRequest(request);
		}
		catch (Exception ex)
		{
			Log.Error("Exception in HandleRequest: " + ex.Message);
		}
		return result;
	}

	private void SetContextResponseHeaders(HttpListenerContext context, Response response)
	{
		context.Response.ContentType = HeaderHelper.MediaTypeString(response.Type);
		context.Response.ContentEncoding = Encoding.UTF8;
		context.Response.StatusCode = (int)response.Result;
	}

	private Response HandleRequest(Request request)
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

	private void SendAccessDeniedResponse(HttpListenerContext context)
	{
		SendAccessDeniedResponse(context, "Access Denied");
	}

	private void SendAccessDeniedResponse(HttpListenerContext context, string message)
	{
		byte[] bytes = Encoding.UTF8.GetBytes(message);
		Send(context, bytes);
	}

	private void Send(HttpListenerContext context, Response response)
	{
		Stream data = response.Data;
		Send(context, data);
	}

	private void Send(HttpListenerContext context, byte[] response)
	{
		MemoryStream message = new MemoryStream(response);
		Send(context, message);
	}

	private void Send(HttpListenerContext context, Stream message)
	{
		HttpListenerResponse response = context.Response;
		Stream outputStream = response.OutputStream;
		if (message != null)
		{
			context.Response.ContentLength64 = message.Length;
			Toolbox.CopyStream(message, outputStream);
		}
		outputStream.Close();
	}
}
