using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using System.Xml.XPath;
using System.Xml.Xsl;
using ICSharpCode.SharpZipLib.Zip;
using TWC.Util;
using TWC.Util.Logging;

namespace TWC.SE.Util;

public class SETools
{
	public enum ProcessChangeStates
	{
		PRESTART,
		POSTSTART,
		PRELEVELCHANGE,
		POSTLEVELCHANGE,
		PRESTOP,
		POSTSTOP
	}

	public delegate void ProcessStateChangeDelegate(ProcessChangeStates arg);

	public struct LOCALTIME
	{
		public short wYear;

		public short wMonth;

		public short wDayOfWeek;

		public short wDay;

		public short wHour;

		public short wMinute;

		public short wSecond;

		public short wMilliseconds;

		public override string ToString()
		{
			string format = "{0}:{1}:{2}:{3} {4}/{5}/{6}";
			return string.Format(format, wHour, wMinute, wSecond, wMilliseconds, wMonth, wDay, wYear);
		}
	}

	private static FileObjectCache<XmlSchema> xsdCache;

	private static FileObjectCache<XslCompiledTransform> xslCache;

	private static XsltSettings settings;

	private static XmlUrlResolver resolver;

	private static XmlWriterSettings defaultXmlWriterSettings;

	private static object _locker;

	static SETools()
	{
		xsdCache = new FileObjectCache<XmlSchema>(GetXsd);
		xslCache = new FileObjectCache<XslCompiledTransform>(GetXsl);
		settings = new XsltSettings(enableDocumentFunction: false, enableScript: true);
		resolver = new XmlUrlResolver();
		defaultXmlWriterSettings = new XmlWriterSettings();
		_locker = new object();
		defaultXmlWriterSettings.OmitXmlDeclaration = true;
	}

