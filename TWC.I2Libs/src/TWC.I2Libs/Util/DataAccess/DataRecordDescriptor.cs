using System.IO;
using System.Xml.Serialization;
using System;
using TWC.SE.Util;
using TWC.Util;

namespace TWC.I2.Util.DataAccess
{
	public class DataRecordDescriptor : DataDescriptor
	{

		public static DataRecordDescriptor Make(string dataType)
		{
			string descriptorFile = $"{Toolbox.GetFilePath(Config.DataRecordDescriptorsRoot)}\\{dataType}.xml";
			DataRecordDescriptor desc = cache.Get(descriptorFile);
			if (desc != null)
			{
				desc.dataType = dataType;
				desc.file = descriptorFile;
			}
			return desc;
		}

		public override bool HasChangedSince(DateTime t)
		{
			return t >= File.GetLastWriteTime(file);
		}

		protected override void DisposeManaged()
		{
			base.DisposeManaged();
		}
		public enum TimeFormat
		{
			Local,
			UTC,
			Eastern,
			Epoch
		}

		public const long NOT_SET = -1L;

		private string[] keyXPath;

		private string expirationXPath;

		private long expirationTime;

		private string expirationFormat;

		private TimeFormat? expirationType = null;

		private long deleteTimeout = -1L;

		private string file;

		private static FileObjectCache<DataRecordDescriptor> cache = new FileObjectCache<DataRecordDescriptor>(Loader);

		[XmlArrayItem("XPath")]
		public string[] Key
		{
			get
			{
				return keyXPath;
			}
			set
			{
				keyXPath = value;
			}
		}

		public string ExpirationXPath
		{
			get
			{
				return expirationXPath;
			}
			set
			{
				expirationXPath = value;
			}
		}

		public long ExpirationTime
		{
			get
			{
				return expirationTime;
			}
			set
			{
				expirationTime = value;
			}
		}

		public string ExpirationFormat
		{
			get
			{
				return expirationFormat;
			}
			set
			{
				expirationFormat = value;
			}
		}

		public TimeFormat? ExpirationType
		{
			get
			{
				return expirationType;
			}
			set
			{
				expirationType = value;
			}
		}

		public long DeleteTimeout
		{
			get
			{
				return deleteTimeout;
			}
			set
			{
				deleteTimeout = value;
			}
		}

		private static DataRecordDescriptor Loader(string descriptorFile)
		{
			DataRecordDescriptor desc = null;
			if (File.Exists(descriptorFile))
			{
				using (File.OpenRead(descriptorFile))
				{
					try
					{
						desc = SETools.DeserializeObject<DataRecordDescriptor>(descriptorFile, Path.Combine(Config.XmlSchemaRoot, "DataRecordDescriptor.xsd"));
					}
					catch (Exception innerException)
					{
						throw new DataAccessException($"Invalid DataRecordDescriptor file '{descriptorFile}'", innerException);
					}
				}
			}
			return desc;
		}
	}
}
