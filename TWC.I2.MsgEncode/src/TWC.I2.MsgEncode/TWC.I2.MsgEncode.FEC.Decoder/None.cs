using System.IO;

namespace TWC.I2.MsgEncode.FEC.Decoder;

internal sealed class None : FecDecoder
{
	public None(Stream inputStream, ushort packetSize, uint filesize)
		: base(inputStream, packetSize, filesize)
	{
		AllocateBuffers(1);
	}

	public override bool Decode(Stream outputStream)
	{
		outputStream.SetLength(0L);
		uint num = base.Filesize;
		uint num2 = (num + base.DataSize - 1) / base.DataSize;
		uint num3 = num2;
		base.PacketsRead = 0u;
		do
		{
			switch (num3)
			{
			case 1u:
				ReadPackets(base.InputStream, 1u, num);
				num = 0u;
				num3 = 0u;
				break;
			default:
				ReadPackets(base.InputStream, 1u, base.DataSize);
				num -= base.DataSize;
				num3--;
				break;
			case 0u:
				return true;
			}
		}
		while (AttemptDecode(outputStream));
		return false;
	}

	private bool AttemptDecode(Stream outputStream)
	{
		if (decodebuffercount == 1 && validbuffers[0])
		{
			outputStream.Write(buffers[0], 0, buffersize[0]);
			return true;
		}
		return false;
	}
}
