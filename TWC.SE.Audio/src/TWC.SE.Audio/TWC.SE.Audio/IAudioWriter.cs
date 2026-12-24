using NAudio.Wave;

namespace TWC.SE.Audio;

public interface IAudioWriter
{
	string FileName { get; }

	int SampleRate { get; }

	int BitsPerSample { get; }

	int Channels { get; }

	WaveFormat Format { get; set; }

	void Open();

	void WriteData(byte[] data, int count);

	void Close();
}
