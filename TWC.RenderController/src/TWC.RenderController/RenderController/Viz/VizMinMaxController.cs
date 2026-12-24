using System;

namespace TWC.I2.RenderController.Viz
{
	internal class VizMinMaxController : ICloneable
	{

		public VizMinMaxController(string path, string fieldName, int sequenceGroup, VizMinMaxControllerType type, float dataRange)
		{
			this.path = path;
			this.fieldName = fieldName;
			this.sequenceGroup = sequenceGroup;
			this.type = type;
			this.dataRange = dataRange;
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
		public enum VizMinMaxControllerType
		{
			FixedMax,
			FixedMin,
			FullRange
		}

		private string path;

		private string fieldName;

		private int sequenceGroup;

		private VizMinMaxControllerType type;

		private float dataRange;

		public string Path => path;

		public string FieldName => fieldName;

		public int SequenceGroup => sequenceGroup;

		public VizMinMaxControllerType Type => type;

		public float DataRange => dataRange;
	}
}
