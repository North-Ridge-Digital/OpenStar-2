using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Text;
using System.Xml.Serialization;
using System.Xml;
using ISceneExport;

namespace SharpSceneExport.DataGraph
{
	public class DataGraphOutput
	{
		private DataGraphNode[] nodes;

		public DataGraphNode[] DataGraphNode
		{
			get
			{
				return nodes;
			}
			set
			{
				nodes = value;
			}
		}
	}

	internal class DataGraphExporter
	{
		private List<DataGraphNode> graphNodes = new List<DataGraphNode>();

		private SharpSceneExport export;

		private List<string> globals = new List<string>();

		private string key;

		private IContainer keyNode;

		public DataGraphExporter(SharpSceneExport export)
		{
			this.export = export;
			key = null;
			keyNode = null;
			IContainer root = export.Scene.Root;
			if (root != null && root.Valid)
			{
				export.WalkTree(DataObjectSearch, null, root);
			}
		}

		public DataGraphOutput Save(string fileName)
		{
			DataGraphOutput o = new DataGraphOutput();
			o.DataGraphNode = graphNodes.ToArray();
			XmlSerializer xs = new XmlSerializer(typeof(DataGraphOutput));
			using XmlTextWriter writer = new XmlTextWriter(fileName, Encoding.UTF8);
			writer.Formatting = Formatting.Indented;
			xs.Serialize(writer, o);
			return o;
		}

		private void ParseDataOutputFields(DataGraphNode node, string key, string input)
		{
			string[] array = input.Split(';');
			foreach (string cmd in array)
			{
				string[] parts = cmd.Split('=');
				if (parts.Length != 2)
				{
					continue;
				}
				if (parts[0].StartsWith("$(PARENT)/"))
				{
					string value = parts[0].Substring(10).Trim();
					if (!node.ContainsOutputField(key, value))
					{
						node.OutputFields.Add(new DataGraphNode.DataField(key, value));
					}
				}
				else if (parts[0].Length > 0)
				{
					string fieldName = parts[0].Trim();
					if (!globals.Contains(fieldName))
					{
						globals.Add(fieldName);
					}
					if (!node.ContainsOutputField("globals", fieldName))
					{
						node.OutputFields.Add(new DataGraphNode.DataField(key, fieldName));
					}
				}
				Regex check = new Regex("\\$\\(([^ ]+)\\)");
				foreach (Match m in check.Matches(parts[1]))
				{
					bool found = false;
					foreach (DataGraphNode.DataField current in node.InputFields)
					{
						if (current.key == key && current.fieldName == m.Groups[1].Value)
						{
							found = true;
							break;
						}
					}
					if (!found)
					{
						node.InputFields.Add(new DataGraphNode.DataField(key, m.Groups[1].Value));
					}
				}
			}
		}

		private DataGraphNode SimpleDataPlugin(string pluginName, IContainer node)
		{
			if (node.HasPlugin(pluginName))
			{
				string fieldName = (string)node.GetPluginValue(pluginName, "FieldName");
				DataGraphNode graphNode = new DataGraphNode(pluginName, PathName(node, keyNode), node.Path);
				graphNode.InputFields.Add(new DataGraphNode.DataField(key, fieldName.Trim()));
				graphNodes.Add(graphNode);
				return graphNode;
			}
			return null;
		}

		private void SimpleTransformationPlugin(string pluginName, IContainer node, DataGraphNode.DataField.DataType dataType)
		{
			SimpleDataPlugin(pluginName, node)?.OutputFields.Add(new DataGraphNode.DataField(node.Path, dataType.ToString(), dataType));
		}

