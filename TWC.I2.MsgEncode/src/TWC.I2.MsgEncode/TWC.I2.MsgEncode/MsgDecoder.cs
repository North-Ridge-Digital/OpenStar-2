using System;
using System.Collections.Generic;
using System.IO;
using System.Xml;

namespace TWC.I2.MsgEncode;

public sealed class MsgDecoder
{
	private class ProcessingStep
	{
		public IMsgDecodeStep processor;

		public XmlElement descriptor;

		public ProcessingStep()
		{
		}

		public ProcessingStep(XmlElement descriptor, IMsgDecodeStep processor)
		{
			this.descriptor = descriptor;
			this.processor = processor;
		}
	}

	private static readonly int LEN_MAGIC = Common.Magic.Length;

	private Dictionary<string, IMsgDecodeStep> processorMap = new Dictionary<string, IMsgDecodeStep>();

	public MsgDecoder()
	{
	}

	public MsgDecoder(IMsgDecodeStep decodeStep)
	{
		processorMap[decodeStep.Tag] = decodeStep;
	}

	public MsgDecoder(IEnumerable<IMsgDecodeStep> decodeChain)
	{
		UpdateDecodeChain(decodeChain);
	}

	public void UpdateDecodeChain(IEnumerable<IMsgDecodeStep> decodeChain)
	{
		if (decodeChain == null)
		{
			return;
		}
		foreach (IMsgDecodeStep item in decodeChain)
		{
			processorMap[item.Tag] = item;
		}
	}

	public static void LoadDescriptorDoc(string fname, out long payloadSize, out XmlDocument doc)
	{
		using FileStream stream = File.Open(fname, FileMode.Open, FileAccess.ReadWrite);
		LoadDescriptorDoc(stream, out payloadSize, out doc);
	}

	public string Decode(string msgFile)
	{
		XmlDocument xmlDocument = ProcessDescriptorDoc(msgFile);
		List<ProcessingStep> list = new List<ProcessingStep>();
		foreach (XmlNode childNode in xmlDocument.DocumentElement.ChildNodes)
		{
			XmlElement descriptor = childNode as XmlElement;
			if (childNode != null)
			{
				string name = childNode.Name;
				if (!processorMap.TryGetValue(name, out var value))
				{
					throw new Exception($"Don't know how to decode msg type: {name}");
				}
				list.Add(new ProcessingStep(descriptor, value));
			}
		}
		list.Reverse();
		foreach (ProcessingStep item in list)
		{
			string text = DecodeOnce(item, msgFile);
			if (text != null && msgFile != text)
			{
				File.Delete(msgFile);
				File.Move(text, msgFile);
			}
			if (text == null)
			{
				break;
			}
		}
		return msgFile;
	}

	private static void LoadDescriptorDoc(FileStream stream, out long payloadSize, out XmlDocument doc)
	{
		payloadSize = 0L;
		doc = null;
		if (stream.Length != 0)
		{
			BinaryReader binaryReader = new BinaryReader(stream);
			stream.Seek(-(LEN_MAGIC + 4), SeekOrigin.End);
			string text = new string(binaryReader.ReadChars(LEN_MAGIC));
			if (text != Common.Magic)
			{
				throw new Exception($"{stream.Name} is not a {Common.Magic} file.");
			}
			uint num = binaryReader.ReadUInt32();
			payloadSize = stream.Length - (num + LEN_MAGIC + 4);
			stream.Seek(payloadSize, SeekOrigin.Begin);
			string xml = new string(binaryReader.ReadChars((int)num));
			doc = new XmlDocument();
			doc.LoadXml(xml);
		}
	}

	private static XmlDocument ProcessDescriptorDoc(string msgFile)
	{
		long payloadSize = 0L;
		XmlDocument doc = null;
		using FileStream fileStream = File.Open(msgFile, FileMode.Open, FileAccess.ReadWrite);
		LoadDescriptorDoc(fileStream, out payloadSize, out doc);
		fileStream.SetLength(payloadSize);
		return doc;
	}

	private string DecodeOnce(ProcessingStep step, string msgFile)
	{
		return step.processor.Decode(msgFile, step.descriptor);
	}
}
