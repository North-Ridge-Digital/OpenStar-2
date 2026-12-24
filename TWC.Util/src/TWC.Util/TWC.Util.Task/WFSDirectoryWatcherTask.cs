using System;
using System.Collections.Generic;
using System.IO;
using TWC.Util.Logging;
using TWC.Util.Timers;

namespace TWC.Util.Task;

public sealed class WFSDirectoryWatcherTask : DirectoryWatcherTask
{
	private List<string> emptyList = new List<string>();

	private FileSystemWatcher watcher;

	private AbstractTimer recoveryTimer;

	public WFSDirectoryWatcherTask(string path, string regEx, bool includeSubdirs = false, AbstractTimer recoveryTimer = null)
		: base(path, regEx)
	{
		this.recoveryTimer = recoveryTimer;
		watcher = new FileSystemWatcher();
		if (Directory.Exists(Toolbox.GetFilePath(path)))
		{
			watcher.Path = Toolbox.GetFilePath(path);
		}
		watcher.NotifyFilter = NotifyFilters.FileName | NotifyFilters.LastWrite;
		watcher.Created += WatcherCreated;
		watcher.Changed += WatcherChanged;
		watcher.Deleted += WatcherDeleted;
		watcher.Renamed += WatcherRenamed;
		watcher.Error += WatcherError;
		watcher.IncludeSubdirectories = includeSubdirs;
		if (recoveryTimer != null)
		{
			this.recoveryTimer.Elapsed += delegate
			{
				TryRestartWatcher();
			};
		}
		SetDetails($"WFSDirectoryWatcherTask({path}, {regEx})");
	}

	public override void Start()
	{
		base.Start();
		SignalStart();
		try
		{
			watcher.EnableRaisingEvents = true;
		}
		catch (Exception e)
		{
			watcher.EnableRaisingEvents = false;
			HandleWatcherError(e);
		}
	}

	public override void Stop()
	{
		base.Stop();
		watcher.EnableRaisingEvents = false;
		watcher.Dispose();
		SignalStop();
	}

	private void TryRestartWatcher()
	{
		string filePath = Toolbox.GetFilePath(path);
		if (Directory.Exists(filePath))
		{
			if (watcher.Path == "")
			{
				watcher.Path = filePath;
			}
			watcher.EnableRaisingEvents = true;
			Log.Info("Watcher for files {0} in {1} restarted", base.FileRegEx.ToString(), watcher.Path);
			recoveryTimer.Stop();
		}
	}

	private void WatcherCreated(object sender, FileSystemEventArgs e)
	{
		try
		{
			if (base.FileRegEx.IsMatch(e.Name))
			{
				List<string> list = new List<string>();
				list.Add(e.FullPath);
				OnFilesChanged(list, emptyList, emptyList);
			}
		}
		catch (Exception ex)
		{
			Log.Error($"Unhandled Exception: {ex}");
			SignalException(ex);
		}
	}

	private void WatcherChanged(object sender, FileSystemEventArgs e)
	{
		try
		{
			if (base.FileRegEx.IsMatch(e.Name))
			{
				List<string> list = new List<string>();
				list.Add(e.FullPath);
				OnFilesChanged(emptyList, list, emptyList);
			}
		}
		catch (Exception ex)
		{
			Log.Error($"Unhandled Exception: {ex}");
			SignalException(ex);
		}
	}

	private void WatcherDeleted(object sender, FileSystemEventArgs e)
	{
		try
		{
			if (base.FileRegEx.IsMatch(e.Name))
			{
				List<string> list = new List<string>();
				list.Add(e.FullPath);
				OnFilesChanged(emptyList, emptyList, list);
			}
		}
		catch (Exception ex)
		{
			Log.Error($"Unhandled Exception: {ex}");
			SignalException(ex);
		}
	}

	private void WatcherRenamed(object sender, RenamedEventArgs e)
	{
		try
		{
			if (base.FileRegEx.IsMatch(e.Name) || base.FileRegEx.IsMatch(e.OldName))
			{
				List<string> list = new List<string>();
				List<string> list2 = new List<string>();
				if (base.FileRegEx.IsMatch(e.Name))
				{
					list.Add(e.FullPath);
				}
				if (base.FileRegEx.IsMatch(e.OldName))
				{
					list2.Add(e.OldFullPath);
				}
				OnFilesChanged(list, emptyList, list2);
			}
		}
		catch (Exception ex)
		{
			Log.Error($"Unhandled Exception: {ex}");
			SignalException(ex);
		}
	}

	private void WatcherError(object sender, ErrorEventArgs e)
	{
		HandleWatcherError(e.GetException());
	}

	private void HandleWatcherError(Exception e)
	{
		Log.Error("Unable to watch for files {0} in {1}. Error description: {2}", base.FileRegEx.ToString(), path, e);
		if (watcher.EnableRaisingEvents)
		{
			watcher.EnableRaisingEvents = false;
		}
		if (recoveryTimer != null)
		{
			recoveryTimer.Start();
		}
		else
		{
			Stop();
		}
	}
}
