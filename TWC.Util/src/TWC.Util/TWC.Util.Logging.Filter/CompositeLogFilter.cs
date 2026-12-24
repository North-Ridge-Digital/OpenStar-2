using System.Collections.Generic;
using System.Linq;
using System.Xml;

namespace TWC.Util.Logging.Filter;

public class CompositeLogFilter : ILogFilter
{
	public enum OperationType
	{
		And,
		Or
	}

	private delegate bool opDelegate(bool b1, bool b2);

	public List<ILogFilter> Filters;

	private OperationType operation;

	private opDelegate op;

	private bool startState;

	public bool Not { get; set; }

	public OperationType Operation
	{
		get
		{
			return operation;
		}
		set
		{
			operation = value;
			switch (operation)
			{
			case OperationType.And:
				op = (bool b1, bool b2) => b1 && b2;
				startState = true;
				break;
			case OperationType.Or:
				op = (bool b1, bool b2) => b1 || b2;
				startState = false;
				break;
			}
		}
	}

	public CompositeLogFilter()
	{
		Filters = new List<ILogFilter>();
		Operation = OperationType.Or;
	}

	public bool Pass(XmlDocument doc)
	{
		return Not ^ Filters.Aggregate(startState, (bool p, ILogFilter f) => p = op(p, f.Pass(doc)));
	}
}
