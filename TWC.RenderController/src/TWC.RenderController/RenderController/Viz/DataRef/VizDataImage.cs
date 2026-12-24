using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizDataImage : VizDataReference
	{
		public VizDataImage(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizDataImage(VizDataImage v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizDataImage(this);
		}

		public override void ExecuteLoadCommands()
		{
		}
	}
}
