using System.IO;
using ICSharpCode.SharpZipLib.Zip;

namespace TWC.SE.Util.Zip;

public class FileDataSource : IStaticDataSource
{
	private string path;

	public FileDataSource(string path)
	{
		this.path = path;
	}

	public Stream GetSource()
	{
		return File.OpenRead(path);
	}
}
