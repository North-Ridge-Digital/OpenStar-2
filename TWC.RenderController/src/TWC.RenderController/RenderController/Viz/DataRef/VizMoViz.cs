using System.IO;
using TWC.I2.Util;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizMoViz : VizDataObject
	{
		public VizMoViz(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public override void ExecuteLoadCommands()
		{
			string path = Path.Combine(Config.VizMovieClipRoot, base.DataTable["clipName"]);
			string cmd = $"{base.VizScenePath}*TREE*{base.RefData}*FUNCTION*MoViz*ClipURI SET {path}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			base.ExecuteLoadCommands();
		}
	}
}
