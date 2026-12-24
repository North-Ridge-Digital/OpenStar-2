using System.Collections.Generic;
using System.IO;
using System.Xml;
using System;
using TWC.SE.Util;
using TWC.Util;

namespace TWC.I2.Util.DataAccess
{
	public class DataViewDescriptor : DataDescriptor
	{

		public static DataViewDescriptor Make(string dataType)
		{
			string descriptorFile = $"{Toolbox.GetFilePath(Config.DataViewDescriptorsRoot)}\\{dataType}.xml";
			DataViewDescriptor desc = cache.Get(descriptorFile);
			if (desc != null)
			{
				desc.dataType = dataType;
				desc.file = descriptorFile;
			}
			return desc;
		}

		public override bool HasChangedSince(DateTime t)
		{
			return t >= File.GetLastWriteTime(file);
		}
		private List<IDataViewNode> dataViewFields = new List<IDataViewNode>();

		private List<IDataViewNode> dataViewVars = new List<IDataViewNode>();

		private static FileObjectCache<DataViewDescriptor> cache = new FileObjectCache<DataViewDescriptor>(Loader);

		private string file;

		public List<IDataViewNode> DataViewVars
		{
			get
			{
				return dataViewVars;
			}
			set
			{
				dataViewVars = value;
			}
		}

		public List<IDataViewNode> DataViewFields
		{
			get
			{
				return dataViewFields;
			}
			set
			{
				dataViewFields = value;
			}
		}

		private static DataViewDescriptor Loader(string descriptorFile)
		{
			DataViewDescriptor desc = null;
			if (File.Exists(descriptorFile))
			{
				desc = new DataViewDescriptor();
				try
				{
					XmlDocument dvd = SETools.LoadXmlDocument(descriptorFile, new string[1] { Path.Combine(Config.XmlSchemaRoot, "DataViewDescriptor.xsd") });
					foreach (XmlNode node in dvd.DocumentElement.ChildNodes)
					{
						switch (node.Name)
						{
						case "Var":
						{
							DataViewField varField = new DataViewField();
							varField.Name = node.SelectSingleNode("Name").InnerText;
							varField.Path = node.SelectSingleNode("Path").InnerText;
							desc.DataViewVars.Add(varField);
							break;
						}
						case "Field":
						{
							DataViewField field = new DataViewField();
							field.Attributes = node.Attributes;
							field.Name = node.SelectSingleNode("Name").InnerText;
							field.Path = node.SelectSingleNode("Path").InnerText;
							desc.DataViewFields.Add(field);
							break;
						}
						case "ConstField":
						{
							ConstField constField = new ConstField();
							constField.Name = node.SelectSingleNode("Name").InnerText;
							constField.Value = node.SelectSingleNode("Value").InnerXml;
							desc.DataViewFields.Add(constField);
							break;
						}
						case "CondVar":
						{
							ConditionalVar cv = new ConditionalVar();
							cv.Name = node.SelectSingleNode("Name").InnerText;
							XmlNodeList Cases = node.SelectNodes("Case");
							foreach (XmlNode var in Cases)
							{
								DataViewCase cs = new DataViewCase();
								cs.Path = var.SelectSingleNode("Path").InnerText;
								cs.Result = var.SelectSingleNode("Result").InnerText;
								cv.Cases.Add(cs);
							}
							XmlNode def = node.SelectSingleNode("Default");
							cv.Default = def.SelectSingleNode("Result").InnerText;
							desc.DataViewVars.Add(cv);
							break;
						}
						case "PyVar":
						{
							PyNode pyVar = CreatePyNode(node);
							desc.DataViewVars.Add(pyVar);
							break;
						}
						case "PyField":
						{
							PyNode pyNode = CreatePyNode(node);
							desc.DataViewFields.Add(pyNode);
							break;
						}
						}
					}
				}
				catch (Exception innerException)
				{
					throw new DataAccessException($"Invalid DataViewDescriptor file '{descriptorFile}'", innerException);
				}
			}
			return desc;
		}

		private static PyNode CreatePyNode(XmlNode node)
		{
			PyNode pyNode = new PyNode();
			pyNode.Name = node.SelectSingleNode("Name").InnerText;
			XmlNode script = node.SelectSingleNode("Script");
			if (script != null)
			{
				pyNode.Script = script.InnerText;
				XmlNodeList scriptParams = node.SelectNodes("ScriptParam");
				foreach (XmlNode var in scriptParams)
				{
					KeyValuePair<string, string> param = new KeyValuePair<string, string>(var.SelectSingleNode("Name").InnerText, var.SelectSingleNode("Value").InnerText);
					pyNode.ScriptParams.Add(param);
				}
			}
			else
			{
				pyNode.Code = node.SelectSingleNode("Code").InnerText;
			}
			XmlNode evaluateFunctionName = node.SelectSingleNode("EvaluateFunctionName");
			if (evaluateFunctionName != null)
			{
				pyNode.EvaluateFunctionName = evaluateFunctionName.InnerText;
				if (!pyNode.EvaluateFunctionName.EndsWith("()"))
				{
					pyNode.EvaluateFunctionName += "()";
				}
			}
			return pyNode;
		}
	}
}
