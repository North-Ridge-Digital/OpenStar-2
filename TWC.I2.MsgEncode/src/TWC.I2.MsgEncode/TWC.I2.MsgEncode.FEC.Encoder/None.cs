using System.IO;

namespace TWC.I2.MsgEncode.FEC.Encoder;

internal sealed class None : FecEncoder
{
	protected override int BufferCount => 1;

	public None(ushort packetSize)
		: base(FecEncoding.None, packetSize, 0, 0)
	{
	}

	protected override uint InternalEncode(Stream inputStream, Stream outputStream)
	{
		inputStream.Seek(0L, SeekOrigin.Begin);
		outputStream.SetLength(0L);
		uint num = (uint)inputStream.Length;
		uint num2 = (num + base.DataSize - 1) / base.DataSize;
		uint num3 = num2;
		base.Filesize = num;
		base.PacketsSent = 0u;
		while (true)
		{
			switch (num3)
			{
			case 1u:
				ClearBuffer(0);
				inputStream.Read(buffers[0], 0, (int)num);
				WritePacket(outputStream, 0);
				num = 0u;
				num3 = 0u;
				break;
			default:
				inputStream.Read(buffers[0], 0, base.DataSize);
				WritePacket(outputStream, 0);
				num -= base.DataSize;
				num3--;
				break;
			case 0u:
				return base.PacketsSent;
			}
			base.PacketsSent++;
		}
	}
}
