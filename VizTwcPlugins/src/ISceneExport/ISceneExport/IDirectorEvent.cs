namespace ISceneExport;

public interface IDirectorEvent
{
	string Name { get; }

	uint Frame { get; }

	uint Duration { get; }

	DirectorEventType Type { get; }

	DirectorEventDirection Direction { get; }
}
