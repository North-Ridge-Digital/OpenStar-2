using System;
using System.Diagnostics;

namespace i2JrLEDManager;

internal class TWC_perf
{
	public enum CounterType
	{
		CirrusOut,
		DataIn,
		TsIn,
		TsOut,
		Viz,
		BitmappedConfig,
		SdVideo,
		HdVideo,
		NumCounters
	}

	private static readonly string[] CategoryName = new string[8] { "TWC I2 Pipeline Cirrus Device Output", "TWC I2 Pipeline DataStream", "TWC I2 Pipeline Transport Stream Input", "TWC I2 Pipeline Transport Stream Output", "TWC I2 Pipeline Viz", "TWC I2 Pipeline Application", "TWC I2 Pipeline Video Encoder", "TWC I2 Pipeline Video Encoder" };

	private static readonly string[] CounterName = new string[8] { "Cirrus Tx OK/sec", "TwcData UDP Tx packets/sec", "TsIn Rx buffers/sec", "TsOut Tx bits/sec", "Viz frames/sec", "Bit mapped configuration information", "Encoded Video frames/sec", "Encoded HD Video frames/sec" };

	private long[] Last = new long[8];

	private long[] Diff = new long[8];

	private PerformanceCounter[] Counters = new PerformanceCounter[8];

	private EventLog log;

	private uint init_pass = 0u;

	private bool initialized = false;

	public TWC_perf(EventLog logger)
	{
		log = logger;
		for (int i = 0; i < 8; i++)
		{
			Counters[i] = null;
			Last[i] = 0L;
			Diff[i] = 0L;
		}
	}

	public void Init()
	{
		bool flag = true;
		for (int i = 0; i < 8; i++)
		{
			if (Counters[i] != null)
			{
				continue;
			}
			Console.WriteLine("Creating {0}/{1}", CategoryName[i], CounterName[i]);
			if (++init_pass < 10)
			{
				log.WriteEntry($"Creating perf {CategoryName[i]}/{CounterName[i]}");
			}
			try
			{
				Counters[i] = new PerformanceCounter(CategoryName[i], CounterName[i], readOnly: true);
			}
			catch (Exception ex)
			{
				if (init_pass < 10)
				{
					log.WriteEntry($"FAILED perf {CategoryName[i]}/{CounterName[i]}, reason {ex.Message}");
				}
				Counters[i] = null;
				if (init_pass < 30 || (init_pass & 0xFF) == 0)
				{
					PerformanceCounter.CloseSharedResources();
				}
				flag = false;
			}
		}
		if (flag)
		{
			log.WriteEntry("Performance Counter Init complete");
		}
		initialized = flag;
	}

	public void CheckCounters()
	{
		if (!initialized)
		{
			Init();
		}
		for (int i = 0; i < 8; i++)
		{
			if (Counters[i] != null)
			{
				long num = 0L;
				try
				{
					num = Counters[i].RawValue;
				}
				catch (Exception)
				{
					num = 0L;
					Last[i] = 0L;
					Diff[i] = 0L;
				}
				if (Last[i] == 0)
				{
					Diff[i] = 0L;
				}
				else
				{
					Diff[i] = num - Last[i];
				}
				Last[i] = num;
			}
		}
	}

	public long ReadDiff(CounterType ctr)
	{
		if (Counters[(int)ctr] == null)
		{
			return 0L;
		}
		return Diff[(int)ctr];
	}

	public long ReadAbs(CounterType ctr)
	{
		if (Counters[(int)ctr] == null)
		{
			return 0L;
		}
		return Last[(int)ctr];
	}
}
