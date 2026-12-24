namespace TWC.SE.Util;

public interface IRunner
{
	string Location { get; set; }

	SETools.ProcessChangeStates State { get; set; }

	void Run();
}
