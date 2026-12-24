using System.Collections.Generic;
using System.Net.Sockets;
using System.Net;
using System.Runtime.CompilerServices;
using System.ServiceModel;
using System.Text.RegularExpressions;
using System.Text;
using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.Logging;
using TWC.Util.Timers;

namespace TWC.I2.RenderController.Viz
{
	internal class VizConnection
	{
		public class VizCommandBlock
		{
			public enum CommandBlockType
			{
				Generic,
				Load,
				Scheduled,
				Connect
			}

			private List<string> cmdList = new List<string>();

			private List<VizTimedCommand> timedCmdList = new List<VizTimedCommand>();

			private bool cmdNumRequired;

			private bool responseExpected;

			private string vizPath;

			private ulong sessionId;

			private CommandBlockType type;

			public List<string> CmdList => cmdList;

			public List<VizTimedCommand> TimedCmdList => timedCmdList;

			public bool CmdNumRequired => cmdNumRequired;

			public bool ResponseExpected => responseExpected;

			public CommandBlockType Type => type;

			public string VizPath
			{
				get
				{
					return vizPath;
				}
				set
				{
					vizPath = value;
				}
			}

			public ulong SessionId
			{
				get
				{
					return sessionId;
				}
				set
				{
					sessionId = value;
				}
			}

			public VizCommandBlock(ulong sessionId)
			{
				type = CommandBlockType.Connect;
				cmdNumRequired = false;
				responseExpected = false;
				SessionId = sessionId;
				cmdList.Add(null);
			}

			public VizCommandBlock(string sceneToLoad, ulong sessionId)
			{
				type = CommandBlockType.Load;
				cmdNumRequired = true;
				responseExpected = true;
				SessionId = sessionId;
				vizPath = sceneToLoad;
				cmdList.Add($"BACKGROUND LOAD {sceneToLoad}");
			}

			public VizCommandBlock(string cmd, bool waitResponse, ulong sessionId)
			{
				type = CommandBlockType.Generic;
				cmdNumRequired = true;
				responseExpected = waitResponse;
				SessionId = sessionId;
				cmdList.Add(cmd);
			}

			public VizCommandBlock(IEnumerable<string> cmdList, bool waitResponse, ulong sessionId)
			{
				type = CommandBlockType.Generic;
				cmdNumRequired = true;
				responseExpected = waitResponse;
				SessionId = sessionId;
				this.cmdList.AddRange(cmdList);
			}

			public VizCommandBlock(VizTimedCommand cmd, ulong sessionId)
			{
				type = CommandBlockType.Scheduled;
				cmdNumRequired = false;
				responseExpected = true;
				SessionId = sessionId;
				timedCmdList.Add(cmd);
				cmdList.Add(cmd.Cmd);
			}

			public VizCommandBlock(IEnumerable<VizTimedCommand> cmdList, ulong sessionId)
			{
				type = CommandBlockType.Scheduled;
				cmdNumRequired = false;
				responseExpected = true;
				SessionId = sessionId;
				timedCmdList.AddRange(cmdList);
				foreach (VizTimedCommand tc in cmdList)
				{
					this.cmdList.Add(tc.Cmd);
				}
			}
		}

		public static VizConnection Instance()
		{
			if (instance == null)
			{
				instance = new VizConnection();
			}
			return instance;
		}

		private const string name = "Viz|Engine";

		private const string dataDevice = "DEVICE*7";

		private const string audioDevice = "DEVICE*4";

		private const string i2RequiredScene = "I2RequiredScene";

		private const string i2RequiredSceneDebug = "I2RequiredSceneDebug";

		private const string i2SDRequiredScene = "I2SDRequiredScene";

		private const string i2SDRequiredSceneDebug = "I2SDRequiredSceneDebug";

		private const string i2TimeCodeScene = "I2TimeCodeScene";

		private const int BuffSize = 16384;

		private ulong connectionSessionId = 1uL;

