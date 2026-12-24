using System;
using System.IO;
using System.Net;
using System.Text;
using System.Threading;
using SnmpSharpNet;

namespace TWC.SE.SNMP;

public class IrdInterface
{
	private const string snmpBaseOid = "1.3.6.1.4.1.1166.1.";

	private const string mibSystemUptimeOid = "1.3.6.1.2.1.1.3.0";

	private const string channelNumberOid = "3.1.2.0";

	private const string currChannel = "11.6.0";

	private const string serialNumberOid = "19.3.0";

	private const string ird4520Oid = "620.";

	private const string ird4520PidAliasingOid = "4.1.5.0";

	private const string ird4520AlarmOid = "7.2.3.0";

	private const string ird4520MainVersOid = "8.2.1.0";

	private const string ird4520EtherVersOid = "8.2.2.0";

	private const string ird4520QualityOid = "11.9.0";

	private const string ird4520PowerOid = "11.10.0";

	private const string ird4520EbNoOid = "11.11.0";

	private const string ird4520PktsOid = "13.1.0";

	private const string ird4520DropsOid = "13.3.0";

	private const string ird4520ModelNameOid = "15.3.0";

	private const string ird4520MacAddrOid = "7.3.4.0";

	private const string ird4520UnitAddrOid = "9.1.1.0";

	private const string ird4520UptimeOid = "9.9.1.0";

	private const string dsr4xxxOid = "621.";

	private const string dsr4xxxPidAliasingOid = "5.1.2.0";

	private const string dsr4xxxResetIRDOid = "5.1.7";

	private const string dsr4xxxBootVersOid = "9.2.1.0";

	private const string dsr4xxxFirmwareVersOid = "9.2.3.0";

	private const string dsr4xxxUpgradeFirmwareVersOid = "9.2.4.0";

	private const string dsr4xxxQualityOid = "11.8.0";

	private const string dsr4xxxPowerOid = "11.9.0";

	private const string dsr4xxxEbNoOid = "11.10.0";

	private const string dsr4xxxMibVersionOid = "14.2.0";

	private const string dsr4xxxModelNameOid = "14.2.0";

	private const string dsr4xxxMacAddrOid = "7.3.4.0";

	private const string dsr4xxxUnitAddrOid = "9.1.1.0";

	private bool writePermission;

	private bool ignoreModel;

	private string errorInfo;

	private string irdIpAddress;

	private string macAddress = "";

	private string unitAddress = "";

	private string serialNumber = "";

	private string[] typeOids = new string[2] { "621.", "620." };

	private string[] modelOids = new string[2] { "14.2.0", "15.3.0" };

	private string[] firmwareOids = new string[2] { "9.2.3.0", "8.2.1.0" };

	private string[] signalQualityOids = new string[2] { "11.8.0", "11.9.0" };

	private string[] ebNoOids = new string[2] { "11.10.0", "11.11.0" };

	private string[] macAddrOids = new string[2] { "7.3.4.0", "7.3.4.0" };

	private string[] unitAddrOids = new string[2] { "9.1.1.0", "9.1.1.0" };

	private int myDsrIndex;

	private UdpTarget agentUdp;

	private bool noReplySourceCheck;

	public string IrdIpAddress
	{
		get
		{
			return irdIpAddress;
		}
		set
		{
			irdIpAddress = value;
		}
	}

