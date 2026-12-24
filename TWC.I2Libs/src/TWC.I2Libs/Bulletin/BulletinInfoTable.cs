using System.Collections.Generic;
using System.IO;
using System.Xml;
using TWC.I2.Util;
using TWC.SE.Util;
using TWC.Util;

namespace TWC.I2.Bulletin
{
	public class BulletinInfoTable
	{
		private string path = Path.Combine(Config.ManagedConfigRoot, "BulletinInfoCfg.xml");

		private int compressThreshold;

		private string removeActionCd = "";

		private string language = "ENG";

		private FileObjectCache<Dictionary<string, BulletinInfo>> cache;

		public int CompressThreshold
		{
			get
			{
				cache.Get(path);
				return compressThreshold;
			}
		}

		public string Language
		{
			get
			{
				cache.Get(path);
				return language;
			}
		}

		public string RemoveActionCd
		{
			get
			{
				cache.Get(path);
				return removeActionCd;
			}
		}

		public BulletinInfo GetBulletinInfo(string phenomena, string significance, string action)
		{
			Dictionary<string, BulletinInfo> d = cache.Get(path);
			string key = phenomena + significance + action;
			if (d.ContainsKey(key))
			{
				return d[key];
			}
			return null;
		}

		private Dictionary<string, BulletinInfo> Loader(string fname)
		{
			string schemaFileName = Path.Combine(Config.XmlSchemaRoot, "BulletinInfoCfg.xsd");
			XmlDocument doc = SETools.LoadXmlDocument(fname, schemaFileName);
			string ct = doc.SelectSingleNode("BulletinInfoCfg/CompressThreshold").InnerText;
			compressThreshold = int.Parse(ct);
			XmlNode node = doc.SelectSingleNode("BulletinInfoCfg/Language");
			language = ((node == null) ? "ENG" : node.InnerText);
			removeActionCd = doc.SelectSingleNode("BulletinInfoCfg/RemoveActionCd").InnerText;
			Dictionary<string, BulletinInfo> dict = new Dictionary<string, BulletinInfo>();
			XmlNodeList entries = doc.SelectNodes("BulletinInfoCfg/BulletinInfo");
			if (entries != null)
			{
				foreach (XmlNode n in entries)
				{
					BulletinInfo bInfo = BulletinInfo.CreateFromNode(n);
					dict[bInfo.Key] = bInfo;
				}
			}
			return dict;
		}

		public BulletinInfoTable()
		{
			cache = new FileObjectCache<Dictionary<string, BulletinInfo>>(Loader);
		}
	}
}
