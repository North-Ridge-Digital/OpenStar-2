using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizDataText : VizDataReference
	{
		public VizDataText(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizDataText(VizDataText v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizDataText(this);
		}

		public override void ExecuteLoadCommands()
		{
		}
	}
}
