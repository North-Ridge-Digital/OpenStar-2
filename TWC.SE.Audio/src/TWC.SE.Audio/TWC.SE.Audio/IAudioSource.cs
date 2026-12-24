using System;
using NAudio.Wave;

namespace TWC.SE.Audio;

public interface IAudioSource
{
	TimeSpan TotalTime { get; }

	string FileName { get; }

	int SampleRate { get; }

	int Bits { get; }

	int Channels { get; }

	WaveFormat Format { get; set; }

	int ReadData(byte[] buffer, int count, int rate, int bits, int channels, ref bool eof);
}
