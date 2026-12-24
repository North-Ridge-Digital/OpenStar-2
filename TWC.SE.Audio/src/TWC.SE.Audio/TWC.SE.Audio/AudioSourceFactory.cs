namespace TWC.SE.Audio;

internal class AudioSourceFactory : ISourceFactory
{
	private ISourceFactory[] factories;

	public AudioSourceFactory()
	{
		factories = new ISourceFactory[2];
		factories[0] = new WaveSourceFactory();
		factories[1] = new Mp3SourceFactory();
	}

	public IAudioSource GetSourceInstance(string fn)
	{
		ISourceFactory[] array = factories;
		foreach (ISourceFactory sourceFactory in array)
		{
			if (sourceFactory.IsSupported(fn))
			{
				return sourceFactory.GetSourceInstance(fn);
			}
		}
		return null;
	}

	public bool IsSupported(string fn)
	{
		return false;
	}
}
