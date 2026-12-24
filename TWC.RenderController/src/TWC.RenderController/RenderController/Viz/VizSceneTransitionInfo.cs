using System;

namespace TWC.I2.RenderController.Viz
{
	public class VizSceneTransitionInfo : ICloneable
	{
		public string InitialPausePoint { get; private set; }

		public int InitialOffsetFrames { get; private set; }

		public string FinalPausePoint { get; private set; }

		public int FinalOffsetFrames { get; private set; }

		public VizSceneTransitionInfo()
			: this("", 0, "", 0)
		{
		}

		public VizSceneTransitionInfo(string initialPausePoint, int initialOffsetFrames, string finalPausePoint, int finalOffsetFrames)
		{
			InitialPausePoint = initialPausePoint ?? "";
			InitialOffsetFrames = initialOffsetFrames;
			FinalPausePoint = finalPausePoint ?? "";
			FinalOffsetFrames = finalOffsetFrames;
		}

		public object Clone()
		{
			return new VizSceneTransitionInfo(InitialPausePoint, InitialOffsetFrames, FinalPausePoint, FinalOffsetFrames);
		}

		public override string ToString()
		{
			return "VizSceneTransitionInfo(InitialPausePoint:" + InitialPausePoint + ", InitialOffsetFrames:" + InitialOffsetFrames + ")";
		}
	}
}
