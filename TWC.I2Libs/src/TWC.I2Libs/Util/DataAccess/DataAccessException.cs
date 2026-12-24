using System.Runtime.Serialization;
using System;

namespace TWC.I2.Util.DataAccess
{
	[Serializable]
	public class DataAccessException : Exception
	{
		public DataAccessException()
		{
		}

		public DataAccessException(string message)
			: base(message)
		{
		}

		public DataAccessException(string message, params object[] args)
			: base(string.Format(message, args))
		{
		}

		public DataAccessException(string message, Exception innerException)
			: base(message, innerException)
		{
		}

		protected DataAccessException(SerializationInfo info, StreamingContext context)
			: base(info, context)
		{
		}
	}
}
