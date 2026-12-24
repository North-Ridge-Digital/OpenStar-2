using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Xml.Linq;
using System.Xml.Schema;
using System.Xml;
using System;
using TWC.Util.Logging;

namespace TWC.I2.Util.DataAccess.DalStore
{
	internal class BackgroundImageDataView : DalViewStore
	{
		private const char FilePathSeparator = '/';

		private const string TOKEN_GENERIC = "[generic]";

		private const string TOKEN_LOC = "[loc]";

		private const string TOKEN_ALERT = "[alert]";

		private const string TOKEN_WX = "[wx]";

		private const string TOKEN_SEASON = "[season]";

		private const int MAX_ITERATIONS = 10000;

		private static List<string> localBackgroundImagePaths = new List<string>();

		private static string backgroundImageFilePrefix = "";

		public BackgroundImageDataView(DataViewDescriptor desc)
			: base(desc)
		{
		}

		public override string Get(string key, DateTime expiration, bool allFieldsRequired, Dictionary<string, string> dicPlaylistValues)
		{
			if (descriptor.DataType != "LocalBackgroundImage")
			{
				return null;
			}
			try
			{
				XmlDocument res = GetDataView(key, descriptor, allFieldsRequired);
				return HandleLocalBackgroundImageDataView(res, key, descriptor, allFieldsRequired)?.DocumentElement.OuterXml;
			}
			catch (Exception innerException)
			{
				throw new DataAccessException($"Error retreiving DataView '{descriptor.DataType}' with key '{key}'.", innerException);
			}
		}

		public XmlDocument HandleLocalBackgroundImageDataView(XmlDocument res, string key, DataViewDescriptor descriptor, bool allFieldsRequired)
		{
			XmlDocument resReturn = res;
			backgroundImageFilePrefix = GetBackgroundImageFieldValue(resReturn, "filePrefix");
			if (string.IsNullOrEmpty(backgroundImageFilePrefix))
			{
				backgroundImageFilePrefix = "domestic\\backgrounds\\Enhanced";
				Log.Debug("BackgroundImageDataView:HandleLocalBackgroundImageDataView new MachineConfigManager");
				MachineConfigManager mcm = new MachineConfigManager();
				if (mcm.HasFlag("Domestic_SD_Universe"))
				{
					backgroundImageFilePrefix = "domesticSD\\backgrounds\\Enhanced";
				}
				Log.Warning("BackgroundImageDataView - 'filePrefix' was not specified in 'Events' file, defaulting to {0}", backgroundImageFilePrefix);
			}
			if (resReturn != null)
			{
				if (localBackgroundImagePaths.Count == 0)
				{
					InitLocalBackgroundImagePaths();
				}
				string locBucket = GetBackgroundImageFieldValue(resReturn, "locBucket");
				string alertBucket = GetBackgroundImageFieldValue(resReturn, "alertBucket");
				string wxBucket = GetBackgroundImageFieldValue(resReturn, "wxBucket");
				string season = "[generic]";
				string filename = "";
				int i = 0;
				bool bValidImageFile = false;
				string fullFilename = "";
				string firstFilename = "";
				while (!bValidImageFile && i < 10000)
				{
					try
					{
						fullFilename = GetBackgroundImageFieldValue(resReturn, "text");
					}
					catch (Exception)
					{
						fullFilename = "";
					}
					if (i == 0)
					{
						firstFilename = fullFilename;
					}
					else if (firstFilename == fullFilename)
					{
						Log.Debug("HandleLocalBackgroundImageDataView: Looped all the way around, index = {0}", i.ToString());
						break;
					}
					if (fullFilename.Contains('/'))
					{
						try
						{
							season = fullFilename.Split('/')[0];
						}
						catch (Exception)
						{
							season = "[generic]";
						}
						try
						{
							filename = fullFilename.Split('/')[1];
						}
						catch (Exception)
						{
							filename = "";
						}
					}
					else
					{
						filename = fullFilename;
					}
					int patternAttempt = 0;
					if (string.IsNullOrEmpty(alertBucket))
					{
						patternAttempt = 2;
					}
					string backgroundImageFileName = "";
					while (!bValidImageFile && patternAttempt < localBackgroundImagePaths.Count)
					{
						string pathPart = localBackgroundImagePaths[patternAttempt].Replace("[loc]", locBucket).Replace("[alert]", alertBucket).Replace("[wx]", wxBucket)
							.Replace("[season]", season)
							.Replace("[generic]", "generic");
						backgroundImageFileName = Path.Combine(backgroundImageFilePrefix, pathPart, filename);
						if (DoesLocalBackgroundImageFileExist(backgroundImageFileName))
						{
							SetBackgroundImagePathNameInRecord(resReturn, backgroundImageFileName);
							bValidImageFile = true;
						}
						else
						{
							patternAttempt++;
						}
					}
					if (!bValidImageFile)
					{
						base.Dal.Clear();
						resReturn = GetDataView(key, descriptor, allFieldsRequired, useCache: false);
					}
					i++;
				}
				if (!bValidImageFile)
				{
					string defaultFileName = GetBackgroundImageFieldValue(resReturn, "defaultFile");
					if (!string.IsNullOrEmpty(defaultFileName))
					{
						defaultFileName = Path.Combine(Config.VizImageRoot, defaultFileName.Replace("/", "\\"));
						SetBackgroundImagePathNameInRecord(resReturn, defaultFileName);
						Log.Warning("BackgroundImageDataView - Could not find a valid background image --> using default background image: {0}", GetBackgroundImageFieldValue(resReturn, "backgroundImagePathName"));
					}
					else
					{
						Log.Error("BackgroundImageDataView - Could not find a valid background image, default background image NOT specified - NO BACKGROUND FOUND!");
					}
				}
			}
			return resReturn;
		}

