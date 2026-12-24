using System.IO;
using System;
using TWC.I2.RenderController.RenderingEngines;
using TWC.I2.Util;
using TWC.SE.Audio;
using TWC.Util.Logging;

namespace TWC.I2.RenderController.Viz.DataRef
{
	public class VizSingleClipAudio : VizDataReference
	{
		public VizSingleClipAudio(string name, string type, string key, string template)
			: base(name, type, key, template)
		{
		}

		public VizSingleClipAudio(VizSingleClipAudio v)
			: base(v)
		{
		}

		public override object Clone()
		{
			return new VizSingleClipAudio(this);
		}

		public override void ExecuteLoadCommands()
		{
			if (base.DataTable.ContainsKey("value"))
			{
				string filename = base.DataTable["value"];
				if (!Path.IsPathRooted(filename))
				{
					filename = Path.Combine(Config.VizDataRoot, filename);
				}
				bool clipError = false;
				double duration = 0.0;
				try
				{
					AudioComposer ac = new AudioComposer();
					ac.AddClip(filename);
					duration = ac.TotalTime.TotalSeconds;
				}
				catch (Exception ex)
				{
					Log.Error("Error loading audio clip: {0}", ex.Message);
					clipError = true;
				}
				if (clipError)
				{
					base.DataTable["vocalClip0"] = "";
					base.DataTable["vocalClip0Length"] = "";
				}
				else
				{
					base.DataTable["vocalClip0"] = base.DataTable["value"];
					base.DataTable["vocalClip0Length"] = duration.ToString();
				}
			}
			base.ExecuteLoadCommands();
		}
	}
}
