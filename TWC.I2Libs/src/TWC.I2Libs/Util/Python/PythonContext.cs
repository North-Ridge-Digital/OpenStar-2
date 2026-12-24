using System.Collections.Generic;

namespace TWC.I2.Util.Python
{
	public class PythonContext
	{

		public PythonContext()
		{
		}

		public PythonContext(IDictionary<string, object> props)
		{
			this.props = props;
		}
		private IDictionary<string, object> props;

		public object this[string key] => props[key];

		public IDictionary<string, object> Props
		{
			get
			{
				return props;
			}
			set
			{
				props = value;
			}
		}
	}
}
