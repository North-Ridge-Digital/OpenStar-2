using System.IO;
using System.IO.Compression;
using System.Xml;
using TWC.Util;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class GzipMsgEncoderDecoder : IMsgEncodeStep, IMsgDecodeStep
{
	private string workDir;

	public string Tag => "GzipCompressedMsg";

	public GzipMsgEncoderDecoder()
		: this(null)
	{
	}

	public GzipMsgEncoderDecoder(string workDir)
	{
		this.workDir = workDir;
	}

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		descriptor.SetAttribute("fname", Path.GetFileName(payloadFile));
		string text = string.Format("{0}.{1}", payloadFile, "gz");
		using Stream readStream = File.OpenRead(payloadFile);
		using Stream writeStream = new GZipStream(File.Open(text, FileMode.Create, FileAccess.Write), CompressionMode.Compress);
		Toolbox.CopyStream(readStream, writeStream);
		return text;
	}

	public string Decode(string payloadFile, XmlElement descriptor)
	{
		string attribute = descriptor.GetAttribute("fname");
		string text = ((workDir == null) ? Path.GetTempFileName() : Path.Combine(workDir, attribute));
		using Stream readStream = new GZipStream(File.OpenRead(payloadFile), CompressionMode.Decompress);
		using Stream writeStream = File.Open(text, FileMode.Create, FileAccess.Write);
		Toolbox.CopyStream(readStream, writeStream);
		return text;
	}
}
