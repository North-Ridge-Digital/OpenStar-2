using System.IO;
using System.Xml;
using System;

namespace TWC.I2.Util.Python
{
	[Serializable]
	internal class PythonSerializedXmlDocument
	{
		public string AppDomainName { get; private set; }

		public string Filename { get; private set; }

		public PythonSerializedXmlDocument(string appDomainName, string filename)
		{
			AppDomainName = appDomainName;
			Filename = PythonExecutor.GetRootTempFolder() + "\\" + appDomainName + "_" + filename + ".xml";
		}

		public void Serialize(XmlDocument d)
		{
			try
			{
				if (File.Exists(Filename))
				{
					File.Delete(Filename);
				}
				using XmlWriter w = XmlWriter.Create(Filename);
				d.WriteTo(w);
			}
			catch (Exception ex)
			{
				PythonExecutor.Error(AppDomainName, "Exception serializing to " + Filename + " : " + ex.ToString());
			}
		}

		public XmlDocument Deserialize(XmlDocument d = null)
		{
			try
			{
				if (d == null)
				{
					d = new XmlDocument();
				}
				else
				{
					d.RemoveAll();
				}
				d.Load(Filename);
			}
			catch (Exception ex)
			{
				PythonExecutor.Error(AppDomainName, "Exception deserializing from " + Filename + " : " + ex.ToString());
			}
			return d;
		}
	}
}
