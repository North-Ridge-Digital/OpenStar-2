using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.ServiceModel;
using System;
using TWC.I2.Util;
using TWC.I2.WCF;
using TWC.Util.Logging;

namespace TWC.I2.MsgProcessor
{
	public sealed class MsgContext
	{
		private static readonly string ExecutionerProxyPropName = "ExecutionerProxy";

		private Dictionary<string, object> queueProperties;

		private MachineConfigManager machineConfig = new MachineConfigManager(alwaysReloadCache: true);

		public Dictionary<string, object> QueueProperties
		{
			get
			{
				return queueProperties;
			}
			set
			{
				queueProperties = value;
			}
		}

		public MachineConfigManager MachineConfig => machineConfig;

		public void SendExecutionerWorkRequest(string workRequest)
		{
			IExecutioner proxy = GetExecutionerProxy();
			if (!Config.PlatformIsI2STV)
			{
				try
				{
					Log.Debug("SendExecutionerWorkRequest(\"{0}\")", workRequest);
					proxy.ExecuteAsync(workRequest);
					return;
				}
				catch (Exception)
				{
					Log.Error("error communicating with Executioner; resetting connection...");
					queueProperties.Remove(ExecutionerProxyPropName);
					throw;
				}
			}
			if (!workRequest.StartsWith("storeData") && !workRequest.StartsWith("storePriorityData"))
			{
				return;
			}
			try
			{
				Log.Debug("WorkRequest(\"{0}\")", workRequest);
				List<string> dataTypes = Config.MsgFeederDataTypes;
				string srcFile = workRequest.Substring(workRequest.IndexOf("=") + 1, workRequest.IndexOf(",") - workRequest.IndexOf("=") - 1);
				string Feed = workRequest.Substring(workRequest.LastIndexOf("=") + 1, workRequest.LastIndexOf(")") - workRequest.LastIndexOf("=") - 1);
				string fileName = Path.GetFileName(srcFile);
				string destPath = Path.GetDirectoryName(srcFile) + "\\..\\twcfeeds\\" + Feed;
				string destFile = Path.Combine(destPath, fileName);
				if (dataTypes.Any(workRequest.Contains))
				{
					if (!Directory.Exists(destPath))
					{
						Directory.CreateDirectory(destPath);
					}
					Log.Debug("Copy file: {0} to {1}", srcFile, destFile);
					File.Copy(srcFile, destFile);
				}
			}
			catch (Exception ex2)
			{
				Log.Error("File Copy failed: {0}", ex2.Message);
			}
		}

		private IExecutioner GetExecutionerProxy()
		{
			object o = null;
			IExecutioner proxy = null;
			if (queueProperties.TryGetValue(ExecutionerProxyPropName, out o))
			{
				proxy = (IExecutioner)o;
			}
			else
			{
				Log.Info("establishing connection to Executioner...");
				int port = 8082;
				string url = $"net.tcp://localhost:{port}/ExecutionerWCFService/";
				ChannelFactory<IExecutioner> factory = new ChannelFactory<IExecutioner>(new NetTcpBinding(), url);
				proxy = factory.CreateChannel();
				queueProperties[ExecutionerProxyPropName] = proxy;
			}
			return proxy;
		}
	}
}
