using System.Collections.Generic;
using System;

namespace TWC.I2.RenderController.RenderingEngines
{
	public class Scene : ICloneable
	{

		public virtual object Clone()
		{
			return new Scene(this);
		}
		private string id;

		private string path;

		private bool loaded;

		private List<DataReference> drl = new List<DataReference>();

		private Window parentWindow;

		public string Id
		{
			get
			{
				return id;
			}
			set
			{
				id = value;
			}
		}

		public string ScenePath => path;

		public bool isLoaded
		{
			get
			{
				return loaded;
			}
			set
			{
				loaded = value;
			}
		}

		public Window ParentWindow
		{
			get
			{
				return parentWindow;
			}
			set
			{
				parentWindow = value;
			}
		}

		public ulong ConnectionSessionId => parentWindow.ConnectionSessionId;

		public virtual void AddDataReference(DataReference r)
		{
			drl.Add(r);
			r.ParentScene = this;
		}

		public DataReference GetDataReference(string name)
		{
			foreach (DataReference d in drl)
			{
				if (d.Name == name)
				{
					return d;
				}
			}
			return null;
		}

		public Scene(string id, string path)
		{
			this.id = id;
			this.path = path;
			loaded = false;
		}

		protected Scene(Scene s)
		{
			id = s.id;
			path = s.path;
			loaded = s.loaded;
			parentWindow = s.parentWindow;
			drl = new List<DataReference>();
			foreach (DataReference d in s.drl)
			{
				drl.Add((DataReference)d.Clone());
			}
		}
	}
}
