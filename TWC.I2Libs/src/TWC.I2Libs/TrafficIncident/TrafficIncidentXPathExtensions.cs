using System.Xml.XPath;
using System.Xml.Xsl;
using System.Xml;
using System;

namespace TWC.I2.TrafficIncident
{
	public class TrafficIncidentXPathExtensions
	{
		public class XPathExtensionFunctions : IXsltContextFunction
		{

			public XPathExtensionFunctions(int minArgs, int maxArgs, XPathResultType returnType, XPathResultType[] argTypes, string functionName)
			{
				this.minArgs = minArgs;
				this.maxArgs = maxArgs;
				this.returnType = returnType;
				this.argTypes = argTypes;
				FunctionName = functionName;
			}
			private XPathResultType[] argTypes;

			private int minArgs;

			private int maxArgs;

			private XPathResultType returnType;

			private string FunctionName;

			public XPathResultType[] ArgTypes => argTypes;

			public int Maxargs => maxArgs;

			public int Minargs => maxArgs;

			public XPathResultType ReturnType => returnType;

			private double GetIncidentDistance(XPathNodeIterator node, double locLat, double locLon)
			{
				return TrafficIncidentProcessor.GetIncidentDistance(node, locLat, locLon);
			}

			public object Invoke(XsltContext xsltContext, object[] args, XPathNavigator docContext)
			{
				if (FunctionName == "GetIncidentDistance")
				{
					return GetIncidentDistance((XPathNodeIterator)args[0], Convert.ToDouble(args[1]), Convert.ToDouble(args[2]));
				}
				return null;
			}
		}

		public class XPathExtensionVariable : IXsltContextVariable
		{

			public XPathExtensionVariable(string prefix, string varName)
			{
				this.prefix = prefix;
				this.varName = varName;
			}

			public object Evaluate(XsltContext xsltContext)
			{
				XsltArgumentList vars = ((CustomContext)xsltContext).ArgList;
				return vars.GetParam(varName, prefix);
			}
			private string prefix;

			private string varName;

			public bool IsLocal => false;

			public bool IsParam => false;

			public XPathResultType VariableType => XPathResultType.Any;
		}

		public class CustomContext : XsltContext
		{

			public CustomContext()
			{
			}

			public CustomContext(NameTable nt, XsltArgumentList args)
				: base(nt)
			{
				argList = args;
			}

			public override IXsltContextFunction ResolveFunction(string prefix, string name, XPathResultType[] argTypes)
			{
				if (LookupNamespace(prefix) == "http://xpathExtensions")
				{
					string text;
					if ((text = name) != null && text == "GetIncidentDistance")
					{
						return new XPathExtensionFunctions(3, 3, XPathResultType.Number, argTypes, "GetIncidentDistance");
					}
				}
				return null;
			}

			public override IXsltContextVariable ResolveVariable(string prefix, string name)
			{
				if (LookupNamespace(prefix) == "http://xpathExtensions" || !prefix.Equals(string.Empty))
				{
					throw new XPathException($"Variable '{prefix}:{name}' is not defined.");
				}
				if (name.Equals("locLat") || name.Equals("locLon"))
				{
					return new XPathExtensionVariable(prefix, name);
				}
				return null;
			}

			public override bool PreserveWhitespace(XPathNavigator node)
			{
				return false;
			}

			public override int CompareDocument(string baseUri, string nextbaseUri)
			{
				return 0;
			}
			private const string ExtensionsNamespaceUri = "http://xpathExtensions";

			private XsltArgumentList argList;

			public override bool Whitespace => true;

			public XsltArgumentList ArgList => argList;
		}
	}
}
