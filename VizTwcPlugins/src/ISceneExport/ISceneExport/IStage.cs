using System.Collections.Generic;

namespace ISceneExport;

public interface IStage
{
	bool Valid { get; }

	IList<IDirector> Directors { get; }

	IScene Scene { get; }

	IDirector FindDirector(string name);
}
