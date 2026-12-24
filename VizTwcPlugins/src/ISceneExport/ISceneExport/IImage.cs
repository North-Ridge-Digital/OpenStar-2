namespace ISceneExport;

public interface IImage
{
	int Width { get; }

	int Height { get; }

	string Path { get; }

	string AlphaPath { get; }

	string BlendPath { get; }

	string DynamicScenePath { get; }
}
