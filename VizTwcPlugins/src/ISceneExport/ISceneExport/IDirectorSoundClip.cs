namespace ISceneExport;

public interface IDirectorSoundClip
{
	string FileName { get; }

	uint Frame { get; }

	uint Duration { get; }

	float ClipStartOffset { get; }

	float ClipEndOffset { get; }
}
