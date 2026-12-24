using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.RenderController.Viz.DataRef;
using TWC.I2.Util;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizEngine : IRenderingEngine
	{

		public VizEngine()
		{
			vc = VizConnection.Instance();
		}

		~VizEngine()
		{
			if (vc != null)
			{
				vc.Close();
			}
		}
		private VizConnection vc;

		public string Name => vc.Name;

		public string DataDevice => vc.DataDevice;

		public string AudioDevice => vc.AudioDevice;

		public ulong ConnectionSessionId => vc.ConnectionSessionId;

		public void ForceConnect()
		{
			vc.SendForceConnect();
		}

		public void LoadPlaylist(Playlist p)
		{
			p.Load();
		}

		public void RunPlaylist(Playlist p, DateTimeFrames startTime, long startDelay)
		{
			p.Run(startTime, startDelay);
		}

		public void CancelPlaylist(Playlist p)
		{
			p.Cancel();
			p.Unload();
		}

		public void CancelPlaylist(Playlist p, DateTimeFrames cancelTime)
		{
			p.Cancel(cancelTime);
		}

		public void UnloadPlaylist(Playlist p)
		{
			p.Unload();
		}

		public bool IsUpdateAllowed(Playlist p1, Playlist p2)
		{
			foreach (Window w in p1.WindowList)
			{
				if (!Config.RenderLayerUpdateList.Contains(w.Id))
				{
					return false;
				}
			}
			return (VizPlaylist)p1 == (VizPlaylist)p2;
		}

		public Playlist PlaylistFactory(string id, long duration, ulong sessionId)
		{
			return new VizPlaylist(id, duration, sessionId);
		}

		public Window WindowFactory(string id, string transition, string scrollWindow, bool immediateReplace)
		{
			return new VizWindow(id, transition, scrollWindow, immediateReplace);
		}

		public Scene SceneFactory(string id, string path, string displayName, string displayBucket, string displayIcon, bool hideInTransition)
		{
			return new VizScene(displayName, displayBucket, displayIcon, id, path, hideInTransition);
		}

		public DataReference DataReferenceFactory(string name, string type, string key, string template)
		{
			string[] parts = name.Split('.');
			if (parts.Length != 4)
			{
				throw new ApplicationException($"Invalid DataReference Name '{name}'. It must have four parts.");
			}
			string vizType = parts[0];
			DataReference dr = null;
			dr = vizType switch
			{
				"DataObject" => new VizDataObject(name, type, key, template), 
				"DataImage" => new VizDataImage(name, type, key, template), 
				"Data3DObject" => new VizData3DObject(name, type, key, template), 
				"DataText" => new VizDataText(name, type, key, template), 
				"DataTable" => new VizDataTable(name, type, key, template), 
				"ImageClip" => new VizImageClip(name, type, key, template), 
				"CWMClient" => new VizCWMClient(name, type, key, template), 
				"MoViz" => new VizMoViz(name, type, key, template), 
				"PlaylistScroller" => new VizPlaylistScrollerRef(name, type, key, template), 
				"ExternalImage" => new VizExternalImage(name, type, key, template), 
				"DesignAutoLayout" => new VizDesignAutoLayout(name, type, key, template), 
				"SingleClipAudio" => new VizSingleClipAudio(name, type, key, template), 
				"MultipleClipAudio" => new VizMultipleClipAudio(name, type, key, template), 
				_ => null, 
			};
			if (dr == null)
			{
				throw new ApplicationException($"Unknown DataReference Type '{vizType}'. Cannot process DataReference '{name}'.");
			}
			return dr;
		}
	}
}
