using System;
using System.IO;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

namespace TWC.SE.Build;

public class CopyDirectory : Task
{
	private string sourceFolder;

	private string destinationFolder;

	[Required]
	public string SourceFolder
	{
		get
		{
			return sourceFolder;
		}
		set
		{
			sourceFolder = value;
		}
	}

	[Required]
	public string DestinationFolder
	{
		get
		{
			return destinationFolder;
		}
		set
		{
			destinationFolder = value;
		}
	}

	public override bool Execute()
	{
		bool result = true;
		base.Log.LogMessage("Copying from {0} to {1}", SourceFolder, DestinationFolder);
		try
		{
			copyAll(new DirectoryInfo(SourceFolder), new DirectoryInfo(DestinationFolder));
		}
		catch (Exception exception)
		{
			base.Log.LogErrorFromException(exception);
			result = false;
		}
		return result;
	}

	private void copyAll(DirectoryInfo source, DirectoryInfo target)
	{
		if (!Directory.Exists(target.FullName))
		{
			Directory.CreateDirectory(target.FullName);
		}
		FileInfo[] files = source.GetFiles();
		foreach (FileInfo fileInfo in files)
		{
			if ((fileInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				fileInfo.CopyTo(Path.Combine(target.FullName, fileInfo.Name), overwrite: true);
			}
		}
		DirectoryInfo[] directories = source.GetDirectories();
		foreach (DirectoryInfo directoryInfo in directories)
		{
			if ((directoryInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				DirectoryInfo target2 = target.CreateSubdirectory(directoryInfo.Name);
				copyAll(directoryInfo, target2);
			}
		}
	}
}
