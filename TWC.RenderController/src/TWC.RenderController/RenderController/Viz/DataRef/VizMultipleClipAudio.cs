
namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizMultipleClipAudio : VizSingleClipAudio
	{
		public VizMultipleClipAudio(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizMultipleClipAudio(VizMultipleClipAudio v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizMultipleClipAudio(this);
		}

		public override void ExecuteLoadCommands()
		{
			base.ExecuteLoadCommands();
		}
	}
}
