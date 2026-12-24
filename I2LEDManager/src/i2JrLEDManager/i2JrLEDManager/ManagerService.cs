using System;
using System.ComponentModel;
using System.ServiceProcess;
using System.Threading;

namespace i2JrLEDManager;

public class ManagerService : ServiceBase
{
	private enum LedMap
	{
		OutputBack = 0,
		TwcData = 1,
		TsIn = 2,
		Debug = 3,
		Power = 4,
		OutputFront = 6
	}

	private const long Bitmap_Valid = 1L;

	private const long Bitmap_Cirrus_Enabled = 2L;

	private const long Bitmap_Encoder_SD_Enabled = 4L;

	private const long Bitmap_Encoder_HD_Enabled = 8L;

	private IContainer components = null;

	private Thread Worker;

	private volatile bool Running;

	private bool UseConsole = false;

	private uint PassesWithoutTwcData = 200u;

	private uint pass = 0u;

	private LightningBug lb;

	protected override void Dispose(bool disposing)
	{
		if (disposing && components != null)
		{
			components.Dispose();
		}
		base.Dispose(disposing);
	}

	private void InitializeComponent()
	{
		base.CanHandlePowerEvent = true;
		base.CanShutdown = true;
		base.ServiceName = "ManagerService";
	}

	public ManagerService(bool isService)
	{
		InitializeComponent();
		UseConsole = !isService;
		base.CanShutdown = true;
		base.CanStop = true;
		base.CanHandlePowerEvent = true;
		base.CanHandleSessionChangeEvent = true;
	}

	protected override void OnStart(string[] args)
	{
		DoLog("Starting thread");
		Running = true;
		Worker = new Thread(DoWork);
		Worker.Start();
		base.OnStart(args);
	}

	protected override void OnStop()
	{
		DoLog("Stopping thread");
		Running = false;
		Worker.Join();
		Worker = null;
		DoLog("Thread stopped");
		base.OnStop();
	}

	protected override void OnShutdown()
	{
		DoLog("Shutdown thread");
		Running = false;
		Worker.Join();
		Worker = null;
		DoLog("Thread stopped");
		base.OnShutdown();
	}

	protected override void OnCustomCommand(int command)
	{
		DoLog($"Custom {command}");
		base.OnCustomCommand(command);
	}

	protected override bool OnPowerEvent(PowerBroadcastStatus powerStatus)
	{
		DoLog($"Power Event {powerStatus}");
		return base.OnPowerEvent(powerStatus);
	}

	protected override void OnSessionChange(SessionChangeDescription changeDescription)
	{
		DoLog($"Session Change ID {changeDescription.SessionId} Reason {changeDescription.Reason}");
		if (changeDescription.SessionId == 1 && changeDescription.Reason == SessionChangeReason.SessionLogoff)
		{
			DoLog("Shutting down due to session 1 logoff");
			Running = false;
		}
		base.OnSessionChange(changeDescription);
	}

	private void DoLog(string str)
	{
		if (UseConsole)
		{
			Console.WriteLine(str);
		}
		else
		{
			EventLog.WriteEntry(str);
		}
	}

	private void DoWork()
	{
		DoLog("Opening Lightning Bug");
		try
		{
			lb = new LightningBug("COM3", EventLog);
		}
		catch (Exception ex)
		{
			DoLog($"Failure opening Lightning Bug: {ex.Message}");
			return;
		}
		DoLog("Creating performance counters");
		TWC_perf tWC_perf = new TWC_perf(EventLog);
		Thread.Sleep(1000);
		DoLog("Initializing performance counters");
		Thread.Sleep(500);
		tWC_perf.Init();
		Thread.Sleep(500);
		tWC_perf.CheckCounters();
		Thread.Sleep(500);
		DoLog("Entering run loop");
		while (Running)
		{
			tWC_perf.CheckCounters();
			long num = tWC_perf.ReadDiff(TWC_perf.CounterType.CirrusOut);
			long num2 = tWC_perf.ReadDiff(TWC_perf.CounterType.DataIn);
			long num3 = tWC_perf.ReadDiff(TWC_perf.CounterType.TsIn);
			long num4 = tWC_perf.ReadDiff(TWC_perf.CounterType.TsOut);
			long num5 = tWC_perf.ReadDiff(TWC_perf.CounterType.Viz);
			long num6 = tWC_perf.ReadAbs(TWC_perf.CounterType.BitmappedConfig);
			long num7 = tWC_perf.ReadDiff(TWC_perf.CounterType.SdVideo);
			long num8 = tWC_perf.ReadDiff(TWC_perf.CounterType.HdVideo);
			if (pass < 4)
			{
				DoLog($"config {num6}");
			}
			if (num2 == 0)
			{
				PassesWithoutTwcData++;
			}
			else
			{
				PassesWithoutTwcData = 0u;
			}
			bool flag = (num6 & 1) != 0;
			if ((num6 & 2) != 0 && num <= 10)
			{
				flag = false;
			}
			if ((num6 & 4) != 0 && (num4 < 500000 || num7 < 10))
			{
				flag = false;
			}
			if ((num6 & 8) != 0 && (num4 < 500000 || num8 < 10))
			{
				flag = false;
			}
			if (num5 <= 10)
			{
				flag = false;
			}
			pass++;
			if (!flag && pass > 100 && pass < 110)
			{
				DoLog($"Cirrus: {num}, TS_In: {num3}, output: {flag}, sd: {num7}, hd: {num8}, TS_Out: {num4}");
			}
			lb.Set(LightningBug.PortNum.Min, flag ? LightningBug.DisplayMode.On : LightningBug.DisplayMode.Off, LightningBug.Color.Primary);
			lb.Set(LightningBug.PortNum.Max, flag ? LightningBug.DisplayMode.On : LightningBug.DisplayMode.Off, LightningBug.Color.Primary);
			lb.Set((LightningBug.PortNum)1, ((num6 & 1) != 0 && PassesWithoutTwcData < 130) ? LightningBug.DisplayMode.On : LightningBug.DisplayMode.Off, LightningBug.Color.Primary);
			lb.Set((LightningBug.PortNum)2, (num3 > 100) ? LightningBug.DisplayMode.On : LightningBug.DisplayMode.Off, LightningBug.Color.Primary);
			lb.Set((LightningBug.PortNum)3, (num6 == 0) ? LightningBug.DisplayMode.On : LightningBug.DisplayMode.Off, LightningBug.Color.Primary);
			lb.Set((LightningBug.PortNum)4, LightningBug.DisplayMode.On, LightningBug.Color.Primary);
			lb.Idle();
			Thread.Sleep(500);
		}
		DoLog("Exiting loop");
		lb.Shutdown();
		DoLog("Done");
	}
}
