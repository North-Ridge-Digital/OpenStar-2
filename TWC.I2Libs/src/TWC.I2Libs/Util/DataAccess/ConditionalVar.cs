using System.Collections.Generic;

namespace TWC.I2.Util.DataAccess
{
	public class ConditionalVar : IDataViewNode
	{
		public string Name;

		public List<DataViewCase> Cases = new List<DataViewCase>();

		public string Default;
	}
}
