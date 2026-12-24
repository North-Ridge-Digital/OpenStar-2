using System.Collections.Generic;
using System.IO;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Net;
using System;
using TWC.I2.Util;

namespace TWC.I2.MsgIngester
{
	public class MsgIngesterApp : I2App
	{
		private static IPAddress IpAddressFromIfString(string ifName)
		{
			IPAddress ifAddr = null;
			if (ifName == "")
			{
				return IPAddress.Loopback;
			}
			if (IPAddress.TryParse(ifName, out ifAddr))
			{
				return ifAddr;
			}
			if (ifName.ToLower() == "localhost")
			{
				return IPAddress.Loopback;
			}
			NetworkInterface[] adapters = NetworkInterface.GetAllNetworkInterfaces();
			NetworkInterface[] array = adapters;
			foreach (NetworkInterface adapter in array)
			{
				if (!(adapter.Name == ifName))
				{
					continue;
				}
				IPInterfaceProperties properties = adapter.GetIPProperties();
				UnicastIPAddressInformationCollection unicasts = properties.UnicastAddresses;
				foreach (UnicastIPAddressInformation u in unicasts)
				{
					if (u.Address.AddressFamily == AddressFamily.InterNetwork)
					{
						return u.Address;
					}
				}
			}
			return null;
		}

		protected override void Setup(string[] args)
		{
			base.LogFileName = "MsgIngester";
			base.RemotingPort = "13006";
			base.Setup(args);
			Config.LoadOcmOn8ConfigFile();
			List<PacketIngester> tasks = new List<PacketIngester>();
			foreach (Multicast config in Config.MsgIngesterMulticastConfigs)
			{
				string volatileRoot = (config.AltVolatileRoot ? Config.AltVolatileRoot : Config.VolatileRoot);
				PacketIngester ingester = new PacketIngester(Path.Combine(volatileRoot, $"MsgIngester-{config.Port}"), Convert.ToInt32(config.Port), config.Priority);
				if (config.Address.StartsWith("127") || config.Address.ToLower().StartsWith("local"))
				{
					ingester.MulticastEnabled = false;
				}
				else
				{
					ingester.MulticastEnabled = true;
					if (config.IfAddress != null)
					{
						ingester.IfAddr = IpAddressFromIfString(config.IfAddress);
					}
					else
					{
						IPAddress ifAddr = null;
						ifAddr = IpAddressFromIfString("TSII ASI Data");
						if (ifAddr == null)
						{
							ifAddr = IpAddressFromIfString("localhost");
						}
						ingester.IfAddr = ifAddr;
					}
					if (config.SrcAddress == null)
					{
						ingester.SrcAddr = null;
					}
					else
					{
						ingester.SrcAddress = config.SrcAddress;
					}
				}
				ingester.MulticastAddress = config.Address;
				ingester.Name = config.Name;
				tasks.Add(ingester);
			}
			tasks.ForEach(delegate(PacketIngester t)
			{
				base.TaskManager.StartTask(t);
			});
		}
	}
}
