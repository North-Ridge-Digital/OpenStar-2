using System;
using System.Diagnostics;
using System.Text;
using System.Threading;
using TWC.Util.Logging;

namespace TWC.Util.Performance;

public static class PerformanceCounterLogging
{
	private static object _lock = new object();

	private static AutoResetEvent _stopPerformanceCounterMonitor;

	private static long _elapsedGen2;

	private static long _gen2Counter;

	private static string[] _loggedCounters = new string[159]
	{
		"Memory", "% Committed Bytes in Use", null, "Memory", "Available Bytes", null, "Memory", "Free System Page Table Entries", null, "Memory",
		"Pool Nonpaged Bytes", null, "Memory", "Pool Paged Bytes", null, "Memory", "Pages/sec", null, "Memory", "Cache Bytes",
		null, "Memory", "Committed Bytes", null, "Process", "Page File Bytes", "_Total", "Process", "Page File Bytes Peak", "_Total",
		"Process", "Virtual Bytes", "_Total", "Process", "Virtual Bytes Peak", "_Total", "Process", "Working Set", "_Total", "Process",
		"Working Set Peak", "_Total", "Process", "Private Bytes", "_Total", "Process", "Page File Bytes", "TWC.Executioner", "Process", "Page File Bytes Peak",
		"TWC.Executioner", "Process", "Virtual Bytes", "TWC.Executioner", "Process", "Virtual Bytes Peak", "TWC.Executioner", "Process", "Working Set", "TWC.Executioner",
		"Process", "Working Set Peak", "TWC.Executioner", "Process", "Private Bytes", "TWC.Executioner", "Process", "Page File Bytes", "viz", "Process",
		"Page File Bytes Peak", "viz", "Process", "Virtual Bytes", "viz", "Process", "Virtual Bytes Peak", "viz", "Process", "Working Set",
		"viz", "Process", "Working Set Peak", "viz", "Process", "Private Bytes", "viz", ".NET CLR Memory", "# Bytes in all Heaps", "_Global_",
		".NET CLR Memory", "# GC Handles", "_Global_", ".NET CLR Memory", "# of Pinned Objects", "_Global_", ".NET CLR Memory", "# of Pinned Objects", "_Global_", ".NET CLR Memory",
		"# Total committed Bytes", "_Global_", ".NET CLR Memory", "# Total reserved Bytes", "_Global_", ".NET CLR Memory", "Finalization Survivors", "_Global_", ".NET CLR Memory", "Large Object Heap size",
		"_Global_", ".NET CLR Memory", "# Bytes in all Heaps", "TWC.Executioner", ".NET CLR Memory", "# GC Handles", "TWC.Executioner", ".NET CLR Memory", "# of Pinned Objects", "TWC.Executioner",
		".NET CLR Memory", "# of Pinned Objects", "TWC.Executioner", ".NET CLR Memory", "# Total committed Bytes", "TWC.Executioner", ".NET CLR Memory", "# Total reserved Bytes", "TWC.Executioner", ".NET CLR Memory",
		"Finalization Survivors", "TWC.Executioner", ".NET CLR Memory", "Large Object Heap size", "TWC.Executioner", ".NET CLR Memory", "# Bytes in all Heaps", "viz", ".NET CLR Memory", "# GC Handles",
		"viz", ".NET CLR Memory", "# of Pinned Objects", "viz", ".NET CLR Memory", "# of Pinned Objects", "viz", ".NET CLR Memory", "# Total committed Bytes", "viz",
		".NET CLR Memory", "# Total reserved Bytes", "viz", ".NET CLR Memory", "Finalization Survivors", "viz", ".NET CLR Memory", "Large Object Heap size", "viz"
	};

	public static void SetCounters(params string[] counters)
	{
		if (counters == null)
		{
			counters = new string[0];
		}
		else if (counters.Length % 3 != 0)
		{
			throw new ArgumentException("The length of the counters array must be divisible by three.");
		}
		lock (_lock)
		{
			_loggedCounters = (string[])counters.Clone();
		}
	}

