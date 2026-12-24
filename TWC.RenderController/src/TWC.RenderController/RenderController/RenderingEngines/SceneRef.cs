using TWC.Util;

namespace TWC.I2.RenderController.RenderingEngines
{
	public class SceneRef
	{

		public SceneRef(string id, long duration)
		{
			this.id = id;
			this.duration = duration;
		}
		private string id;

		private long duration;

		private DateTimeFrames startTime;

		public string Id => id;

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

		public DateTimeFrames StartTime
		{
			get
			{
				return startTime;
			}
			set
			{
				startTime = value;
			}
		}

		public override string ToString()
		{
			return string.Format("{0} start time = {1}, duration = {2} frames", id ?? "null", startTime, duration);
		}
	}
}
