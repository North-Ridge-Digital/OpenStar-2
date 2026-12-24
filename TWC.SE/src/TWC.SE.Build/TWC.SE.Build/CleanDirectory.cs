using System;
using System.IO;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

namespace TWC.SE.Build;

public class CleanDirectory : Task
{
	private string folder;

	[Required]
	public string Folder
	{
		get
		{
			return folder;
		}
		set
		{
			folder = value;
		}
	}

	public override bool Execute()
	{
		bool result = true;
		base.Log.LogMessage("Removing all files/directories from {0}", Folder);
		try
		{
			removeAll(new DirectoryInfo(Folder));
		}
		catch (Exception exception)
		{
			base.Log.LogErrorFromException(exception);
			result = false;
		}
		return result;
	}

	private void removeAll(DirectoryInfo folder)
	{
		FileInfo[] files = folder.GetFiles();
		foreach (FileInfo fileInfo in files)
		{
			if ((fileInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				fileInfo.Delete();
			}
		}
		DirectoryInfo[] directories = folder.GetDirectories();
		foreach (DirectoryInfo directoryInfo in directories)
		{
			if ((directoryInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				removeAll(directoryInfo);
				directoryInfo.Delete();
			}
		}
	}
}