		private AbstractTimer reconnectTimer;

		private bool noVizEngine;

		private string address = "localhost";

		private int port = 6100;

		private int loadingCallbackPort = 7100;

		private int perfCallbackPort = 7109;

		private int sendTimeout = 6000;

		private VizPerfListener perf;

		private Socket sock;

		private Socket callbackSocket;

		private byte[] CmdBuffer = new byte[16384];

		private byte[] ReceiveBuffer = new byte[16384];

		private ulong cmdNumber = 1uL;

		private uint reconnectCount;

		private VizOnAirPreview window;

		private Regex r = new Regex("^(?<cmdNumber>[0-9]*) (?<response>.*)$");

		private Regex infoRegEx = new Regex("loc=<(?<NAME>[\\w+\\/?]+)>\\s+ref=(?<REFCOUNT>[0-9]+)");

		private II2Service i2service;

		private IExecutioner executioner;

		private static VizConnection instance = null;

		private object lockObject = new object();

		private object timerLockObject = new object();

		public string Name => "Viz|Engine";

		public string DataDevice => "DEVICE*7";

		public string AudioDevice => "DEVICE*4";

		public bool NoVizEngine
		{
			set
			{
				noVizEngine = value;
			}
		}

		public ulong ConnectionSessionId
		{
			get
			{
				lock (lockObject)
				{
					return connectionSessionId;
				}
			}
		}

		internal Regex InfoRegEx => infoRegEx;

		public List<string> SendGenericCmds(IEnumerable<string> cmds, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(cmds, waitResponse: true, sessionId);
			return SendVizCommands(vcb, startup: false);
		}

		public void SendGenericCmdsWOResponse(IEnumerable<string> cmds, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(cmds, waitResponse: false, sessionId);
			SendVizCommands(vcb, startup: false);
		}

		public string SendGenericCmd(string cmd, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(cmd, waitResponse: true, sessionId);
			return SendVizCommands(vcb, startup: false)[0];
		}

		public void SendGenericCmdWOResponse(string cmd, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(cmd, waitResponse: false, sessionId);
			SendVizCommands(vcb, startup: false);
		}

		public string SendTimedCmd(VizTimedCommand cmd, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(cmd, sessionId);
			return SendVizCommands(vcb, startup: false)[0];
		}

		public List<string> SendTimedCmds(IEnumerable<VizTimedCommand> cmds, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(cmds, sessionId);
			return SendVizCommands(vcb, startup: false);
		}

		public void SendBackgroundLoad(string vizPath, ulong sessionId)
		{
			VizCommandBlock vcb = new VizCommandBlock(vizPath, sessionId);
			SendVizCommands(vcb, startup: false);
		}

		public void SendForceConnect()
		{
			VizCommandBlock vcb = new VizCommandBlock(ConnectionSessionId);
			SendVizCommands(vcb, startup: false);
		}

		public void Close()
		{
			try
			{
				if (perf != null)
				{
					perf.Stop();
				}
				if (sock != null)
				{
					Log.Info("Closing Viz|Engine Connection.");
					sock.Close();
				}
				if (callbackSocket != null)
				{
					Log.Info("Closing Viz|Engine Callback Connection.");
					callbackSocket.Close();
				}
			}
			finally
			{
				lock (lockObject)
				{
					connectionSessionId++;
				}
				perf = null;
				sock = null;
				callbackSocket = null;
			}
		}

		public bool IsSceneLoaded(string sceneName)
		{
			List<string> cmds = new List<string>();
			cmds.Add("SCENE INFO");
			VizCommandBlock vcb = new VizCommandBlock(cmds, waitResponse: true, ConnectionSessionId);
			List<string> respList = SendVizCommands(vcb, startup: true);
			string resp = respList[0];
			cmds.Clear();
			MatchCollection mc = infoRegEx.Matches(resp);
			for (int ii = 0; ii < mc.Count; ii++)
			{
				string scene = mc[ii].Groups["NAME"].Value;
				int refCount = Convert.ToInt32(mc[ii].Groups["REFCOUNT"].Value);
				if (scene == sceneName)
				{
					Log.Debug("Scene Ref Count: {0} = {1}", sceneName, refCount);
					return true;
				}
			}
			return false;
		}

