using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml.Xsl;
using System.Xml;
using System;
using IronPython.Hosting;
using TWC.I2.Util.Python;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util.DataAccess.DalStore
{
	internal class DalViewStore : AbtsractDalStore
	{

		public override string Get(string key, DateTime expiration, bool allFieldsRequired, Dictionary<string, string> dicPlaylistValues)
		{
			_ = base.Dal;
			try
			{
				return GetDataView(key, descriptor, allFieldsRequired)?.DocumentElement.OuterXml;
			}
			catch (Exception innerException)
			{
				throw new DataAccessException($"Error retreiving DataView '{descriptor.DataType}' with key '{key}'.", innerException);
			}
		}

		public override void Store(XmlElement doc)
		{
			ThrowReadOnly();
		}

		public override void StoreData(string fileName)
		{
			ThrowReadOnly();
		}

		public override void Clear()
		{
			xslCache.Clear();
			pyScriptRunners.Clear();
		}

		public override void Truncate()
		{
		}

		public override void Delete(string key)
		{
			ThrowReadOnly();
		}

		private void ThrowReadOnly()
		{
			throw new InvalidOperationException("views are read-only");
		}

		private Dictionary<string, string> BuildParams(string key, DataViewDescriptor desc, bool useCache = true)
		{
			Dictionary<string, string> parameters = new Dictionary<string, string>();
			int keyIndex = 0;
			string[] array = key.Split('-');
			foreach (string token in array)
			{
				parameters.Add(keyIndex.ToString(), token);
				keyIndex++;
			}
			foreach (IDataViewNode node in desc.DataViewVars)
			{
				if (node is ConditionalVar)
				{
					ConditionalVar condVar = node as ConditionalVar;
					parameters.Add(condVar.Name, EvaluateCondition(desc, parameters, condVar, useCache));
					continue;
				}
				if (node is DataViewField)
				{
					DataViewField var = node as DataViewField;
					parameters.Add(var.Name, GetVarValue(desc, parameters, var, useCache));
					continue;
				}
				if (node is PyNode)
				{
					PyNode var2 = node as PyNode;
					parameters.Add(var2.Name, GetPyNodeValue(var2, parameters));
					continue;
				}
				throw new InvalidCastException("Invalid type Exception");
			}
			return parameters;
		}

		private void AddElem(XmlElement parent, string tag, string text)
		{
			XmlElement elem = parent.OwnerDocument.CreateElement(tag);
			elem.InnerXml = text;
			parent.AppendChild(elem);
		}

		public XmlDocument GetDataView(string key, DataViewDescriptor desc, bool areAllFieldsRequired, bool useCache = true)
		{
			XmlDocument xDoc = new XmlDocument();
			XmlNode xRoot = xDoc.CreateElement(desc.DataType);
			xDoc.AppendChild(xRoot);
			Dictionary<string, string> parameters = new Dictionary<string, string>();
			int keyIndex = 0;
			Log.Debug("GetDataView key={0}", key);
			string[] array = key.Split('-');
			foreach (string token in array)
			{
				parameters.Add(keyIndex.ToString(), token);
				keyIndex++;
			}
			foreach (IDataViewNode node in desc.DataViewVars)
			{
				if (node is ConditionalVar)
				{
					ConditionalVar condVar = node as ConditionalVar;
					parameters.Add(condVar.Name, EvaluateCondition(desc, parameters, condVar, useCache));
					continue;
				}
				if (node is DataViewField)
				{
					DataViewField var = node as DataViewField;
					parameters.Add(var.Name, GetVarValue(desc, parameters, var, useCache));
					continue;
				}
				if (node is PyNode)
				{
					PyNode var2 = node as PyNode;
					parameters.Add(var2.Name, GetPyNodeValue(var2, parameters));
					continue;
				}
				throw new InvalidCastException("Invalid type Exception");
			}
			foreach (IDataViewNode field in desc.DataViewFields)
			{
				if (field is ConstField)
				{
					XmlElement xElement = xDoc.CreateElement(((ConstField)field).Name);
					string value = DoMacroSubstitution(((ConstField)field).Value, parameters);
					xElement.InnerXml = value;
					xRoot.AppendChild(xElement);
					continue;
				}
				if (field is PyNode)
				{
					XmlElement xElement2 = xDoc.CreateElement(((PyNode)field).Name);
					string value2 = GetPyNodeValue(field as PyNode, parameters);
					xElement2.InnerXml = value2;
					xRoot.AppendChild(xElement2);
					continue;
				}
				XmlNode newNode = null;
				if (ParsePath(((DataViewField)field).Path, parameters, out var subType, out var subKey, out var xsl, out var xPath))
				{
					newNode = CreateDataViewNode(xDoc, ((DataViewField)field).Name, ((DataViewField)field).Attributes, subType, subKey, xsl, xPath, areAllFieldsRequired);
					if (newNode != null)
					{
						xRoot.AppendChild(newNode);
					}
					else if (areAllFieldsRequired)
					{
						return null;
					}
					continue;
				}
				throw new DataAccessException("DataViewDescriptor '{0}' is invalid. Field node '{1}' has invalid Path '{2}'.", desc.DataType, ((DataViewField)field).Name, ((DataViewField)field).Path);
			}
			return xDoc;
		}

		private bool ParsePath(string path, Dictionary<string, string> parameters, out string dataType, out string key, out string xsl, out string xPath)
		{
			path = DoMacroSubstitution(path, parameters);
			int index = path.IndexOf('/');
			xPath = path.Substring(index + 1);
			string typeKeyXsl = path.Substring(0, index);
			string[] dataDescriptorParts = typeKeyXsl.Split(':');
			dataType = (key = (xsl = string.Empty));
			if (dataDescriptorParts.Length < 2 || dataDescriptorParts.Length > 3)
			{
				return false;
			}
			dataType = dataDescriptorParts[0];
			key = dataDescriptorParts[1];
			if (dataDescriptorParts.Length == 3)
			{
				xsl = dataDescriptorParts[2];
			}
			return true;
		}

		private string EvaluateCondition(DataViewDescriptor desc, Dictionary<string, string> parameters, ConditionalVar condVar, bool useCache = true)
		{
			_ = condVar.Name;
			foreach (DataViewCase c in condVar.Cases)
			{
				string varValue = GetVarValue(desc, parameters, c, useCache);
				if (varValue != "N-O-T-S-E-T")
				{
					return c.Result;
				}
			}
			return condVar.Default;
		}

		private XmlDocument GetTransformed(string type, string key, string xsl, bool useCache = true)
		{
			if (string.IsNullOrEmpty(xsl))
			{
				return base.Dal.Get(type, key, areAllFieldsRequired: false, useCache);
			}
			string transformedKey = $"{type}-{key}-{xsl}";
			if (transformCache.TryGetValue(transformedKey, out var dataRecord))
			{
				return dataRecord;
			}
			dataRecord = base.Dal.Get(type, key, areAllFieldsRequired: false, useCache);
			if (dataRecord != null)
			{
				XsltArgumentList args = new XsltArgumentList();
				args.AddExtensionObject("urn:DataFormat", new DataFormat());
				string xslPath = Path.Combine(Config.DataViewDescriptorsXslRoot, xsl);
				XslCompiledTransform trans = xslCache.Get(xslPath);
				dataRecord = SETools.TranslateXmlDocument(dataRecord, trans, args);
			}
			transformCache[transformedKey] = dataRecord;
			return dataRecord;
		}

		private string GetVarValue(DataViewDescriptor desc, Dictionary<string, string> parameters, DataViewField var, bool useCache = true)
		{
			string varValue = "N-O-T-S-E-T";
			if (ParsePath(var.Path, parameters, out var subType, out var subKey, out var xsl, out var xPath))
			{
				XmlDocument dataRecord = GetTransformed(subType, subKey, xsl, useCache);
				if (dataRecord != null)
				{
					XmlNode xVarNode = null;
					try
					{
						xVarNode = dataRecord.DocumentElement.SelectSingleNode(xPath);
					}
					catch (Exception innerException)
					{
						throw new DataAccessException($"DataViewDescriptor '{desc.DataType}' is invalid. Var node '{var.Name}' has invalid xPath: '{xPath}'", innerException);
					}
					if (xVarNode != null)
					{
						varValue = xVarNode.InnerXml;
					}
				}
				return varValue;
			}
			throw new DataAccessException("DataViewDescriptor '{0}' is invalid. Var node '{1}' has invalid Path '{2}'.", desc.DataType, var.Name, var.Path);
		}

		private string DoMacroSubstitution(string path, Dictionary<string, string> parameters)
		{
			path = macroSubstitutionRegex.Replace(path, delegate(Match m)
			{
				string value = m.Groups[1].Value;
				if (!parameters.ContainsKey(value))
				{
					throw new DataAccessException($"Parameter substitution failed. Invalid number of parameters passed or Variable not defined. Var: '{value}'");
				}
				return parameters[value];
			});
			return path;
		}

		private XmlNode CreateDataViewNode(XmlDocument xDoc, string nodeName, XmlAttributeCollection attributes, string dataType, string key, string xsl, string xPath, bool isFieldRequired, bool useCache = true)
		{
			XmlDocument dataRecord = GetTransformed(dataType, key, xsl, useCache);
			string value = null;
			if (dataRecord != null)
			{
				try
				{
					value = XmlUtil.GetNodeValue(dataRecord.DocumentElement.SelectSingleNode(xPath));
				}
				catch (Exception innerException)
				{
					throw new DataAccessException($"There was an error getting value for DataView: '{xDoc.DocumentElement.Name}' field '{nodeName}'", innerException);
				}
			}
			if (string.IsNullOrEmpty(value))
			{
				XmlNode xDefault = attributes.GetNamedItem("default");
				if (xDefault != null)
				{
					value = xDefault.Value;
				}
			}
			if (value != null)
			{
				XmlNode xField = CreateEmptyDataViewNodeWithAttributes(xDoc, nodeName, attributes);
				xField.InnerXml = value;
				return xField;
			}
			if (!isFieldRequired)
			{
				return CreateEmptyDataViewNodeWithAttributes(xDoc, nodeName, attributes);
			}
			return null;
		}

		private static XmlNode CreateEmptyDataViewNodeWithAttributes(XmlDocument xDoc, string nodeName, XmlAttributeCollection attributes)
		{
			XmlNode xField = xDoc.CreateElement(nodeName);
			foreach (XmlAttribute attrib in attributes)
			{
				XmlAttribute attr = xDoc.CreateAttribute(attrib.Name);
				attr.Value = attrib.Value;
				xField.Attributes.Append(attr);
			}
			return xField;
		}

		private string GetPyNodeValue(PyNode field, Dictionary<string, string> viewParameters)
		{
			PythonRunner pyRunner;
			EngineModule mod;
			if (!string.IsNullOrEmpty(field.Script))
			{
				pyRunner = pyScriptRunners.Get(Path.Combine(Path.Combine(Config.DataViewDescriptorsRoot, "Py"), field.Script));
				mod = LoadData(pyRunner, field.ScriptParams, viewParameters);
				mod.Globals.Add("dal", base.Dal);
				mod = pyRunner.RunScript(new PythonContext(), mod);
			}
			else
			{
				InitPythonCodeRunner();
				pyRunner = pyCodeRunner;
				mod = pyRunner.CreateModule("", new Dictionary<string, object>(pyRunner.DefaultGlobals), publishMode: false);
				string code = DoMacroSubstitution(field.Code, viewParameters);
				mod.Globals.Add("dal", base.Dal);
				pyRunner.Execute(code, mod);
			}
			if (mod != null)
			{
				string evaluateFunction = field.EvaluateFunctionName;
				object res = pyRunner.EvaluateAs<object>(evaluateFunction, mod);
				return res.ToString();
			}
			throw new DataAccessException("There was an error executing python script {0}", field.Script);
		}

		private static XslCompiledTransform XslLoader(string filePath)
		{
			XslCompiledTransform xsl = new XslCompiledTransform();
			filePath = Toolbox.GetFilePath(filePath);
			try
			{
				xsl.Load(Toolbox.GetFilePath(filePath), settings, resolver);
				return xsl;
			}
			catch (Exception innerException)
			{
				throw new DataAccessException($"Error loading Xsl file '{filePath}'", innerException);
			}
		}

		private EngineModule LoadData(PythonRunner pyRunner, IEnumerable<KeyValuePair<string, string>> scriptParams, Dictionary<string, string> viewParameters)
		{
			StringBuilder sb = new StringBuilder();
			sb.AppendFormat("param = Data()\n");
			foreach (KeyValuePair<string, string> param in scriptParams)
			{
				string val = DoMacroSubstitution(param.Value, viewParameters);
				val = (string.IsNullOrEmpty(val) ? "None" : $"\"\"\"{val}\"\"\"");
				sb.AppendFormat("param.{0} = {1}\n", param.Key, val);
			}
			string cmd = sb.ToString();
			EngineModule mod = pyRunner.CreateModule("", new Dictionary<string, object>(pyRunner.DefaultGlobals), publishMode: false);
			pyRunner.Execute(cmd, mod);
			return mod;
		}

		private static PythonRunner PyScriptRunnerLoader(string fileName)
		{
			PythonRunner pyRunner = InitPyRunner();
			if (File.Exists(fileName + ".include"))
			{
				XmlDocument doc = new XmlDocument();
				doc.Load(fileName + ".include");
				foreach (XmlElement reference in doc.SelectNodes("include/refs/ref"))
				{
					pyRunner.AddReference(reference.InnerText);
				}
				foreach (XmlElement import in doc.SelectNodes("include/imports/import"))
				{
					pyRunner.AddImportStatement(import.InnerText);
				}
			}
			pyRunner.FileName = fileName;
			return pyRunner;
		}

		private static void InitPythonCodeRunner()
		{
			if (pyCodeRunner == null)
			{
				pyCodeRunner = InitPyRunner();
			}
		}

		private static PythonRunner InitPyRunner()
		{
			PythonRunner pyRunner = new PythonRunner();
			string libPath = Path.Combine(Config.RootPath, "PyLib");
			if (Directory.Exists(libPath))
			{
				pyRunner.AddToPath(libPath);
			}
			pyRunner.Execute(PyInitCode);
			return pyRunner;
		}
		private const char KeyPartSeparator = '-';

		private const string VAR_NOT_SET = "N-O-T-S-E-T";

		private Regex macroSubstitutionRegex = new Regex("\\{([^\\}]*)\\}", RegexOptions.Compiled);

		private static XsltSettings settings = new XsltSettings(enableDocumentFunction: false, enableScript: true);

		private static XmlUrlResolver resolver = new XmlUrlResolver();

		private static FileObjectCache<XslCompiledTransform> xslCache = new FileObjectCache<XslCompiledTransform>(XslLoader);

		private static FileObjectCache<PythonRunner> pyScriptRunners = new FileObjectCache<PythonRunner>(PyScriptRunnerLoader);

		private static PythonRunner pyCodeRunner;

		private Dictionary<string, XmlDocument> transformCache = new Dictionary<string, XmlDocument>();

		private static readonly string PyInitCode = "class Data:\n\tpass";

		protected DataViewDescriptor descriptor;

		public DalViewStore(DataViewDescriptor desc)
		{
			descriptor = desc;
		}
	}
}
