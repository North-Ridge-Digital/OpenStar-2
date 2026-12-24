namespace TWC.SE.Util;

public class CompilerLoader<T> : CompilerLoaderBase<T>
{
	public delegate void CompilerProcedure(string srcFile, string outFile);

	public delegate T LoaderProcedure(string fname);

	private CompilerProcedure compileProc;

	private LoaderProcedure loadProc;

	public CompilerLoader(CompilerProcedure compileProc, LoaderProcedure loadProc)
	{
		this.compileProc = compileProc;
		this.loadProc = loadProc;
	}

	public CompilerLoader(CompilerProcedure compileProc, LoaderProcedure loadProc, string compiledFileExt)
		: base(compiledFileExt)
	{
		this.compileProc = compileProc;
		this.loadProc = loadProc;
	}

	protected override void Compile(string srcFile, string outFile)
	{
		compileProc(srcFile, outFile);
	}

	protected override T Load(string fname)
	{
		return loadProc(fname);
	}
}