	public static void ZipSingleFile(string fileName)
	{
		try
		{
			string path = Path.ChangeExtension(fileName, ".zip");
			using ZipOutputStream zipOutputStream = new ZipOutputStream(new FileStream(path, FileMode.Create, FileAccess.Write));
			zipOutputStream.SetLevel(5);
			FileInfo fileInfo = new FileInfo(fileName);
			if ((fileInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				string name = fileInfo.Name;
				using (FileStream readStream = File.OpenRead(fileInfo.FullName))
				{
					ZipEntry entry = new ZipEntry(name);
					zipOutputStream.PutNextEntry(entry);
					Toolbox.CopyStream(readStream, zipOutputStream);
				}
				zipOutputStream.Finish();
			}
		}
		catch (Exception value)
		{
			Console.WriteLine(value);
		}
	}

	private static void ZipDirectory(ZipOutputStream s, string diskPath, string zipPath)
	{
		FileInfo[] files = new DirectoryInfo(diskPath).GetFiles();
		foreach (FileInfo fileInfo in files)
		{
			if ((fileInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				string name = fileInfo.Name;
				string name2 = Path.Combine(zipPath, name);
				using FileStream readStream = File.OpenRead(fileInfo.FullName);
				ZipEntry entry = new ZipEntry(name2);
				s.PutNextEntry(entry);
				Toolbox.CopyStream(readStream, s);
			}
		}
		string[] directories = Directory.GetDirectories(diskPath);
		foreach (string text in directories)
		{
			DirectoryInfo directoryInfo = new DirectoryInfo(text);
			if ((directoryInfo.Attributes & FileAttributes.Hidden) != FileAttributes.Hidden)
			{
				string name3 = directoryInfo.Name;
				string text2 = Path.Combine(zipPath, name3);
				ZipEntry entry2 = new ZipEntry(text2 + "/");
				s.PutNextEntry(entry2);
				ZipDirectory(s, text, text2);
			}
		}
	}

	public static void ZipDirectory(string zipFile, string directory)
	{
		using ZipOutputStream zipOutputStream = new ZipOutputStream(new FileStream(zipFile, FileMode.Create, FileAccess.Write));
		zipOutputStream.SetLevel(5);
		ZipDirectory(zipOutputStream, directory, string.Empty);
		zipOutputStream.Finish();
	}

	public static void Unzip(string path, string file)
	{
		using ZipInputStream zipInputStream = new ZipInputStream(File.OpenRead(file));
		try
		{
			ZipEntry nextEntry;
			while ((nextEntry = zipInputStream.GetNextEntry()) != null)
			{
				string directoryName = Path.GetDirectoryName(nextEntry.Name);
				string fileName = Path.GetFileName(nextEntry.Name);
				Directory.CreateDirectory(Path.Combine(path, directoryName));
				if (!(fileName != string.Empty))
				{
					continue;
				}
				using FileStream fileStream = File.Create(Path.Combine(path, nextEntry.Name));
				byte[] array = new byte[2048];
				while (true)
				{
					int num = zipInputStream.Read(array, 0, array.Length);
					if (num > 0)
					{
						fileStream.Write(array, 0, num);
						continue;
					}
					break;
				}
			}
		}
		finally
		{
			zipInputStream.Close();
		}
	}

	public static T DeserializeObject<T>(string xmlFile, string xsdFile)
	{
		string filePath = Toolbox.GetFilePath(xsdFile);
		Log.Debug($"Loading xml document {xmlFile} with xsd: {filePath}");
		XmlSchema xmlSchema = xsdCache.Get(filePath);
		bool err = false;
		StringBuilder msg = new StringBuilder();
		XmlReaderSettings xmlReaderSettings = new XmlReaderSettings();
		xmlReaderSettings.Schemas.Add(xmlSchema);
		xmlReaderSettings.ValidationType = ValidationType.Schema;
		xmlReaderSettings.ValidationEventHandler += delegate(object o, ValidationEventArgs e)
		{
			if (e.Severity == XmlSeverityType.Error)
			{
				err = true;
				msg.Append(e.Message);
				msg.Append('\n');
			}
		};
		T result;
		using (XmlReader xmlReader = XmlReader.Create(xmlFile, xmlReaderSettings))
		{
			lock (xmlSchema)
			{
				XmlSerializer xmlSerializer = new XmlSerializer(typeof(T));
				result = (T)xmlSerializer.Deserialize(xmlReader);
			}
		}
		if (err)
		{
			throw new Exception(msg.ToString());
		}
		return result;
	}

	public static T DeserializeObject<T>(string xmlFile)
	{
		using XmlReader xmlReader = XmlReader.Create(xmlFile);
		XmlSerializer xmlSerializer = new XmlSerializer(typeof(T));
		return (T)xmlSerializer.Deserialize(xmlReader);
	}

	public static T DeserializeObject<T>(string xmlFile, Type[] extraTypes)
	{
		using XmlReader xmlReader = XmlReader.Create(xmlFile);
		XmlSerializer xmlSerializer = new XmlSerializer(typeof(T), extraTypes);
		return (T)xmlSerializer.Deserialize(xmlReader);
	}

	public static void SerializeObject<T>(T value, string xmlFile)
	{
		using XmlWriter xmlWriter = XmlWriter.Create(xmlFile);
		XmlSerializer xmlSerializer = new XmlSerializer(typeof(T));
		xmlSerializer.Serialize(xmlWriter, value);
	}

	public static string SerializeObject(object value)
	{
		return SerializeObject(value, defaultXmlWriterSettings);
	}

	public static string SerializeObject(object value, XmlWriterSettings writerSettings)
	{
		StringBuilder stringBuilder = new StringBuilder();
		using XmlWriter xmlWriter = XmlWriter.Create(stringBuilder, writerSettings);
		XmlSerializer xmlSerializer = new XmlSerializer(value.GetType());
		xmlSerializer.Serialize(xmlWriter, value);
		return stringBuilder.ToString();
	}

	public static XmlDocument LoadXmlDocument(string xmlFile, string xsdFile)
	{
		using XmlReader xmlReader = XmlReader.Create(xmlFile);
		return LoadXmlDocument(xmlReader, new string[1] { xsdFile });
	}

	public static XmlDocument LoadXmlDocument(string xmlFile, IEnumerable<string> xsdFiles)
	{
		using XmlReader xmlReader = XmlReader.Create(xmlFile);
		return LoadXmlDocument(xmlReader, xsdFiles);
	}

	public static XmlDocument LoadXmlString(string xml, string xsdFile)
	{
		using XmlReader xmlReader = XmlReader.Create(new StringReader(xml));
		return LoadXmlDocument(xmlReader, new string[1] { xsdFile });
	}

	public static XmlDocument LoadXmlString(string xml, IEnumerable<string> xsdFiles)
	{
		using XmlReader xmlReader = XmlReader.Create(new StringReader(xml));
		return LoadXmlDocument(xmlReader, xsdFiles);
	}

	private static XmlDocument LoadXmlDocument(XmlReader xmlReader, IEnumerable<string> xsdFiles)
	{
		bool lockTaken = false;
		object locker = default(object);
		try
		{
			Monitor.Enter(locker = _locker, ref lockTaken);
			XmlSchemaSet xmlSchemaSet = new XmlSchemaSet();
			if (xsdFiles != null)
			{
				foreach (string xsdFile in xsdFiles)
				{
					string filePath = Toolbox.GetFilePath(xsdFile);
					XmlSchema schema = xsdCache.Get(filePath);
					xmlSchemaSet.Add(schema);
				}
			}
			XmlReaderSettings xmlReaderSettings = new XmlReaderSettings();
			xmlReaderSettings.ValidationType = ValidationType.Schema;
			xmlReaderSettings.Schemas = xmlSchemaSet;
			bool valErr = false;
			StringBuilder sb = new StringBuilder();
			xmlReaderSettings.ValidationEventHandler += delegate(object sender, ValidationEventArgs args)
			{
				valErr = true;
				sb.AppendLine(args.Message);
			};
			XmlDocument xmlDocument = new XmlDocument();
			using (XmlReader reader = XmlReader.Create(xmlReader, xmlReaderSettings))
			{
				xmlDocument.Load(reader);
			}
			if (valErr)
			{
				throw new XmlSchemaValidationException(sb.ToString());
			}
			return xmlDocument;
		}
		finally
		{
			if (lockTaken)
			{
				Monitor.Exit(locker);
			}
		}
	}

	public static string TranslateXmlDoc(IXPathNavigable doc, string xslFile, XsltArgumentList xslArgs)
	{
		XslCompiledTransform xslCompiledTransform = xslCache.Get(xslFile);
		StringBuilder stringBuilder = new StringBuilder();
		using (XmlTextWriter xmlTextWriter = new XmlTextWriter(new StringWriter(stringBuilder)))
		{
			xmlTextWriter.Formatting = Formatting.Indented;
			xslCompiledTransform.Transform(doc, xslArgs, xmlTextWriter);
		}
		return stringBuilder.ToString();
	}

	public static XmlDocument TranslateXmlDocument(IXPathNavigable doc, string xslFile, XsltArgumentList xslArgs)
	{
		string xml = TranslateXmlDoc(doc, xslFile, xslArgs);
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.LoadXml(xml);
		return xmlDocument;
	}

	public static string TranslateXmlDoc(IXPathNavigable doc, XslCompiledTransform xslt, XsltArgumentList xslArgs)
	{
		StringBuilder stringBuilder = new StringBuilder();
		using (XmlTextWriter xmlTextWriter = new XmlTextWriter(new StringWriter(stringBuilder)))
		{
			xmlTextWriter.Formatting = Formatting.Indented;
			xslt.Transform(doc, xslArgs, xmlTextWriter);
		}
		return stringBuilder.ToString();
	}

	public static XmlDocument TranslateXmlDocument(IXPathNavigable doc, XslCompiledTransform xslt, XsltArgumentList xslArgs)
	{
		string xml = TranslateXmlDoc(doc, xslt, xslArgs);
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.LoadXml(xml);
		return xmlDocument;
	}

	private static XmlSchema GetXsd(string name)
	{
		using Stream stream = File.OpenRead(Toolbox.GetFilePath(name));
		return XmlSchema.Read(stream, null);
	}

	private static XslCompiledTransform GetXsl(string name)
	{
		XslCompiledTransform xslCompiledTransform = new XslCompiledTransform();
		xslCompiledTransform.Load(Toolbox.GetFilePath(name), settings, resolver);
		return xslCompiledTransform;
	}

	public static void ClearTemps()
	{
		foreach (KeyValuePair<string, XslCompiledTransform> item in xslCache.Items)
		{
			Console.WriteLine($"Removing temporary files for {item.Key}");
			item.Value.TemporaryFiles.Delete();
		}
	}

	public static bool CompareStreams(Stream s1, Stream s2, long length)
	{
		byte[] array = new byte[4096];
		byte[] array2 = new byte[4096];
		using (s1)
		{
			using (s2)
			{
				while (length > 0)
				{
					int num = array.Length;
					if (num > length)
					{
						num = (int)length;
					}
					length -= num;
					s1.Read(array, 0, num);
					s2.Read(array2, 0, num);
					for (int i = 0; i < num; i++)
					{
						if (array[i] != array2[i])
						{
							return false;
						}
					}
				}
			}
		}
		return true;
	}

	public static bool CompareFiles(string file1, string file2)
	{
		if (file1 == file2)
		{
			return true;
		}
		FileStream fileStream = null;
		FileStream fileStream2 = null;
		try
		{
			fileStream = new FileStream(file1, FileMode.Open);
			fileStream2 = new FileStream(file2, FileMode.Open);
			if (fileStream.Length != fileStream2.Length)
			{
				return false;
			}
			return CompareStreams(fileStream, fileStream2, fileStream.Length);
		}
		catch (Exception ex)
		{
			Log.Debug(ex);
			throw ex;
		}
		finally
		{
			fileStream?.Close();
			fileStream2?.Close();
		}
	}

	public static bool GetLocalTime(out LOCALTIME lTime)
	{
		lTime = default(LOCALTIME);
		try
		{
			return GetLTime(out lTime);
		}
		catch (Exception ex)
		{
			Log.Error(ex.Message);
		}
		return false;
	}

	public static bool SetLocalTime(ref LOCALTIME lTime)
	{
		try
		{
			return SetLTime(ref lTime);
		}
		catch (Exception ex)
		{
			Log.Error(ex.Message);
		}
		return false;
	}

	public static bool GetSystemTime(out LOCALTIME lTime)
	{
		lTime = default(LOCALTIME);
		try
		{
			return GetSTime(out lTime);
		}
		catch (Exception ex)
		{
			Log.Error(ex.Message);
		}
		return false;
	}

	public static bool SetSystemTime(ref LOCALTIME lTime)
	{
		try
		{
			return SetSTime(ref lTime);
		}
		catch (Exception ex)
		{
			Log.Error(ex.Message);
		}
		return false;
	}

	[DllImport("kernel32", EntryPoint = "GetLocalTime", SetLastError = true)]
	private static extern bool GetLTime(out LOCALTIME systemTime);

	[DllImport("kernel32", EntryPoint = "SetLocalTime", SetLastError = true)]
	private static extern bool SetLTime(ref LOCALTIME systemTime);

	[DllImport("kernel32", EntryPoint = "GetSystemTime", SetLastError = true)]
	private static extern bool GetSTime(out LOCALTIME systemTime);

	[DllImport("kernel32", EntryPoint = "SetSystemTime", SetLastError = true)]
	private static extern bool SetSTime(ref LOCALTIME systemTime);
}
