using System;
using System.Collections.Generic;
using System.Xml;

namespace TWC.Util;

public static class XmlUtil
{
	public static string GetAttr(XmlNode node, string name)
	{
		XmlAttribute xmlAttribute = node.Attributes[name];
		if (xmlAttribute == null)
		{
			throw new Exception($"{node.Name} node missing required attribute {name}");
		}
		return xmlAttribute.Value;
	}

	public static string GetAttr(XmlNode node, string name, string dflt)
	{
		XmlAttribute xmlAttribute = node.Attributes[name];
		if (xmlAttribute != null)
		{
			return xmlAttribute.Value;
		}
		return dflt;
	}

	public static string GetNodeValue(XmlNode node)
	{
		if (node == null)
		{
			return null;
		}
		if (node is XmlElement)
		{
			return node.InnerXml;
		}
		return node.Value;
	}

	public static string GetChildNodeValue(XmlNode parent, string name, string deflt = null)
	{
		if (parent == null || name == null)
		{
			return deflt;
		}
		XmlNode xmlNode = parent.SelectSingleNode(name);
		if (xmlNode == null)
		{
			return deflt;
		}
		return GetNodeValue(xmlNode) ?? deflt;
	}

	public static int GetChildNodeValue(XmlNode parent, string name, int deflt)
	{
		string childNodeValue = GetChildNodeValue(parent, name);
		if (childNodeValue != null && int.TryParse(childNodeValue, out var result))
		{
			return result;
		}
		return deflt;
	}

	public static bool GetChildNodeValue(XmlNode parent, string name, bool deflt)
	{
		string childNodeValue = GetChildNodeValue(parent, name);
		if (childNodeValue == null)
		{
			return deflt;
		}
		childNodeValue = childNodeValue.ToLower();
		if (childNodeValue == "true")
		{
			return true;
		}
		if (childNodeValue == "false")
		{
			return false;
		}
		return deflt;
	}

	public static XmlElement CreateElement(XmlDocument doc, XmlNode parentNode, string name, object value = null)
	{
		if (doc == null)
		{
			if (parentNode == null)
			{
				throw new ArgumentException("The parent node must be a document, or attached to a document.");
			}
			doc = parentNode.OwnerDocument ?? (parentNode as XmlDocument);
			if (doc == null)
			{
				throw new ArgumentException("The parent node must be a document, or attached to a document.");
			}
		}
		if (parentNode == null)
		{
			parentNode = doc.FirstChild;
		}
		XmlElement xmlElement = doc.CreateElement(name);
		if (value != null)
		{
			xmlElement.InnerText = value.ToString();
		}
		return (XmlElement)parentNode.AppendChild(xmlElement);
	}

	public static XmlElement CreateElement(XmlNode parentNode, string name, object value = null)
	{
		return CreateElement(null, parentNode, name, value);
	}

	public static XmlAttribute CreateAttribute(XmlDocument doc, XmlNode node, string name, object value)
	{
		if (value == null)
		{
			return null;
		}
		if (doc == null)
		{
			if (node == null)
			{
				throw new ArgumentException("The node must be a document, or attached to a document.");
			}
			doc = node.OwnerDocument ?? (node as XmlDocument);
			if (doc == null)
			{
				throw new ArgumentException("The parent node must be a document, or attached to a document.");
			}
		}
		if (node == null)
		{
			node = doc.FirstChild;
		}
		XmlAttribute xmlAttribute = doc.CreateAttribute(name);
		xmlAttribute.Value = value.ToString();
		return node.Attributes.Append(xmlAttribute);
	}

	public static XmlAttribute CreateAttribute(XmlNode node, string name, object value)
	{
		return CreateAttribute(null, node, name, value);
	}

	public static XmlElement SelectSingleElement(XmlNode node, string path)
	{
		XmlNodeList xmlNodeList = node.SelectNodes(path);
		foreach (object item in xmlNodeList)
		{
			if (item is XmlElement result)
			{
				return result;
			}
		}
		return null;
	}

	public static IEnumerable<XmlElement> SelectElements(XmlNode node, string path)
	{
		XmlNodeList nodes = node.SelectNodes(path);
		foreach (object thing in nodes)
		{
			if (thing is XmlElement element)
			{
				yield return element;
			}
		}
	}
}
