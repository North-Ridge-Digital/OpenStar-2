using System;
using System.Collections.Generic;
using System.Xml.Serialization;

namespace TWC.Util.Configuration.Timers;

public class DayOfWeek
{
	private System.DayOfWeek dow;

	[XmlIgnore]
	public System.DayOfWeek Day
	{
		get
		{
			return dow;
		}
		set
		{
			dow = value;
		}
	}

	public object DayAsObject
	{
		get
		{
			return dow;
		}
		set
		{
			dow = (System.DayOfWeek)value;
		}
	}

	public DayOfWeek()
	{
	}

	public DayOfWeek(System.DayOfWeek dow)
	{
		this.dow = dow;
	}

	[CfgInstanceProvider("Everyday", "Add every day of the week.")]
	public static List<DayOfWeek> AddEveryday()
	{
		List<DayOfWeek> list = new List<DayOfWeek>();
		list.Add(new DayOfWeek(System.DayOfWeek.Sunday));
		list.Add(new DayOfWeek(System.DayOfWeek.Monday));
		list.Add(new DayOfWeek(System.DayOfWeek.Tuesday));
		list.Add(new DayOfWeek(System.DayOfWeek.Wednesday));
		list.Add(new DayOfWeek(System.DayOfWeek.Thursday));
		list.Add(new DayOfWeek(System.DayOfWeek.Friday));
		list.Add(new DayOfWeek(System.DayOfWeek.Saturday));
		return list;
	}
}
