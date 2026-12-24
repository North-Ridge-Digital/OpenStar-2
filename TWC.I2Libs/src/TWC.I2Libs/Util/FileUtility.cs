using System.IO;
using System.Linq;
using System;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	internal class FileUtility
	{
		public static bool DoesFileExist(string fullFilePath)
		{
			bool bExists = false;
			if (string.IsNullOrEmpty(fullFilePath))
			{
				return bExists;
			}
			string filePath = "";
			string fileName = "";
			try
			{
				int indexOfLastSlash = fullFilePath.LastIndexOf("\\");
				string contentBeforeLastSlash = "";
				string contentAfterLastSlash = "";
				if (indexOfLastSlash >= 0)
				{
					contentBeforeLastSlash = fullFilePath.Substring(0, indexOfLastSlash);
					contentAfterLastSlash = fullFilePath.Substring(indexOfLastSlash + 1);
				}
				fileName = contentAfterLastSlash;
				filePath = contentBeforeLastSlash;
				bExists = Directory.Exists(filePath);
				if (!bExists)
				{
					return bExists;
				}
				bExists = Directory.EnumerateFiles(filePath, fileName).Any();
			}
			catch (DirectoryNotFoundException)
			{
				bExists = false;
			}
			catch (Exception ex2)
			{
				bExists = false;
				Log.Error("FileUtility - File existence check error, checking for path {0}, file {1} : {2}", filePath, fileName, ex2.ToString());
			}
			return bExists;
		}

		public static string GetFullFilePath(string path)
		{
			string fullFilePath = path.Replace("/", "\\");
			if (!string.IsNullOrEmpty(fullFilePath))
			{
				fullFilePath = fullFilePath.Replace("{VizDataRoot}", Config.VizDataRoot);
			}
			return fullFilePath;
		}
	}
}
