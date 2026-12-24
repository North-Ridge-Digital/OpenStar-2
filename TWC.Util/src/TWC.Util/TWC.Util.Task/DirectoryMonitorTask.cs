using System;
using System.IO;

namespace TWC.Util.Task;

[Obsolete("This class has been depreceated.  Use a DirectoryWatcherTask instead.")]
public class DirectoryMonitorTask : AbstractTask
{
	public delegate void FileEvent(string fileName);

	private FileSystemWatcher watcher;

	public event FileEvent FileCreated;

	public event FileEvent FileChanged;

	public event FileEvent FileDeleted;

	public event FileEvent FileRenamed;

	public DirectoryMonitorTask(string path, string filter)
	{
		watcher = new FileSystemWatcher();
		watcher.Path = Toolbox.GetFilePath(path);
		watcher.NotifyFilter = NotifyFilters.FileName | NotifyFilters.LastWrite;
		watcher.Filter = filter;
		watcher.Created += watcher_Created;
		watcher.Changed += watcher_Changed;
		watcher.Deleted += watcher_Deleted;
		watcher.Renamed += watcher_Renamed;
		SetDetails($"DirectoryMonitorTask({path}, {filter})");
	}

	public override void Start()
	{
		base.Start();
		watcher.EnableRaisingEvents = true;
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		watcher.EnableRaisingEvents = false;
		watcher.Dispose();
		SignalStop();
	}

	private void watcher_Created(object sender, FileSystemEventArgs e)
	{
		if (this.FileCreated != null)
		{
			this.FileCreated(e.FullPath.ToString());
		}
	}

	private void watcher_Changed(object sender, FileSystemEventArgs e)
	{
		if (this.FileChanged != null)
		{
			this.FileChanged(e.FullPath.ToString());
		}
	}

	private void watcher_Deleted(object sender, FileSystemEventArgs e)
	{
		if (this.FileDeleted != null)
		{
			this.FileDeleted(e.FullPath.ToString());
		}
	}

	private void watcher_Renamed(object sender, RenamedEventArgs e)
	{
		if (this.FileRenamed != null)
		{
			this.FileRenamed(e.FullPath.ToString());
		}
	}
}
