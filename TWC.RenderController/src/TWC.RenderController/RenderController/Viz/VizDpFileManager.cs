using System.Collections.Generic;
using System.IO;
using System.Xml;
using System;
using TWC.I2.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.RenderController.Viz
{
	public class VizDpFileManager
	{
		private string backupFilePath;

		private List<string> files = new List<string>();

		private static VizDpFileManager instance = null;

		public static VizDpFileManager Instance()
		{
			if (instance == null)
			{
				instance = new VizDpFileManager();
			}
			return instance;
		}

		public void UpdateDpFiles(IEnumerable<string> updatedDpFiles)
		{
			foreach (string dpfile in updatedDpFiles)
			{
				string path = dpfile.ToLower();
				if (!files.Contains(path))
				{
					files.Add(path);
				}
			}
			SaveBackupFile();
		}

		public void SendUpdatedDPFiles()
		{
			foreach (string path in files)
			{
				string cmd = $"{VizConnection.Instance().DataDevice}*PARAMETER*OnTheFlyDPFile SET {path}";
				VizConnection.Instance().SendGenericCmd(cmd, 0uL);
			}
			files.Clear();
			DeleteBackupFile();
		}

		private void LoadBackupFile()
		{
			try
			{
				if (!File.Exists(backupFilePath))
				{
					return;
				}
				XmlDocument doc = new XmlDocument();
				doc.Load(backupFilePath);
				foreach (XmlElement e in doc.DocumentElement.SelectNodes("DpFile"))
				{
					files.Add(XmlUtil.GetAttr(e, "path"));
				}
			}
			catch (Exception ex)
			{
				Log.Error("VizDpFileManager: Error loading backup file: '{0}'", ex.ToString());
			}
		}

		private void SaveBackupFile()
		{
			try
			{
				XmlDocument doc = new XmlDocument();
				XmlElement root = doc.CreateElement("UpdatedDpFiles");
				doc.AppendChild(root);
				foreach (string path in files)
				{
					XmlElement dpFile = doc.CreateElement("DpFile");
					dpFile.SetAttribute("path", path);
					root.AppendChild(dpFile);
				}
				doc.Save(backupFilePath);
			}
			catch (Exception ex)
			{
				Log.Error("VizDpFileManager: Error saving backup file: '{0}'", ex.ToString());
			}
		}

		private void DeleteBackupFile()
		{
			try
			{
				if (File.Exists(backupFilePath))
				{
					File.Delete(backupFilePath);
				}
			}
			catch (Exception ex)
			{
				Log.Error("VizDpFileManager: Error deleting backup file: '{0}'", ex.ToString());
			}
		}

		public VizDpFileManager()
		{
			backupFilePath = Path.Combine(Config.VolatileRoot, "UpdatedVizDpFiles.xml");
			LoadBackupFile();
		}
	}
}