	public string MacAddress
	{
		get
		{
			if (string.IsNullOrEmpty(macAddress))
			{
				macAddress = GetStringOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + macAddrOids[myDsrIndex]);
			}
			return macAddress;
		}
		set
		{
			macAddress = value;
		}
	}

	public string UnitAddress
	{
		get
		{
			if (string.IsNullOrEmpty(unitAddress))
			{
				unitAddress = GetStringOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + unitAddrOids[myDsrIndex]);
			}
			return unitAddress;
		}
		set
		{
			unitAddress = value;
		}
	}

	public string SerialNumber
	{
		get
		{
			if (string.IsNullOrEmpty(serialNumber))
			{
				serialNumber = GetStringOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + "19.3.0");
			}
			return serialNumber;
		}
		set
		{
			serialNumber = value;
		}
	}

	public string Uptime
	{
		get
		{
			return GetStringOidValue("1.3.6.1.2.1.1.3.0");
		}
		set
		{
		}
	}

	private UdpTarget AgentUdp
	{
		get
		{
			return agentUdp;
		}
		set
		{
			agentUdp = value;
		}
	}

	public string ErrorInfo
	{
		get
		{
			return errorInfo;
		}
		set
		{
			errorInfo = value;
		}
	}

	public bool Permission
	{
		get
		{
			return writePermission;
		}
		set
		{
			writePermission = value;
		}
	}

	public int Channel
	{
		get
		{
			return GetIntOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + "11.6.0");
		}
		set
		{
			if (Channel != value && WasSuccessful())
			{
				SetOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + "3.1.2.0", value);
			}
		}
	}

	public string FirmwareVersion
	{
		get
		{
			if (ignoreModel)
			{
				return string.Empty;
			}
			return GetStringOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + firmwareOids[myDsrIndex]);
		}
		set
		{
			ErrorInfo = "Set not support!";
		}
	}

	public string MibVersion
	{
		get
		{
			if (ignoreModel)
			{
				return string.Empty;
			}
			return GetStringOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + "14.2.0");
		}
		set
		{
			ErrorInfo = "Set not support!";
		}
	}

	public string ModelName
	{
		get
		{
			if (ignoreModel)
			{
				return string.Empty;
			}
			return GetStringOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + modelOids[myDsrIndex]);
		}
		set
		{
			ErrorInfo = "Set not support!";
		}
	}

	public int EbNo
	{
		get
		{
			int result = -256;
			if (!ignoreModel)
			{
				result = GetIntOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + ebNoOids[myDsrIndex]);
				if (ErrorInfo != string.Empty)
				{
					result = -256;
				}
			}
			else
			{
				ErrorInfo = "Command not allowed.";
			}
			return result;
		}
		set
		{
			ErrorInfo = "Set not support!";
		}
	}

	public int SignalQuality
	{
		get
		{
			int result = -256;
			if (!ignoreModel)
			{
				result = GetIntOidValue("1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + signalQualityOids[myDsrIndex]);
				if (ErrorInfo != string.Empty)
				{
					result = -256;
				}
			}
			else
			{
				ErrorInfo = "Command not allowed.";
			}
			return result;
		}
		set
		{
			ErrorInfo = "Set not support!";
		}
	}

	private void determineIRDModel()
	{
		myDsrIndex = 0;
		for (int i = 0; i < typeOids.Length; i++)
		{
			searchForModel(i);
			if (ErrorInfo.Length > 0)
			{
				ErrorInfo = string.Empty;
				continue;
			}
			ErrorInfo = string.Empty;
			myDsrIndex = i;
			break;
		}
	}

	private void searchForModel(int modelIndex)
	{
		string text = "1.3.6.1.4.1.1166.1." + typeOids[myDsrIndex] + modelOids[myDsrIndex];
		_ = string.Empty;
		try
		{
			GetStringOidValue(text);
			myDsrIndex = modelIndex;
			ErrorInfo = string.Empty;
		}
		catch (Exception ex)
		{
			string text2 = ErrorInfo;
			ErrorInfo = text2 + " Unable to determine DSR model number " + text + ", exception " + ex.ToString();
		}
	}

	public IrdInterface(string irdIpAddress, bool setReplySourceCheck = false)
	{
		noReplySourceCheck = setReplySourceCheck;
		string[] array = irdIpAddress.Split(':');
		ErrorInfo = string.Empty;
		IpAddress ipAddress = new IpAddress(array[0]);
		int port = 161;
		if (array.Length > 1)
		{
			port = Convert.ToInt32(array[1]);
		}
		AgentUdp = new UdpTarget((IPAddress)ipAddress, port, 2000, 1);
		determineIRDModel();
	}

	public IrdInterface(string irdIpAddress, string nicName, int nicPort, bool noModel, bool setReplySourceCheck = false)
	{
		noReplySourceCheck = setReplySourceCheck;
		ignoreModel = noModel;
		string[] array = irdIpAddress.Split(':');
		ErrorInfo = string.Empty;
		try
		{
			IpAddress ipAddress = new IpAddress(array[0]);
			int port = 161;
			if (array.Length > 1)
			{
				port = Convert.ToInt32(array[1]);
			}
			AgentUdp = new UdpTarget(nicName, nicPort, (IPAddress)ipAddress, port, 2000, 1);
			_ = string.Empty;
			if (!ignoreModel)
			{
				determineIRDModel();
			}
		}
		catch (Exception ex)
		{
			ErrorInfo = ex.Message;
		}
	}

	public IrdInterface(string irdIpAddress, bool noModel, bool setReplySourceCheck = false)
	{
		noReplySourceCheck = setReplySourceCheck;
		ignoreModel = noModel;
		string[] array = irdIpAddress.Split(':');
		ErrorInfo = string.Empty;
		IpAddress ipAddress = new IpAddress(array[0]);
		int port = 161;
		if (array.Length > 1)
		{
			port = Convert.ToInt32(array[1]);
		}
		AgentUdp = new UdpTarget((IPAddress)ipAddress, port, 2000, 1);
		_ = string.Empty;
		if (!ignoreModel)
		{
			determineIRDModel();
		}
	}

	public IrdInterface(string irdIpAddress, string model, bool setReplySourceCheck = false)
	{
		noReplySourceCheck = setReplySourceCheck;
		modelOids = new string[2] { "44", "45" };
		string[] array = irdIpAddress.Split(':');
		ErrorInfo = string.Empty;
		IpAddress ipAddress = new IpAddress(array[0]);
		int port = 161;
		if (array.Length > 1)
		{
			port = Convert.ToInt32(array[1]);
		}
		AgentUdp = new UdpTarget((IPAddress)ipAddress, port, 2000, 1);
		for (int i = 0; i < modelOids.Length; i++)
		{
			if (model.Contains(modelOids[i]))
			{
				myDsrIndex = i;
				break;
			}
		}
		if (myDsrIndex < 0)
		{
			myDsrIndex = 0;
			ErrorInfo = "Unknown DSR Model specified, defaulting to " + modelOids[myDsrIndex];
		}
	}

	private IrdInterface()
	{
	}

	~IrdInterface()
	{
		if (AgentUdp != null)
		{
			AgentUdp.Close();
		}
	}

	public void SetOidValue(string oid, int newValue)
	{
		if (!Permission)
		{
			ErrorInfo = "No permission to set values";
			return;
		}
		try
		{
			Integer32 value = new Integer32(newValue);
			Oid oid2 = new Oid(oid);
			Pdu pdu = new Pdu(PduType.Set);
			pdu.VbList.Add(oid2, value);
			SetRequest(pdu);
		}
		catch (Exception ex)
		{
			ErrorInfo = "SetOid() Unknown exception occured: " + ex.ToString();
		}
	}

	public void SetOidValue(string oid, string newValue)
	{
		if (!Permission)
		{
			ErrorInfo = "No permission to set values";
			return;
		}
		try
		{
			OctetString value = new OctetString(newValue);
			Oid oid2 = new Oid(oid);
			Pdu pdu = new Pdu(PduType.Set);
			pdu.VbList.Add(oid2, value);
			SetRequest(pdu);
		}
		catch (Exception ex)
		{
			ErrorInfo = "SetOid() Unknown exception occured: " + ex.ToString();
		}
	}

	public void SetOidValue(string oid, IpAddress newValue)
	{
		if (!Permission)
		{
			ErrorInfo = "No permission to set values";
			return;
		}
		try
		{
			Oid oid2 = new Oid(oid);
			Pdu pdu = new Pdu(PduType.Set);
			pdu.VbList.Add(oid2, newValue);
			SetRequest(pdu);
		}
		catch (Exception ex)
		{
			ErrorInfo = "SetOid() Unknown exception occured: " + ex.ToString();
		}
	}

	private void SetRequest(Pdu pdu)
	{
		SnmpV2Packet snmpV2Packet = null;
		try
		{
			ErrorInfo = string.Empty;
			AgentParameters agentParameters = new AgentParameters(SnmpVersion.Ver2, new OctetString("private"));
			agentParameters.DisableReplySourceCheck = noReplySourceCheck;
			if (AgentUdp.Request(pdu, agentParameters) is SnmpV2Packet snmpV2Packet2)
			{
				if (snmpV2Packet2.Pdu.ErrorStatus != 0)
				{
					ErrorInfo = "SetRequest(): " + SnmpError.ErrorMessage(snmpV2Packet2.Pdu.ErrorStatus);
				}
			}
			else
			{
				ErrorInfo = "Null result from SetRequest()";
			}
		}
		catch (SnmpAuthenticationException ex)
		{
			ErrorInfo = "SetRequest() SnmpAuthenticationException " + ex.ToString();
		}
		catch (SnmpDecodingException ex2)
		{
			ErrorInfo = "SetRequest() SnmpDecodingException " + ex2.ToString();
		}
		catch (SnmpInvalidPduTypeException ex3)
		{
			ErrorInfo = "SetRequest() SnmpInvalidPduTypeException " + ex3.ToString();
		}
		catch (SnmpInvalidVersionException ex4)
		{
			ErrorInfo = "SetRequest() SnmpInvalidVersionException " + ex4.ToString();
		}
		catch (SnmpNetworkException ex5)
		{
			ErrorInfo = "SetRequest() SnmpNetworkException " + ex5.ToString();
		}
		catch (SnmpPrivacyException ex6)
		{
			ErrorInfo = "SetRequest() SnmpPrivacyException " + ex6.ToString();
		}
		catch (SnmpException ex7)
		{
			ErrorInfo = "SetRequest() SnmpException " + ex7.ToString();
		}
		catch (Exception ex8)
		{
			ErrorInfo = "SetRequest() Unknown exception occured: " + ex8.ToString();
		}
	}

	public int GetIntOidValue(string oid)
	{
		int result = -1;
		SnmpV2Packet oidValue = GetOidValue(oid);
		if (oidValue != null)
		{
			result = new Integer32(oidValue.Pdu.VbList[0].Value.ToString());
		}
		return result;
	}

	public long GetInt64OidValue(string oid)
	{
		long result = -1L;
		SnmpV2Packet oidValue = GetOidValue(oid);
		if (oidValue != null)
		{
			result = Convert.ToInt64(oidValue.Pdu.VbList[0].Value.ToString());
		}
		return result;
	}

	public string GetHexStringOidValue(string oid)
	{
		OctetString octetString = null;
		SnmpV2Packet oidValue = GetOidValue(oid);
		if (oidValue != null)
		{
			octetString = new OctetString(oidValue.Pdu.VbList[0].Value.ToString());
			return octetString.ToHexString();
		}
		return string.Empty;
	}

	public IpAddress GetIpAddressOidValue(string oid)
	{
		SnmpV2Packet oidValue = GetOidValue(oid);
		if (oidValue != null)
		{
			return new IpAddress(oidValue.Pdu.VbList[0].Value.ToString());
		}
		return new IpAddress("0.0.0.0");
	}

	public string GetStringOidValue(string oid)
	{
		string text = string.Empty;
		SnmpV2Packet oidValue = GetOidValue(oid);
		if (oidValue != null)
		{
			text = oidValue.Pdu.VbList[0].Value.ToString();
			if (text.Contains("SNMP No-Such-Instance"))
			{
				ErrorInfo += text;
			}
		}
		return text;
	}

	private SnmpV2Packet GetOidValue(string oid)
	{
		SnmpV2Packet result = null;
		ErrorInfo = string.Empty;
		try
		{
			Pdu pdu = new Pdu(PduType.Get);
			pdu.VbList.Add(oid);
			result = GetRequest(pdu);
		}
		catch (Exception ex)
		{
			ErrorInfo = "GetOidValue() Unknown exception occured: " + ex.ToString();
		}
		return result;
	}

	private SnmpV2Packet GetOidValues(string[] oid)
	{
		SnmpV2Packet result = null;
		ErrorInfo = string.Empty;
		try
		{
			Pdu pdu = new Pdu(PduType.Get);
			for (int i = 0; i < oid.Length; i++)
			{
				pdu.VbList.Add(oid[i]);
			}
			result = GetRequest(pdu);
		}
		catch (Exception ex)
		{
			ErrorInfo = "GetOidValues() Unknown exception occured: " + ex.ToString();
		}
		return result;
	}

	private SnmpV2Packet GetRequest(Pdu pdu)
	{
		SnmpV2Packet snmpV2Packet = null;
		try
		{
			ErrorInfo = string.Empty;
			AgentParameters agentParameters = new AgentParameters(SnmpVersion.Ver2, new OctetString("public"));
			agentParameters.DisableReplySourceCheck = noReplySourceCheck;
			snmpV2Packet = AgentUdp.Request(pdu, agentParameters) as SnmpV2Packet;
			if (snmpV2Packet != null)
			{
				if (snmpV2Packet.Pdu.ErrorStatus != 0)
				{
					ErrorInfo = "GetRequest(): " + SnmpError.ErrorMessage(snmpV2Packet.Pdu.ErrorStatus);
					snmpV2Packet = null;
				}
			}
			else
			{
				ErrorInfo = "Null result from GetRequest()";
			}
		}
		catch (SnmpAuthenticationException ex)
		{
			ErrorInfo = "GetRequest() SnmpAuthenticationException " + ex.ToString();
		}
		catch (SnmpDecodingException ex2)
		{
			ErrorInfo = "GetRequest() SnmpDecodingException " + ex2.ToString();
		}
		catch (SnmpInvalidPduTypeException ex3)
		{
			ErrorInfo = "GetRequest() SnmpInvalidPduTypeException " + ex3.ToString();
		}
		catch (SnmpInvalidVersionException ex4)
		{
			ErrorInfo = "GetRequest() SnmpInvalidVersionException " + ex4.ToString();
		}
		catch (SnmpNetworkException ex5)
		{
			ErrorInfo = "GetRequest() SnmpNetworkException " + ex5.ToString();
		}
		catch (SnmpPrivacyException ex6)
		{
			ErrorInfo = "GetRequest() SnmpPrivacyException " + ex6.ToString();
		}
		catch (SnmpException ex7)
		{
			ErrorInfo = "GetRequest() SnmpException " + ex7.ToString();
		}
		catch (Exception ex8)
		{
			ErrorInfo = "GetRequest() Unknown exception occured: " + ex8.ToString();
		}
		return snmpV2Packet;
	}

	public bool WasSuccessful()
	{
		bool result = true;
		if (ErrorInfo.Length > 0)
		{
			result = false;
		}
		return result;
	}

	public bool IsValidChannel(int channel)
	{
		if (channel > 0 && channel < 4096)
		{
			return true;
		}
		return false;
	}

	public string GetVersions()
	{
		return "";
	}

	public string GetSignalStats()
	{
		return "";
	}

	public void SaveMib(string directoryPath)
	{
		string text = directoryPath + "\\" + ModelName + "-" + DateTime.Now.ToString("yyyyMMddHHmmssff") + ".savemib";
		if (File.Exists(text))
		{
			ErrorInfo = "File " + text + " already exists, SaveMib aborted.";
			return;
		}
		using StreamWriter streamWriter = new StreamWriter(text, append: false);
		try
		{
			ErrorInfo = string.Empty;
			AgentParameters agentParameters = new AgentParameters(SnmpVersion.Ver2, new OctetString("public"));
			Pdu pdu = new Pdu(PduType.GetBulk);
			Oid oid = new Oid("1.3.6.1.4.1.1166.1");
			Oid oid2 = (Oid)oid.Clone();
			pdu.NonRepeaters = 0;
			pdu.MaxRepetitions = 5;
			while (oid2 != null)
			{
				if (pdu.RequestId != 0)
				{
					pdu.RequestId++;
				}
				pdu.VbList.Clear();
				pdu.VbList.Add(oid2);
				SnmpV2Packet snmpV2Packet = (SnmpV2Packet)AgentUdp.Request(pdu, agentParameters);
				if (snmpV2Packet != null)
				{
					if (snmpV2Packet.Pdu.ErrorStatus != 0)
					{
						ErrorInfo = "Error in SaveMib(): " + snmpV2Packet.Pdu.ErrorStatus;
						streamWriter.WriteLine(ErrorInfo);
						streamWriter.Flush();
						oid2 = null;
						break;
					}
					foreach (Vb vb in snmpV2Packet.Pdu.VbList)
					{
						if (oid.IsRootOf(vb.Oid))
						{
							streamWriter.WriteLine("{0}, {1}, {2}", vb.Oid.ToString(), SnmpConstants.GetTypeName(vb.Value.Type), vb.Value.ToString());
							streamWriter.Flush();
							if (vb.Value.Type == SnmpConstants.SMI_ENDOFMIBVIEW)
							{
								oid2 = null;
								break;
							}
							oid2 = vb.Oid;
							continue;
						}
						oid2 = null;
						break;
					}
				}
				else
				{
					streamWriter.WriteLine("No response received from SNMP agent.");
					ErrorInfo = "No response received from SNMP agent.";
				}
			}
		}
		catch (Exception ex)
		{
			ErrorInfo = ex.ToString();
		}
	}

	public string UpdateMib(string filename, bool singleStep, int delayTime)
	{
		int num = 0;
		int num2 = 0;
		int num3 = 0;
		if (!File.Exists(filename))
		{
			ErrorInfo = "File " + filename + " does not exist - UpdateMib() aborted.";
			return ErrorInfo;
		}
		StringBuilder stringBuilder = new StringBuilder();
		using (StreamReader streamReader = new StreamReader(filename))
		{
			while (!streamReader.EndOfStream)
			{
				string[] array = null;
				try
				{
					ErrorInfo = string.Empty;
					string text = streamReader.ReadLine().TrimStart();
					if (text.Trim().Length < 1 || text[0] == '#')
					{
						continue;
					}
					Console.WriteLine("Processing {0}", text);
					num3++;
					array = text.Split(',');
					switch (array[1].ToUpper().TrimStart(' '))
					{
					case "INTEGER32":
					{
						int newValue2 = new Integer32(array[2].TrimStart(' '));
						SetOidValue(array[0], newValue2);
						break;
					}
					case "OCTETSTRING":
						SetOidValue(array[0], array[2].TrimStart(' '));
						break;
					case "IPADDRESS":
					{
						IpAddress newValue = new IpAddress(array[2].TrimStart(' '));
						SetOidValue(array[0], newValue);
						break;
					}
					}
					Thread.Sleep(delayTime);
					if (singleStep)
					{
						if (!WasSuccessful())
						{
							Console.WriteLine(ErrorInfo);
						}
						Console.WriteLine("\r\nPress enter key to continue.");
						Console.ReadLine();
					}
					goto IL_01d1;
				}
				catch (Exception ex)
				{
					ErrorInfo = ErrorInfo + " Unknown exception: " + ex.ToString();
					goto IL_01d1;
				}
				IL_01d1:
				if (!WasSuccessful())
				{
					stringBuilder.Append(ErrorInfo);
					if (array != null)
					{
						stringBuilder.AppendFormat(", occurred setting {0} to {1} '{2}'\r\n", array[0], array[1], array[2]);
					}
					ErrorInfo = string.Empty;
					num2++;
				}
				else
				{
					num++;
				}
			}
		}
		if (stringBuilder.Length > 0)
		{
			ErrorInfo = stringBuilder.ToString();
		}
		stringBuilder.AppendFormat("Total Processed: {0}, Completed: {1}, Errors: {2}\r\n", num3, num, num2);
		return stringBuilder.ToString();
	}

	public string VerifyMib(string filename)
	{
		int num = 0;
		int num2 = 0;
		int num3 = 0;
		if (!File.Exists(filename))
		{
			ErrorInfo = "File " + filename + " does not exist - VerifyMib() aborted.";
			return ErrorInfo;
		}
		StringBuilder stringBuilder = new StringBuilder();
		using (StreamReader streamReader = new StreamReader(filename))
		{
			while (!streamReader.EndOfStream)
			{
				string[] array = null;
				try
				{
					ErrorInfo = string.Empty;
					string text = streamReader.ReadLine().TrimStart();
					if (text.Trim().Length < 1 || text[0] == '#')
					{
						continue;
					}
					Console.WriteLine("Verifying {0}", text);
					num3++;
					array = text.Split(',');
					switch (array[1].ToUpper().TrimStart(' '))
					{
					case "INTEGER32":
					{
						int num4 = new Integer32(array[2].TrimStart(' '));
						int intOidValue = GetIntOidValue(array[0]);
						if (num4 != intOidValue)
						{
							object obj2 = ErrorInfo;
							ErrorInfo = string.Concat(obj2, "ERROR: The Value of ", array[0], " should be ", num4, ", is ", intOidValue);
						}
						break;
					}
					case "OCTETSTRING":
					{
						string text2 = array[2].TrimStart(' ');
						string stringOidValue = GetStringOidValue(array[0]);
						if (!stringOidValue.Equals(text2))
						{
							string text3 = ErrorInfo;
							ErrorInfo = text3 + "ERROR: The Value of " + array[0] + " should be " + text2 + ", is " + stringOidValue;
						}
						break;
					}
					case "IPADDRESS":
					{
						IpAddress ipAddress = new IpAddress(array[2].TrimStart(' '));
						IpAddress ipAddressOidValue = GetIpAddressOidValue(array[0]);
						if (!ipAddressOidValue.Equals(ipAddress))
						{
							object obj = ErrorInfo;
							ErrorInfo = string.Concat(obj, "ERROR: The Value of ", array[0], " should be ", ipAddress, ", is ", ipAddressOidValue);
						}
						break;
					}
					}
					goto IL_02d7;
				}
				catch (Exception ex)
				{
					ErrorInfo = ErrorInfo + " Unknown exception: " + ex.ToString();
					goto IL_02d7;
				}
				IL_02d7:
				if (!WasSuccessful())
				{
					stringBuilder.Append(ErrorInfo);
					if (array != null)
					{
						stringBuilder.AppendFormat(", occurred verifying {0} as {1} '{2}'\r\n", array[0], array[1], array[2]);
					}
					ErrorInfo = string.Empty;
					num2++;
				}
				else
				{
					num++;
				}
				Thread.Sleep(100);
			}
		}
		if (stringBuilder.Length > 0)
		{
			ErrorInfo = stringBuilder.ToString();
		}
		stringBuilder.AppendFormat("Total Verified: {0}, Completed: {1}, Errors: {2}\r\n", num3, num, num2);
		return stringBuilder.ToString();
	}
}
