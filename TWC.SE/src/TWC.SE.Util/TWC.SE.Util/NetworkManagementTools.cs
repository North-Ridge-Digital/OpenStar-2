using System;
using System.Collections.Generic;
using System.Management;
using TWC.Util.Logging;

namespace TWC.SE.Util;

public class NetworkManagementTools
{
	private static Dictionary<uint, string> returnCodes = new Dictionary<uint, string>
	{
		{ 0u, "Successful completion, no reboot required" },
		{ 1u, "Successful completion, reboot required" },
		{ 64u, "Method not supported on this platform" },
		{ 65u, "Unknown failure" },
		{ 66u, "Invalid subnet mask" },
		{ 67u, "An error occurred while processing an instance that was returned" },
		{ 68u, "Invalid input parameter" },
		{ 69u, "More than five gateways specified" },
		{ 70u, "Invalid IP address" },
		{ 71u, "Invalid gateway IP address" },
		{ 72u, "An error occurred while accessing the registry for the requested information" },
		{ 73u, "Invalid domain name" },
		{ 74u, "Invalid host name" },
		{ 75u, "No primary or secondary WINS server defined" },
		{ 76u, "Invalid file" },
		{ 77u, "Invalid system path" },
		{ 78u, "File copy failed" },
		{ 79u, "Invalid security parameter" },
		{ 80u, "Unable to configure TCP/IP service" },
		{ 81u, "Unable to configure DHCP service" },
		{ 82u, "Unable to renew DHCP lease" },
		{ 83u, "Unable to release DHCP lease" },
		{ 84u, "IP not enabled on adapter" },
		{ 85u, "IPX not enabled on adapter" },
		{ 86u, "Frame or network number bounds error" },
		{ 87u, "Invalid frame type" },
		{ 88u, "Invalid network number" },
		{ 89u, "Duplicate network number" },
		{ 90u, "Parameter out of bounds" },
		{ 91u, "Access denied" },
		{ 92u, "Out of memory" },
		{ 93u, "Already exists" },
		{ 94u, "Path, file, or object not found" },
		{ 95u, "Unable to notify service" },
		{ 96u, "Unable to notify DNS service" },
		{ 97u, "Interface not configurable" },
		{ 98u, "Not all DHCP leases could be released or renewed" },
		{ 100u, "DHCP not enabled on adapter" }
	};

	public static bool SetDHCP(string nicName)
	{
		ManagementObject networkAdapterConfigurationObject = GetNetworkAdapterConfigurationObject(nicName);
		if (networkAdapterConfigurationObject != null)
		{
			networkAdapterConfigurationObject.InvokeMethod("EnableDHCP", null, null);
			ManagementBaseObject methodParameters = networkAdapterConfigurationObject.GetMethodParameters("SetDNSServerSearchOrder");
			methodParameters["DNSServerSearchOrder"] = null;
			ManagementBaseObject managementBaseObject = networkAdapterConfigurationObject.InvokeMethod("SetDNSServerSearchOrder", methodParameters, null);
			uint num = (uint)managementBaseObject["returnValue"];
			if (num != 0)
			{
				Log.Error("SetDHCP for {0} exited with error code {1}, {2}", nicName, num, returnCodes[num]);
				return false;
			}
			return true;
		}
		Log.Error("Network interface {0} does not exist. Could not apply IP settings", nicName);
		return false;
	}

	public static bool SetIP(string nicName, string ipAddresses, string subnetMasks, string gateways, string dnsAddresses)
	{
		ManagementObject networkAdapterConfigurationObject = GetNetworkAdapterConfigurationObject(nicName);
		bool result = true;
		if (networkAdapterConfigurationObject != null)
		{
			ManagementBaseObject methodParameters = networkAdapterConfigurationObject.GetMethodParameters("EnableStatic");
			ManagementBaseObject methodParameters2 = networkAdapterConfigurationObject.GetMethodParameters("SetGateways");
			ManagementBaseObject methodParameters3 = networkAdapterConfigurationObject.GetMethodParameters("SetDNSServerSearchOrder");
			methodParameters["IPAddress"] = ipAddresses.Split(',');
			methodParameters["SubnetMask"] = subnetMasks.Split(',');
			if (string.IsNullOrEmpty(gateways))
			{
				methodParameters2["DefaultIPGateway"] = new string[0];
				methodParameters2["GatewayCostMetric"] = new int[0];
			}
			else
			{
				string[] array = (string[])(methodParameters2["DefaultIPGateway"] = gateways.Split(','));
				int[] array3 = new int[array.Length];
				for (int i = 0; i < array.Length; i++)
				{
					array3[i] = i + 1;
				}
				methodParameters2["GatewayCostMetric"] = array3;
			}
			if (string.IsNullOrEmpty(dnsAddresses))
			{
				methodParameters3["DNSServerSearchOrder"] = new string[0];
			}
			else
			{
				methodParameters3["DNSServerSearchOrder"] = dnsAddresses.Split(',');
			}
			ManagementBaseObject managementBaseObject = networkAdapterConfigurationObject.InvokeMethod("EnableStatic", methodParameters, null);
			uint num = (uint)managementBaseObject["returnValue"];
			if (num != 0)
			{
				Log.Error("SetIP: Setting static IP for '{0}' exited with error code {1}, {2}. IP Address: '{3}', Netmask: '{4}'", nicName, num, returnCodes[num], ipAddresses, subnetMasks);
				result = false;
			}
			ManagementBaseObject managementBaseObject2 = networkAdapterConfigurationObject.InvokeMethod("SetGateways", methodParameters2, null);
			num = (uint)managementBaseObject2["returnValue"];
			if (num != 0)
			{
				Log.Error("SetIP: Setting Gateway for '{0}' exited with error code {1}, {2}. Gateway: '{3}'", nicName, num, returnCodes[num], gateways);
				result = false;
			}
			ManagementBaseObject managementBaseObject3 = networkAdapterConfigurationObject.InvokeMethod("SetDNSServerSearchOrder", methodParameters3, null);
			num = (uint)managementBaseObject3["returnValue"];
			if (num != 0)
			{
				Log.Error("SetIP: Setting DNS for '{0}' exited with error code {1}, {2}. DNS: '{3}'", nicName, num, returnCodes[num], dnsAddresses);
				result = false;
			}
		}
		else
		{
			Log.Error("Network interface {0} does not exist. Could not apply IP settings", nicName);
			result = false;
		}
		return result;
	}

