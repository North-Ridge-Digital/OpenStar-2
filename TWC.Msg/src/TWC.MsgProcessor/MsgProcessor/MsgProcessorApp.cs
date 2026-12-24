using System.ServiceModel;
using System;
using TWC.I2.MsgProcessor.WCF;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.JobProcessor.JobFactories;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.I2.MsgProcessor
{
	public class MsgProcessorApp : I2App
	{
		private static readonly string HighPriQueueName = "HighPriority";

		private static readonly string RoutineQueueName = "Routine";

		private static readonly string ProcHighPriMsgWorkReq = "processHighPriMsg";

		private static readonly string ProcRoutineMsgWorkReq = "processMsg";

		private WCFTask wcf;

		private JobProcessor processor;

		public static MsgProcessorApp Instance => (MsgProcessorApp)I2App.instance;

		public void Process(string path, bool highPriority)
		{
			try
			{
				WorkRequest workRequest = new WorkRequest();
				workRequest.JobName = (highPriority ? "processHighPriMsg" : "processMsg");
				WorkRequest wr = workRequest;
				wr.Parameters["MsgFile"] = path;
				Log.Debug("Process(path=\"{0}\", highPri={1})", path, highPriority);
				processor.Enqueue(wr);
			}
			catch (Exception ex)
			{
				Log.Error("error enqueueing msg file: {0}, {1}\n{2}", path, ex.Message, ex);
			}
		}

		protected override void Setup(string[] args)
		{
			base.LogFileName = "MsgProcessor";
			base.RemotingPort = "13005";
			base.Setup(args);
			processor = new JobProcessor();
			processor.AddJobQueue(HighPriQueueName);
			processor.AddJobQueue(RoutineQueueName);
			JobTypeFactoryDictionary factory = new JobTypeFactoryDictionary();
			factory.Add(ProcHighPriMsgWorkReq, HighPriQueueName, typeof(MsgProcessorJob), new MsgContext());
			factory.Add(ProcRoutineMsgWorkReq, RoutineQueueName, typeof(MsgProcessorJob), new MsgContext());
			processor.AddJobFactory(factory);
			base.TaskManager.StartTask(processor);
			NetTcpBinding binding = new NetTcpBinding();
			binding.ReceiveTimeout = TimeSpan.MaxValue;
			wcf = new WCFTask(typeof(MsgProcessorWCFService), typeof(IMsgProcessor), Config.MsgProcessor.RemotingUri, binding);
			base.TaskManager.StartTask(wcf);
		}
	}
}
