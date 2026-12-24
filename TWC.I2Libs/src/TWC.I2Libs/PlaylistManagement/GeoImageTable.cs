using System.Collections.Generic;
using System.IO;
using System.Xml.Schema;
using System.Xml.Serialization;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.PlaylistManagement
{
	public class GeoImageTable<T> where T : IGeoImageDef
	{

		public GeoImageTable(string tableName, string schemaName)
		{
			filePath = Path.Combine(Config.ManagedConfigRoot, tableName);
			xsdPath = Path.Combine(Config.XmlSchemaRoot, schemaName);
			geoCache = new FileObjectCache<List<T>>(Loader, alwaysCheckExpired: false);
		}

		public void SetDirty()
		{
			geoCache.SetDirty(filePath);
			Find("foo", "bar");
		}

		public T Find(string type, string area)
		{
			List<T> list = geoCache.Get(filePath);
			foreach (T t in list)
			{
				if (t.Type == type && t.Area == area)
				{
					return t;
				}
			}
			return default(T);
		}

		public T Find(string type, float lon, float lat)
		{
			List<T> list = geoCache.Get(filePath);
			foreach (T t in list)
			{
				if (t.Type == type && lon >= t.LowerLeftLong && lon <= t.UpperRightLong && lat >= t.LowerLeftLat && lat <= t.UpperRightLat)
				{
					return t;
				}
			}
			return default(T);
		}
		private FileObjectCache<List<T>> geoCache;

		private string filePath;

		private string xsdPath;

		public IList<T> All => geoCache.Get(filePath);

		private List<T> Loader(string path)
		{
			List<T> list = new List<T>();
			if (File.Exists(path))
			{
				XmlDocument doc = null;
				try
				{
					doc = SETools.LoadXmlDocument(path, xsdPath);
				}
				catch (XmlSchemaException ex)
				{
					Log.Warning("GeoImageTable Loader: exception from XSD {0} about {1}: {2}", xsdPath, path, ex.Message);
				}
				catch (Exception ex2)
				{
					throw new Exception($"GeoImageTable Loader - Invalid xml file {path}: {ex2.Message}", ex2);
				}
				try
				{
					if (doc == null)
					{
						doc = new XmlDocument();
						doc.Load(path);
					}
					XmlSerializer xs = new XmlSerializer(typeof(T));
					foreach (XmlNode n in doc.DocumentElement.ChildNodes)
					{
						XmlNodeReader nr = new XmlNodeReader(n);
						object geoImageDef = xs.Deserialize(nr);
						CheckForCMRDefFileName(geoImageDef);
						list.Add((T)geoImageDef);
					}
				}
				catch (XmlException ex3)
				{
					throw new Exception($"GeoImageTable Loader: Invalid xml file {path} - {ex3.Message}", ex3);
				}
				catch (Exception ex4)
				{
					throw new Exception($"GeoImageTable Loader: Unable to serialize xml file {path} - {ex4.Message}", ex4);
				}
			}
			return list;
		}

		private void CheckForCMRDefFileName(object geoImageDef)
		{
			if (geoImageDef == null || !(geoImageDef is CMRDef))
			{
				return;
			}
			CMRDef cmrDef = (CMRDef)geoImageDef;
			if (!File.Exists(Path.Combine(Config.MapsRoot, cmrDef.FileName)))
			{
				if (!File.Exists(Path.Combine(Config.MapsRoot, cmrDef.DefaultFileName)))
				{
					Log.Error("CMRDEF Loader Error: Unable to find CMR file {0} or {1}", cmrDef.FileName, cmrDef.DefaultFileName);
				}
				else
				{
					Log.Warning("CMRDEF Loader: CMR file {0} not found, using default filename {1}", cmrDef.FileName, cmrDef.DefaultFileName);
					cmrDef.FileName = cmrDef.DefaultFileName;
				}
			}
		}
	}
}
