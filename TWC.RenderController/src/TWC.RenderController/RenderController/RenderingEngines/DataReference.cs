using System.Collections.Generic;
using System;

namespace TWC.I2.RenderController.RenderingEngines
{
	public abstract class DataReference : ICloneable
	{
		private string name;

		private string type;

		private string key;

		private string template;

		private bool isTemplate;

		private Dictionary<string, string> dataTable = new Dictionary<string, string>();

		private Scene parentScene;

		public string Name => name;

		public string Type => type;

		public string Key => key;

		public string Template => template;

		public bool IsTemplate => isTemplate;

		public IDictionary<string, string> DataTable => dataTable;

		public Scene ParentScene
		{
			get
			{
				return parentScene;
			}
			set
			{
				parentScene = value;
			}
		}

		public ulong ConnectionSessionId => parentScene.ConnectionSessionId;

		public abstract object Clone();

		public virtual void AddDataElement(string key, string value)
		{
			dataTable[key] = value;
		}

		public DataReference(string name, string type, string key, string template)
		{
			this.name = name;
			this.type = type;
			this.key = key;
			if (!string.IsNullOrEmpty(template))
			{
				this.template = template;
				isTemplate = true;
				this.name = $"{name}.{key}";
			}
		}

		public DataReference(DataReference dr)
		{
			name = dr.name;
			type = dr.type;
			key = dr.key;
			template = dr.template;
			isTemplate = dr.isTemplate;
			dataTable = new Dictionary<string, string>(dr.dataTable);
		}
	}
}
