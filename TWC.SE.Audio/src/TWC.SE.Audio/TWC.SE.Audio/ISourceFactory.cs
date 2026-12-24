namespace TWC.SE.Audio;

public interface ISourceFactory
{
	IAudioSource GetSourceInstance(string fn);

	bool IsSupported(string fn);
}
