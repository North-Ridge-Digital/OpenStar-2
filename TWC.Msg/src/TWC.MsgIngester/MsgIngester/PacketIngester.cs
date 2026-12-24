using System.Collections.Generic;
using System.IO;
using System.Net.Sockets;
using System.Net;
using System.Runtime.InteropServices;
using System.ServiceModel;
using System;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Msg;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using TWC.Util.Performance;
using TWC.Util.Task;

namespace TWC.I2.MsgIngester
{
	public class PacketIngester : AbstractTask
	{

		public IPAddress SrcAddr { get; set; }

		public int MulticastPort { get; set; }

		public bool MulticastEnabled { get; set; }

		public bool PriorityIngester { get; set; }

		public PacketIngester(string workDir, int port, bool priority)
			: this(workDir, IPAddress.Any, port, joinMcastGroup: false, null, priority)
		{
			OnMessageReceived = DefaultOnMessageRecieved;
		}

		public PacketIngester(string workDir, int port, OnMessageReceivedEvent onMessageRecieved)
			: this(workDir, IPAddress.Any, port, joinMcastGroup: false, onMessageRecieved)
		{
		}
		public delegate void OnMessageReceivedEvent(string path);

		private const int MaxCullCnt = 10;

		private const int SocketRecvBuffSize = 5242880;

		private readonly string workDir;

		private IPAddress ipAddr;

		private IMsgProcessor msgProcessor;

		private IPEndPoint ipEndPoint;

		private UdpClient udpClient;

		private readonly Dictionary<uint, MessageInfo> msgMap = new Dictionary<uint, MessageInfo>();

		private uint packetCnt;

		private static readonly TimeSpan MaxTimeBetweenPkts = TimeSpan.FromMinutes(20.0);

		private static readonly TimeSpan CullMsgTimeout = TimeSpan.FromMinutes(5.0);

		public uint PacketCntCullThreshold { get; set; }

		public OnMessageReceivedEvent OnMessageReceived { private get; set; }

		public string MulticastAddress
		{
			get
			{
				return ipAddr.ToString();
			}
			set
			{
				ipAddr = IPAddress.Parse(value);
			}
		}

		public string IfAddress
		{
			get
			{
				return IfAddr.ToString();
			}
			set
			{
				IfAddr = IPAddress.Parse(value);
			}
		}

		public IPAddress IfAddr { get; set; }

		public string SrcAddress
		{
			get
			{
				return SrcAddr.ToString();
			}
			set
			{
				SrcAddr = IPAddress.Parse(value);
			}
		}

		public override void Start()
		{
			base.Start();
			SignalStart();
			Log.Info("Listening on {0}:{1}", ipAddr, MulticastPort);
			Listen(ipAddr, MulticastPort, MulticastEnabled);
		}

		public override void Stop()
		{
			base.Stop();
			if (udpClient != null)
			{
				lock (udpClient)
				{
					udpClient.Close();
				}
			}
			SignalStop();
		}

