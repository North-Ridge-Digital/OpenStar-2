using System.Collections.Generic;
using System.Text;
using TWC.I2.RenderController.RenderingEngines;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizDataTable : VizDataReference
	{
		public VizDataTable(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizDataTable(VizDataTable v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizDataTable(this);
		}

		public override void ExecuteLoadCommands()
		{
			StringBuilder sb = new StringBuilder();
			sb.Append(string.Format("{0}*PARAMETER*Data SET {1}[{2}] = {3}", VizConnection.Instance().DataDevice, base.RefData, base.Key, "{{"));
			foreach (KeyValuePair<string, string> dataItem in base.DataTable)
			{
				sb.Append(dataItem.Key + " = \"\"" + dataItem.Value + "\"\";");
			}
			sb.Append("}};");
			VizConnection.Instance().SendGenericCmd(sb.ToString(), base.ConnectionSessionId);
		}

		public override void Update(bool immediateReplace)
		{
			ExecuteLoadCommands();
		}
	}
}
