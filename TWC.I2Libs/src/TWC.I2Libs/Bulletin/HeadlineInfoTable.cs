using System.Collections.Generic;
using System.IO;
using System.Xml;
using TWC.I2.Util;
using TWC.SE.Util;
using TWC.Util;

namespace TWC.I2.Bulletin
{
	public class HeadlineInfoTable
	{

		public HeadlineInfo GetBulletinHeadlineInfo(string phenomena, string significance, string action, string headlineType)
		{
			Dictionary<string, HeadlineInfo> d = cache.Get(path);
			string key = phenomena + significance + action + headlineType;
			if (d.ContainsKey(key))
			{
				return d[key];
			}
			return null;
		}

		private Dictionary<string, HeadlineInfo> Loader(string fname)
		{
			string schemaFileName = Path.Combine(Config.XmlSchemaRoot, "HeadlineCfg.xsd");
			XmlDocument doc = SETools.LoadXmlDocument(fname, schemaFileName);
			Dictionary<string, HeadlineInfo> dict = new Dictionary<string, HeadlineInfo>();
			XmlNodeList entries = doc.SelectNodes("HeadlineCfg/HeadlineInfo");
			if (entries != null)
			{
				foreach (XmlNode n in entries)
				{
					HeadlineInfo bInfo = HeadlineInfo.CreateFromNode(n);
					dict[bInfo.Key] = bInfo;
				}
			}
			return dict;
		}
		private string path = Path.Combine(Config.ManagedConfigRoot, "HeadlineCfg.xml");

		private FileObjectCache<Dictionary<string, HeadlineInfo>> cache;

		public HeadlineInfoTable()
		{
			cache = new FileObjectCache<Dictionary<string, HeadlineInfo>>(Loader);
		}
	}
}
