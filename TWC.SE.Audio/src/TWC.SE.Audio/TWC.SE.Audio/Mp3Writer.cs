using System;
using NAudio.Wave;

namespace TWC.SE.Audio;

internal class Mp3Writer : IAudioWriter
{
	public string FileName
	{
		get
		{
			throw new Exception("The method or operation is not implemented.");
		}
		set
		{
			throw new Exception("The method or operation is not implemented.");
		}
	}

	public int SampleRate
	{
		get
		{
			throw new Exception("The method or operation is not implemented.");
		}
		set
		{
			throw new Exception("The method or operation is not implemented.");
		}
	}

	public int BitsPerSample
	{
		get
		{
			throw new Exception("The method or operation is not implemented.");
		}
		set
		{
			throw new Exception("The method or operation is not implemented.");
		}
	}

	public int Channels
	{
		get
		{
			throw new Exception("The method or operation is not implemented.");
		}
		set
		{
			throw new Exception("The method or operation is not implemented.");
		}
	}

	public WaveFormat Format
	{
		get
		{
			throw new Exception("The method or operation is not implemented.");
		}
		set
		{
			throw new Exception("The method or operation is not implemented.");
		}
	}

	public Mp3Writer(string fn)
	{
		throw new Exception("Class not implemented yet");
	}

	public Mp3Writer(string fn, int bitRate, int sampleRate, int channels)
	{
		throw new Exception("Class not implemented yet");
	}

	public void Close()
	{
		throw new Exception("The method or operation is not implemented.");
	}

	public void Open()
	{
		throw new Exception("The method or operation is not implemented.");
	}

	public void WriteData(byte[] data, int count)
	{
		throw new Exception("The method or operation is not implemented.");
	}
}
