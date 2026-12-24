using System;
using System.Xml;
using TWC.SE.SNMP;

namespace TWC.SE.Util;

public class AltFeed
{
	private static IrdInterface IrdObject;

	public static bool RequestChannelChange(string irdIpAddress, string dateTime, int channel, bool permission)
	{
		IrdObject = new IrdInterface(irdIpAddress);
		if (!IrdObject.WasSuccessful())
		{
			return false;
		}
		IrdObject.Permission = permission;
		DateTime maxValue = DateTime.MaxValue;
		try
		{
			maxValue = DateTime.Parse(dateTime);
			DateTime dateTime2 = DateTime.SpecifyKind(maxValue, DateTimeKind.Utc);
			if (maxValue.CompareTo(DateTime.MinValue) == 0)
			{
				IrdObject.Channel = channel;
				return IrdObject.WasSuccessful();
			}
			DateTime dateTime3 = dateTime2.ToLocalTime();
			IrdObject.ErrorInfo = "Functionality not implemented to change channel at " + dateTime3.ToString();
		}
		catch
		{
			IrdObject.ErrorInfo = "Invalid date format: " + dateTime;
		}
		return false;
	}

	public static bool RequestChannelChange(string irdIpAddress, string ifName, int ifPort, string dateTime, int channel, bool permission)
	{
		IrdObject = new IrdInterface(irdIpAddress, ifName, ifPort, noModel: false);
		if (!IrdObject.WasSuccessful())
		{
			return false;
		}
		IrdObject.Permission = permission;
		DateTime minValue = DateTime.MinValue;
		try
		{
			minValue = DateTime.Parse(dateTime);
			DateTime dateTime2 = DateTime.SpecifyKind(minValue, DateTimeKind.Utc);
			if (minValue.CompareTo(DateTime.MinValue) == 0)
			{
				IrdObject.Channel = channel;
				return IrdObject.WasSuccessful();
			}
			DateTime dateTime3 = dateTime2.ToLocalTime();
			IrdObject.ErrorInfo = "Functionality not implemented to change channel at " + dateTime3.ToString();
		}
		catch
		{
			IrdObject.ErrorInfo = "Invalid date format: " + dateTime;
		}
		return false;
	}

	public static string GetIrdError()
	{
		if (IrdObject != null)
		{
			return IrdObject.ErrorInfo;
		}
		return string.Empty;
	}

	public static string GetMacAddress()
	{
		return IrdObject.MacAddress;
	}

	public static string GetUnitAddress()
	{
		return IrdObject.UnitAddress;
	}

	public static string GetSerialNumber()
	{
		return IrdObject.SerialNumber;
	}

	public static bool ChangeChannel(string irdIpAddress, int channel, bool permission)
	{
		IrdObject = new IrdInterface(irdIpAddress);
		if (!IrdObject.WasSuccessful())
		{
			return false;
		}
		IrdObject.Permission = permission;
		IrdObject.Channel = channel;
		return IrdObject.WasSuccessful();
	}

	public static bool ChangeChannel(string irdIpAddress, string ifName, int ifPort, int channel, bool permission)
	{
		IrdObject = new IrdInterface(irdIpAddress, ifName, ifPort, noModel: false);
		if (!IrdObject.WasSuccessful())
		{
			return false;
		}
		IrdObject.Permission = permission;
		IrdObject.Channel = channel;
		return IrdObject.WasSuccessful();
	}

	public static int GetCurrentChannel(string irdIpAddress)
	{
		IrdObject = new IrdInterface(irdIpAddress);
		return IrdObject.Channel;
	}

	public static int GetCurrentChannel(string irdIpAddress, string ifName, int ifPort)
	{
		IrdObject = new IrdInterface(irdIpAddress, ifName, ifPort, noModel: false);
		return IrdObject.Channel;
	}

	public static int? ResetChannel(string configFile)
	{
		string empty = string.Empty;
		int? result = null;
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.Load(configFile);
		XmlNode xmlNode = xmlDocument.SelectSingleNode("ANFConfig/IpAddress");
		if (xmlNode == null)
		{
			throw new Exception("No IRD IpAddress defined in ANFConfig.");
		}
		empty = xmlNode.InnerText;
		int currentChannel = GetCurrentChannel(empty);
		if (currentChannel > 0)
		{
			int num = 0;
			XmlNode xmlNode2 = xmlDocument.SelectSingleNode("ANFConfig/PrimaryChannel");
			if (xmlNode2 != null)
			{
				num = Convert.ToInt32(xmlNode2.InnerText);
				if (currentChannel == num)
				{
					return 1;
				}
			}
			if (num < 1)
			{
				throw new Exception("Invalid Primary Channel in ANFConfig.");
			}
			bool flag = false;
			XmlNode xmlNode3 = xmlDocument.SelectSingleNode("ANFConfig/IRDWriteAccess");
			if (xmlNode3 == null)
			{
				throw new Exception("No IRDWriteAccess defined in ANFConfig.");
			}
			flag = Convert.ToBoolean(xmlNode3.InnerText);
			result = ((!ResetChannel(empty, flag, num)) ? new int?(0) : new int?(1));
		}
		else if (GetIrdError() != string.Empty)
		{
			result = 0;
		}
		return result;
	}

	public static bool ResetChannel(string IrdIpAddress, bool permission, int primaryChannel)
	{
		IrdObject = new IrdInterface(IrdIpAddress);
		if (!IrdObject.WasSuccessful())
		{
			return false;
		}
		IrdObject.Permission = permission;
		IrdObject.Channel = primaryChannel;
		return IrdObject.WasSuccessful();
	}

	public static bool ResetChannel(string irdIpAddress, string ifName, int ifPort, bool permission, int primaryChannel)
	{
		IrdObject = new IrdInterface(irdIpAddress, ifName, ifPort, noModel: false);
		if (!IrdObject.WasSuccessful())
		{
			return false;
		}
		IrdObject.Permission = permission;
		IrdObject.Channel = primaryChannel;
		return IrdObject.WasSuccessful();
	}
}
