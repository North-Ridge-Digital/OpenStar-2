using System;

namespace TWC.I2.RenderController.RenderingEngines
{
	public abstract class VizDataReference : DataReference
	{

		public VizDataReference(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
			string[] nparts = name.Split('.');
			if (nparts.Length != 4)
			{
				throw new ArgumentException($"Invalid DataReference: Reference name {name} requires four parts.");
			}
			refType = nparts[0];
			refData = nparts[1];
			refContainer = nparts[2];
			if (!string.IsNullOrEmpty(template))
			{
				string[] tparts = template.Split('.');
				if (tparts.Length != 2)
				{
					throw new ArgumentException($"Invalid DataReference: Template name '{template}' requires two parts.");
				}
				templateSrc = refContainer;
				templateDst = tparts[0];
				templateName = tparts[1];
			}
		}

		public VizDataReference(VizDataReference v)
			: base(v)
		{
			refType = v.refType;
			refData = v.refData;
			refContainer = v.refContainer;
			templateSrc = v.templateSrc;
			templateDst = v.templateDst;
			templateName = v.templateName;
			templateRefName = v.templateRefName;
			vizScenePath = v.vizScenePath;
		}
		private string refType;

		private string refData;

		private string refContainer;

		private string templateSrc;

		private string templateDst;

		private string templateName;

		private string templateRefName;

		private string vizScenePath;

		public string RefType => refType;

		public string RefData => refData;

		public string RefContainer => refContainer;

		public string TemplateName => templateName;

		public string TemplateSource => templateSrc;

		public string TemplateDestination => templateDst;

		public string TemplateRefName
		{
			get
			{
				return templateRefName;
			}
			set
			{
				templateRefName = value;
			}
		}

		public string VizScenePath
		{
			get
			{
				return vizScenePath;
			}
			set
			{
				vizScenePath = value;
			}
		}

		public abstract override object Clone();

		public virtual void ExecuteLoadCommands()
		{
		}

		public virtual void ExecuteLoadCommands(Playlist p)
		{
			ExecuteLoadCommands();
		}

		public virtual void Update(bool immediateReplace)
		{
		}
	}
}
