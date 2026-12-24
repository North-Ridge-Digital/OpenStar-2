
namespace TWC.I2.Util.DataAccess
{
	public class ConstField : IDataViewNode
	{
		private string name;

		private string value;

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

		public string Value
		{
			get
			{
				return value;
			}
			set
			{
				this.value = value;
			}
		}
	}
}