		private void Connect()
		{
			bool success = false;
			try
			{
				Log.Info("Connecting to {0} with ReceiveTimeout {1} msec", Name, Config.RenderEngineResponseTimeout * 1000);
				reconnectCount++;
				sock = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
				sock.Connect(address, port);
				sock.SendTimeout = sendTimeout;
				sock.ReceiveTimeout = Config.RenderEngineResponseTimeout * 1000;
				callbackSocket = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp);
				IPEndPoint iep = new IPEndPoint(IPAddress.Any, loadingCallbackPort);
				callbackSocket.Bind(iep);
				perf = new VizPerfListener(perfCallbackPort);
				perf.Start();
				SendReset();
				InitEngine();
				reconnectCount = 0u;
				Log.Info(string.Format("Connected to {0} on {1}.", "Viz|Engine", port));
				lock (timerLockObject)
				{
					if (reconnectTimer != null)
					{
						reconnectTimer.Stop();
						reconnectTimer = null;
					}
				}
				success = true;
			}
			catch (Exception ex)
			{
				Log.Error("{0} connection failed: {1}", Name, ex);
			}
			finally
			{
				if (!success)
				{
					Close();
					ScheduleReconnect();
				}
			}
		}

		private void ScheduleReconnect()
		{
			try
			{
				if (Config.RenderEngineMaxRetryCount != 0 && reconnectCount >= Config.RenderEngineMaxRetryCount)
				{
					Log.Error("ENGINE CONNECT FAILURE. Re-starting engine via I2Service!");
					II2Service i2 = GetI2Service();
					i2.RestartProcess("viz");
					reconnectCount = 0u;
				}
			}
			catch (Exception ex)
			{
				Log.Error("Error communicating with I2Service. Can't restart engine! {0}", ex.Message);
				i2service = null;
			}
			try
			{
				Log.Debug("Scheduling Engine Reconnect in {0} seconds", Config.RenderEngineReconnectDelay);
				lock (timerLockObject)
				{
					if (reconnectTimer != null)
					{
						reconnectTimer.Stop();
						reconnectTimer = null;
					}
					DateTime shortWaitTime = DateTime.Now.AddSeconds(Config.RenderEngineReconnectDelay);
					reconnectTimer = new SingleFireTimer(shortWaitTime);
					reconnectTimer.Elapsed += delegate
					{
						Log.Debug("Attempting to reconnect to {0}", Name);
						try
						{
							VizCommandBlock vcb = new VizCommandBlock(ConnectionSessionId);
							SendVizCommands(vcb, startup: false);
						}
						catch (EngineConnectionException)
						{
						}
					};
					reconnectTimer.Start();
				}
			}
			catch (Exception ex2)
			{
				Log.Error("Could not schedule reconnect: {0}", ex2);
			}
		}

