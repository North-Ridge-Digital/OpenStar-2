using System.Collections.Generic;
using System.IO;
using System.ServiceModel;
using System.Threading;
using System;
using TWC.I2.Common;
using TWC.I2.Executioner.WCF;
using TWC.I2.JobFactory;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.I2.Executioner
{
	public class ExecutionerApp : I2App
	{
		private WCFTask wcf;

		public static ExecutionerApp Instance => (ExecutionerApp)I2App.instance;

		public JobProcessor Processor { get; private set; }

		protected override void Setup(string[] args)
		{
			base.LogFileName = "Executioner";
			base.RemotingPort = "13003";
			base.Setup(args);
			Config.LoadConfigFile(Path.Combine(Config.ConfigRoot, "I2AppConfig.xml"));
			Processor = new JobProcessor("Executioner.Main");
			NetTcpBinding netTcpBinding = new NetTcpBinding();
			netTcpBinding.ReceiveTimeout = TimeSpan.MaxValue;
			netTcpBinding.SendTimeout = TimeSpan.MaxValue;
			netTcpBinding.OpenTimeout = TimeSpan.FromMinutes(10.0);
			netTcpBinding.CloseTimeout = TimeSpan.FromMinutes(10.0);
			NetTcpBinding binding = netTcpBinding;
			wcf = new WCFTask(typeof(ExecutionerWCFService), typeof(IExecutioner), Config.Executioner.RemotingUri, binding);
			List<string> list = new List<string>();
			list.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "TWC.Executioner.exe"));
			list.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "TWC.I2FSharpLib.dll"));
			List<string> assemblyList = list;
			JobTypeFactoryReflection factory1 = new JobTypeFactoryReflection(assemblyList);
			Processor.AddJobFactory(factory1);
			JobFuncFactoryReflection factory2 = new JobFuncFactoryReflection(assemblyList);
			Processor.AddJobFactory(factory2);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.Admin), ThreadPriority.AboveNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.Heartbeat), ThreadPriority.Normal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.HighPriority), ThreadPriority.Normal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.HighPriorityData), ThreadPriority.Normal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.HighPriorityImage), ThreadPriority.Normal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.RoutineData), ThreadPriority.BelowNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.Command), ThreadPriority.BelowNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.RoutineImage), ThreadPriority.BelowNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.Status), ThreadPriority.BelowNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.BackChannel), ThreadPriority.BelowNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.StarBundle), ThreadPriority.BelowNormal);
			Processor.AddJobQueue(Enum.GetName(typeof(TWC.I2.JobFactory.JobQueue), TWC.I2.JobFactory.JobQueue.Background), ThreadPriority.Lowest);
			base.TaskManager.StartTask(Processor);
			base.TaskManager.StartTask(wcf);
			Processor.EnqueueJob("clearANF()");
			Processor.EnqueueJob("bulletinJob(Startup=True)");
			Processor.EnqueueJob("headlineJob()");
		}

		protected override void Stop()
		{
			Log.Debug("Disposing Board Instance");
			BoardInstance.DisposeInstance();
			base.Stop();
		}
	}
}
