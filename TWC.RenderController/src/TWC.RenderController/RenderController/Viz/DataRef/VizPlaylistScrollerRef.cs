using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	internal class VizPlaylistScrollerRef : VizDataReference
	{
		public VizPlaylistScrollerRef(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizPlaylistScrollerRef(VizPlaylistScrollerRef v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizPlaylistScrollerRef(this);
		}

		public override void ExecuteLoadCommands(Playlist p)
		{
			string windowId = base.ParentScene.ParentWindow.ScrollWindow;
			string scroll = base.DataTable["scroll"];
			Window target = null;
			foreach (Window w in p.WindowList)
			{
				if (w.Id == windowId)
				{
					target = w;
					break;
				}
			}
			foreach (Window w2 in p.WindowList)
			{
				foreach (SceneRef e in w2.SceneSequence)
				{
					VizScene s = (VizScene)w2.GetScene(e.Id);
					if (s.VizPath == base.VizScenePath)
					{
						s.UpdatePlaylistScroller(base.RefContainer, target, scroll);
						return;
					}
				}
			}
		}
	}
}
