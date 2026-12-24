using System;
using System.Collections.Generic;
using System.IO;
using System.Xml;
using System.Xml.Serialization;
using System.Xml.XPath;
using ICSharpCode.SharpZipLib.Zip;

namespace TWC.SE.StarBundle;

[XmlType("StarBundle")]
public class StarBundleInfo
{
	public static readonly string MANIFEST_UNIX = "MetaData/manifest.xml";

	public static readonly string MANIFEST_DOS = "MetaData\\manifest.xml";

	private DateTime applyDate = DateTime.MinValue;

	private bool localTime;

	private List<FileAction> fileActions;

	private bool okToDelete = true;

	[XmlIgnore]
	public string StagedFileName { get; set; }

	[XmlIgnore]
	public bool OkToDelete
	{
		get
		{
			return okToDelete;
		}
		set
		{
			okToDelete = value;
		}
	}

	[XmlIgnore]
	public bool IsTimeToProcess
	{
		get
		{
			if (localTime)
			{
				return applyDate < DateTime.Now;
			}
			return applyDate < DateTime.UtcNow;
		}
	}

	public ulong Version { get; set; }

	public string ApplyDate
	{
		get
		{
			return applyDate.ToString();
		}
		set
		{
			applyDate = DateTime.Parse(value);
		}
	}

	public string Type { get; set; }

	public bool ApplyLocalTime
	{
		get
		{
			return localTime;
		}
		set
		{
			localTime = value;
		}
	}

	[XmlArrayItem("Update", typeof(UpdateAction))]
	[XmlArrayItem("Add", typeof(AddAction))]
	[XmlArrayItem("Delete", typeof(DeleteAction))]
	public List<FileAction> FileActions
	{
		get
		{
			return fileActions;
		}
		set
		{
			fileActions = value;
		}
	}

	public void AddAction(FileAction action)
	{
		if (fileActions.Count == 0)
		{
			fileActions.Add(action);
			return;
		}
		int num;
		for (num = fileActions.Count - 1; num >= 0; num--)
		{
			FileAction fileAction = fileActions[num];
			if (fileAction.Version < action.Version)
			{
				break;
			}
		}
		fileActions.Insert(num + 1, action);
	}

	public void UpdateFileActionVersions()
	{
		for (int i = 0; i < fileActions.Count; i++)
		{
			FileAction fileAction = fileActions[i];
			if (fileAction.Version == null)
			{
				fileAction.Version = new FileAction.ActionVersion(Version);
			}
			else if (fileAction.Version.Version == 0)
			{
				fileAction.Version.Version = Version;
			}
			fileAction.Dest = fileAction.Dest.Replace(Path.AltDirectorySeparatorChar, Path.DirectorySeparatorChar);
		}
	}

	public bool RemoveSupersededActions()
	{
		return RemoveSupersededActions(0, fileActions.Count - 1);
	}

	public bool RemoveSupersededActions(int start, int end)
	{
		bool result = false;
		List<FileAction> list = new List<FileAction>();
		for (int i = 0; i <= end; i++)
		{
			FileAction fileAction = fileActions[i];
			bool flag = false;
			for (int j = i + 1; j < fileActions.Count; j++)
			{
				FileAction action = fileActions[j];
				if (fileAction.IsSupersededBy(action))
				{
					flag = true;
					result = true;
					break;
				}
			}
			if (!flag)
			{
				list.Add(fileAction);
			}
		}
		fileActions = list;
		return result;
	}

	public bool HasSupersededActions(FileAction action)
	{
		foreach (FileAction fileAction in FileActions)
		{
			if (action.IsSupersededBy(fileAction))
			{
				return true;
			}
		}
		return false;
	}

	public XmlDocument GetManifestDoc()
	{
		XmlDocument xmlDocument = new XmlDocument();
		XPathNavigator xPathNavigator = xmlDocument.CreateNavigator();
		using XmlWriter xmlWriter = xPathNavigator.AppendChild();
		XmlSerializerNamespaces xmlSerializerNamespaces = new XmlSerializerNamespaces();
		xmlSerializerNamespaces.Add("", "");
		XmlSerializer xmlSerializer = new XmlSerializer(typeof(StarBundleInfo));
		xmlSerializer.Serialize(xmlWriter, this, xmlSerializerNamespaces);
		return xmlDocument;
	}

	public static StarBundleInfo GetStarBundleInfo(string stagedBundle)
	{
		try
		{
			using ZipFile zipFile = new ZipFile(stagedBundle);
			ZipEntry zipEntry = zipFile.GetEntry(MANIFEST_DOS) ?? zipFile.GetEntry(MANIFEST_UNIX);
			if (zipEntry == null)
			{
				throw new FileNotFoundException($"Manifest for Bundle {stagedBundle} could not be found");
			}
			using XmlReader xmlReader = XmlReader.Create(zipFile.GetInputStream(zipEntry));
			XmlSerializer xmlSerializer = new XmlSerializer(typeof(StarBundleInfo));
			StarBundleInfo starBundleInfo = (StarBundleInfo)xmlSerializer.Deserialize(xmlReader);
			starBundleInfo.StagedFileName = stagedBundle;
			starBundleInfo.UpdateFileActionVersions();
			return starBundleInfo;
		}
		catch (FileNotFoundException)
		{
			throw;
		}
		catch (Exception innerException)
		{
			throw new FileNotFoundException($"Manifest for Bundle {stagedBundle} could not be found", innerException);
		}
	}
}
