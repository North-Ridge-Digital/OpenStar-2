#define TRACE
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;

namespace TWC.Util.Performance;

public class PerformanceCounterManager
{
	private static readonly PerformanceCounterManager instance = new PerformanceCounterManager();

	public static readonly Dictionary<string, string> DynamicCounters = new Dictionary<string, string>();

	private readonly Dictionary<string, PerformanceCounter> counterMap = new Dictionary<string, PerformanceCounter>();

	public static PerformanceCounterManager Instance => instance;

	public PerformanceCounter GetCounter(string counterName, string counterCategory)
	{
		return GetCounter(counterName, counterCategory, isReadOnly: false);
	}

	public PerformanceCounter GetCounter(string counterName, string counterCategory, bool isReadOnly)
	{
		return GetCounter(counterName, counterCategory, "", isReadOnly);
	}

	public PerformanceCounter GetCounter(string counterName, string counterCategory, string instanceName, bool isReadOnly)
	{
		string key = counterName + "/" + counterCategory;
		if (!counterMap.ContainsKey(key))
		{
			PerformanceCounter value = ((instanceName.Length == 0) ? new PerformanceCounter(counterCategory, counterName, isReadOnly) : new PerformanceCounter(counterCategory, counterName, instanceName, isReadOnly));
			counterMap[key] = value;
		}
		return counterMap[key];
	}

	public static bool AddCounter(string counterName, string counterDesc, string counterCategory, string categoryDesc)
	{
		bool result = false;
		try
		{
			Dictionary<string, PerformanceCounter> dictionary = new Dictionary<string, PerformanceCounter>();
			CounterCreationDataCollection counterCreationDataCollection = new CounterCreationDataCollection();
			bool flag = false;
			if (PerformanceCounterCategory.Exists(counterCategory))
			{
				if (!PerformanceCounterCategory.CounterExists(counterName, counterCategory))
				{
					PerformanceCounterCategory performanceCounterCategory = PerformanceCounterCategory.GetCategories().First((PerformanceCounterCategory c) => c.CategoryName == counterCategory);
					PerformanceCounter[] counters = performanceCounterCategory.GetCounters();
					foreach (PerformanceCounter performanceCounter in counters)
					{
						dictionary.Add(performanceCounter.CounterName, performanceCounter);
						counterCreationDataCollection.Add(new CounterCreationData
						{
							CounterName = performanceCounter.CounterName,
							CounterHelp = performanceCounter.CounterHelp,
							CounterType = performanceCounter.CounterType
						});
					}
					flag = true;
				}
			}
			else
			{
				flag = true;
			}
			if (flag)
			{
				counterCreationDataCollection.Add(new CounterCreationData
				{
					CounterName = counterName,
					CounterHelp = counterDesc,
					CounterType = PerformanceCounterType.NumberOfItems32
				});
				if (PerformanceCounterCategory.Exists(counterCategory))
				{
					PerformanceCounterCategory.Delete(counterCategory);
				}
				PerformanceCounterCategory.Create(counterCategory, categoryDesc, PerformanceCounterCategoryType.SingleInstance, counterCreationDataCollection);
				foreach (KeyValuePair<string, PerformanceCounter> item in dictionary)
				{
					PerformanceCounter performanceCounter2 = new PerformanceCounter(counterCategory, item.Key, readOnly: false);
					performanceCounter2.RawValue = item.Value.RawValue;
				}
			}
			if (!DynamicCounters.ContainsKey(counterDesc))
			{
				DynamicCounters.Add(counterDesc, counterName);
			}
			result = true;
		}
		catch (Exception ex)
		{
			Trace.WriteLine(ex.Message);
		}
		return result;
	}
}
