using System.Diagnostics;
using System.IO;
using TWC.I2.Util;

namespace TWC.I2.PipelineController;

public class PipelineControllerApp : I2App
{
	public static PipelineControllerApp Instance => (PipelineControllerApp)I2App.instance;

	protected override void Setup(string[] args)
	{
		bool flag = true;
		string path = "C:\\Program Files\\TWC";
		string text = Path.Combine(path, flag ? "FakePipeline" : "I2JrPipeline");
		string text2 = Path.Combine(path, "TwcGstSdk\\bin");
		ProcessStartInfo processStartInfo = new ProcessStartInfo();
		string text3 = processStartInfo.EnvironmentVariables["path"];
		text3 = text2 + ";" + text3;
		text3 = text + ";" + text3;
		processStartInfo.EnvironmentVariables["path"] = text3;
		text3 = processStartInfo.EnvironmentVariables["path"];
		base.LogFileName = "PipelineController";
		base.RemotingPort = "13007";
		base.Setup(args);
	}

	protected override void Stop()
	{
		base.Stop();
	}
}
