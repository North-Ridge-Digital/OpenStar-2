using System.IO;
using System;
using TWC.I2.MsgEncode.FEC;
using TWC.I2.MsgEncode.ProcessingSteps;
using TWC.I2.MsgEncode;
using TWC.I2.MsgProcessor.MsgDecoders;
using TWC.I2.Util;
using TWC.Util.JobProcessor.Jobs;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;

namespace TWC.I2.MsgProcessor
{
	public class MsgProcessorJob : PropertyParamsJob
	{
		private readonly MsgContext msgContext;

		private MsgDecoder msgDecoder;

		public string MsgFile { get; set; }

		public MsgProcessorJob(MsgContext msgContext)
		{
			this.msgContext = msgContext;
		}

		public override void Run(JobContext context)
		{
			try
			{
				Log.Debug("processing {0}...", MsgFile);
				base.Run(context);
				string tempDir = Path.Combine(Config.VolatileRoot, "FECDecoder");
				if (!Directory.Exists(tempDir))
				{
					Directory.CreateDirectory(tempDir);
				}
				if (!FecDecoder.DecodeFile(1405, MsgFile, tempDir))
				{
					Log.Error("too much packet loss to rebuild file: {0}", MsgFile);
					return;
				}
				msgContext.QueueProperties = context.QueueProperties;
				msgDecoder = new MsgDecoder();
				msgDecoder.UpdateDecodeChain(new IMsgDecodeStep[7]
				{
					new GzipMsgEncoderDecoder(),
					new ExecMsgDecodeStep(msgContext),
					new CheckHeadendIdMsgDecodeStep(msgContext),
					new CheckStarFlagsDecodeStep(msgContext),
					new TransferIdMsgDecodeStep(msgContext),
					new MsgDecryptStep(),
					new SplitMsgStep(msgDecoder)
				});
				MsgFile = msgDecoder.Decode(MsgFile);
			}
			catch (Exception ex)
			{
				Log.Error("error processing file: {0}, {1}", MsgFile, ex.Message);
				Log.Debug(ex);
			}
		}
	}
}
