using System;
using System.IO;

namespace TWC.SE.Util;

public abstract class CompilerLoaderBase<T>
{
	private string compiledFileExt;

	public CompilerLoaderBase()
		: this("compiled")
	{
	}

	public CompilerLoaderBase(string compiledFileExt)
	{
		this.compiledFileExt = compiledFileExt;
	}

	public virtual T LoadFile(string fname)
	{
		string text = $"{fname}.{compiledFileExt}";
		FileInfo fileInfo = new FileInfo(fname);
		FileInfo fileInfo2 = new FileInfo(text);
		if (!fileInfo.Exists && !fileInfo2.Exists)
		{
			throw new FileNotFoundException($"source and .compiled version of file '{fname}' is missing");
		}
		if (!fileInfo.Exists)
		{
			return Load(text);
		}
		if (!fileInfo2.Exists || fileInfo.LastWriteTime >= fileInfo2.LastWriteTime)
		{
			Exception innerException = null;
			try
			{
				Compile(fname, text);
			}
			catch (Exception ex)
			{
				File.Delete(text);
				innerException = ex;
			}
			fileInfo2 = new FileInfo(text);
			if (!fileInfo2.Exists || fileInfo.LastWriteTime > fileInfo2.LastWriteTime)
			{
				throw new ApplicationException($"compile-procedure failed to produce compiled file for '{fname}'", innerException);
			}
		}
		return Load(text);
	}

	protected abstract void Compile(string srcFile, string outFile);

	protected abstract T Load(string fname);
}
