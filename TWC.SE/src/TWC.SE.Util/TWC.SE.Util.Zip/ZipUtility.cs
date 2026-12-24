using System;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using ICSharpCode.SharpZipLib.Zip;
using TWC.Util;

namespace TWC.SE.Util.Zip;

public class ZipUtility : IDisposable
{
	private ZipFile zipFile;

	public ZipFile ZipFile => zipFile;

	public ZipUtility(string zipFileName)
	{
		if (!File.Exists(zipFileName))
		{
			throw new FileNotFoundException($"The given zip file '{zipFileName}' does not exist", zipFileName);
		}
		zipFile = new ZipFile(zipFileName);
	}

	public void Extract(string entry, string outputFile)
	{
		ZipEntry entry2 = ZipFile.GetEntry(entry);
		if (entry2 == null)
		{
			throw new FileNotFoundException($"The file {entry} could not be found inside zip file {ZipFile.Name}", entry);
		}
		string directoryName = Path.GetDirectoryName(outputFile);
		if (!string.IsNullOrEmpty(directoryName))
		{
			Directory.CreateDirectory(directoryName);
		}
		using Stream inputStream = ZipFile.GetInputStream(entry2);
		StreamToFile(inputStream, outputFile);
	}

	public void ExtractAll(string destination)
	{
		Directory.CreateDirectory(destination);
		foreach (ZipEntry item in ZipFile)
		{
			if (item.IsDirectory)
			{
				Directory.CreateDirectory(Path.Combine(destination, item.Name));
			}
			else if (item.IsFile)
			{
				string text = Path.Combine(destination, item.Name);
				string directoryName = Path.GetDirectoryName(text);
				Directory.CreateDirectory(directoryName);
				using Stream inputStream = ZipFile.GetInputStream(item);
				StreamToFile(inputStream, text);
			}
		}
	}

	public List<string> ExtractAllMatching(Predicate<ZipEntry> test, string destination)
	{
		List<string> list = new List<string>();
		Directory.CreateDirectory(destination);
		foreach (ZipEntry item in ZipFile)
		{
			if (!test(item))
			{
				continue;
			}
			if (item.IsDirectory)
			{
				Directory.CreateDirectory(Path.Combine(destination, item.Name));
				continue;
			}
			string text = Path.Combine(destination, item.Name);
			Directory.CreateDirectory(Path.GetDirectoryName(text));
			using (Stream inputStream = ZipFile.GetInputStream(item))
			{
				StreamToFile(inputStream, text);
			}
			list.Add(text);
		}
		return list;
	}

	public List<string> ExtractAllMatching(Regex r, string destination)
	{
		return ExtractAllMatching((ZipEntry e) => !e.IsDirectory && r.IsMatch(e.Name), destination);
	}

	public List<string> ExtractAllMatching(string wildcard, string destination)
	{
		Regex r = new Regex(WildcardToRegex(wildcard));
		return ExtractAllMatching(r, destination);
	}

	public void Dispose()
	{
		ZipFile.Close();
	}

	private static void StreamToFile(Stream inputStream, string outputFile)
	{
		using FileStream writeStream = new FileStream(outputFile, FileMode.Create, FileAccess.Write);
		Toolbox.CopyStream(inputStream, writeStream);
	}

	private static string WildcardToRegex(string pattern)
	{
		return "^" + Regex.Escape(pattern).Replace("\\*", ".*").Replace("\\?", ".") + "$";
	}
}
