using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Xml.Serialization;
using System;
using TWC.SE.Util;
using TWC.Util.Logging;

namespace TWC.I2.Updater
{
	public class FolderSnapshot
	{

		public static FolderSnapshot Load(string folder)
		{
			string snapshotFileName = GetSnapshotFileName(folder);
			if (File.Exists(snapshotFileName))
			{
				try
				{
					FolderSnapshot snapshot = SETools.DeserializeObject<FolderSnapshot>(snapshotFileName);
					snapshot.Folder = folder;
					return snapshot;
				}
				catch (Exception ex)
				{
					Log.Error("Error reading snapshot file: " + ex.Message);
					return null;
				}
			}
			return null;
		}

		public static FolderSnapshot Create(string folder, string filePatterns = null)
		{
			return new FolderSnapshot(folder, filePatterns);
		}

		public static void Delete(string folder)
		{
			string snapshotFileName = GetSnapshotFileName(folder);
			if (File.Exists(snapshotFileName))
			{
				File.Delete(snapshotFileName);
			}
		}

		private static string GetSnapshotFileName(string folder)
		{
			if (string.IsNullOrEmpty(folder))
			{
				throw new ArgumentException("The folder parameter must specify an existing directory.", "folder");
			}
			if (!Directory.Exists(folder))
			{
				throw new DirectoryNotFoundException($"The directory '{folder}' does not exist.");
			}
			return Path.Combine(folder, "snapshot.xml");
		}

		private static bool FilePatternsMatch(string a, string b)
		{
			if (a == null)
			{
				if (b != null)
				{
					return b == "*.*";
				}
				return true;
			}
			if (b == null)
			{
				return a == "*.*";
			}
			if (string.Compare(a, b, ignoreCase: true) == 0)
			{
				return true;
			}
			char[] separator = new char[1] { ';' };
			IEnumerator<string> apatterns = a.Split(separator, StringSplitOptions.RemoveEmptyEntries).OrderBy((string x) => x, StringComparer.InvariantCultureIgnoreCase).GetEnumerator();
			IEnumerator<string> bpatterns = b.Split(separator, StringSplitOptions.RemoveEmptyEntries).OrderBy((string x) => x, StringComparer.InvariantCultureIgnoreCase).GetEnumerator();
			while (apatterns.MoveNext())
			{
				if (!bpatterns.MoveNext())
				{
					return false;
				}
				if (string.Compare(apatterns.Current, bpatterns.Current, ignoreCase: true) != 0)
				{
					return false;
				}
			}
			return !bpatterns.MoveNext();
		}

		private FolderSnapshot()
		{
			existingFiles = new SortedList<string, ExistingFile>(StringComparer.InvariantCultureIgnoreCase);
		}

		private FolderSnapshot(string folder, string filePatterns = null)
			: this()
		{
			Folder = Path.GetFullPath(folder);
			FilePatterns = (string.IsNullOrEmpty(filePatterns) ? "*.*" : filePatterns);
			string[] allFileNames = GetFileNames();
			string[] array = allFileNames;
			foreach (string fileName in array)
			{
				ExistingFile e = new ExistingFile(fileName);
				existingFiles.Add(e.Name, e);
			}
			Save();
		}

		private string[] GetFileNames()
		{
			string[] patterns = FilePatterns.Split(new char[1] { ';' }, StringSplitOptions.RemoveEmptyEntries);
			if (patterns.Length == 0)
			{
				FilePatterns = "*.*";
				patterns = new string[1] { FilePatterns };
			}
			SortedList<string, string> allFileNames = new SortedList<string, string>(StringComparer.InvariantCultureIgnoreCase);
			string[] array = patterns;
			foreach (string pattern in array)
			{
				string[] matchingFileNames = Directory.GetFiles(Folder, pattern);
				string[] array2 = matchingFileNames;
				foreach (string matchingFileName in array2)
				{
					if (!allFileNames.ContainsKey(matchingFileName) && !matchingFileName.EndsWith("\\snapshot.xml", StringComparison.InvariantCultureIgnoreCase))
					{
						allFileNames.Add(matchingFileName, matchingFileName);
					}
				}
			}
			return allFileNames.Keys.ToArray();
		}

		private const string SnapshotFileName = "snapshot.xml";

		private SortedList<string, ExistingFile> existingFiles;

		[XmlIgnore]
		public string Folder { get; set; }

		public string FilePatterns { get; set; }

		[XmlElement("Counter")]
		public int CounterValue { get; set; }

		[XmlIgnore]
		public int Counter
		{
			get
			{
				return CounterValue;
			}
			set
			{
				if (value != CounterValue)
				{
					CounterValue = value;
					Save();
				}
			}
		}

		public ExistingFile[] ExistingFiles
		{
			get
			{
				return existingFiles.Values.ToArray();
			}
			set
			{
				existingFiles.Clear();
				if (value != null)
				{
					foreach (ExistingFile e in value)
					{
						existingFiles.Add(e.Name, e);
					}
				}
			}
		}

		public bool IsUpToDate()
		{
			string[] fileNames = GetFileNames();
			if (fileNames.Length != existingFiles.Count)
			{
				return false;
			}
			string[] array = fileNames;
			foreach (string fileName in array)
			{
				if (!existingFiles.TryGetValue(Path.GetFileName(fileName), out var e) || !e.IsUpToDate(Folder))
				{
					return false;
				}
			}
			return true;
		}

		private void Save()
		{
			string snapshotFileName = GetSnapshotFileName(Folder);
			SETools.SerializeObject(this, snapshotFileName);
		}

		private static string GetFileHashString(string filename)
		{
			using FileStream fs = new FileStream(filename, FileMode.Open, FileAccess.Read);
			MD5CryptoServiceProvider provider = new MD5CryptoServiceProvider();
			byte[] hashBytes = provider.ComputeHash(fs);
			return BitConverter.ToString(hashBytes).ToLower();
		}
		public class ExistingFile
		{
			public string Name { get; set; }

			public string Hash { get; set; }

			public DateTime Date { get; set; }

			public ExistingFile()
			{
			}

			public ExistingFile(string filename)
			{
				Name = Path.GetFileName(filename);
				Date = File.GetLastWriteTime(filename);
				Hash = GetFileHashString(filename);
			}

			public bool IsUpToDate(string folder)
			{
				string filename = Path.Combine(folder, Name);
				if (File.Exists(filename) && File.GetLastWriteTime(filename) == Date)
				{
					string hash = GetFileHashString(filename);
					return hash == Hash;
				}
				return false;
			}
		}
	}
}
