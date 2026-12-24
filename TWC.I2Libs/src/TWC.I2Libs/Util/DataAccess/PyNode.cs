using System.Collections.Generic;
using System.Xml;

namespace TWC.I2.Util.DataAccess
{
	public class PyNode : IDataViewNode
	{
		private XmlAttributeCollection attributes;

		private string name;

		private string code;

		private string script;

		private string evaluateFunctionName = "Result()";

		private List<KeyValuePair<string, string>> scriptParams = new List<KeyValuePair<string, string>>();

		public XmlAttributeCollection Attributes
		{
			get
			{
				return attributes;
			}
			set
			{
				attributes = value;
			}
		}

		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		public string Code
		{
			get
			{
				return code;
			}
			set
			{
				code = value;
			}
		}

		public string Script
		{
			get
			{
				return script;
			}
			set
			{
				script = value;
			}
		}

		public List<KeyValuePair<string, string>> ScriptParams
		{
			get
			{
				return scriptParams;
			}
			set
			{
				scriptParams = value;
			}
		}

		public string EvaluateFunctionName
		{
			get
			{
				return evaluateFunctionName;
			}
			set
			{
				evaluateFunctionName = value;
			}
		}
	}
}
