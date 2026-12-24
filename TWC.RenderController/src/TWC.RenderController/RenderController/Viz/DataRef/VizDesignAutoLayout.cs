using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizDesignAutoLayout : VizDataReference
	{
		public VizDesignAutoLayout(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizDesignAutoLayout(VizDesignAutoLayout v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizDesignAutoLayout(this);
		}

		public override void ExecuteLoadCommands()
		{
			string maxLabels = base.DataTable["maxLabels"];
			string cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2DesignAutoLayout*MaxLabels SET {maxLabels}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
		}
	}
}
