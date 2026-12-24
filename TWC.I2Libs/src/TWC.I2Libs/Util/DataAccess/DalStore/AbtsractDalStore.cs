using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml;
using System;
using TWC.Util;

namespace TWC.I2.Util.DataAccess.DalStore
{
	public abstract class AbtsractDalStore : Disposable, IDalStore, IDisposable
	{
		public DataAccessLayer Dal { get; private set; }

		public virtual void Init(DataAccessLayer owner)
		{
			Dal = owner;
		}

		public abstract string Get(string key, DateTime expiration, bool bAllFieldsRequired, Dictionary<string, string> dicPlaylistValues);

		public virtual Dictionary<string, string> Get(IEnumerable<string> keys, DateTime expiration, bool bAllFieldsRequired, Dictionary<string, string> dicPlaylistValues)
		{
			Dictionary<string, string> result = new Dictionary<string, string>();
			foreach (string k in keys)
			{
				string val = Get(k, expiration, bAllFieldsRequired, dicPlaylistValues);
				if (val != null)
				{
					result[k] = val;
				}
			}
			return result;
		}

		public abstract void Store(XmlElement record);

		public abstract void StoreData(string fileName);

		public virtual void StoreData(IEnumerable<XmlElement> records)
		{
			foreach (XmlElement r in records)
			{
				Store(r);
			}
		}

		public virtual List<string> GetKeys(string wildCard)
		{
			List<string> result = GetAllKeys();
			if (result.Count == 0)
			{
				return result;
			}
			StringBuilder b = new StringBuilder();
			foreach (char c in wildCard)
			{
				if (c == '*')
				{
					b.Append('.');
				}
				else if (!char.IsLetterOrDigit(c) && !char.IsWhiteSpace(c) && c != '_')
				{
					b.Append('\\');
				}
				b.Append(c);
			}
			Regex r = new Regex(b.ToString());
			return result.FindAll(r.IsMatch);
		}

		public virtual List<string> GetAllKeys()
		{
			return new List<string>();
		}

		public abstract void Truncate();

		public abstract void Clear();

		public virtual void Clean()
		{
		}

		public abstract void Delete(string key);

		public virtual void DeleteKeys(IEnumerable<string> keys)
		{
			foreach (string k in keys)
			{
				Delete(k);
			}
		}
	}
}
