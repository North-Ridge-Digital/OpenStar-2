using System;
using TWC.Util;

namespace TWC.I2.Util.DataAccess
{
	public abstract class DataDescriptor : Disposable
	{

		public DataDescriptor()
		{
		}

		public static DataDescriptor CreateFromDataType(string dataType)
		{
			DataDescriptor desc = DataRecordDescriptor.Make(dataType);
			if (desc == null)
			{
				desc = DataViewDescriptor.Make(dataType);
			}
			return desc;
		}
		protected DateTime modificationDate;

		protected string dataType;

		public string DataType => dataType;

		public abstract bool HasChangedSince(DateTime t);
	}
}
