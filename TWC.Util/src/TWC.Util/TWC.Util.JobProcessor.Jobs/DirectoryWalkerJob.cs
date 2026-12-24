using System;
using System.IO;
using System.Text.RegularExpressions;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor.Jobs;

public abstract class DirectoryWalkerJob : PropertyParamsJob
{
	private string baseDir;

	private bool recurse;

	private string filePattern;

	protected Regex regEx;

	private int processLimit;

	private JobContext ctx;

	private bool delEmpty;

	private string excludeDir;

	public string Directory
	{
		get
		{
			return baseDir;
		}
		set
		{
			baseDir = value;
			SetAttribute("Directory", baseDir);
		}
	}

	public bool Recurse
	{
		get
		{
			return recurse;
		}
		set
		{
			recurse = value;
			SetAttribute("Recurse", recurse.ToString());
		}
	}

	public string FilePattern
	{
		get
		{
			return filePattern;
		}
		set
		{
			filePattern = value;
			regEx = ((filePattern == null) ? null : new Regex(filePattern));
			SetAttribute("FilePattern", filePattern);
		}
	}

	public int ProcessLimit
	{
		get
		{
			return processLimit;
		}
		set
		{
			processLimit = value;
			SetAttribute("ProcessLimit", processLimit);
		}
	}

	public bool DeleteEmptyDirectories
	{
		get
		{
			return delEmpty;
		}
		set
		{
			delEmpty = value;
			SetAttribute("DeleteEmptyDirectories", delEmpty);
		}
	}

	public JobContext Ctx
	{
		get
		{
			return ctx;
		}
		set
		{
			ctx = value;
		}
	}

	public string ExcludeDirectoryRegEx
	{
		get
		{
			return excludeDir;
		}
		set
		{
			excludeDir = value;
		}
	}

	public DirectoryWalkerJob()
	{
		Directory = "C:\\temp";
		Recurse = false;
		FilePattern = null;
	}

	public override void Run(JobContext context)
	{
		base.Run(context);
		Ctx = context;
		string filePath = Toolbox.GetFilePath(baseDir);
		if (!System.IO.Directory.Exists(filePath))
		{
			Log.Warning("{0}: {1} does not exist", Name, filePath);
			return;
		}
		DateTime now = DateTime.Now;
		Log.Info("{0}: Starting {0} Job for {1}\\{2} at {3}", Name, filePath, regEx, now);
		int count = 0;
		WalkDirectories(filePath, now, count);
		if (DeleteEmptyDirectories)
		{
			DeleteEmptyDirectory(filePath);
		}
		Log.Info("{0}: Finished {0} Job for {1}\\{2} at {3}", Name, filePath, regEx, DateTime.Now);
	}

	protected abstract void Process(string path, DateTime now);

	protected void LogError(string file, Exception ex)
	{
		Log.Error("{0}: {1}", Name, ex.Message);
	}

	private void DeleteEmptyDirectory(string arg_dir)
	{
		if (Recurse)
		{
			string[] directories = System.IO.Directory.GetDirectories(arg_dir);
			string[] array = directories;
			foreach (string arg_dir2 in array)
			{
				DeleteEmptyDirectory(arg_dir2);
			}
		}
		if (isDirectoryEmpty(arg_dir))
		{
			Log.Info("Deleting empty directory {0}", arg_dir);
			System.IO.Directory.Delete(arg_dir);
		}
	}

	private static bool isDirectoryEmpty(string path)
	{
		string[] directories = System.IO.Directory.GetDirectories(path);
		if (directories.Length == 0)
		{
			string[] files = System.IO.Directory.GetFiles(path);
			return 0 == files.Length;
		}
		return false;
	}

	private int WalkDirectories(string path, DateTime now, int count)
	{
		if (Recurse)
		{
			string[] directories = System.IO.Directory.GetDirectories(path);
			string[] array = directories;
			foreach (string path2 in array)
			{
				if (processLimit != 0 && count >= processLimit)
				{
					return count;
				}
				count += WalkDirectories(path2, now, count);
			}
		}
		if (!Exclude(path))
		{
			string[] files = System.IO.Directory.GetFiles(path);
			string[] array2 = files;
			foreach (string text in array2)
			{
				if (processLimit != 0 && count >= processLimit)
				{
					break;
				}
				try
				{
					if (regEx == null || regEx.IsMatch(text))
					{
						Process(text, now);
						count++;
					}
				}
				catch (Exception ex)
				{
					LogError(text, ex);
				}
			}
		}
		else
		{
			Log.Debug("Path {0} excluded by regex {1}, skipping", path, ExcludeDirectoryRegEx);
		}
		return count;
	}

	private bool Exclude(string path)
	{
		if (ExcludeDirectoryRegEx == null)
		{
			return false;
		}
		if (Regex.Match(path, ExcludeDirectoryRegEx, RegexOptions.IgnoreCase).Success)
		{
			return true;
		}
		return false;
	}
}
