using System;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor.Jobs;

public sealed class ProcFile : AbstractJob
{
	private string baseDir;

	private bool recurse;

	private string filePattern;

	private Regex regex;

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
			regex = ((filePattern == null) ? null : new Regex(filePattern));
			SetAttribute("FilePattern", filePattern);
		}
	}

	public ProcFile()
	{
		Directory = null;
		Recurse = false;
		FilePattern = null;
	}

	public override void Run(JobContext context)
	{
		base.Run(context);
		string filePath = Toolbox.GetFilePath(baseDir);
		if (!System.IO.Directory.Exists(filePath))
		{
			Log.Warning("{0}: {1} does not exist", Name, filePath);
		}
		else
		{
			WalkDirectory(context, filePath);
		}
	}

	private void WalkDirectory(JobContext context, string path)
	{
		if (recurse)
		{
			string[] directories = System.IO.Directory.GetDirectories(path);
			string[] array = directories;
			foreach (string path2 in array)
			{
				WalkDirectory(context, path2);
			}
		}
		string[] files = System.IO.Directory.GetFiles(path);
		List<string> list = new List<string>(files.Length);
		string[] array2 = files;
		foreach (string text in array2)
		{
			try
			{
				if (regex == null || regex.IsMatch(text))
				{
					list.Add(text);
				}
			}
			catch (Exception ex)
			{
				LogError(text, ex);
			}
		}
		if (list.Count <= 0)
		{
			return;
		}
		Log.Info("{0}: {1} files to proc", Name, list.Count);
		foreach (string item in list)
		{
			ProcTheFile(context, item);
		}
	}

	private void ProcTheFile(JobContext context, string file)
	{
		try
		{
			Log.Info("{0}: proc {1}", Name, file);
			context.Processor.EnqueueJob(file);
		}
		catch (Exception ex)
		{
			LogError(file, ex);
		}
	}

	private void LogError(string file, Exception ex)
	{
		Log.Error("{0}: error proc file {0}: {1}", Name, file, ex.Message);
		Log.Debug(ex.ToString());
	}
}
