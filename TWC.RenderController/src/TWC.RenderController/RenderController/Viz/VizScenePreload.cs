using System;

namespace TWC.I2.RenderController.Viz
{
	public class VizScenePreload : ICloneable
	{

		public VizScenePreload(bool useStartTime)
		{
			this.useStartTime = useStartTime;
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
		private bool useStartTime;

		public bool UseStartTime => useStartTime;
	}
}
