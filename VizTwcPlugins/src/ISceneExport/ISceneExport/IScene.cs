namespace ISceneExport;

public interface IScene
{
	string Name { get; }

	string Path { get; }

	bool Valid { get; }

	IContainer Root { get; }

	IStage Stage { get; }

	WindowSize WindowSize { get; }

	bool HasPlugin(string pluginName);

	object GetPluginValue(string pluginName, string paramName);

	bool SetPluginValue(string pluginName, string paramName, object value);

	IContainer GetContainer(string path);

	void AddFile(string fileName);

	void RemoveFile(string fileName);

	void RemoveAllFiles();

	void Close();
}
