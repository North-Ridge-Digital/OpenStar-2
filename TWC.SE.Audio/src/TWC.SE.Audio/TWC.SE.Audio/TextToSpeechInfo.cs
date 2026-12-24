using System;

namespace TWC.SE.Audio;

public class TextToSpeechInfo
{
	public string Filename { get; private set; }

	public TimeSpan Duration { get; private set; }

	public TextToSpeechInfo(string filename, TimeSpan duration)
	{
		Filename = filename;
		Duration = duration;
	}

	public override string ToString()
	{
		return string.Concat("TextToSpeechInfo(Filename=", Filename, ", Duration=", Duration, ")");
	}
}
