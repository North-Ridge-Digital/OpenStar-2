using System.Collections.Generic;
using System.Xml.Serialization;

namespace SharpSceneExport.DataGraph
{
	public class DataGraphNode
	{
		public class DataField
		{
			public enum DataType
			{
				DataPool,
				Position,
				Rotation,
				Scaling,
				FunctionParameter,
				Center
			}

			[XmlAttribute]
			public string key;

			[XmlAttribute]
			public string fieldName;

			[XmlAttribute]
			public DataType dataType;

			public DataField()
			{
			}

			public DataField(string key, string fieldName)
			{
				this.key = key;
				this.fieldName = fieldName;
				dataType = DataType.DataPool;
			}

			public DataField(string key, string fieldName, DataType dataType)
			{
				this.key = key;
				this.fieldName = fieldName;
				this.dataType = dataType;
			}
		}

		public DataGraphNode()
		{
			inputFields = new List<DataField>();
			outputFields = new List<DataField>();
		}

		public DataGraphNode(string pluginName, string path, string fullPath)
		{
			this.pluginName = pluginName;
			this.path = path;
			this.fullPath = fullPath;
			inputFields = new List<DataField>();
			outputFields = new List<DataField>();
		}

		private string pluginName;

		private string label;

		private string path;

		private string fullPath;

		private List<DataField> inputFields;

		private List<DataField> outputFields;

		public string PluginName
		{
			get
			{
				return pluginName;
			}
			set
			{
				pluginName = value;
			}
		}

		public string Label
		{
			get
			{
				return label;
			}
			set
			{
				label = value;
			}
		}

		public string Path
		{
			get
			{
				return path;
			}
			set
			{
				path = value;
			}
		}

		public string FullPath
		{
			get
			{
				return fullPath;
			}
			set
			{
				fullPath = value;
			}
		}

		[XmlIgnore]
		public List<DataField> InputFields => inputFields;

		[XmlIgnore]
		public List<DataField> OutputFields => outputFields;

		[XmlArray("InputFields")]
		[XmlArrayItem("DataField")]
		public DataField[] InputFieldsArray
		{
			get
			{
				return inputFields.ToArray();
			}
			set
			{
				inputFields = new List<DataField>(value);
			}
		}

		[XmlArrayItem("DataField")]
		[XmlArray("OutputFields")]
		public DataField[] OutputFieldsArray
		{
			get
			{
				return outputFields.ToArray();
			}
			set
			{
				outputFields = new List<DataField>(value);
			}
		}

		public bool ContainsOutputField(string key, string fieldName)
		{
			foreach (DataField field in outputFields)
			{
				if (field.key == key && field.fieldName == fieldName)
				{
					return true;
				}
			}
			return false;
		}
	}
}
