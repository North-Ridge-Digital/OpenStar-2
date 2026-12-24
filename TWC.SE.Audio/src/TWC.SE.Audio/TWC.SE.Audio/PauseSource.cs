using System;
using NAudio.Wave;

namespace TWC.SE.Audio;

internal class PauseSource : IAudioSource
{
	private WaveFormat format;

	private TimeSpan totalTime;

	private int offset;

	public TimeSpan TotalTime => totalTime;

	public string FileName => "PAUSE";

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
			if (format == null)
			{
				format = value;
			}
		}
	}

	public PauseSource(int msec)
	{
		totalTime = new TimeSpan(0, 0, 0, 0, msec);
		offset = 0;
	}

	public int ReadData(byte[] buffer, int count, int rate, int bits, int channels, ref bool eof)
	{
		format = new WaveFormat(rate, bits, channels);
		int num = format.BitsPerSample * format.SampleRate * format.Channels / 8;
		int num2 = num * (int)totalTime.TotalMilliseconds / 1000;
		int num3 = 0;
		eof = offset >= num2;
		if (!eof)
		{
			if (offset + count > num2)
			{
				num3 = num2 - offset;
				eof = true;
			}
			else
			{
				num3 = count;
			}
			Array.Copy(new byte[num3], buffer, num3);
			offset += num3;
		}
		return num3;
	}
}
