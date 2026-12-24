using System.Collections.Generic;

namespace ISceneExport;

public interface IDirectorSoundTrack
{
	string Name { get; }

	int Channel { get; }

	IList<IDirectorSoundClip> Clips { get; }
}
