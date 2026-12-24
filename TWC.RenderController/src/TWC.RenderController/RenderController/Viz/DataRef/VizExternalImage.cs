using System.IO;
using TWC.I2.Util;

namespace TWC.I2.RenderController.Viz.DataRef
{
	internal class VizExternalImage : VizDataObject
	{
		public VizExternalImage(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public override void ExecuteLoadCommands()
		{
			if (base.DataTable.ContainsKey("fileName"))
			{
				base.DataTable["fileName"] = Path.Combine(Config.VizExternalImageRoot, base.DataTable["fileName"]);
			}
			if (base.DataTable.ContainsKey("value"))
			{
				base.DataTable["value"] = Path.Combine(Config.VizExternalImageRoot, base.DataTable["value"]);
			}
			base.ExecuteLoadCommands();
		}
	}
}
