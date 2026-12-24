using System.IO;
using System;

namespace TWC.I2.MsgIngester
{
	public class MessageInfo
	{
		public MessageHeaderOpt hdrOpt;

		public string workDir;

		public FileStream payloadStream;

		public uint pcktCnt;

		public DateTime lastPacketTime;

		public bool complete;

		public DateTime completeTime;
	}
}
