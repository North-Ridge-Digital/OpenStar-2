using System.IO;
using System.Xml;
using TWC.Util;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class SplitMsgStep : IMsgEncodeStep, IMsgDecodeStep
{
	private long splitId;

	private long splitPart;

	private long splitCount;

	private MsgDecoder decoder;

	public string Tag => "SplitMsg";

	public SplitMsgStep(MsgDecoder decoder)
	{
		this.decoder = decoder;
	}

	public SplitMsgStep(long splitId, long splitPart, long splitCount)
	{
		this.splitId = splitId;
		this.splitPart = splitPart;
		this.splitCount = splitCount;
	}

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		descriptor.SetAttribute("id", splitId.ToString());
		descriptor.SetAttribute("part", splitPart.ToString());
		descriptor.SetAttribute("count", splitCount.ToString());
		return payloadFile;
	}

	public string Decode(string payloadFile, XmlElement descriptor)
	{
		string directoryName = Path.GetDirectoryName(payloadFile);
		string attribute = descriptor.GetAttribute("id");
		string attribute2 = descriptor.GetAttribute("part");
		string attribute3 = descriptor.GetAttribute("count");
		string path = attribute + "_" + attribute2 + "_" + attribute3;
		string destFileName = Path.Combine(directoryName, path);
		File.Move(payloadFile, destFileName);
		if (AllPresent(directoryName, attribute, attribute3))
		{
			long result = 0L;
			long.TryParse(attribute3, out result);
			string text = Path.Combine(directoryName, attribute);
			FileStream fileStream = new FileStream(text, FileMode.Create, FileAccess.Write);
			for (int i = 0; i < result; i++)
			{
				string path2 = Path.Combine(directoryName, attribute + "_" + (i + 1) + "_" + attribute3);
				FileStream fileStream2 = new FileStream(path2, FileMode.Open, FileAccess.Read);
				Toolbox.CopyStream(fileStream2, fileStream);
				fileStream2.Close();
				File.Delete(path2);
			}
			fileStream.Close();
			decoder.Decode(text);
		}
		return null;
	}

	private bool AllPresent(string workDir, string id, string count)
	{
		bool result = true;
		long result2 = 0L;
		long.TryParse(count, out result2);
		for (int i = 0; i < result2; i++)
		{
			string path = Path.Combine(workDir, id + "_" + (i + 1) + "_" + count);
			if (!File.Exists(path))
			{
				result = false;
				break;
			}
		}
		return result;
	}
}