		private void InitEngine()
		{
			List<string> cmds = new List<string>();
			cmds.Add("PLAY INIT");
			cmds.Add("PLAY*MODE SET NEXT");
			cmds.Add("PLAY CLEAR");
			cmds.Add($"FEEDBACK*CLIENT ADD localhost {loadingCallbackPort}");
			cmds.Add($"FEEDBACK*COMMAND ADD localhost {loadingCallbackPort} BACKGROUND_LOADING");
			if (Config.PerformanceLoggingEnabled)
			{
				cmds.Add($"FEEDBACK*CLIENT ADD localhost {perfCallbackPort}");
				cmds.Add($"FEEDBACK*COMMAND ADD localhost {perfCallbackPort} FN");
			}
			if (Config.PerformanceMonitorEnabled)
			{
				cmds.Add("MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE SET 1");
			}
			VizCommandBlock vcb = new VizCommandBlock(cmds, waitResponse: false, 0uL);
			SendVizCommands(vcb, startup: true);
			string requiredScene = "";
			if (Config.SDEnabled)
			{
				requiredScene = "I2SDRequiredScene";
				if (Config.PerformanceMonitorEnabled)
				{
					requiredScene = "I2SDRequiredSceneDebug";
				}
			}
			else
			{
				requiredScene = "I2RequiredScene";
				if (Config.PerformanceMonitorEnabled)
				{
					requiredScene = "I2RequiredSceneDebug";
				}
			}
			cmds.Clear();
			cmds.Add($"SCENE*{requiredScene} LOAD");
			cmds.Add($"REND*1 SET_OBJECT SCENE*{requiredScene}");
			cmds.Add($"SCENE*{requiredScene}*STAGE START");
			vcb = new VizCommandBlock(cmds, waitResponse: true, 0uL);
			List<string> respList = SendVizCommands(vcb, startup: true);
			if (respList != null)
			{
				foreach (string response in respList)
				{
					if (response.Contains("ERROR"))
					{
						throw new ApplicationException($"Error loading {requiredScene}");
					}
				}
			}
			if (Config.TimeCodeDisplayEnabled)
			{
				cmds.Clear();
				cmds.Add(string.Format("SCENE*{0} LOAD", "I2TimeCodeScene"));
				cmds.Add(string.Format("REND*13 SET_OBJECT SCENE*{0}", "I2TimeCodeScene"));
				cmds.Add(string.Format("SCENE*{0}*STAGE START", "I2TimeCodeScene"));
				vcb = new VizCommandBlock(cmds, waitResponse: true, 0uL);
				List<string> rList = SendVizCommands(vcb, startup: true);
				if (rList != null)
				{
					foreach (string response2 in rList)
					{
						if (response2.Contains("ERROR"))
						{
							throw new ApplicationException(string.Format("Error loading {0}", "I2TimeCodeScene"));
						}
					}
				}
			}
			try
			{
				Log.Info("Ask Executioner for Bulletin Crawl status...");
				IExecutioner execute = GetExecutioner();
				execute.ExecuteAsync("bulletinJob(Startup=true)");
			}
			catch (Exception)
			{
				Log.Error("Error communicating with Executioner. Can't get bulletin status!");
				executioner = null;
			}
		}

		private void SendReset()
		{
			List<string> cmds = new List<string>();
			cmds.Add("MAIN SWITCH_EXTERNAL");
			cmds.Add("MAIN CLEANUP");
			if (Config.RenderPreviewEnabled)
			{
				cmds.Add($"MAIN*CONFIGURATION*VIDEO*ASPECT SET {(double)window.Width / (double)window.Height}");
				cmds.Add(string.Format("RENDERER WINDOW_OPEN_ON_PARENT 0x{0} {1} {2} ONAIR", window.Handle.ToInt64().ToString("X"), window.Width, window.Height));
				cmds.Add(string.Format("RENDERER WINDOW_REPARENT 0x{0}", window.Handle.ToInt64().ToString("X")));
				cmds.Add($"MAIN*CONFIGURATION*VIDEO*ASPECT SET {(double)window.Width / (double)window.Height}");
				cmds.Add($"RENDERER WINDOW_RESIZE {window.Width} {window.Height}");
			}
			cmds.Add("MAIN ON_AIR ON");
			cmds.Add($"{AudioDevice}*PARAMETER*Reset INVOKE");
			VizCommandBlock vcb = new VizCommandBlock(cmds, waitResponse: true, 0uL);
			List<string> respList = SendVizCommands(vcb, startup: true);
			bool mainCleanupFailed = respList[1] != "OK";
			bool windowOpenFailed = false;
			if (respList.Count > 4 && string.IsNullOrEmpty(respList[3]))
			{
				windowOpenFailed = true;
			}
			if (mainCleanupFailed || windowOpenFailed)
			{
				try
				{
					Log.Error("Can't reset engine. '{0}' Re-starting engine via I2Service!", windowOpenFailed ? "Window Open Failed" : "Background Load in progress");
					II2Service i2 = GetI2Service();
					i2.RestartProcess("viz");
				}
				catch (Exception)
				{
					Log.Error("Error communicating with I2Service. Can't restart engine!");
					i2service = null;
					throw;
				}
			}
		}

