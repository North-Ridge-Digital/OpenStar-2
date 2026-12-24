using System.Collections.Generic;
using System;
using IronPython.Hosting;
using IronPython.Modules;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util.Python
{
	public class PythonRunner : Disposable
	{

		public PythonRunner()
		{
			Init();
		}

		public PythonRunner(string fileName)
		{
			Init();
			FileName = fileName;
		}

		private void Init()
		{
			script = null;
			pe = new PythonEngine();
			clr = (ClrModule)pe.Import("clr");
		}

		protected override void DisposeManaged()
		{
			script = null;
			clr.Dispose();
			clr = null;
			pe.Shutdown();
			pe.Dispose();
			pe = null;
		}
		public delegate void OnError(Exception ex);

		private CompiledCode script;

		private ClrModule clr;

		private PythonEngine pe;

		private string fileName;

		public string FileName
		{
			get
			{
				return fileName;
			}
			set
			{
				fileName = value;
				script = pe.CompileFile(fileName);
			}
		}

		public IDictionary<string, object> DefaultGlobals => pe.DefaultModule.Globals;

		public void AddReference(string assemblyName)
		{
			clr.AddReference(assemblyName);
		}

		public void AddImportStatement(string statement)
		{
			pe.Import(statement);
		}

		public void AddToPath(string pythonLibPath)
		{
			pe.AddToPath(pythonLibPath);
		}

		public void AddDefaultModuleGlobal(string name, object value)
		{
			pe.DefaultModule.Globals[name] = value;
		}

		public EngineModule CreateModule(string moduleName, IDictionary<string, object> globals, bool publishMode)
		{
			return pe.CreateModule(moduleName, globals, publishMode);
		}

		public bool Run(PythonContext context)
		{
			return Run(context, delegate(Exception ex)
			{
				Log.Error(ex.Message);
			});
		}

		public bool Run(PythonContext context, OnError onErr)
		{
			bool success = true;
			EngineModule module = pe.CreateModule("", new Dictionary<string, object>(pe.DefaultModule.Globals), publishModule: false);
			try
			{
				ApplyContext(module, context);
				script.Execute(module);
			}
			catch (Exception ex)
			{
				onErr?.Invoke(ex);
				success = false;
			}
			finally
			{
				module.Globals.Clear();
				pe.Sys.ClearException();
			}
			return success;
		}

		public EngineModule RunScript(PythonContext context)
		{
			EngineModule module = pe.CreateModule("", new Dictionary<string, object>(pe.DefaultModule.Globals), publishModule: false);
			return RunScript(context, module);
		}

		public EngineModule RunScript(PythonContext context, EngineModule module)
		{
			try
			{
				ApplyContext(module, context);
				script.Execute(module);
				return module;
			}
			catch (Exception ex)
			{
				Log.Error(ex.Message);
				return null;
			}
			finally
			{
				pe.Sys.ClearException();
			}
		}

		public void Execute(string code)
		{
			try
			{
				pe.Execute(code);
			}
			finally
			{
				pe.Sys.ClearException();
			}
		}

		public void Execute(string code, EngineModule mod)
		{
			try
			{
				pe.Execute(code, mod);
			}
			finally
			{
				pe.Sys.ClearException();
			}
		}

		public T EvaluateAs<T>(string expression)
		{
			try
			{
				return pe.EvaluateAs<T>(expression);
			}
			finally
			{
				pe.Sys.ClearException();
			}
		}

		public T EvaluateAs<T>(string expression, EngineModule mod)
		{
			try
			{
				return pe.EvaluateAs<T>(expression, mod);
			}
			finally
			{
				pe.Sys.ClearException();
			}
		}

		public static object RunScriptWithoutLeaking(string filename, params object[] args)
		{
			return PythonExecutor.RunScriptWithoutLeaking(filename, args);
		}

		private static void ApplyContext(EngineModule module, PythonContext context)
		{
			if (context.Props == null)
			{
				return;
			}
			foreach (KeyValuePair<string, object> prop in context.Props)
			{
				module.Globals[prop.Key] = prop.Value;
			}
		}
	}
}
