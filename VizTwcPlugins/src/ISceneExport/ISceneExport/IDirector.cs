using System.Collections.Generic;

namespace ISceneExport;

public interface IDirector
{
	bool Valid { get; }

	string Name { get; }

	uint Start { get; }

	uint Duration { get; }

	IList<IDirectorEvent> Events { get; }

	IList<IDirectorSoundTrack> Tracks { get; }

	IScene Scene { get; }
}
