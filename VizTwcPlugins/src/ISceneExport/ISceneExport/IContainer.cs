using System.Collections.Generic;

namespace ISceneExport;

public interface IContainer
{
	string Name { get; }

	string Path { get; }

	string ImagePath { get; }

	string ImageAlphaPath { get; }

	string ImageBlendPath { get; }

	string FontPath { get; }

	string GeomPath { get; }

	string GeomPlugin { get; }

	string DynamicTextureScenePath { get; }

	int Id { get; }

	bool Valid { get; }

	bool Visible { get; }

	IScene Scene { get; }

	IContainer Parent { get; }

	IContainer FirstChild { get; }

	IContainer NextSibling { get; }

	IList<IContainer> Children { get; }

	IDirector Director { get; }

	ScreenBoudingBox ScreenBoudingBox { get; }

	IList<string> FunctionPlugins { get; }

	int ImageWidth { get; }

	int ImageHeight { get; }

	ITexture Texture { get; }

	bool SendCmd(string cmd);

	bool HasPlugin(string pluginName);

	object GetPluginValue(string pluginName, string paramName);

	bool SetPluginValue(string pluginName, string paramName, object value);
}
