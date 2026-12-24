using System.Collections.Generic;
using System.Text.RegularExpressions;

namespace TWC.Util.Task;

public abstract class DirectoryWatcherTask : AbstractTask
{
	public delegate void FileEvent(IEnumerable<string> newFiles, IEnumerable<string> changedFiles, IEnumerable<string> deletedFiles);

	protected string path;

	protected Regex fileRegEx;

	public string Path => path;

	public Regex FileRegEx => fileRegEx;

	public event FileEvent FilesChanged;

	public DirectoryWatcherTask(string path, string regEx)
	{
		this.path = path;
		fileRegEx = new Regex(regEx);
		SetDetails($"DirectoryWatcherTask({path}, {regEx})");
	}

	protected void OnFilesChanged(IEnumerable<string> newFiles, IEnumerable<string> changedFiles, IEnumerable<string> deletedFiles)
	{
		this.FilesChanged?.Invoke(newFiles, changedFiles, deletedFiles);
	}
}
