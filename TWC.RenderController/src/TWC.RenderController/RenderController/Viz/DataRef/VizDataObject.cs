using System.Collections.Generic;
using System.Text;
using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizDataObject : VizDataReference
	{
		public VizDataObject(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizDataObject(VizDataObject v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizDataObject(this);
		}

		public override void ExecuteLoadCommands()
		{
			string node = base.RefContainer;
			if (base.IsTemplate)
			{
				string cmd = string.Format("{0}*TREE*{1} COPY {0}*TREE*{2} RIGHT_BOTTOM", base.VizScenePath, base.TemplateSource, base.TemplateDestination);
				string resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				int offset = resp.IndexOf('#') + 1;
				string newNode = resp.Substring(offset, resp.Length - offset);
				cmd = $"{base.VizScenePath}*TREE*#{newNode}*FUNCTION*DataObject*TypeStr SET {base.Type}";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				string longitude = base.DataTable["locLong"];
				string latitude = base.DataTable["locLat"];
				cmd = $"{base.VizScenePath}*TREE*#{newNode}*FUNCTION*WPosition*longitude SET {longitude}";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				cmd = $"{base.VizScenePath}*TREE*#{newNode}*FUNCTION*WPosition*latitude SET {latitude}";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				cmd = $"{base.VizScenePath}*TREE*#{newNode}*ACTIVE SET 1";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				node = $"#{newNode}";
			}
			StringBuilder sb = new StringBuilder();
			string baseSet = $"{base.VizScenePath}*TREE*{node}*FUNCTION*ControlDPObject*input SET ";
			foreach (KeyValuePair<string, string> dataItem in base.DataTable)
			{
				string value = dataItem.Value;
				if (string.IsNullOrEmpty(value))
				{
					value = " ";
				}
				sb.Append(dataItem.Key + "=\"\"" + value + "\"\";");
			}
			if (sb.Length > 0)
			{
				VizConnection.Instance().SendGenericCmd(baseSet + sb.ToString(), base.ConnectionSessionId);
			}
		}
	}
}