		private string GetBackgroundImageFieldValue(XmlDocument doc, string fieldName)
		{
			string value = "";
			foreach (XmlNode node in doc.SelectNodes($"/LocalBackgroundImage/{fieldName}"))
			{
				if (!string.IsNullOrEmpty(node.InnerText))
				{
					value = node.InnerText;
					break;
				}
			}
			return value;
		}

		private void SetBackgroundImagePathNameInRecord(XmlDocument doc, string value)
		{
			foreach (XmlNode node in doc.SelectNodes("/LocalBackgroundImage/backgroundImagePathName"))
			{
				node.InnerText = value;
			}
		}

		private bool DoesLocalBackgroundImageFileExist(string imageFile)
		{
			bool bExists = false;
			if (string.IsNullOrEmpty(imageFile))
			{
				return bExists;
			}
			string fullFilePath = Path.Combine(Config.VizImageRoot, imageFile.Replace("/", "\\"));
			return FileUtility.DoesFileExist(fullFilePath);
		}

		private static void InitLocalBackgroundImagePaths()
		{
			try
			{
				localBackgroundImagePaths.Clear();
				XDocument doc = GetBackgroundImageConfigDocument();
				if (doc == null)
				{
					return;
				}
				IEnumerable<string> paths = doc.Element("BackgroundImageConfig").Elements("BackgroundImagePath").Select(delegate(XElement elem)
				{
					string value = elem.Element("Part1").Value;
					string value2 = elem.Element("Part2").Value;
					string value3 = elem.Element("Part3").Value;
					return value + "\\" + value2 + "\\" + value3;
				});
				foreach (string path in paths)
				{
					localBackgroundImagePaths.Add(path);
				}
			}
			catch (Exception ex)
			{
				localBackgroundImagePaths.Clear();
				localBackgroundImagePaths.Add("[loc]\\[alert]\\[generic]");
				localBackgroundImagePaths.Add("[generic]\\[alert]\\[generic]");
				localBackgroundImagePaths.Add("[loc]\\[wx]\\[season]");
				localBackgroundImagePaths.Add("[loc]\\[wx]\\[generic]");
				localBackgroundImagePaths.Add("[generic]\\[wx]\\[season]");
				localBackgroundImagePaths.Add("[generic]\\[wx]\\[generic]");
				localBackgroundImagePaths.Add("[loc]\\[generic]\\[season]");
				localBackgroundImagePaths.Add("[loc]\\[generic]\\[generic]");
				localBackgroundImagePaths.Add("[generic]\\[generic]\\[season]");
				localBackgroundImagePaths.Add("[generic]\\[generic]\\[generic]");
				Log.Warning("Error loading background path config file in InitLocalBackgroundImagePaths: {0}\n{1}. Using default order.", ex.Message, ex);
			}
			finally
			{
				for (int i = 0; i < localBackgroundImagePaths.Count; i++)
				{
				}
			}
		}

		private static XDocument GetBackgroundImageConfigDocument()
		{
			string path = Path.Combine(Config.ManagedConfigRoot, "BackgroundImageConfig.xml");
			if (!File.Exists(path))
			{
				return null;
			}
			try
			{
				string s = File.ReadAllText(path);
				XDocument doc = XDocument.Parse(s);
				XmlSchemaSet schemas = new XmlSchemaSet();
				schemas.Add("", XmlReader.Create(Path.Combine(Config.XmlSchemaRoot, "BackgroundImageConfig.xsd")));
				bool errors = false;
				doc.Validate(schemas, delegate(object o, ValidationEventArgs e)
				{
					Log.Error("BackgroundImageDataView: Validation error, loading {0} : {1}", path, e.Exception);
					errors = true;
				});
				if (!errors)
				{
					return doc;
				}
				return null;
			}
			catch (Exception ex)
			{
				Log.Error("BackgroundImageDataView: Error loading Background Image Config File {0} : {1}", path, ex.ToString());
				return null;
			}
		}
	}
}