		private void ClearAllScenes()
		{
			List<string> cmds = new List<string>();
			cmds.Add("SCENE INFO");
			VizCommandBlock vcb = new VizCommandBlock(cmds, waitResponse: true, ConnectionSessionId);
			List<string> respList = SendVizCommands(vcb, startup: false);
			string resp = respList[0];
			cmds.Clear();
			MatchCollection mc = infoRegEx.Matches(resp);
			for (int ii = 0; ii < mc.Count; ii++)
			{
				string scene = mc[ii].Groups["NAME"].Value;
				int refCount = Convert.ToInt32(mc[ii].Groups["REFCOUNT"].Value);
				switch (scene)
				{
				case "I2RequiredScene":
				case "I2RequiredSceneDebug":
				case "I2SDRequiredScene":
				case "I2SDRequiredSceneDebug":
					continue;
				}
				if (refCount == 0)
				{
					cmds.Add($"SCENE*{scene} CLOSE");
					cmds.Add($"SCENE*{scene} DELETE");
				}
			}
			if (cmds.Count > 0)
			{
				vcb = new VizCommandBlock(cmds, waitResponse: false, 0uL);
				SendVizCommands(vcb, startup: true);
			}
		}

		private void BuildErrorString(List<object> data, int indent, StringBuilder sb)
		{
			foreach (object obj in data)
			{
				if (obj is string strobj)
				{
					AppendIndent(indent, sb);
					sb.AppendLine(strobj);
				}
				else if (obj is List<object> list)
				{
					BuildErrorString(list, indent + 1, sb);
				}
			}
		}

		private void AppendIndent(int indent, StringBuilder sb)
		{
			for (int i = 0; i < indent; i++)
			{
				sb.Append("   ");
			}
		}

		private List<object> ParseVizTree(string input)
		{
			List<object> result = new List<object>();
			ParseVizTree(result, input);
			return result;
		}

		private string ParseVizTree(List<object> parent, string input)
		{
			int child = input.IndexOf('{');
			int end = input.IndexOf('}');
			while (child >= 0 && child < end)
			{
				if (child > 2)
				{
					parent.Add(input.Substring(0, child - 1));
				}
				List<object> childNodes = new List<object>();
				input = ParseVizTree(childNodes, input.Substring(child + 1));
				parent.Add(childNodes);
				child = input.IndexOf('{');
				end = input.IndexOf('}');
			}
			if (end > 1)
			{
				parent.Add(input.Substring(0, end - 1));
				if (input.Length > end)
				{
					return input.Substring(end + 1);
				}
			}
			return string.Empty;
		}

		private string BuildVizCommandString(VizCommandBlock vcb)
		{
			StringBuilder sb = new StringBuilder();
			foreach (string cmd in vcb.CmdList)
			{
				string cmdString = ((!vcb.CmdNumRequired) ? $"{cmd}\0" : ((!vcb.ResponseExpected) ? $"-1 {cmd}\0" : $"{cmdNumber++} {cmd}\0"));
				sb.EnsureCapacity(sb.Length + cmdString.Length + 1);
				sb.Append(cmdString);
			}
			return sb.ToString();
		}

