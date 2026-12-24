using System;
using System.IO;
using NAudio.Wave;

namespace TWC.SE.Audio;

internal class Mp3SourceFactory : ISourceFactory
{
	public IAudioSource GetSourceInstance(string fn)
	{
		try
		{
			return new Mp3Source(fn);
		}
		catch (FormatException)
		{
			return null;
		}
	}

	public bool IsSupported(string fn)
	{
		bool flag = false;
		if (File.Exists(fn))
		{
			FileStream fileStream = new FileStream(fn, FileMode.Open, FileAccess.Read);
			try
			{
				flag = Id3v2Tag.ReadTag(fileStream) != null;
				if (!flag)
				{
					new Mp3Frame(fileStream);
					flag = true;
				}
			}
			catch (FormatException)
			{
			}
			fileStream.Close();
		}
		return flag;
	}
}
