using System.IO;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.Util;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizCWMClient : VizDataReference
	{
		public VizCWMClient(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizCWMClient(VizCWMClient v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizCWMClient(this);
		}

		public override void ExecuteLoadCommands()
		{
			string longitude = base.DataTable["longitude"];
			string latitude = base.DataTable["latitude"];
			string distance = base.DataTable["distance"];
			string cmr = base.DataTable["cmr"];
			longitude = longitude.Replace("W", "-").Replace("E", "");
			latitude = latitude.Replace("S", "-").Replace("N", "");
			string cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*CWMClient*CMR SET {Path.Combine(Config.MapsRoot, cmr)}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Map*CmrLon SET {longitude}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Map*CmrLat SET {latitude}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Map*CmrWidth SET {distance}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Map*getCmr INVOKE";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
		}
	}
}