		private List<string> SocketSendReceive(string cmd, int cmdCount, bool readResponse, bool useCmdNumbers)
		{
			Log.Debug("Viz Command Sent: {0}", cmd);
			CmdBuffer = StringToByteArray(cmd);
			for (int bytesSent = 0; bytesSent < CmdBuffer.Length; bytesSent += sock.Send(CmdBuffer, bytesSent, CmdBuffer.Length - bytesSent, SocketFlags.None))
			{
			}
			if (!readResponse)
			{
				return null;
			}
			List<string> responses = new List<string>(cmdCount);
			int offset = 0;
			string resp = null;
			int skipCountdown = 3;
			int responsesRcvd = 0;
			while (responsesRcvd < cmdCount)
			{
				if (resp == null)
				{
					int recvBytes = sock.Receive(ReceiveBuffer, 10000, SocketFlags.None);
					resp = ByteArrayToString(ReceiveBuffer, recvBytes);
					offset = 0;
				}
				int end = -1;
				while (true)
				{
					if (resp.Length > offset + 1)
					{
						end = resp.IndexOf('\0', offset + 1);
						if (end != -1)
						{
							break;
						}
					}
					int recvBytes2 = sock.Receive(ReceiveBuffer, 10000, SocketFlags.None);
					resp += ByteArrayToString(ReceiveBuffer, recvBytes2);
				}
				string response = resp.Substring(offset, end - offset);
				offset += response.Length + 1;
				Log.Debug("Viz RAW Response responsesRcvd={0} cmdCount={1} resp.Len={2} '{3}'", responsesRcvd, cmdCount, resp.Length, resp);
				if (useCmdNumbers)
				{
					Match m = r.Match(response);
					ulong cmdCheck = ulong.Parse(m.Groups["cmdNumber"].Value);
					ulong expectedResponseNum = (ulong)((long)cmdNumber - (long)cmdCount + responsesRcvd);
					if (cmdCheck != expectedResponseNum)
					{
						if (cmdCheck <= 1 && skipCountdown > 0)
						{
							Log.Warning("SKIPPING Viz command number mismatch - expected {0}, parsed {1} from resp [{2}] resp.Length={3}", expectedResponseNum, cmdCheck, resp, resp.Length);
							skipCountdown--;
							continue;
						}
						throw new Exception($"Viz command number mismatch - expected {expectedResponseNum}, parsed {cmdCheck} from resp [{resp}] resp.Length={resp.Length}");
					}
					response = m.Groups["response"].Value;
				}
				responses.Add(response);
				responsesRcvd++;
				Log.Debug("Viz Response = {0}", response);
			}
			return responses;
		}

