using System;
using TWC.Util.JobProcessor.Jobs;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;

namespace TWC.I2.RenderController
{
	public class RenderControllerJob : PropertyParamsJob
	{

		public RenderControllerJob()
		{
			enqueueTime = DateTime.UtcNow;
		}
		private DateTime enqueueTime;

		private string renderControllerFile;

		public string RenderControllerFile
		{
			get
			{
				return renderControllerFile;
			}
			set
			{
				renderControllerFile = value;
			}
		}

		public override void Run(JobContext context)
		{
			Log.Info("Processing render control document {0}", renderControllerFile);
			RenderControl.Instance.ProcessDoc(renderControllerFile, enqueueTime);
		}
	}
}
