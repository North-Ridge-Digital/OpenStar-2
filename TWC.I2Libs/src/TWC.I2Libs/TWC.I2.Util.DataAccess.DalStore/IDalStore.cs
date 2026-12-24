using System.Collections.Generic;
using System.Xml;
using System;

namespace TWC.I2.Util.DataAccess.DalStore
{
	public interface IDalStore : IDisposable
	{
		void Init(DataAccessLayer owner);

		string Get(string key, DateTime expiration, bool allFieldsRequired, Dictionary<string, string> dicPlaylistValues);

		Dictionary<string, string> Get(IEnumerable<string> keys, DateTime expiration, bool bAllFieldsRequired, Dictionary<string, string> dicPlaylistValues);

		List<string> GetKeys(string wildCard);

		List<string> GetAllKeys();

		void Truncate();

		void Clear();

		void Clean();

		void Delete(string key);

		void DeleteKeys(IEnumerable<string> keys);

		void Store(XmlElement singleRecord);

		void StoreData(string fileName);

		void StoreData(IEnumerable<XmlElement> records);
	}
}
