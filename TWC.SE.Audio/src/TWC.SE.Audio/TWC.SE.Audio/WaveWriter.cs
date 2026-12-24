using System;
using NAudio.Wave;

namespace TWC.SE.Audio;

public class WaveWriter : IAudioWriter
{
	private WaveFileWriter wfw;

	private WaveFormat format;

	private string fileName;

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

	public int BitsPerSample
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
			format = value;
		}
	}

	public WaveWriter(string fn)
		: this(fn, 48000, 16, 6)
	{
	}

	public WaveWriter(string fn, int rate, int bits, int channels)
	{
		fileName = fn;
		format = new WaveFormat(rate, bits, channels);
	}

	public void Open()
	{
		if (wfw == null)
		{
			wfw = new WaveFileWriter(fileName, format);
		}
	}

	public void Close()
	{
		if (wfw != null)
		{
			wfw.Close();
		}
		wfw = null;
	}

	public void WriteData(byte[] data, int count)
	{
		try
		{
			wfw.WriteData(data, 0, count);
		}
		catch (Exception)
		{
			Close();
			throw;
		}
	}
}
