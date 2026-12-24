using System;
using NAudio.Wave;

namespace TWC.SE.Audio;

internal class Mp3Source : IAudioSource
{
	private WaveStream reader;

	private WaveFormat format;

	private TimeSpan totalTime;

	private string fileName;

	public TimeSpan TotalTime => totalTime;

	public string FileName => fileName;

	public int SampleRate
	{
		get
		{
			if (format != null)
			{
				return format.SampleRate;
			}
			return 0;
		}
	}

	public int Bits
	{
		get
		{
			if (format != null)
			{
				return format.BitsPerSample;
			}
			return 0;
		}
	}

	public int Channels
	{
		get
		{
			if (format != null)
			{
				return format.Channels;
			}
			return 0;
		}
	}

	public WaveFormat Format
	{
		get
		{
			return format;
		}
		set
		{
		}
	}

	public Mp3Source(string fn)
	{
		fileName = fn;
		LoadFileInfo(fn);
	}

	public int ReadData(byte[] buffer, int count, int rate, int bits, int channels, ref bool eof)
	{
		if (reader == null)
		{
			Open(rate, bits, channels);
		}
		try
		{
			int num = reader.Read(buffer, 0, count);
			eof = num < count;
			if (eof)
			{
				Close();
			}
			return num;
		}
		catch (Exception)
		{
			Close();
			throw;
		}
	}

	private void Open(int rate, int bits, int channels)
	{
		Mp3FileReader sourceStream = new Mp3FileReader(fileName);
		WaveFormatConversionStream waveFormatConversionStream = (WaveFormatConversionStream)WaveFormatConversionStream.CreatePcmStream(sourceStream);
		WaveFormat waveFormat = new WaveFormat(rate, bits, channels);
		if (!waveFormat.Equals(waveFormatConversionStream.WaveFormat))
		{
			reader = new WaveFormatConversionStream(waveFormat, waveFormatConversionStream);
		}
		else
		{
			reader = waveFormatConversionStream;
		}
	}

	private void Close()
	{
		reader.Close();
		reader = null;
	}

	private void LoadFileInfo(string fn)
	{
		Mp3FileReader mp3FileReader = new Mp3FileReader(fn);
		WaveFormatConversionStream waveFormatConversionStream = (WaveFormatConversionStream)WaveFormatConversionStream.CreatePcmStream(mp3FileReader);
		totalTime = waveFormatConversionStream.TotalTime;
		format = waveFormatConversionStream.WaveFormat;
		waveFormatConversionStream.Close();
		mp3FileReader.Close();
	}
}
