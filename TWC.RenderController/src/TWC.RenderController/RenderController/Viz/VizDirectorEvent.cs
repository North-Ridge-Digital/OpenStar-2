using System;
using TWC.Util.Logging;

namespace TWC.I2.RenderController.Viz
{
	public class VizDirectorEvent : ICloneable
	{

		public double Duration(long totalDefaultDurations, double usableDuration)
		{
			if (totalDefaultDurations == 0)
			{
				return 0.0;
			}
			return (double)DefaultDuration * usableDuration / (double)totalDefaultDurations;
		}

		public override string ToString()
		{
			if (!validEvent)
			{
				return "VizDirectorEvent INVALID";
			}
			return string.Concat("VizDirectorEvent(Name=", name, ", type=", type, ", eventPosition=", eventPosition, ", default duration=", duration);
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
		public enum DirectorEventTypes
		{
			STOP_POINT,
			PAUSE_POINT,
			UNSUPPORTED_TYPE
		}

		private string name;

		private DirectorEventTypes type;

		private long eventPosition;

		private long duration;

		private bool validEvent = true;

		public string Name => name;

		public DirectorEventTypes Type => type;

		public long Position => eventPosition;

		public long DefaultDuration => duration;

		public bool ValidEvent => validEvent;

		public VizDirectorEvent(string name, DirectorEventTypes type, long eventPosition, long duration)
		{
			if (string.IsNullOrEmpty(name))
			{
				Log.Warning("Director keyframe at {0} not named!", eventPosition);
				validEvent = false;
			}
			this.name = name;
			this.type = type;
			this.eventPosition = eventPosition;
			this.duration = duration;
		}
	}
}