		[MethodImpl(MethodImplOptions.Synchronized)]
		private List<string> SendVizCommands(VizCommandBlock vcb, bool startup)
		{
			bool success = false;
			ulong currentId = ConnectionSessionId;
			if (vcb.SessionId != 0 && vcb.SessionId != currentId)
			{
				Log.Warning("The connection session id does not match. Request = {0} Current = {1}", vcb.SessionId, currentId);
				throw new EngineConnectionException();
			}
			try
			{
				if (!startup && sock == null)
				{
					Connect();
				}
				if (sock == null)
				{
					Log.Debug("Connect failed: {0}", vcb.CmdList[0]);
					throw new EngineConnectionException();
				}
				if (vcb.Type == VizCommandBlock.CommandBlockType.Connect)
				{
					success = true;
					return null;
				}
				string cmdString = BuildVizCommandString(vcb);
				List<string> responses = SocketSendReceive(cmdString, vcb.CmdList.Count, vcb.ResponseExpected, vcb.CmdNumRequired);
				if (vcb.Type == VizCommandBlock.CommandBlockType.Load)
				{
					string loadResp = responses[0];
					if (loadResp == "OK - already loaded!")
					{
						Log.Debug("Item already loaded.");
						success = true;
						return null;
					}
					if (loadResp != "OK" && loadResp != "OK - already waiting in background loading queue!")
					{
						success = false;
						return null;
					}
					bool started = false;
					byte[] buff = new byte[1024];
					int recvBytes = 0;
					DateTime timeout = DateTime.UtcNow.AddMilliseconds(Config.SceneLoadTimeout * 1000);
					DateTime start = DateTime.UtcNow;
					while (true)
					{
						int left = (int)(timeout - DateTime.UtcNow).TotalMilliseconds;
						if (left <= 0)
						{
							throw new TimeoutException("background load timeout");
						}
						callbackSocket.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReceiveTimeout, left);
						recvBytes = callbackSocket.Receive(buff, 0, buff.Length, SocketFlags.None);
						string fullResp = ByteArrayToString(buff, recvBytes);
						string trimmedRresp = fullResp.Remove(fullResp.IndexOf('\0'));
						Log.Debug("SendBackgroundCmd received '{0}'", trimmedRresp);
						if (fullResp.Length > trimmedRresp.Length + 1)
						{
							Log.Warning("SendBackgroundCmd received before cleanup'{0}' len={1}", fullResp, fullResp.Length);
							Log.Warning("SendBackgroundCmd received after  cleanup'{0}' len={1}", trimmedRresp, trimmedRresp.Length);
						}
						if (trimmedRresp.StartsWith("BACKGROUND BEGIN "))
						{
							string scene = trimmedRresp.Substring(17);
							started = ((scene == vcb.VizPath) ? true : false);
						}
						else if (started && trimmedRresp.StartsWith("BACKGROUND END "))
						{
							break;
						}
					}
					DateTime end = DateTime.UtcNow;
					TimeSpan ts = end - start;
					Log.Debug("SendBackgroundCmd Load Time: {0}", ts.ToString());
					string cmd = $"BACKGROUND*REPORT GET {vcb.VizPath} REMOVE";
					VizCommandBlock block = new VizCommandBlock(cmd, waitResponse: true, ConnectionSessionId);
					cmdString = BuildVizCommandString(block);
					loadResp = SocketSendReceive(cmdString, 1, readResponse: true, useCmdNumbers: true)[0];
					List<object> data = ParseVizTree(loadResp);
					if (data.Count > 1 && data[1] is List<object>)
					{
						List<object> errors = (List<object>)data[1];
						if (errors.Count > 0 && errors[0] is List<object>)
						{
							StringBuilder errstr = new StringBuilder();
							BuildErrorString(errors, 0, errstr);
							Log.Error("Scene {0} errors: {1}", vcb.VizPath, errstr.ToString());
						}
					}
					success = true;
					return null;
				}
				success = true;
				return responses;
			}
			catch (Exception ex)
			{
				Log.Error("SendVizCommands Error: {0}", ex.ToString());
				return null;
			}
			finally
			{
				if (!success)
				{
					if (startup)
					{
						throw new EngineConnectionException();
					}
					Close();
					ScheduleReconnect();
					throw new EngineConnectionException();
				}
			}
		}

		private II2Service GetI2Service()
		{
			if (i2service == null)
			{
				Log.Info("establishing connection to I2Service...");
				ChannelFactory<II2Service> factory = new ChannelFactory<II2Service>(new NetTcpBinding(), Config.I2Service.RemotingUri);
				i2service = factory.CreateChannel();
			}
			return i2service;
		}

		private IExecutioner GetExecutioner()
		{
			if (executioner == null)
			{
				Log.Info("establishing connection to Executioner...");
				ChannelFactory<IExecutioner> factory = new ChannelFactory<IExecutioner>(new NetTcpBinding(), Config.Executioner.RemotingUri);
				executioner = factory.CreateChannel();
			}
			return executioner;
		}

		private static byte[] StringToByteArray(string str)
		{
			ASCIIEncoding encoding = new ASCIIEncoding();
			return encoding.GetBytes(str);
		}

		private static string ByteArrayToString(byte[] array, int count)
		{
			ASCIIEncoding enc = new ASCIIEncoding();
			return enc.GetString(array, 0, count);
		}

		private VizConnection()
		{
			if (Config.RenderPreviewEnabled)
			{
				window = new VizOnAirPreview();
			}
		}
	}
}
