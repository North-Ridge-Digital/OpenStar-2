namespace ISceneExport;

public interface ISceneExporter
{
	IScene Scene { get; }

	IScene GetScene(string path);

	void Log(string msg);
}
