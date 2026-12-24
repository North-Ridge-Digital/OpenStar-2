using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizData3DObject : VizDataReference
	{
		public VizData3DObject(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizData3DObject(VizData3DObject v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizData3DObject(this);
		}

		public override void ExecuteLoadCommands()
		{
		}
	}
}
