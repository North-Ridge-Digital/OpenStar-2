using System;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	internal class VizMovie : ICloneable
	{

		public VizMovie(string path, string refName, string pausePoint, double start)
		{
			this.path = path;
			this.refName = refName;
			this.pausePoint = pausePoint;
			this.start = start;
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
		private string path;

		private string refName;

		private string pausePoint;

		private double start;

		public string Path => path;

		public string RefName => refName;

		public string PausePoint => pausePoint;

		public double Start => start;

		public VizTimedCommand SchedulePlayback(DateTimeFrames cmdTimeFrames, VizDirector defaultDirector, string vizScenePath, long sceneDuration)
		{
			double eventTime = defaultDirector.CalcEventTime(PausePoint, sceneDuration) + Start;
			cmdTimeFrames = cmdTimeFrames.AddFrames((uint)eventTime);
			string cmd = $"T{cmdTimeFrames.Time} {vizScenePath}*TREE*{Path}*FUNCTION*MoViz*ButtonPlayFromStart INVOKE";
			return new VizTimedCommand(cmdTimeFrames, cmd);
		}
	}
}
