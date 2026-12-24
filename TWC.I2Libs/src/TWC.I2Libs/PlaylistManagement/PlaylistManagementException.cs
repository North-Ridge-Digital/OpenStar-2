using System.Runtime.Serialization;
using System;

namespace TWC.I2.PlaylistManagement
{
	[Serializable]
	public class PlaylistManagementException : Exception
	{
		public PlaylistManagementException()
		{
		}

		public PlaylistManagementException(string message)
			: base(message)
		{
		}

		public PlaylistManagementException(string message, params object[] args)
			: base(string.Format(message, args))
		{
		}

		public PlaylistManagementException(string message, Exception innerException)
			: base(message, innerException)
		{
		}

		protected PlaylistManagementException(SerializationInfo info, StreamingContext context)
			: base(info, context)
		{
		}
	}
}
