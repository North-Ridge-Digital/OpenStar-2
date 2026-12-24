using System;
using System.Xml;

namespace TWC.Util.Logging.Filter;

public class StringMatchLogFilter : ILogFilter
{
	public enum ComparisonMethod
	{
		StartsWith,
		Contains,
		EndsWith
	}

	private delegate bool passMethodHandler(XmlDocument xdoc);

	public StringComparison ComparisonType = StringComparison.InvariantCulture;

	private bool not;

	private ComparisonMethod method;

	private passMethodHandler passMethod;

	public bool Not
	{
		get
		{
			return not;
		}
		set
		{
			not = value;
			SetOperation();
		}
	}

	public string MatchString { get; set; }

	public ComparisonMethod Method
	{
		get
		{
			return method;
		}
		set
		{
			method = value;
			SetOperation();
		}
	}

	public StringMatchLogFilter()
	{
		Method = ComparisonMethod.StartsWith;
	}

	public bool Pass(XmlDocument doc)
	{
		return passMethod(doc);
	}

	protected void SetOperation()
	{
		switch (Method)
		{
		case ComparisonMethod.StartsWith:
			if (Not)
			{
				passMethod = (XmlDocument doc) => !doc.OuterXml.StartsWith(MatchString, ComparisonType);
			}
			else
			{
				passMethod = (XmlDocument doc) => doc.OuterXml.StartsWith(MatchString, ComparisonType);
			}
			return;
		case ComparisonMethod.EndsWith:
			if (Not)
			{
				passMethod = (XmlDocument doc) => !doc.OuterXml.EndsWith(MatchString, ComparisonType);
			}
			else
			{
				passMethod = (XmlDocument doc) => doc.OuterXml.EndsWith(MatchString, ComparisonType);
			}
			return;
		}
		if (Not)
		{
			passMethod = (XmlDocument doc) => doc.OuterXml.IndexOf(MatchString, ComparisonType) < 0;
		}
		else
		{
			passMethod = (XmlDocument doc) => doc.OuterXml.IndexOf(MatchString, ComparisonType) >= 0;
		}
	}
}