		private void DataPluginSearch(XmlElement childNode, IContainer child)
		{
			DataGraphNode graphNode = SimpleDataPlugin("Data3DObject", child);
			if (child.HasPlugin("DataAction"))
			{
				string fieldName = (string)child.GetPluginValue("DataAction", "FieldName");
				graphNode = new DataGraphNode("DataAction", PathName(child, keyNode), child.Path);
				graphNode.InputFields.Add(new DataGraphNode.DataField(key, fieldName.Trim()));
				graphNodes.Add(graphNode);
				string action = (string)child.GetPluginValue("DataAction", "Action");
				ParseDataOutputFields(graphNode, key, action);
			}
			if (child.HasPlugin("DataActionTable"))
			{
				string fieldName2 = (string)child.GetPluginValue("DataActionTable", "FieldName");
				graphNode = new DataGraphNode("DataActionTable", PathName(child, keyNode), child.Path);
				graphNode.InputFields.Add(new DataGraphNode.DataField(key, fieldName2.Trim()));
				graphNodes.Add(graphNode);
				string action2 = (string)child.GetPluginValue("DataActionTable", "DefaultAction");
				ParseDataOutputFields(graphNode, key, action2);
				for (int i = 1; i <= 20; i++)
				{
					action2 = (string)child.GetPluginValue("DataActionTable", "Action" + i);
					ParseDataOutputFields(graphNode, key, action2);
				}
			}
			graphNode = SimpleDataPlugin("DataAlpha", child);
			if (child.HasPlugin("DataAnim"))
			{
				string result = (string)child.GetPluginValue("DataAnim", "FieldName");
				graphNode = new DataGraphNode("DataAnim", PathName(child, keyNode), child.Path);
				ParseDataOutputFields(graphNode, key, result);
				graphNodes.Add(graphNode);
			}
			graphNode = SimpleDataPlugin("DataArrow", child);
			SimpleTransformationPlugin("DataCenter", child, DataGraphNode.DataField.DataType.Center);
			if (child.HasPlugin("DataCondition"))
			{
				string fieldName3 = (string)child.GetPluginValue("DataCondition", "FieldName");
				string action3 = (string)child.GetPluginValue("DataCondition", "Action");
				graphNode = new DataGraphNode("DataCondition", PathName(child, keyNode), child.Path);
				graphNode.InputFields.Add(new DataGraphNode.DataField(key, fieldName3.Trim()));
				ParseDataOutputFields(graphNode, key, action3);
				if ((bool)child.GetPluginValue("DataCondition", "ElseEnable"))
				{
					string elseAction = (string)child.GetPluginValue("DataCondition", "ElseAction");
					ParseDataOutputFields(graphNode, key, elseAction);
				}
				graphNodes.Add(graphNode);
			}
			graphNode = SimpleDataPlugin("DataGraph", child);
			graphNode = SimpleDataPlugin("DataGraphPoint", child);
			graphNode = SimpleDataPlugin("DataImage", child);
			graphNode = SimpleDataPlugin("DataInRange", child);
			if (graphNode != null)
			{
				string result2 = (string)child.GetPluginValue("DataInRange", "result");
				if (!string.IsNullOrEmpty(result2))
				{
					graphNode.OutputFields.Add(new DataGraphNode.DataField(key, result2.Trim()));
				}
			}
			graphNode = SimpleDataPlugin("DataKey", child);
			graphNode = SimpleDataPlugin("DataKeyFrame", child);
			graphNode = SimpleDataPlugin("DataKeyFrame2", child);
			if (child.HasPlugin("DataMathObject"))
			{
				string fieldName4 = (string)child.GetPluginValue("DataMathObject", "FieldName");
				string result3 = (string)child.GetPluginValue("DataMathObject", "result");
				graphNode = new DataGraphNode("DataMathObject", PathName(child, keyNode), child.Path);
				graphNode.InputFields.Add(new DataGraphNode.DataField(key, fieldName4.Trim()));
				if (!string.IsNullOrEmpty(result3))
				{
					graphNode.OutputFields.Add(new DataGraphNode.DataField(key, result3.Trim()));
				}
				graphNodes.Add(graphNode);
			}
			if (child.HasPlugin("DataObjectTracker"))
			{
				string result4 = (string)child.GetPluginValue("DataObjectTracker", "DestField");
				graphNode = new DataGraphNode("DataObjectTracker", PathName(child, keyNode), child.Path);
				switch ((int)child.GetPluginValue("DataObjectTracker", "type"))
				{
				case 0:
					graphNode.InputFields.Add(new DataGraphNode.DataField(child.Path, DataGraphNode.DataField.DataType.Position.ToString(), DataGraphNode.DataField.DataType.Position));
					break;
				case 1:
					graphNode.InputFields.Add(new DataGraphNode.DataField(child.Path, DataGraphNode.DataField.DataType.Rotation.ToString(), DataGraphNode.DataField.DataType.Rotation));
					break;
				case 2:
					graphNode.InputFields.Add(new DataGraphNode.DataField(child.Path, DataGraphNode.DataField.DataType.Scaling.ToString(), DataGraphNode.DataField.DataType.Scaling));
					break;
				}
				graphNodes.Add(graphNode);
				string objectKey = key;
				if ((bool)child.GetPluginValue("DataObjectTracker", "useObjContainer"))
				{
					IContainer objContainer = (IContainer)child.GetPluginValue("DataObjectTracker", "objContainer");
					objectKey = export.GetRefKey(objContainer);
				}
				if (!string.IsNullOrEmpty(result4))
				{
					graphNode.OutputFields.Add(new DataGraphNode.DataField(objectKey, result4.Trim()));
				}
			}
			graphNode = SimpleDataPlugin("DataParameter", child);
			if (graphNode != null)
			{
				string functionName = (string)child.GetPluginValue("DataParameter", "functionName");
				graphNode.OutputFields.Add(new DataGraphNode.DataField(child.Path, functionName, DataGraphNode.DataField.DataType.FunctionParameter));
				graphNode = new DataGraphNode(functionName, PathName(child, keyNode), child.Path);
				graphNode.InputFields.Add(new DataGraphNode.DataField(child.Path, functionName, DataGraphNode.DataField.DataType.FunctionParameter));
				graphNodes.Add(graphNode);
			}
			SimpleTransformationPlugin("DataPosition", child, DataGraphNode.DataField.DataType.Position);
			SimpleTransformationPlugin("DataRotation", child, DataGraphNode.DataField.DataType.Rotation);
			SimpleTransformationPlugin("DataScale", child, DataGraphNode.DataField.DataType.Scaling);
			graphNode = SimpleDataPlugin("DataSelector", child);
			graphNode = SimpleDataPlugin("DataSwitch", child);
			graphNode = SimpleDataPlugin("DataTemo", child);
			graphNode = SimpleDataPlugin("DataText", child);
		}

