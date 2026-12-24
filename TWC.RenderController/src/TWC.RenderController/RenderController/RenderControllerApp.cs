using System.IO;
using System.ServiceModel;
using System.Threading;
using System;
using TWC.I2.RenderController.WCF;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.SE.Util.Zip;
using TWC.Util.Task;

namespace TWC.I2.RenderController
{
	public sealed class RenderControllerApp : I2App
	{
		private RenderControl renderControl;

		private WCFTask wcf;

		public RenderControllerApp()
			: base(useEventLoop: true)
		{
		}

		protected override void Setup(string[] args)
		{
			string remoteRenderFile = null;
			if (args.Length == 1 && File.Exists(args[0]) && !args[0].ToLower().EndsWith("i2appconfig.xml"))
			{
				remoteRenderFile = args[0];
				args = new string[2] { "/c", "Config\\I2AppConfig.xml" };
			}
			base.LogFileName = "RenderController";
			base.RemotingPort = "13001";
			base.Setup(args);
			renderControl = new RenderControl();
			NetTcpBinding binding = new NetTcpBinding();
			binding.ReceiveTimeout = TimeSpan.MaxValue;
			wcf = new WCFTask(typeof(RenderControllerWCFService), typeof(IRenderController), Config.RenderController.RemotingUri, binding);
			base.TaskManager.StartTask(renderControl);
			base.TaskManager.StartTask(wcf);
			if (remoteRenderFile == null)
			{
				return;
			}
			if (Path.GetExtension(remoteRenderFile) == ".zip")
			{
				using ZipUtility zip = new ZipUtility(remoteRenderFile);
				zip.ExtractAll("C:\\");
				renderControl.ProcessDoc("C:\\playlist.xml");
			}
			else if (Path.GetExtension(remoteRenderFile) == ".xml")
			{
				renderControl.ProcessDoc(remoteRenderFile);
			}
			while (renderControl.PlaylistRunning)
			{
				Thread.Sleep(1000);
			}
			base.TaskManager.StopAllTasks();
		}

		protected override void Shutdown()
		{
			base.Shutdown();
			TSIIBoard.Instance.Shutdown();
		}
	}
}
