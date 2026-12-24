using System;
using System.Diagnostics;
using System.IO.Ports;
using System.Threading;

namespace i2JrLEDManager;

public class LightningBug
{
	public enum PortNum : byte
	{
		Min = 0,
		Max = 6
	}

	public enum DisplayMode
	{
		Off,
		On,
		Blink
	}

	public enum Color
	{
		Primary,
		Secondary,
		Both
	}

	public const byte FirstBicolor = 1;

	public const byte LastBicolor = 3;

	public const byte NumPorts = 7;

	private int _baudRate = 115200;

	private readonly string _portName;

	private SerialPort _serialPort;

	private uint Pass = 0u;

	private DisplayMode[] Modes = new DisplayMode[7];

	private Color[] Colors = new Color[7];

	private EventLog log;

	public LightningBug(string PortName, EventLog logger)
	{
		uint num = 0u;
		log = logger;
		for (int i = 0; i < 7; i++)
		{
			Modes[i] = DisplayMode.Off;
			Colors[i] = Color.Primary;
		}
		_portName = PortName;
		while (true)
		{
			bool flag = true;
			try
			{
				_serialPort = new SerialPort(_portName, _baudRate, Parity.None, 8, StopBits.One);
				_serialPort.Handshake = Handshake.None;
				_serialPort.ReadTimeout = 1;
				_serialPort.Open();
				break;
			}
			catch (Exception ex)
			{
				if (++num > 10)
				{
					throw ex;
				}
				log.WriteEntry($"Failed to open port {_portName}, reason {ex.Message}");
				Thread.Sleep(500);
			}
		}
	}

	public bool Set(PortNum port, DisplayMode mode, Color color)
	{
		if (((int)port < 1 || (int)port > 3) && color != Color.Primary)
		{
			return false;
		}
		Modes[(uint)port] = mode;
		Colors[(uint)port] = color;
		return true;
	}

	public void Idle()
	{
		byte[] array = new byte[2] { 0, 168 };
		bool flag = (++Pass & 1) != 0;
		for (byte b = 0; b < 7; b++)
		{
			DisplayMode displayMode = Modes[b];
			Color color = Colors[b];
			if (color != Color.Secondary && (displayMode == DisplayMode.On || (displayMode == DisplayMode.Blink && flag)))
			{
				array[0] |= (byte)(1 << (int)b);
			}
			if (b >= 1 && b <= 3 && color != Color.Primary && (displayMode == DisplayMode.On || (displayMode == DisplayMode.Blink && flag)))
			{
				array[1] |= (byte)(1 << b - 1);
			}
		}
		_serialPort.Write(array, 0, 2);
		for (int i = 0; i < 3; i++)
		{
			try
			{
				_serialPort.ReadByte();
			}
			catch
			{
				break;
			}
		}
	}

	public void Shutdown()
	{
		byte[] buffer = new byte[1] { 128 };
		_serialPort.Write(buffer, 0, 1);
		_serialPort.Close();
		log.WriteEntry("Lightning Bug shutdown sent");
	}
}
