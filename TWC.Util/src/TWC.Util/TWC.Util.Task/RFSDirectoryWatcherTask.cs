using System;
using System.Collections.Generic;
using System.IO;
using System.Timers;
using TWC.Util.Logging;
using TWC.Util.Timers;

namespace TWC.Util.Task;

public sealed class RFSDirectoryWatcherTask : DirectoryWatcherTask
{
	private AbstractTimer timer;

	private string recoveryFile = "";

	private DateTime lastScanTime;

	private DateTime currentScanTime;

	private List<FileInfo> previousDirectoryScan;

	private DirectoryInfo dir;

	private bool isRecovering;

	private bool needsTimeliness = true;

	private TimeSpan cushion = new TimeSpan(0, 6, 0);

	private bool isErrorLogged;

	private bool isDirectoryInitialized;

	public RFSDirectoryWatcherTask(string path, string regEx, AbstractTimer timer)
		: this(path, regEx, timer, "")
	{
	}

	public RFSDirectoryWatcherTask(string path, string regEx, AbstractTimer timer, string recoveryFile)
		: this(path, regEx, timer, recoveryFile, needsTimeliness: true)
	{
	}

	public RFSDirectoryWatcherTask(string path, string regEx, AbstractTimer timer, string recoveryFile, bool needsTimeliness)
		: base(path, regEx)
	{
		SetDetails($"RFSDirectoryWatcherTask({path}, {regEx}, {timer}, {recoveryFile})");
		this.timer = timer;
		this.recoveryFile = recoveryFile;
		this.needsTimeliness = needsTimeliness;
		InitializeDirectory();
		ElapsedEventHandler value = delegate
		{
			Run();
		};
		timer.Elapsed += value;
	}

	public override void Start()
	{
		base.Start();
		timer.Start();
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		timer.Stop();
		SignalStop();
	}

	private void Run()
	{
		try
		{
			if (!isDirectoryInitialized)
			{
				InitializeDirectory();
			}
			else
			{
				Run_();
			}
		}
		catch (Exception ex)
		{
			Log.Error($"Unhandled Exception: {ex}");
			SignalException(ex);
		}
	}

	private void Run_()
	{
		List<FileInfo> list = new List<FileInfo>();
		List<List<string>> list2 = new List<List<string>>();
		currentScanTime = DateTime.Now;
		if (isRecovering)
		{
			lastScanTime = GetLastDirScanTime();
			isRecovering = false;
		}
		try
		{
			list = GetDirSnapShot();
			list2 = GetDirectoryChanges(list);
			previousDirectoryScan = list;
			lastScanTime = currentScanTime;
			if (isErrorLogged)
			{
				isErrorLogged = false;
				Log.Info("Watcher for files {0} in {1} restarted.", base.FileRegEx.ToString(), path);
			}
		}
		catch
		{
			List<string> item = new List<string>();
			list2.Add(item);
			list2.Add(item);
			list2.Add(item);
			if (!isErrorLogged)
			{
				Log.Error("Unable to watch for files {0} in {1}.", base.FileRegEx.ToString(), path);
				isErrorLogged = true;
			}
		}
		OnFilesChanged(list2[0], list2[1], list2[2]);
		if (recoveryFile.Length > 0)
		{
			WriteLastScanTime();
		}
	}

	private void InitializeDirectory()
	{
		if (isDirectoryInitialized)
		{
			return;
		}
		dir = new DirectoryInfo(Toolbox.GetFilePath(path));
		if (!dir.Exists)
		{
			if (!isErrorLogged)
			{
				Log.Error("Unable to watch for files {0} in {1} because directory does not exist.", base.FileRegEx.ToString(), path);
				isErrorLogged = true;
			}
			return;
		}
		previousDirectoryScan = new List<FileInfo>();
		if (recoveryFile.Length > 0)
		{
			isRecovering = true;
		}
		else
		{
			isRecovering = false;
			lastScanTime = DateTime.Now;
			previousDirectoryScan = GetDirSnapShot();
		}
		isDirectoryInitialized = true;
	}

	private List<List<string>> GetDirectoryChanges(List<FileInfo> currentScan)
	{
		List<string> list = new List<string>();
		List<string> list2 = new List<string>();
		List<string> list3 = new List<string>();
		List<FileInfo> list4 = new List<FileInfo>(previousDirectoryScan);
		List<List<string>> list5 = new List<List<string>>();
		FileInfo file;
		foreach (FileInfo item in currentScan)
		{
			file = item;
			int num = list4.FindIndex((FileInfo fileExists) => fileExists.FullName == file.FullName);
			if (num >= 0)
			{
				FileInfo file2 = list4[num];
				list4.Remove(list4[num]);
				if (HasFileChanged(file, file2))
				{
					list2.Add(file.FullName);
				}
			}
			else if (needsTimeliness)
			{
				if (IsTimelyFile(file))
				{
					list.Add(file.FullName);
				}
			}
			else
			{
				list.Add(file.FullName);
			}
		}
		foreach (FileInfo item2 in list4)
		{
			list3.Add(item2.FullName);
		}
		list5.Add(list);
		list5.Add(list2);
		list5.Add(list3);
		return list5;
	}

	private List<FileInfo> GetDirSnapShot()
	{
		dir.Refresh();
		List<FileInfo> list = new List<FileInfo>(dir.GetFiles());
		List<FileInfo> list2 = new List<FileInfo>();
		foreach (FileInfo item in list)
		{
			if (base.FileRegEx.IsMatch(item.Name))
			{
				list2.Add(item);
			}
		}
		return list2;
	}

	private DateTime GetLastScanTime()
	{
		DateTime dateTime = default(DateTime);
		using StreamReader streamReader = new StreamReader(Toolbox.GetFilePath(recoveryFile));
		return DateTime.Parse(streamReader.ReadLine());
	}

	private DateTime GetLastDirScanTime()
	{
		DateTime dateTime = default(DateTime);
		try
		{
			return GetLastScanTime();
		}
		catch
		{
			Log.Warning("The file {0} does not exist. Using 'now' as the last scan time.", recoveryFile);
			return DateTime.Now;
		}
	}

	private bool HasFileChanged(FileInfo file1, FileInfo file2)
	{
		bool result = false;
		if (file1.LastWriteTime != file2.LastWriteTime)
		{
			result = true;
		}
		return result;
	}

	private bool IsTimelyFile(FileInfo file)
	{
		bool result = true;
		if (file.LastWriteTime < lastScanTime - cushion)
		{
			result = false;
		}
		return result;
	}

	private void WriteLastScanTime()
	{
		using StreamWriter streamWriter = File.CreateText(Toolbox.GetFilePath(recoveryFile));
		streamWriter.WriteLine(lastScanTime.ToString());
	}
}
