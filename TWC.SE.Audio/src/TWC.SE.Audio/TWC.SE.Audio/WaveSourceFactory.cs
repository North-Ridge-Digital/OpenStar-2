using System;
using System.IO;

namespace TWC.SE.Audio;

internal class WaveSourceFactory : ISourceFactory
{
	public IAudioSource GetSourceInstance(string fn)
	{
		try
		{
			return new WaveSource(fn);
		}
		catch (FormatException)
		{
			return null;
		}
	}

	public bool IsSupported(string fn)
	{
		FileStream fileStream = new FileStream(fn, FileMode.Open, FileAccess.Read);
		BinaryReader binaryReader = new BinaryReader(fileStream);
		byte[] array = binaryReader.ReadBytes(24);
		binaryReader.Close();
		fileStream.Close();
		if (array[0] == 82 && array[1] == 73 && array[2] == 70 && array[3] == 70 && array[8] == 87 && array[9] == 65 && array[10] == 86 && array[11] == 69 && (array[22] == 6 || array[22] == 2))
		{
			return array[23] == 0;
		}
		return false;
	}
}
