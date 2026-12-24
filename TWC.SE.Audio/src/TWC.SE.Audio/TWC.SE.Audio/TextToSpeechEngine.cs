using System;
using System.IO;
using NAudio.Wave;
using TWC.I2.Util;
using TWC.Util;
using TWC.Util.Logging;
using TextToSpeechInterface;

namespace TWC.SE.Audio;

public class TextToSpeechEngine
{
	private const string VOCAL_CLIPS_FOLDER = "VocalClips";

	private const int ENCODING_SAMPLES_PER_SECOND = 16000;

	private const int ENCODING_BYTES_PER_SAMPLE = 2;

	private const int ENCODING_BITS_PER_SAMPLE = 16;

	private const int ENCODING_CHANNELS = 6;

	private const int ENCODING_OUTPUT_CHANNEL = 4;

	private string _outputPath;

	public bool ApplyRules { get; set; }

	public bool PreceedingBeep { get; set; }

	public TextToSpeechEngine(bool applyRules, bool beep)
	{
		_outputPath = Path.Combine(Config.VolatileRoot, "VocalClips");
		ApplyRules = applyRules;
		PreceedingBeep = beep;
	}

	public TextToSpeechEngine()
		: this(applyRules: true, beep: false)
	{
	}

	public TextToSpeechInfo TextToAudioFile(string text, string wavFilename = null)
	{
		TextToSpeechConfig configuration = TextToSpeechConfig.GetConfiguration();
		if (configuration == null)
		{
			Log.Error("The text-to-speech configuration settings could not be loaded.");
		}
		if (string.IsNullOrWhiteSpace(text))
		{
			return null;
		}
		Log.Info("Beginning Text-To-Speech conversion");
		if (ApplyRules && configuration != null)
		{
			text = configuration.ApplyRules(text);
		}
		if (string.IsNullOrWhiteSpace(wavFilename))
		{
			wavFilename = Toolbox.GetTempFileName(_outputPath, "TextToSpeech_", ".wav");
		}
		else if (!Path.IsPathRooted(wavFilename))
		{
			wavFilename = Path.Combine(_outputPath, Path.GetFileName(wavFilename));
		}
		string text2 = Path.Combine(Path.GetDirectoryName(wavFilename), Path.GetFileNameWithoutExtension(wavFilename) + "_tmp.wav");
		try
		{
			Synthesizer synthesizer = new Synthesizer();
			TextToSpeechResult textToSpeechResult = synthesizer.TextToAudioFile(Config.TextToSpeechRate, Config.TextToSpeechVolume, Config.TextToSpeechVoice, text, text2);
			if (!textToSpeechResult.Success)
			{
				Log.Error("Error synthesizing speech: " + textToSpeechResult.LogMessage);
				return null;
			}
			if (!string.IsNullOrEmpty(textToSpeechResult.LogMessage))
			{
				Log.Info(textToSpeechResult.LogMessage);
			}
		}
		catch (Exception ex)
		{
			Log.Error("Error synthesizing speech: " + ex.ToString());
			return null;
		}
		string text3 = null;
		if (PreceedingBeep)
		{
			text3 = GetBeepFile();
			if (string.IsNullOrWhiteSpace(text3) || !File.Exists(text3))
			{
				text3 = null;
			}
		}
		WaveFormat format = new WaveFormat(16000, 16, 6);
		using (WaveFileWriter waveFileWriter = new WaveFileWriter(wavFilename, format))
		{
			byte[] array = new byte[12];
			int num = 6;
			if (text3 != null)
			{
				try
				{
					using WaveFileReader waveFileReader = new WaveFileReader(text3);
					while (waveFileReader.Read(array, num, 2) == 2)
					{
						waveFileWriter.WriteData(array, 0, array.Length);
					}
				}
				catch (Exception ex2)
				{
					Log.Error("Exception encoding beep:" + ex2.ToString());
				}
			}
			try
			{
				using WaveFileReader waveFileReader2 = new WaveFileReader(text2);
				while (waveFileReader2.Read(array, num, 2) == 2)
				{
					if (array[num] == 0)
					{
						array[num] = 1;
					}
					waveFileWriter.WriteData(array, 0, array.Length);
				}
			}
			catch (Exception ex3)
			{
				Log.Error("Exception encoding TTS:" + ex3.ToString());
				waveFileWriter.Flush();
				return null;
			}
			waveFileWriter.Flush();
		}
		TimeSpan totalTime;
		using (WaveFileReader waveFileReader3 = new WaveFileReader(wavFilename))
		{
			totalTime = waveFileReader3.TotalTime;
		}
		try
		{
			File.Delete(text2);
		}
		catch (Exception ex4)
		{
			Log.Info("Could not delete temporary file " + text2 + " : " + ex4.ToString());
		}
		Log.Info("Text to speech translation complete.  Filename is " + wavFilename + ", duration is " + totalTime);
		return new TextToSpeechInfo(wavFilename, totalTime);
	}

	private string GetBeepFile()
	{
		string text;
		if (string.Compare(Config.TextToSpeechBeep, Config.DefaultTextToSpeechBeep) != 0)
		{
			text = Path.Combine(Config.VizAudioRoot, Config.TextToSpeechBeep);
			try
			{
				if (!File.Exists(text))
				{
					throw new FileNotFoundException("Text to speech beep file does not exist.", text);
				}
				return text;
			}
			catch (Exception ex)
			{
				Log.Error(ex.ToString());
			}
		}
		text = Path.Combine(Config.VizAudioRoot, Config.DefaultTextToSpeechBeep);
		try
		{
			if (!File.Exists(text))
			{
				throw new FileNotFoundException("Text to speech beep file does not exist.", text);
			}
			return text;
		}
		catch (Exception ex2)
		{
			Log.Error(ex2.ToString());
			return null;
		}
	}
}
