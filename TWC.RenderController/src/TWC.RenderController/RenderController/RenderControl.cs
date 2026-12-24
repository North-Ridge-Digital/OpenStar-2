using System.IO;
using System.Runtime.CompilerServices;
using System.Xml;
using System;
using TWC.I2.RenderController.RemoteRenderProducer;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.RenderController.Viz;
using TWC.I2.Util;
using TWC.SE.Util;
using TWC.Util.JobProcessor.JobFactories;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;
using TWC.Util.Task;
using TWC.Util;

namespace TWC.I2.RenderController
{
	public class RenderControl : AbstractTask
	{
		private static object locker = new object();

		private static RenderControl instance;

		private PlaylistManager plm;

		private TWC.I2.RenderController.RemoteRenderProducer.RemoteRenderProducer remoteRenderProducer;

		private JobProcessor processor = new JobProcessor();

		private TaskManager taskManager = new TaskManager();

		private static readonly string queueName = "RenderController";

		private static readonly string workReq = "processDoc";

		public static RenderControl Instance => instance;

		public static object Locker => locker;

		public override void Start()
		{
			instance = this;
			base.Start();
			plm = PlaylistManager.Init(new VizEngine());
			Log.Info("RenderController Started");
			SignalStart();
			taskManager.StartTask(processor);
		}

		public override void Stop()
		{
			taskManager.StopTask(processor);
			lock (Locker)
			{
				instance = null;
			}
			base.Stop();
			SignalStop();
		}

		public Playlist GetPlaylist(string id)
		{
			return plm.GetPlaylist(id);
		}

		public bool PlaylistRunning => plm.PlaylistRunning;

		[MethodImpl(MethodImplOptions.Synchronized)]
		private void ProcessDoc(XmlDocument doc, DateTime queueTime)
		{
			XmlElement root = doc.DocumentElement;
			bool noRenderingEngine = remoteRenderProducer != null;
			try
			{
				foreach (XmlElement e in root.SelectNodes("LoadPlaylist|RunPlaylist|CancelPlaylist|UnloadPlaylist|UpdateVizDpFiles|ParsePlaylist"))
				{
					string id = XmlUtil.GetAttr(e, "id");
					switch (e.Name)
					{
					case "LoadPlaylist":
						plm.LoadPlaylist(id, e, noRenderingEngine);
						break;
					case "RunPlaylist":
						plm.RunPlaylist(id, e, noRenderingEngine);
						break;
					case "CancelPlaylist":
						plm.CancelPlaylist(id, e);
						break;
					case "UnloadPlaylist":
						plm.UnloadPlaylist(id, e);
						break;
					case "UpdateVizDpFiles":
						plm.UpdateVizDpFiles(id, e);
						break;
					case "ParsePlaylist":
						plm.LoadPlaylist(id, e, noRenderingEngine: true);
						break;
					}
				}
			}
			finally
			{
				if (remoteRenderProducer != null)
				{
					remoteRenderProducer.ProcessDoc(doc, queueTime);
				}
			}
		}

		public void EnqueueDoc(string xmlFile)
		{
			try
			{
				WorkRequest wr = new WorkRequest();
				wr.JobName = workReq;
				wr.Parameters["RenderControllerFile"] = xmlFile;
				processor.Enqueue(wr);
			}
			catch (Exception ex)
			{
				Log.Error("error enqueueing file: {0}, {1}\n{2}", xmlFile, ex.Message, ex);
			}
		}

		public bool PlaylistActive(string id)
		{
			return plm.PlaylistActive(id);
		}

		public void ProcessDoc(string xmlFile)
		{
			ProcessDoc(xmlFile, DateTime.UtcNow);
		}

		public void ProcessDoc(string xmlFile, DateTime queueTime)
		{
			XmlDocument doc = null;
			try
			{
				doc = SETools.LoadXmlDocument(xmlFile, Path.Combine(Config.XmlSchemaRoot, "Playlist.xsd"));
				ProcessDoc(doc, queueTime);
			}
			catch (Exception ex)
			{
				Log.Error("Error processing RenderControl document {0}. Reason: {1}", xmlFile, ex);
			}
		}

		public RenderControl()
		{
			if (Config.RemoteRender != null)
			{
				XmlNode enabledNode = Config.RemoteRender.SelectSingleNode("Producer");
				if (enabledNode != null && enabledNode.InnerText == "true")
				{
					remoteRenderProducer = new TWC.I2.RenderController.RemoteRenderProducer.RemoteRenderProducer(Config.RemoteRender);
				}
			}
			processor.AddJobQueue(queueName);
			JobTypeFactoryDictionary factory = new JobTypeFactoryDictionary { 
			{
				workReq,
				queueName,
				typeof(RenderControllerJob)
			} };
			processor.AddJobFactory(factory);
		}
	}
}