		private void DataObjectSearch(XmlElement parentNode, IContainer node)
		{
			if (!node.HasPlugin("DataObject"))
			{
				return;
			}
			string key = export.GetRefKey(node);
			if (key == null && node.HasPlugin("I2PlaylistScrollElementDesign") && node.HasPlugin("ControlDPObject"))
			{
				string index = (string)node.GetPluginValue("ControlDPObject", "description");
				IContainer playlistScroller = (IContainer)node.GetPluginValue("I2PlaylistScrollElementDesign", "TargetScrollerContainer");
				if (index == null || playlistScroller == null || export.GetRefKey(playlistScroller) == null)
				{
					return;
				}
				key = export.GetRefKey(playlistScroller) + "/" + index;
			}
			string desc = export.GetRefDesc(node);
			if (desc == null)
			{
				desc = node.Name;
			}
			DataGraphNode graphNode = new DataGraphNode("DataObject", PathName(node), node.Path);
			graphNode.Label = desc;
			string fieldtext = (string)node.GetPluginValue("DataObject", "Fields");
			string[] fields = fieldtext.Split('\n');
			string[] array = fields;
			foreach (string field in array)
			{
				if (field.Length >= 10)
				{
					string fieldName = field.Substring(9, field.Length - 10);
					if (fieldName[0] != '#')
					{
						graphNode.OutputFields.Add(new DataGraphNode.DataField(key, fieldName));
					}
				}
			}
			graphNodes.Add(graphNode);
			this.key = key;
			keyNode = node;
			export.WalkTree(DataPluginSearch, null, node, lookNext: false);
		}

		private string PathName(IContainer node)
		{
			if (node.Parent != null)
			{
				return PathName(node.Parent) + "/" + node.Name;
			}
			return node.Name;
		}

		private string PathName(IContainer node, IContainer top)
		{
			if (node.Parent != null && node.Parent.Path != top.Path)
			{
				return PathName(node.Parent, top) + "/" + node.Name;
			}
			return node.Name;
		}
	}
}
