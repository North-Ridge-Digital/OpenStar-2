using System.Collections.ObjectModel;
using System.IO;
using System.Management.Automation.Runspaces;
using System.Management.Automation;
using System.Text;
using System;
using TWC.SE.Util;
using TWC.Util.Logging;

namespace TWC.I2.Util
{
	public class PSRunner : IRunner
	{

		public void Run()
		{
			Log.Info("State is {0}", State);
			ScriptsLocation = Location;
			string scriptsLocation = Path.Combine(Config.ManagedRoot, ScriptsLocation);
			if (!Directory.Exists(scriptsLocation))
			{
				Log.Info("Scripts Directory {0} does not exist.", scriptsLocation);
			}
			else
			{
				Log.Info("Scripts location is {0}", scriptsLocation);
				RunScript(Path.Combine(scriptsLocation, GetScript(ScriptsLocation)));
			}
		}
		private string ScriptsLocation = "ServiceEventScripts";

		private string prestart = "PreStart.ps1";

		private string poststart = "PostStart.ps1";

		private string prestop = "PreStop.ps1";

		private string poststop = "PostStop.ps1";

		private string prelevelchange = "PreLevelChange.ps1";

		private string postlevelchange = "PostLevelChange.ps1";

		private SETools.ProcessChangeStates state;

		private string location;

		public string Location
		{
			get
			{
				return location;
			}
			set
			{
				location = value;
			}
		}

		public SETools.ProcessChangeStates State
		{
			get
			{
				return state;
			}
			set
			{
				state = value;
			}
		}

		private void RunScript(string scriptFile)
		{
			if (!File.Exists(scriptFile))
			{
				Log.Error("Script file {0} does not exist", scriptFile);
				return;
			}
			Log.Info("Running script: {0}", scriptFile);
			using StreamReader myFile = new StreamReader(scriptFile);
			string scriptText = myFile.ReadToEnd();
			Runspace runspace = null;
			try
			{
				runspace = RunspaceFactory.CreateRunspace();
				runspace.Open();
				Pipeline pipeline = runspace.CreatePipeline();
				pipeline.Commands.AddScript(scriptText);
				string rootPath = Path.GetFullPath(Config.RootPath);
				if (!rootPath.EndsWith("\\") || !rootPath.EndsWith("/"))
				{
					rootPath += "\\";
				}
				runspace.SessionStateProxy.SetVariable("RootPath", rootPath);
				pipeline.Commands.Add("Out-String");
				Collection<PSObject> results = pipeline.Invoke();
				StringBuilder stringBuilder = new StringBuilder();
				foreach (PSObject obj in results)
				{
					stringBuilder.AppendLine(obj.ToString());
				}
				Log.Info("Ran ScriptFile {0}, Output: {1}", scriptFile, stringBuilder.ToString());
			}
			finally
			{
				runspace?.Close();
			}
		}

		private string GetScript(string Name)
		{
			return State switch
			{
				SETools.ProcessChangeStates.PRESTART => prestart, 
				SETools.ProcessChangeStates.POSTSTART => poststart, 
				SETools.ProcessChangeStates.PRESTOP => prestop, 
				SETools.ProcessChangeStates.POSTSTOP => poststop, 
				SETools.ProcessChangeStates.PRELEVELCHANGE => prelevelchange, 
				SETools.ProcessChangeStates.POSTLEVELCHANGE => postlevelchange, 
				_ => throw new Exception($"PSRunner: State Name = {Name} not recognized"), 
			};
		}
	}
}