	public static string GetIP(string nicName)
	{
		ManagementObject networkAdapterConfigurationObject = GetNetworkAdapterConfigurationObject(nicName);
		if (networkAdapterConfigurationObject == null)
		{
			throw new Exception("Network Adapter not found");
		}
		return ((string[])networkAdapterConfigurationObject["IPAddress"])[0];
	}

	public static bool GetTcpIpProperties(string nicName, out bool dhcpEnabled, out string[] ipAddresses, out string[] subnetMasks, out string[] gateways, out ushort[] gatewayMetrics, out string[] dnsAddresses)
	{
		ManagementObject networkAdapterConfigurationObject = GetNetworkAdapterConfigurationObject(nicName);
		if (networkAdapterConfigurationObject == null)
		{
			dhcpEnabled = false;
			ipAddresses = null;
			subnetMasks = null;
			gateways = null;
			gatewayMetrics = null;
			dnsAddresses = null;
			return false;
		}
		dhcpEnabled = networkAdapterConfigurationObject["DHCPEnabled"] != null && (bool)networkAdapterConfigurationObject["DHCPEnabled"];
		ipAddresses = ((networkAdapterConfigurationObject["IPAddress"] != null) ? ((string[])networkAdapterConfigurationObject["IPAddress"]) : null);
		subnetMasks = ((networkAdapterConfigurationObject["IPSubnet"] != null) ? ((string[])networkAdapterConfigurationObject["IPSubnet"]) : null);
		gateways = ((networkAdapterConfigurationObject["DefaultIPGateway"] != null) ? ((string[])networkAdapterConfigurationObject["DefaultIPGateway"]) : null);
		gatewayMetrics = ((networkAdapterConfigurationObject["GatewayCostMetric"] != null) ? ((ushort[])networkAdapterConfigurationObject["GatewayCostMetric"]) : null);
		dnsAddresses = ((networkAdapterConfigurationObject["DNSServerSearchOrder"] != null) ? ((string[])networkAdapterConfigurationObject["DNSServerSearchOrder"]) : null);
		return true;
	}

	public static bool GetTcpIpProperties(string nicName, out bool dhcpEnabled, out string ipAddress, out string subnetMask, out string gateway, out string preferredDnsAddresses, out string alternateDnsAddress)
	{
		if (GetTcpIpProperties(nicName, out dhcpEnabled, out string[] ipAddresses, out string[] subnetMasks, out string[] gateways, out ushort[] _, out string[] dnsAddresses))
		{
			ipAddress = ((ipAddresses != null && ipAddresses.Length > 0) ? ipAddresses[0] : string.Empty);
			subnetMask = ((subnetMasks != null && subnetMasks.Length > 0) ? subnetMasks[0] : string.Empty);
			gateway = ((gateways != null && gateways.Length > 0) ? gateways[0] : string.Empty);
			preferredDnsAddresses = ((dnsAddresses != null && dnsAddresses.Length > 0) ? dnsAddresses[0] : string.Empty);
			alternateDnsAddress = ((dnsAddresses != null && dnsAddresses.Length > 1) ? dnsAddresses[1] : string.Empty);
			return true;
		}
		dhcpEnabled = false;
		ipAddress = null;
		subnetMask = null;
		gateway = null;
		preferredDnsAddresses = null;
		alternateDnsAddress = null;
		return false;
	}

	private static ManagementObject GetNetworkAdapterConfigurationObject(string nicName)
	{
		ManagementClass managementClass = new ManagementClass("Win32_NetworkAdapterConfiguration");
		ManagementObjectCollection instances = managementClass.GetInstances();
		foreach (ManagementObject item in instances)
		{
			if (!(bool)item["ipEnabled"])
			{
				continue;
			}
			ManagementObjectCollection related = item.GetRelated();
			string text = string.Empty;
			foreach (ManagementObject item2 in related)
			{
				if ((string)item2["__CLASS"] == "Win32_NetworkAdapter")
				{
					object obj = item2["NetConnectionID"];
					if (obj != null)
					{
						text = obj.ToString();
					}
					break;
				}
			}
			if (text == nicName)
			{
				return item;
			}
		}
		return null;
	}
}
