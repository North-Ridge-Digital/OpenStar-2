using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Threading;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess.DalStore;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util.DataAccess
{
	public class DataAccessLayer : Disposable
	{

		public void ForceClear()
		{
			Clear();
		}

		public void Clear()
		{
			List<DalKey> invalidStores = new List<DalKey>(stores.Count);
			foreach (KeyValuePair<DalKey, StoreInfo> info in stores)
			{
				info.Value.cache.Clear();
				info.Value.store.Clear();
				if (info.Value.descriptor != null && info.Value.descriptor.HasChangedSince(info.Value.created))
				{
					invalidStores.Add(info.Key);
				}
			}
			foreach (DalKey k in invalidStores)
			{
				StoreInfo invalidInfo = stores[k];
				stores.Remove(k);
				invalidInfo.store.Dispose();
				invalidInfo.descriptor.Dispose();
			}
		}

		protected StoreInfo GetStoreInfo(string recordType)
		{
			DalKey dalKey = new DalKey();
			dalKey.TypeName = recordType;
			dalKey.ThreadId = Thread.CurrentThread.ManagedThreadId;
			DalKey key = dalKey;
			if (stores.TryGetValue(key, out var info))
			{
				return info;
			}
			DataDescriptor descriptor = DataDescriptor.CreateFromDataType(recordType);
			if (descriptor == null)
			{
				throw new DataAccessException("Could not resolve type named '{0}'", recordType);
			}
			IDalStore dalstore;
			if (descriptor is DataRecordDescriptor)
			{
				dalstore = new SqliteStore(recordType, descriptor as DataRecordDescriptor);
			}
			else
			{
				if (!(descriptor is DataViewDescriptor))
				{
					throw new ApplicationException("BUG - Someone must have added a new DataDescriptor type without fixing this factory method.. SIGH");
				}
				dalstore = ((!(descriptor.DataType == "LocalBackgroundImage")) ? new DalViewStore(descriptor as DataViewDescriptor) : new BackgroundImageDataView(descriptor as DataViewDescriptor));
			}
			dalstore.Init(this);
			return CreateStoreInfo(recordType, dalstore, descriptor);
		}

		public XmlDocument Get(string recordType, string key)
		{
			try
			{
				return Get(recordType, key, areAllFieldsRequired: false);
			}
			catch (Exception ex)
			{
				throw new DataAccessException($"Could not Get record type '{recordType}' with key '{key}', Message = '{ex.Message}', InnerException = '{ex.InnerException}'", ex);
			}
		}

		public XmlDocument Get(string recordType, string key, bool areAllFieldsRequired, bool useCache = true)
		{
			StoreInfo info = GetStoreInfo(recordType);
			XmlDocument result = null;
			if (useCache && info.cache.TryGetValue(key, out result))
			{
				return result;
			}
			string xml = info.store.Get(key, DateTime.Now, areAllFieldsRequired, dicPlaylistValues);
			if (!string.IsNullOrEmpty(xml))
			{
				result = new XmlDocument();
				result.LoadXml(xml);
			}
			info.cache[key] = result;
			return result;
		}

		public Dictionary<string, XmlDocument> Get(string recordType, IEnumerable<string> keys, bool areAllFieldsRequired)
		{
			StoreInfo info = GetStoreInfo(recordType);
			Dictionary<string, XmlDocument> results = new Dictionary<string, XmlDocument>();
			List<string> remainingKeys = new List<string>();
			foreach (string key in keys)
			{
				if (info.cache.TryGetValue(key, out var tmp))
				{
					if (tmp != null)
					{
						results[key] = tmp;
					}
				}
				else
				{
					info.cache[key] = null;
					remainingKeys.Add(key);
				}
			}
			foreach (KeyValuePair<string, string> entry in info.store.Get(remainingKeys, DateTime.Now, areAllFieldsRequired, dicPlaylistValues))
			{
				XmlDocument doc = new XmlDocument();
				doc.LoadXml(entry.Value);
				info.cache[entry.Key] = doc;
				results[entry.Key] = doc;
			}
			return results;
		}

		public void Store(string filePath)
		{
			XmlDocument xdoc = new XmlDocument();
			xdoc.Load(filePath);
			Store(xdoc);
		}

		public void Store(XmlDocument record)
		{
			GetStoreInfo(record.DocumentElement.Name).store.Store(record.DocumentElement);
		}

		public void StoreData(string filePath)
		{
			XmlDocument xdoc = new XmlDocument();
			xdoc.Load(filePath);
			StoreData(xdoc);
		}

		public void StoreData(XmlDocument data)
		{
			StoreData(data.DocumentElement.ChildNodes[0].Name, DocToElem(data));
		}

		public void StoreData(string recordType, IEnumerable<XmlElement> records)
		{
			GetStoreInfo(recordType).store.StoreData(records);
		}

		public void Delete(string recordType)
		{
			GetStoreInfo(recordType).store.Truncate();
			Log.Info("Deleted {0} record", recordType);
		}

		public void Delete(string recordType, string key)
		{
			GetStoreInfo(recordType).store.Delete(key);
		}

		public void Delete(string recordType, IEnumerable<string> keys)
		{
			GetStoreInfo(recordType).store.DeleteKeys(keys);
		}

		public List<string> GetDataKeysList(string recordType)
		{
			return GetStoreInfo(recordType).store.GetAllKeys();
		}

		public List<string> GetDataKeysList(string recordType, string wildCard)
		{
			if (string.IsNullOrEmpty(wildCard))
			{
				return new List<string>();
			}
			return GetStoreInfo(recordType).store.GetKeys(wildCard);
		}

		public List<string> GetDataKeysList(string recordType, IEnumerable<string> wildCards)
		{
			List<string> result = new List<string>();
			foreach (string wildCard in wildCards)
			{
				result.AddRange(GetDataKeysList(recordType, wildCard));
			}
			return result;
		}

		public IEnumerable<string> GetDataRecordTypes()
		{
			FileInfo[] records = new DirectoryInfo(Config.DataRecordDescriptorsRoot).GetFiles("*.xml");
			List<string> result = new List<string>(records.Length);
			FileInfo[] array = records;
			foreach (FileInfo f in array)
			{
				result.Add(Path.GetFileNameWithoutExtension(f.Name));
			}
			return result;
		}

		public IEnumerable<string> GetDataViewTypes()
		{
			FileInfo[] views = new DirectoryInfo(Config.DataViewDescriptorsRoot).GetFiles("*.xml");
			List<string> result = new List<string>(views.Length);
			FileInfo[] array = views;
			foreach (FileInfo f in array)
			{
				result.Add(Path.GetFileNameWithoutExtension(f.Name));
			}
			return result;
		}

		public IEnumerable<string> GetTypes()
		{
			FileInfo[] records = new DirectoryInfo(Config.DataRecordDescriptorsRoot).GetFiles("*.xml");
			FileInfo[] views = new DirectoryInfo(Config.DataViewDescriptorsRoot).GetFiles("*.xml");
			List<string> result = new List<string>(records.Length + views.Length);
			FileInfo[] array = records;
			foreach (FileInfo f in array)
			{
				result.Add(Path.GetFileNameWithoutExtension(f.Name));
			}
			FileInfo[] array2 = views;
			foreach (FileInfo f2 in array2)
			{
				result.Add(Path.GetFileNameWithoutExtension(f2.Name));
			}
			return result;
		}

		public void Clean()
		{
			foreach (string t in GetTypes())
			{
				Clean(t);
			}
		}

		[Obsolete("This function will be removed soon")]
		public void Clean(int maxDeletes)
		{
		}

		[Obsolete("This function will be removed soon")]
		public void Clean(int maxDeletes, int folderThreshold)
		{
		}

		public void Clean(string recordType)
		{
			GetStoreInfo(recordType).store.Clean();
		}

		[Obsolete("This function will be removed soon")]
		public void Clean(string recordType, int maxDeletes, int folderThreshold)
		{
		}

		public void TruncateRecord(string recordType)
		{
			GetStoreInfo(recordType).store.Truncate();
			Log.Info("Truncated {0} record", recordType);
		}

		public static string GetKey(XmlElement e, DataRecordDescriptor descriptor)
		{
			StringBuilder bldr = new StringBuilder();
			string[] key = descriptor.Key;
			foreach (string node in key)
			{
				bldr.Append(XmlUtil.GetNodeValue(e.SelectSingleNode(node)));
				bldr.Append('_');
			}
			bldr.Remove(bldr.Length - 1, 1);
			return bldr.ToString();
		}

		public static DateTime? GetExpiration(XmlElement e, DataRecordDescriptor descriptor)
		{
			if (descriptor.ExpirationXPath == null)
			{
				return null;
			}
			XmlNode expirationNode = e.SelectSingleNode(descriptor.ExpirationXPath);
			if (expirationNode == null)
			{
				throw new DataAccessException("Expiration Path ({0}) not found for record type ({1})", descriptor.ExpirationXPath, e.Name);
			}
			TimeZoneInfo timeZone = null;
			return Toolbox.StringToDateTimeUTC(tzi: descriptor.ExpirationType switch
			{
				DataRecordDescriptor.TimeFormat.Local => TimeZoneInfo.Local, 
				DataRecordDescriptor.TimeFormat.UTC => TimeZoneInfo.Utc, 
				DataRecordDescriptor.TimeFormat.Eastern => TimeZoneInfo.FindSystemTimeZoneById("Eastern Standard Time"), 
				DataRecordDescriptor.TimeFormat.Epoch => TimeZoneInfo.Utc, 
				_ => throw new DataAccessException("Expiration Type not set: ({0})", e.Name), 
			}, t: XmlUtil.GetNodeValue(expirationNode), fmt: descriptor.ExpirationFormat).AddSeconds(descriptor.ExpirationTime);
		}

		protected override void DisposeManaged()
		{
			foreach (KeyValuePair<DalKey, StoreInfo> s in stores)
			{
				s.Value.store.Dispose();
				s.Value.cache.Clear();
			}
			base.DisposeManaged();
		}

		private StoreInfo CreateStoreInfo(string typeName, IDalStore dalstore, DataDescriptor desc)
		{
			StoreInfo info = new StoreInfo();
			info.created = DateTime.Now;
			info.store = dalstore;
			info.cache = new Dictionary<string, XmlDocument>();
			info.descriptor = desc;
			DalKey dalKey = new DalKey();
			dalKey.TypeName = typeName;
			dalKey.ThreadId = Thread.CurrentThread.ManagedThreadId;
			DalKey key = dalKey;
			stores[key] = info;
			return info;
		}
		protected sealed class StoreInfo
		{
			public Dictionary<string, XmlDocument> cache;

			public IDalStore store;

			public DateTime created;

			public DataDescriptor descriptor;
		}

		private class DalKey
		{
			public string TypeName;

			public int ThreadId;

			public override bool Equals(object obj)
			{
				if (obj is DalKey other && other.TypeName == TypeName)
				{
					return other.ThreadId == ThreadId;
				}
				return false;
			}

			public override int GetHashCode()
			{
				return TypeName.GetHashCode() + ThreadId.GetHashCode();
			}

			public override string ToString()
			{
				return TypeName + "/" + ThreadId;
			}
		}

		private Dictionary<DalKey, StoreInfo> stores = new Dictionary<DalKey, StoreInfo>();

		private Dictionary<string, string> dicPlaylistValues = new Dictionary<string, string>();

		public DataAccessLayer()
		{
			CreateStoreInfo("system", new SysInfoStore("system"), null);
			CreateStoreInfo("identity", new SysInfoStore("identity"), null);
			CreateStoreInfo("event", new SysInfoStore("event"), null);
		}

		public DataAccessLayer(Dictionary<string, string> dicPlaylistValues)
		{
			this.dicPlaylistValues = dicPlaylistValues;
			CreateStoreInfo("system", new SysInfoStore("system"), null);
			CreateStoreInfo("identity", new SysInfoStore("identity"), null);
			CreateStoreInfo("event", new SysInfoStore("event"), null);
		}

		private IEnumerable<XmlElement> DocToElem(XmlDocument doc)
		{
			foreach (object item in doc.DocumentElement.ChildNodes)
			{
				if (item is XmlElement)
				{
					yield return item as XmlElement;
				}
			}
		}
	}
}