		private void Listen(IPAddress ipaddr, int port, bool joinMcastGroup)
		{
			ipEndPoint = new IPEndPoint(ipaddr, port);
			udpClient = new UdpClient();
			udpClient.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, optionValue: true);
			IPEndPoint localEp = new IPEndPoint(IfAddr ?? IPAddress.Any, port);
			udpClient.Client.Bind(localEp);
			if (joinMcastGroup)
			{
				if (IfAddr == null)
				{
					udpClient.JoinMulticastGroup(ipaddr, 64);
				}
				else
				{
					Socket s = udpClient.Client;
					if (SrcAddr == null)
					{
						byte[] joinPrms = new byte[8];
						ipaddr.GetAddressBytes().CopyTo(joinPrms, 0);
						IfAddr.GetAddressBytes().CopyTo(joinPrms, 4);
						s.SetSocketOption(SocketOptionLevel.IP, SocketOptionName.AddMembership, joinPrms);
					}
					else
					{
						byte[] joinPrms2 = new byte[12];
						ipaddr.GetAddressBytes().CopyTo(joinPrms2, 0);
						SrcAddr.GetAddressBytes().CopyTo(joinPrms2, 4);
						IfAddr.GetAddressBytes().CopyTo(joinPrms2, 8);
						s.SetSocketOption(SocketOptionLevel.IP, SocketOptionName.AddSourceMembership, joinPrms2);
					}
				}
			}
			udpClient.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReceiveBuffer, 5242880);
			udpClient.BeginReceive(Receive, null);
		}

		private void Receive(IAsyncResult ar)
		{
			if (base.IsStopCalled)
			{
				return;
			}
			lock (udpClient)
			{
				try
				{
					byte[] buff = udpClient.EndReceive(ar, ref ipEndPoint);
					ProcessPacket(buff);
				}
				catch (Exception ex)
				{
					Log.Error("unhandled exception: {0}", ex);
				}
				udpClient.BeginReceive(Receive, null);
			}
		}

		private unsafe void ProcessPacket(byte[] buff)
		{
			int pHdrLen = sizeof(DgPacket.PacketHeader);
			int buffOffset = 0;
			bool completionPacket = false;
			DgPacket.PacketHeader phdr = default(DgPacket.PacketHeader);
			CopyTo((IntPtr)(&phdr), ref buff, ref buffOffset, pHdrLen);
			DgPacket.MakeHostByteOrder(ref phdr);
			Log.Debug("received packet {0}:{1}:{2}", phdr.msgId, phdr.segNum, phdr.pktNum);
			try
			{
				PerformanceCounterInterface counter = new PerformanceCounterInterface();
				string counterName = string.Format(Config.PerfCtLastMsgIngesterPacketReceived, base.Name);
				counter.ResetET(counterName, Config.PerfCtI2ClientCategory);
			}
			catch
			{
			}
			MessageInfo msgInfo = GetMessageInfo(phdr);
			try
			{
				msgInfo.lastPacketTime = DateTime.Now;
				if (msgInfo.complete)
				{
					Log.Debug("received packet for already completed msg {0}; ignoring", phdr.msgId);
					return;
				}
				completionPacket = (phdr.flags & DgPacket.Flags.Completed) != 0;
				if (completionPacket)
				{
					EventLogger.LogEvent(new MessageCompleteEvent(phdr.msgId, timeout: false, msgInfo.pcktCnt));
					ProcessMessage(msgInfo, phdr.msgId, success: true);
				}
				else if (phdr.pktNum == 0)
				{
					ProcessHeaderPacket(msgInfo, buff, ref buffOffset);
				}
				else
				{
					StorePacketPayload(msgInfo.payloadStream, phdr.pktNum, buff, buffOffset);
				}
			}
			catch (Exception ex)
			{
				Log.Warning("error while processing packet for message {0}; aborting the message: {1}\n{2}", phdr.msgId, ex, ex.StackTrace);
				EventLogger.LogEvent(new MessageCompleteEvent(phdr.msgId, timeout: true, msgInfo.pcktCnt));
				if (!completionPacket)
				{
					Log.Warning("Error '{0}' forced close of {1}", ex.Message, msgInfo.payloadStream.Name);
					ProcessMessage(msgInfo, phdr.msgId, success: false);
				}
			}
			finally
			{
				if (packetCnt++ > PacketCntCullThreshold)
				{
					packetCnt = 0u;
					Cull();
				}
			}
		}

		private unsafe static void ProcessHeaderPacket(MessageInfo msgInfo, byte[] buff, ref int buffOffset)
		{
			int mHdrLen = sizeof(DgPacket.MessageHeader);
			msgInfo.hdrOpt = new MessageHeaderOpt();
			fixed (DgPacket.MessageHeader* p = &msgInfo.hdrOpt.msgHdr)
			{
				CopyTo((IntPtr)p, ref buff, ref buffOffset, mHdrLen);
			}
			DgPacket.MakeHostByteOrder(ref msgInfo.hdrOpt.msgHdr);
			if (msgInfo.hdrOpt.msgHdr.msgType != DgPacket.MsgType.I2)
			{
				DisposeMessageInfo(msgInfo);
				return;
			}
			int sHdrLen = sizeof(DgPacket.SegmentHeader);
			DgPacket.SegmentHeader shdr = default(DgPacket.SegmentHeader);
			CopyTo((IntPtr)(&shdr), ref buff, ref buffOffset, sHdrLen);
			DgPacket.MakeHostByteOrder(ref shdr);
			msgInfo.pcktCnt = shdr.pktCount;
		}

		private static void StorePacketPayload(Stream stream, uint pktNum, byte[] buff, int buffOffset)
		{
			int payloadLen = buff.Length - buffOffset;
			if (payloadLen >= 1)
			{
				long offset = (pktNum - 1) * 1405;
				stream.Seek(offset, SeekOrigin.Begin);
				stream.Write(buff, buffOffset, payloadLen);
			}
		}

		private void ProcessMessage(MessageInfo msgInfo, uint msgId, bool success)
		{
			string msgFile = string.Empty;
			try
			{
				msgInfo.payloadStream.Close();
				msgFile = Path.ChangeExtension(msgInfo.payloadStream.Name, ".i2m");
				MoveFile(msgInfo.payloadStream.Name, msgFile);
				EventLogger.LogEvent(new FileTransferEvent(msgFile, success, msgId));
				SignalOnMessageRecieved(msgFile);
			}
			catch (Exception ex)
			{
				Log.Warning("error completing processing of message {0}: {1}", msgId, ex);
				EventLogger.LogEvent(new FileTransferEvent(msgFile, success: false, msgId));
			}
			finally
			{
				DisposeMessageInfo(msgInfo);
			}
		}

		private MessageInfo GetMessageInfo(DgPacket.PacketHeader phdr)
		{
			if (!msgMap.TryGetValue(phdr.msgId, out var msg))
			{
				msg = new MessageInfo();
				msgMap[phdr.msgId] = msg;
				OpenPayloadFile(msg, phdr);
			}
			return msg;
		}

		private void SignalOnMessageRecieved(string fname)
		{
			if (OnMessageReceived != null)
			{
				try
				{
					OnMessageReceived(fname);
				}
				catch (Exception ex)
				{
					Log.Error("error processing message file {0}: {1}", fname, ex.Message);
				}
			}
		}

		private void DefaultOnMessageRecieved(string fname)
		{
			try
			{
				IMsgProcessor proxy = GetMsgProcessorProxy();
				if (PriorityIngester)
				{
					Log.Info("ProcessHighPriorityMsg(\"{0}\")", fname);
					proxy.ProcessHighPriorityMsg(fname);
				}
				else
				{
					Log.Info("ProcessMsg(\"{0}\")", fname);
					proxy.ProcessMsg(fname);
				}
			}
			catch (Exception)
			{
				RemoveMsgProcessorProxy();
				throw;
			}
		}

		private static void DisposeMessageInfo(MessageInfo msgInfo)
		{
			msgInfo.complete = true;
			msgInfo.completeTime = DateTime.Now;
			msgInfo.payloadStream.Close();
			File.Delete(msgInfo.payloadStream.Name);
			msgInfo.payloadStream = null;
			msgInfo.hdrOpt = null;
		}

		private void OpenPayloadFile(MessageInfo msgInfo, DgPacket.PacketHeader phdr)
		{
			string payloadFileName = $"{workDir}\\msg-{phdr.msgId}.payload";
			msgInfo.payloadStream = new FileStream(payloadFileName, FileMode.Create, FileAccess.ReadWrite, FileShare.Read);
		}

		private static void MoveFile(string src, string dst)
		{
			if (File.Exists(dst))
			{
				File.Delete(dst);
			}
			File.Move(src, dst);
		}

		private static void CopyTo(IntPtr ptr, ref byte[] buf, ref int offset, int cnt)
		{
			Marshal.Copy(buf, offset, ptr, cnt);
			offset += cnt;
		}

		private void Cull()
		{
			DateTime now = DateTime.Now;
			uint cullCnt = 0u;
			List<uint> rmIds = new List<uint>();
			foreach (KeyValuePair<uint, MessageInfo> kvp in msgMap)
			{
				if (++cullCnt > 10)
				{
					break;
				}
				uint msgId = kvp.Key;
				MessageInfo msgInfo = kvp.Value;
				if (msgInfo.complete)
				{
					if (now - msgInfo.lastPacketTime > CullMsgTimeout)
					{
						rmIds.Add(msgId);
					}
					continue;
				}
				TimeSpan expireTimeout = ((msgInfo.hdrOpt == null || msgInfo.hdrOpt.msgHdr.msgTimeOut == 0) ? MaxTimeBetweenPkts : TimeSpan.FromSeconds(msgInfo.hdrOpt.msgHdr.msgTimeOut));
				if (now - msgInfo.lastPacketTime > expireTimeout)
				{
					Log.Info("expiring msg {0} after {1} idle time", msgId, expireTimeout);
					EventLogger.LogEvent(new MessageCompleteEvent(msgId, timeout: true, msgInfo.pcktCnt));
					ProcessMessage(msgInfo, msgId, success: true);
				}
			}
			foreach (uint id in rmIds)
			{
				msgMap.Remove(id);
			}
		}

		private IMsgProcessor GetMsgProcessorProxy()
		{
			if (msgProcessor == null)
			{
				ChannelFactory<IMsgProcessor> factory = new ChannelFactory<IMsgProcessor>(new NetTcpBinding(), Config.MsgProcessor.RemotingUri);
				msgProcessor = factory.CreateChannel();
			}
			return msgProcessor;
		}

		private void RemoveMsgProcessorProxy()
		{
			msgProcessor = null;
		}

		public PacketIngester(string workDir, IPAddress ipaddr, int port, bool joinMcastGroup = false, OnMessageReceivedEvent onMessageReceived = null, bool priority = false, IPAddress ifAddr = null, IPAddress srcAddr = null)
		{
			PacketCntCullThreshold = 5120u;
			this.workDir = workDir;
			Directory.CreateDirectory(workDir);
			ipAddr = ipaddr;
			IfAddr = ifAddr;
			SrcAddr = srcAddr;
			MulticastPort = port;
			MulticastEnabled = joinMcastGroup;
			OnMessageReceived = onMessageReceived;
			PriorityIngester = priority;
		}
	}
}
