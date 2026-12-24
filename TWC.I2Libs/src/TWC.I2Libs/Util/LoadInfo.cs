using System.Collections.Generic;
using System.Linq;
using System;
using TWC.Util.JobProcessor;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	public class LoadInfo
	{
		private const int FPS = 30;

		public string PresentationId;

		public DateTime Time;

		public int Duration;

		public bool Valid;

		public static string LOAD_PROPS = "LoadProps";

		internal void SaveLoadProperties(JobContext context)
		{
			List<LoadInfo> loadProps = GetLoadInfo(context);
			loadProps.RemoveAll((LoadInfo lp) => lp.Time < DateTime.UtcNow - TimeSpan.FromMinutes(30.0));
			loadProps.Add(this);
		}

		public void SetupInputSwitch(JobContext context, string starttimeframes)
		{
			List<LoadInfo> loadProps = GetLoadInfo(context);
			if (loadProps == null)
			{
				return;
			}
			LoadInfo li = loadProps.Find((LoadInfo lp) => lp.PresentationId == PresentationId);
			if (li == null)
			{
				return;
			}
			if (li.Valid)
			{
				string starttime = "";
				string[] parts = starttimeframes.Split(':');
				if (parts.Length <= 0)
				{
					Log.Error("StartTimeFrames was invalid: {0}, cannot setup input switch for DataPump", starttimeframes);
					return;
				}
				int startframes;
				if (parts.Length == 3)
				{
					starttime = parts.Take(parts.Length).Aggregate((string time, string next) => time + ":" + next);
					startframes = 0;
				}
				else
				{
					starttime = parts.Take(parts.Length - 1).Aggregate((string time, string next) => time + ":" + next);
					startframes = Convert.ToInt32(parts.Last());
				}
				Duration = li.Duration;
				int durationseconds = Duration / 30;
				int durationframes = Duration % 30;
				DataPumpInterface dpi = new DataPumpInterface();
				Log.Info("Setting up Input Switch: {0}:{1}; Duration: {2}s {3}f, PresentationId={4}", starttime, startframes, durationseconds, durationframes, PresentationId);
				dpi.SetupInputSwitch(context, starttime, Convert.ToInt32(startframes), durationseconds, durationframes, PresentationId, -1L, -1L);
			}
			else
			{
				Log.Warning("No movie to run, invalid movie file.");
			}
		}

		private List<LoadInfo> GetLoadInfo(JobContext context)
		{
			List<LoadInfo> loadProps = null;
			object o = null;
			if (context.QueueProperties.TryGetValue(LOAD_PROPS, out o))
			{
				loadProps = (List<LoadInfo>)o;
			}
			else
			{
				loadProps = new List<LoadInfo>();
				context.QueueProperties[LOAD_PROPS] = loadProps;
			}
			return loadProps;
		}
	}
}
