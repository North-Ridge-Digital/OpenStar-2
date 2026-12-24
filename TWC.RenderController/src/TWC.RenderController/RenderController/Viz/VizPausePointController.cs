using System;

namespace TWC.I2.RenderController.Viz
{
	internal class VizPausePointController : ICloneable
	{

		public VizPausePointController(string path, string fieldName, string name, int totalDurationOffset)
		{
			this.path = path;
			this.fieldName = fieldName;
			this.name = name;
			this.totalDurationOffset = totalDurationOffset;
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
		private string path;

		private string fieldName;

		private string name;

		private int totalDurationOffset;

		public string Path => path;

		public string FieldName => fieldName;

		public string Name => name;

		public int TotalDurationOffset => totalDurationOffset;
	}
}
