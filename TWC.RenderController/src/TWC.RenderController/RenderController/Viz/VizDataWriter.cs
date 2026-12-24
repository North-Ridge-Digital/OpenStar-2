using System;

namespace TWC.I2.RenderController.Viz
{
	internal class VizDataWriter : ICloneable
	{

		public VizDataWriter(string path, string sourceDataType, string sourceDataField, string targetDataType, string targetDataField)
		{
			this.path = path;
			this.sourceDataType = sourceDataType;
			this.sourceDataField = sourceDataField;
			this.targetDataType = targetDataType;
			this.targetDataField = targetDataField;
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
		private string path;

		private string sourceDataType;

		private string sourceDataField;

		private string targetDataType;

		private string targetDataField;

		public string Path => path;

		public string SourceDataType => sourceDataType;

		public string SourceDataField => sourceDataField;

		public string TargetDataType => targetDataType;

		public string TargetDataField => targetDataField;
	}
}