	public static string[] GetCounters()
	{
		lock (_lock)
		{
			return (string[])_loggedCounters.Clone();
		}
	}

	public static void LogPerformanceCounters(Log.EntryType entryType = Log.EntryType.Debug)
	{
		LogPerformanceCounters(null, entryType);
	}

	public static void LogPerformanceCounters(string msg, Log.EntryType entryType = Log.EntryType.Debug)
	{
		if (!Monitor.TryEnter(_lock))
		{
			return;
		}
		if (++_gen2Counter % 60 == 0)
		{
			Stopwatch stopwatch = Stopwatch.StartNew();
			GC.Collect();
			stopwatch.Stop();
			_elapsedGen2 += stopwatch.ElapsedMilliseconds;
		}
		try
		{
			StringBuilder stringBuilder = new StringBuilder();
			for (int i = 0; i < _loggedCounters.Length; i += 3)
			{
				AppendPerformanceCounter(stringBuilder, _loggedCounters[i], _loggedCounters[i + 1], _loggedCounters[i + 2]);
			}
			if (msg == null)
			{
				stringBuilder.Insert(0, "Performance counter ");
			}
			else
			{
				stringBuilder.Insert(0, " ").Insert(0, msg);
			}
			Log.Write(entryType, stringBuilder.ToString());
		}
		finally
		{
			Monitor.Exit(_lock);
		}
	}

	private static StringBuilder AppendPerformanceCounter(StringBuilder b, string categoryName, string counterName, string instanceName = null)
	{
		PerformanceCounter performanceCounter = null;
		try
		{
			float value;
			using (performanceCounter = (string.IsNullOrWhiteSpace(instanceName) ? new PerformanceCounter(categoryName, counterName, readOnly: true) : new PerformanceCounter(categoryName, counterName, instanceName, readOnly: true)))
			{
				performanceCounter.NextValue();
				value = performanceCounter.NextValue();
			}
			return AppendPerformanceCounter(b, value, categoryName, counterName, instanceName);
		}
		catch (Exception ex)
		{
			Log.Error("Error logging performance counter " + categoryName + "." + counterName + "." + instanceName + ":" + ex.Message);
			return b;
		}
	}

	private static StringBuilder AppendPerformanceCounter(StringBuilder b, float value, string categoryName, string counterName, string instanceName = null)
	{
		if (b.Length > 0)
		{
			b.Append(";");
		}
		string value2 = value.ToString("F6").TrimEnd('0').TrimEnd('.');
		string text = categoryName + "." + counterName;
		if (!string.IsNullOrWhiteSpace(instanceName))
		{
			text = text + "." + instanceName;
		}
		b.Append(text).Append("=").Append(value2);
		return b;
	}

	public static void StartMonitoringPerformanceCounters(params string[] counters)
	{
		SetCounters(counters);
		StartMonitoringPerformanceCounters();
	}

	public static void StartMonitoringPerformanceCounters()
	{
		lock (_lock)
		{
			if (_stopPerformanceCounterMonitor == null)
			{
				_stopPerformanceCounterMonitor = new AutoResetEvent(initialState: false);
				Thread thread = new Thread(MonitorPerformanceCounters);
				thread.Start();
			}
		}
	}

	public static void StopMonitoringPerformanceCounters()
	{
		Interlocked.Exchange(ref _stopPerformanceCounterMonitor, null)?.Set();
	}

	private static void MonitorPerformanceCounters()
	{
		bool flag = false;
		LogPerformanceCounters("Periodic performance counter");
		do
		{
			WaitHandle[] waitHandles = new WaitHandle[1] { _stopPerformanceCounterMonitor };
			int num = WaitHandle.WaitAny(waitHandles, 60000);
			flag = num == 0;
			LogPerformanceCounters("Periodic performance counter");
		}
		while (!flag);
	}
}
