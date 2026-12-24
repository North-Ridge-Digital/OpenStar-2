using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.Util.Logging;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizImageClip : VizDataReference
	{
		public VizImageClip(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizImageClip(VizImageClip v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizImageClip(this);
		}

		public override void ExecuteLoadCommands()
		{
			string vlnName;
			if (base.DataTable.ContainsKey("VlnFile"))
			{
				vlnName = base.DataTable["VlnFile"];
			}
			else
			{
				Log.Error("VlnFile not present in DataView for scene {0}", base.ParentScene.ScenePath);
				vlnName = string.Empty;
			}
			string loopValidTime;
			if (base.DataTable.ContainsKey("loopValidTime"))
			{
				loopValidTime = base.DataTable["loopValidTime"];
			}
			else
			{
				Log.Error("'loopValidTime' not present in DataView for scene {0}", base.ParentScene.ScenePath);
				loopValidTime = "0";
			}
			string cmd;
			if (string.IsNullOrEmpty(loopValidTime) || loopValidTime == "0")
			{
				cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*ACTIVE SET 0";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				return;
			}
			string firstImageTime = base.DataTable["firstImageTime"];
			if (!string.IsNullOrEmpty(firstImageTime))
			{
				firstImageTime = DateTime.ParseExact(firstImageTime, "yyyyMMddHHmm", null).ToString("yyyy_MM_dd_HH:mm");
			}
			string lastImageTime = base.DataTable["lastImageTime"];
			if (!string.IsNullOrEmpty(lastImageTime))
			{
				lastImageTime = DateTime.ParseExact(lastImageTime, "yyyyMMddHHmm", null).ToString("yyyy_MM_dd_HH:mm");
			}
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*imageClip*m_iExternalRemote SET 1";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*imageClip*m_iKeepUnder SET 0";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*imageClip*imageLoadFileName SET {vlnName}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*imageClip*sStartTime SET {firstImageTime}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*imageClip*sEndTime SET {lastImageTime}";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*imageClip*init INVOKE";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
		}
	}
}
