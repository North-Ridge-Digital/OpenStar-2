using System.IO;

namespace TWC.SE.Util;

public class FileCompilerLoader : CompilerLoader<string>
{
	public FileCompilerLoader(CompilerProcedure compileProc)
		: base(compileProc, (LoaderProcedure)File.ReadAllText)
	{
	}

	public FileCompilerLoader(CompilerProcedure compileProc, string compiledFileExt)
		: base(compileProc, (LoaderProcedure)File.ReadAllText, compiledFileExt)
	{
	}
}
