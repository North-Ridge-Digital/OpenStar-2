using System;
using System.Collections.Generic;
using NAudio.Wave;

namespace TWC.SE.Audio;

public class AudioComposer
{
	private const int maxDataBlock = 15360;

	private List<IAudioSource> sources;

	private AudioSourceFactory factory;

	public TimeSpan TotalTime => GetTotalTime();

	public int MaxChannels => GetMaxChannels();

	public AudioComposer()
	{
		sources = new List<IAudioSource>();
		factory = new AudioSourceFactory();
	}

	public void Clear()
	{
		sources.Clear();
	}

	public void AddClip(string fileName)
	{
		IAudioSource sourceInstance = factory.GetSourceInstance(fileName);
		if (sourceInstance != null)
		{
			AddClip(sourceInstance);
			return;
		}
		throw new FormatException("File type not supported or recognized: " + fileName);
	}

	public void AddPause(int msec)
	{
		sources.Add(new PauseSource(msec));
	}

	public void AddPause(int msecs, WaveFormat format)
	{
		PauseSource pauseSource = new PauseSource(msecs);
		pauseSource.Format = format;
		sources.Add(pauseSource);
	}

	public void Produce(IAudioWriter writer)
	{
		byte[] array = new byte[15360];
		int num = 0;
		int num2 = 0;
		try
		{
			writer.Open();
			foreach (IAudioSource source in sources)
			{
				bool eof = false;
				do
				{
					num = source.ReadData(array, 15360, writer.Format.SampleRate, writer.Format.BitsPerSample, writer.Format.Channels, ref eof);
					writer.WriteData(array, num);
					num2 += num;
				}
				while (!eof);
			}
		}
		finally
		{
			writer.Close();
		}
	}

	private void AddClip(IAudioSource source)
	{
		sources.Add(source);
	}

	private TimeSpan GetTotalTime()
	{
		TimeSpan result = new TimeSpan(0, 0, 0);
		foreach (IAudioSource source in sources)
		{
			result += source.TotalTime;
		}
		return result;
	}

	private int GetMaxChannels()
	{
		int num = 0;
		foreach (IAudioSource source in sources)
		{
			num = ((source.Channels > num) ? source.Channels : num);
		}
		return num;
	}
}
