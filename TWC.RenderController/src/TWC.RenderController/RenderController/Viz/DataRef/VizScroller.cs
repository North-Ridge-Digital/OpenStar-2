using System.Collections.Generic;
using System.Text;
using TWC.I2.RenderController.RenderingEngines;
using TWC.Util.Logging;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizScroller : VizDataReference
	{
		public class ScrollElement
		{

			public ScrollElement(string design, string dataObject, string dataTable, string key, string vocalClip, string vocalDuration)
			{
				this.design = design;
				this.dataObject = dataObject;
				this.dataTable = dataTable;
				this.key = key;
				this.vocalClip = vocalClip;
				this.vocalDuration = vocalDuration;
			}

			public object Clone()
			{
				return MemberwiseClone();
			}
			private string design;

			private string dataObject;

			private string dataTable;

			private string key;

			private string vocalClip;

			private string vocalDuration;

			public string Design => design;

			public string DataObject => dataObject;

			public string DataTable => dataTable;

			public string Key => key;

			public string VocalClip => vocalClip;

			public string VocalDuration => vocalDuration;
		}

		public override object Clone()
		{
			return new VizScroller(this);
		}

		public override void ExecuteLoadCommands()
		{
			LoadData(immediateReplace: true);
		}

		public override void Update(bool immediateReplace)
		{
			LoadData(immediateReplace);
		}

		public void AddDataElement(VizDataReference vdr)
		{
			string vocalClip = null;
			string vocalDuration = null;
			if (vdr.DataTable.ContainsKey("vocalClip0"))
			{
				vocalClip = vdr.DataTable["vocalClip0"];
				vocalDuration = vdr.DataTable["vocalClip0Length"];
			}
			ScrollElement se = new ScrollElement(vdr.TemplateName, vdr.TemplateName, vdr.RefData, vdr.Key, vocalClip, vocalDuration);
			elementList.Add(se);
		}

		public void ClearDataElementList()
		{
			elementList.Clear();
		}

		private void LoadData(bool immediateReplace)
		{
			if (string.IsNullOrEmpty(VizNodeId))
			{
				Log.Error($"No scroller viz node id found!! Cannot talk to Viz Scroller plugin in {base.VizScenePath} at {base.RefContainer}!");
				return;
			}
			StringBuilder elemSource = new StringBuilder();
			int index = -1;
			if (single && elementList.Count > 0)
			{
				index = offset++ % elementList.Count;
			}
			StringBuilder sbLog = new StringBuilder();
			if (single)
			{
				sbLog.AppendLine($"Scroller: Count {((elementList.Count > 0) ? 1 : 0)}");
			}
			else
			{
				sbLog.AppendLine($"Scroller: Count {elementList.Count}");
			}
			string dataActionContainer = base.RefContainer;
			string resp;
			string cmd;
			for (int ii = 0; ii < elementList.Count; ii++)
			{
				if (index < 0 || ii == index)
				{
					ScrollElement e = elementList[ii];
					cmd = $"{base.VizScenePath}*TREE*{dataActionContainer} ADD BOTTOM";
					resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					dataActionContainer = resp;
					string containerName = $"ControlAction_{e.Key}";
					cmd = $"{base.VizScenePath}*TREE*{dataActionContainer}*NAME SET {containerName}";
					resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					cmd = $"{base.VizScenePath}*TREE*{dataActionContainer}*FUNCTION SET BUILT_IN*FUNCTION*ControlAction";
					resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					string actionName = $"PUSH_I2Scroller_{e.Key}";
					cmd = $"{base.VizScenePath}*TREE*{dataActionContainer}*FUNCTION*ControlAction*field_id SET {actionName}";
					resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					StringBuilder action = new StringBuilder();
					action.Append($"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Scroller*OnScrollEvent INVOKE;");
					if (!string.IsNullOrEmpty(e.VocalClip))
					{
						action.Append(string.Format("{0}*CLIPNAME SET {1};{3}*STAGE*DIRECTOR*{4}*KEY*${5}*TIME SET {2};{3}*STAGE*DIRECTOR*{4} SHOW 0.0;{3}*STAGE*DIRECTOR*{4} CONTINUE;", TTSAudio.ClipKeyFrame, e.VocalClip, e.VocalDuration, base.VizScenePath, TTSAudioDirector, TTSAudio.EndStopPoint));
					}
					cmd = $"{base.VizScenePath}*TREE*{dataActionContainer}*FUNCTION*ControlAction*action SET {action}";
					resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
					if (!single && ii > 0)
					{
						elemSource.Append(" ");
					}
					elemSource.Append($"({e.Design} (,onEnter, {base.VizScenePath}*TREE*{dataActionContainer}*FUNCTION*ControlAction*input SET 1)");
					elemSource.Append($" ({e.DataObject},DPVariable,{e.DataTable}[{e.Key}])");
					if (isLinkedObject)
					{
						elemSource.Append($" ({linkedObject},DPVariable,{e.DataTable}[{e.Key}])");
					}
					elemSource.Append(")");
					sbLog.AppendLine($"Scroller: Item[{ii}] Table: {e.DataTable} Key: {e.Key}");
				}
			}
			elemSource.Append(";");
			cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Scroller*ScrollTime SET {Duration})";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"GEOM*#{VizNodeId}*active SET 1";
			VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			cmd = $"GEOM*#{VizNodeId}*source SET {elemSource}";
			resp = VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
			Log.Info("{0}", sbLog.ToString());
			if (immediateReplace)
			{
				cmd = $"GEOM*#{VizNodeId}*reinitialize INVOKE";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				Log.Info("Scroller: Immediate Replacement ({0}*TREE*{1})", base.VizScenePath, base.RefContainer);
			}
			else
			{
				cmd = $"{base.VizScenePath}*TREE*{base.RefContainer}*FUNCTION*I2Scroller*OnElementSourceChanged INVOKE";
				VizConnection.Instance().SendGenericCmd(cmd, base.ConnectionSessionId);
				Log.Info("Scroller: Replacement After Next Scroll ({0}*TREE*{1})", base.VizScenePath, base.RefContainer);
			}
		}

		public enum ScrollerMode
		{
			Scroller,
			Flipper
		}

		private List<ScrollElement> elementList = new List<ScrollElement>();

		private bool isLinkedObject;

		private string linkedObject;

		private string ttsAudioDirector;

		private long duration;

		private ScrollerMode mode;

		private bool single;

		private string vizNodeId;

		private static int offset = 0;

		private string ttsAudioPath;

		private VizI2Audio ttsAudio;

		public ScrollerMode ScrollMode => mode;

		public string LinkedObject => linkedObject;

		public string TTSAudioDirector
		{
			get
			{
				return ttsAudioDirector;
			}
			set
			{
				ttsAudioDirector = value;
			}
		}

		public string TTSAudioPath => ttsAudioPath;

		public VizI2Audio TTSAudio
		{
			get
			{
				return ttsAudio;
			}
			set
			{
				ttsAudio = value;
			}
		}

		public string VizNodeId
		{
			get
			{
				return vizNodeId;
			}
			set
			{
				vizNodeId = value;
			}
		}

		public long Duration
		{
			get
			{
				return duration;
			}
			set
			{
				duration = value;
			}
		}

		public VizScroller(string name, string type, string key, string linkedObject, string ttsAudioDirector, string ttsAudioPath, bool single, VizScene scene)
			: base(name, type, key, "")
		{
			if (!string.IsNullOrEmpty(linkedObject))
			{
				this.linkedObject = linkedObject;
				isLinkedObject = true;
			}
			if (!string.IsNullOrEmpty(ttsAudioDirector))
			{
				this.ttsAudioDirector = ttsAudioDirector;
			}
			if (!string.IsNullOrEmpty(ttsAudioPath))
			{
				this.ttsAudioPath = ttsAudioPath;
			}
			if (base.RefData == "Flip")
			{
				mode = ScrollerMode.Flipper;
			}
			else
			{
				mode = ScrollerMode.Scroller;
			}
			this.single = single;
			Duration = 0L;
			base.ParentScene = scene;
			base.VizScenePath = scene.VizPath;
		}

		public VizScroller(VizScroller v)
			: base(v)
		{
			elementList = new List<ScrollElement>();
			foreach (ScrollElement s in v.elementList)
			{
				elementList.Add((ScrollElement)s.Clone());
			}
			isLinkedObject = v.isLinkedObject;
			linkedObject = v.linkedObject;
			mode = v.mode;
			single = v.single;
			vizNodeId = v.vizNodeId;
			Duration = Duration;
		}
	}
}
