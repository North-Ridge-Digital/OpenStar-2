using System.Xml;

namespace TWC.I2.Util.DataAccess
{
	public class DataViewField : IDataViewNode
	{
		private XmlAttributeCollection attributes;

		private string name;

		private string path;

		public XmlAttributeCollection Attributes
		{
			get
			{
				return attributes;
			}
			set
			{
				attributes = value;
			}
		}

		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		public string Path
		{
			get
			{
				return path;
			}
			set
			{
				path = value;
			}
		}
	}
}
