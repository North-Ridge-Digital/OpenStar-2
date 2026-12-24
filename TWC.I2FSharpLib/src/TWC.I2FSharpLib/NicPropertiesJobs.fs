// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\NicPropertiesJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.NicPropertiesJobs
open System
open System.IO
open System.Net.NetworkInformation
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.SE.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging

let BACKCHANNEL_NIC_PROPERTIES_XML = "BackChannelNicProperties.xml"
let TS_IN_NIC_PROPERTIES_XML = "TsInNicProperties.xml"
let TS_OUT_NIC_PROPERTIES_XML = "TsOutNicProperties.xml"
let ALT_TS_OUT_NIC_PROPERTIES_XML = "AlternateTsOutNicProperties.xml"
let UTILITY_PROPERTIES_XML = "UtilityProperties.xml"
//
let private appendValuesFromStateFile (root : XmlNode) (propFile : string) =
    let backChannelNicPropertiesDoc = new XmlDocument()
    if File.Exists(propFile) then
        backChannelNicPropertiesDoc.Load(propFile)
        backChannelNicPropertiesDoc.DocumentElement.ChildNodes
        |> Seq.cast<XmlNode>
        |> Seq.iter (importNodeDeepIgnore root)
//
//
let private appendActualNicProperties (root : XmlNode) (nicName : string) =
    let success, dhcpEnabled, (ipAddress : string), subnetMask, gateway, preferredDnsAddresses, alternateDnsAddress =
        NetworkManagementTools.GetTcpIpProperties(nicName)
    //
    if success then
        appendTextElementIgnore root "NicDhcpEnabled" (dhcpEnabled.ToString())
        appendTextElementIgnore root "NicIpAddress" ipAddress
        appendTextElementIgnore root "NicNetmask" subnetMask
        appendTextElementIgnore root "NicGateway" gateway
        appendTextElementIgnore root "NicDns1Address" preferredDnsAddresses
        appendTextElementIgnore root "NicDns2Address" alternateDnsAddress
        true
    else
        let err = sprintf "Error retrieving information from the network interface, %s may not exist." nicName
        appendTextElementIgnore root "Error" err
        false
//
let private addGlobalNetworkProperties (root : XmlNode) =
    let globalPropertiesNode = appendElement root "GlobalProperties"
    let ipGlobalProperties = IPGlobalProperties.GetIPGlobalProperties()
    [
        ("HostName", ipGlobalProperties.HostName)
        ("PrimaryDnsSuffix", ipGlobalProperties.DomainName)
        ("NodeType", ipGlobalProperties.NodeType.ToString())
        ("WinsProxyEnabled", ipGlobalProperties.IsWinsProxy.ToString())
    ]
    //
    //
    |> List.iter (fun (name, value) -> appendTextElementIgnore globalPropertiesNode name value)
//
//
let private addActiveNicIPPropertiesToAdapterNode (adapterProperties : IPInterfaceProperties) (adapterNode : XmlNode) =
    adapterProperties.UnicastAddresses
    |> Seq.iter (fun uni ->
                     appendTextElementIgnore adapterNode "IpAddress" (uni.Address.ToString())
                     appendTextElementIgnore adapterNode "Subnet" (uni.IPv4Mask.ToString())
                )
    //
    adapterProperties.GatewayAddresses
    |> Seq.iter (fun address -> appendTextElementIgnore adapterNode "GatewayAddresses" (address.Address.ToString()))
    //
    adapterProperties.DnsAddresses
    |> Seq.iter (fun address -> appendTextElementIgnore adapterNode "DnsServer" (address.ToString()))
    //
    adapterProperties.WinsServersAddresses
    |> Seq.iter (fun address -> appendTextElementIgnore adapterNode "WinsServer" (address.ToString()))
//
//
let private addIPProperties (root : XmlNode) (adapter : NetworkInterface) =
    let adapterProperties = adapter.GetIPProperties()
    let adapterNode = appendElement root "EthernetAdapter"
    //
    appendTextElementIgnore adapterNode "Name" adapter.Name
    appendTextElementIgnore adapterNode "Description" adapter.Description
    appendTextElementIgnore adapterNode "ConnectionDnsSuffix" adapterProperties.DnsSuffix
    appendTextElementIgnore adapterNode "PhysicalAddress" (adapter.GetPhysicalAddress().ToString())
    appendTextElementIgnore adapterNode "MediaState" (adapter.OperationalStatus.ToString())
    //
    if adapter.Supports(NetworkInterfaceComponent.IPv4) then
        appendTextElementIgnore adapterNode "DhcpEnabled" (adapterProperties.GetIPv4Properties().IsDhcpEnabled.ToString())
    //
    if adapter.OperationalStatus = OperationalStatus.Up then
        addActiveNicIPPropertiesToAdapterNode adapterProperties adapterNode
//
//
let private addAdapterProperties (root : XmlNode) =
    NetworkInterface.GetAllNetworkInterfaces()
    |> Array.filter (fun i -> i.NetworkInterfaceType = NetworkInterfaceType.Ethernet)
    |> Array.iter (addIPProperties root)
//
//
let private updateStateFile (root : string) (propFile : string) (ipAddress : string) (netmask : string) (gateway : string) (dns1 : string) (dns2 : string) =
    let doc, root = createDocument root
    appendTextElementIgnore root "ConfigIpAddress" ipAddress
    appendTextElementIgnore root "ConfigNetmask" netmask
    appendTextElementIgnore root "ConfigGateway" gateway
    appendTextElementIgnore root "ConfigDns1Address" dns1
    appendTextElementIgnore root "ConfigDns2Address" dns2
    doc.Save(Path.Combine(Config.StateRoot, propFile))
//
//
let private updateStateFileAlternate (root : string) (propFile : string) (ipAddress : string) (netmask : string) (gateway : string) (dns1 : string) (dns2 : string) (runSSHServer : string) =
    let doc, root = createDocument root
    appendTextElementIgnore root "ConfigIpAddress" ipAddress
    appendTextElementIgnore root "ConfigNetmask" netmask
    appendTextElementIgnore root "ConfigGateway" gateway
    appendTextElementIgnore root "ConfigDns1Address" dns1
    appendTextElementIgnore root "ConfigDns2Address" dns2
    appendTextElementIgnore root "runSSHServer" runSSHServer
    doc.Save(Path.Combine(Config.StateRoot, propFile))
//
//
let private setDHCP (nicName : string) (funcName : string) (errorsNode : XmlNode) =
    try
        let success = NetworkManagementTools.SetDHCP(nicName)
        if success then
            Log.Info("{0} configuration set to DHCP", nicName)
        else
            //
            appendTextElementIgnore errorsNode "Error" (sprintf "Could not configure %s" nicName)
        success
    with e ->
        Log.Error("Exception occured while executing {0}: {1}", funcName, e.ToString())
        appendTextElementIgnore errorsNode "Error" e.Message
        false
//
//
let private logSetStaticIPResult success nicName ipAddress netmask gateway dns1 dns2 =
    if success then
        Log.Info("{5} configuration set to: ip='{0}', net mask='{1}', gateway='{2}', preferred dns='{3}', alternate dns='{4}'",
                 ipAddress, netmask, gateway, dns1, dns2, nicName)
    else
        Log.Error("Error setting new {5} configuration:  ip='{0}', net mask='{1}', gateway='{2}', preferred dns='{3}', alternate dns='{4}'",
                  ipAddress, netmask, gateway, dns1, dns2, nicName)
//
//
let private setStaticIP (nicName : string) (funcName : string) (ipAddress : string) (netmask : string) (gateway : string) (dns1 : string) (dns2 : string) (errorsNode : XmlNode) =
    let success =
        if not (String.IsNullOrEmpty(netmask)) then
            let dnsAddresses = if not (String.IsNullOrEmpty(dns1)) then dns1 else ""
            let dnsAddresses = if not (String.IsNullOrEmpty(dns2)) then sprintf "%s,%s" dnsAddresses dns2 else dnsAddresses
            //
            try
                NetworkManagementTools.SetIP(nicName, ipAddress, netmask, gateway, dnsAddresses)
            with e ->
                Log.Error("Exception occured while executing {0}: {1}", funcName, e.ToString())
                appendTextElementIgnore errorsNode "Error" e.Message
                false
        else
            appendTextElementIgnore errorsNode "Error" "Netmask was not specified"
            false
    //
    logSetStaticIPResult success nicName ipAddress netmask gateway dns1 dns2
    success
//
//
let private getNicProperties (provType : Config.HeadendProvisionEnum) (nicName : string) (funcName : string) (propFile : string) (commandId : string) =
    let doc, root = createDocument "NicProperties"
    appendAttribute root "name" nicName
    //
    let success =
        if not (isCorrectProvisionType provType) then
            let str = sprintf "%s function is not supported." funcName
            Log.Error str
            appendTextElementIgnore root "Error" str
            false
        else
            appendValuesFromStateFile root propFile
            appendActualNicProperties root nicName
    //
    completeCommand commandId success doc |> ignore
    doc
//
//
let private setNicProperties (provType : Config.HeadendProvisionEnum) (nicName : string) (funcName : string) (xmlRoot : string) (propFile : string) (commandId : string) (ipAddress : string) (netmask : string) (gateway : string) (dns1 : string) (dns2 : string) =
    let responseDoc, root = createDocument xmlRoot
    let errorsNode = responseDoc.CreateElement("Errors")
    //
    let success =
        if not (isCorrectProvisionType provType) then
            let str = sprintf "%s function is not supported." funcName
            Log.Error str
            appendTextElementIgnore errorsNode "Error" str
            false
        elif String.IsNullOrEmpty(ipAddress) then
            //
            setDHCP nicName funcName errorsNode
        else
            setStaticIP nicName funcName ipAddress netmask gateway dns1 dns2 errorsNode
    //
    if errorsNode.ChildNodes.Count > 0 then root.AppendChild(errorsNode) |> ignore
    //
    if success then
        updateStateFile xmlRoot propFile ipAddress netmask gateway dns1 dns2
        appendTextElementIgnore root "Info" "Set NIC properties completed."
    //
    completeCommand commandId success responseDoc |> ignore
    responseDoc
//
//
let private setNic (provType : Config.HeadendProvisionEnum) (nicName : string) (funcName : string) (xmlRoot : string) (propFile : string) (commandId : string) (configFile : string) =
    let responseDoc, root = createDocument xmlRoot
    let errorsNode = responseDoc.CreateElement("Errors")
    //
    let mutable success = false
    let mutable ipAddress = ""
    let mutable broadcast = ""
    let mutable netmask = ""
    let mutable gateway = ""
    let mutable dns1 = ""
    let mutable dns2 = ""
    //
    if not (isCorrectProvisionType provType) then
        let str = sprintf "%s function is not supported." funcName
        Log.Error str
        appendTextElementIgnore errorsNode "Error" str
    elif not (File.Exists(configFile)) then
        let str = sprintf "Error executing %s job. The file '%s' does not exist." funcName configFile
        Log.Error str
        appendTextElementIgnore errorsNode "Error" str
    else
        //
        let configDoc = new XmlDocument()
        configDoc.Load(configFile)
        //
        if configDoc.SelectSingleNode(xmlRoot) <> null then
            //
            ipAddress <- getElement (sprintf "%s/ConfigIpAddress" xmlRoot) configDoc
            if String.IsNullOrEmpty(ipAddress) then
                //
                success <- setDHCP nicName funcName errorsNode
            else
                broadcast <- getElement (sprintf "%s/ConfigBroadcast" xmlRoot) configDoc
                netmask <- getElement (sprintf "%s/ConfigNetmask" xmlRoot) configDoc
                gateway <- getElement (sprintf "%s/ConfigGateway" xmlRoot) configDoc
                dns1 <- getElement (sprintf "%s/ConfigDns1Address" xmlRoot) configDoc
                dns2 <- getElement (sprintf "%s/ConfigDns2Address" xmlRoot) configDoc
                //
                success <- setStaticIP nicName funcName ipAddress netmask gateway dns1 dns2 errorsNode
        else
            let str = sprintf "Error executing %s job. Invalid file '%s'." funcName configFile
            Log.Error str
            appendTextElementIgnore errorsNode "Error" str
    //
    if errorsNode.ChildNodes.Count > 0 then root.AppendChild(errorsNode) |> ignore
    //
    if success then
        updateStateFile xmlRoot propFile ipAddress netmask gateway dns1 dns2
        appendTextElementIgnore root "Info" "Set NIC properties completed."
    //
    completeCommand commandId success responseDoc |> ignore
    responseDoc
//
//
//
//
//
//
//
//
[<JobFactory("getBackChannelNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Retrieve BackChannel NIC Properties", "Get BackChannel NIC TCP/IP Properties")>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let getBackChannelNicPropertiesJob (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    getNicProperties (Config.HeadendProvisionEnum.I2HD ||| Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "BackChannel" "getBackChannelNicPropertiesJob" (Path.Combine(Config.StateRoot, BACKCHANNEL_NIC_PROPERTIES_XML)) commandId
//
//
//
//
//
[<JobFactory("getTsInNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Retrieve TS_In NIC Properties", "Get TS_In NIC TCP/IP Properties", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let getTsInNicProperties (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    getNicProperties (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "TS_In" "getTsInNicProperties" (Path.Combine(Config.StateRoot, TS_IN_NIC_PROPERTIES_XML)) commandId
//
//
//
//
//
[<JobFactory("getTsOutNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Retrieve TS_Out NIC Properties", "Get TS_Out NIC TCP/IP Properties", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let getTsOutNicProperties (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    getNicProperties (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "TS_Out" "getTsOutNicProperties" (Path.Combine(Config.StateRoot, TS_OUT_NIC_PROPERTIES_XML)) commandId
//
//
//
//
//
[<JobFactory("getAlternateTsOutNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Retrieve Alternate_TS_Out NIC Properties", "Get Alternate_TS_Out NIC TCP/IP Properties", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getAlternateTsOutNicProperties (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    getNicProperties (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "Alternate_TS_Out" "getAlternateTsOutNicProperties" (Path.Combine(Config.StateRoot, ALT_TS_OUT_NIC_PROPERTIES_XML)) commandId
//
//
//
[<JobFactory("getAllNicsPropertiesJob", JobQueue.Background)>]
[<JobFactorySummary("Retrieve All NICs Properties", "Get All NICs TCP/IP Properties")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getAllNicsPropertiesJob (context : JobContext) =
    let doc, root = createDocument "NicProperties"
    //
    addGlobalNetworkProperties root
    addAdapterProperties root
    //
    doc
//
//
//
//
[<JobFactory("setBackChannelNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Set BackChannel NIC Properties", "Set BackChannel NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.")>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let setBackChannelNicPropertiesJob (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Backchannel IP Address.", "")>] ipAddress : string)
        ([<JobFuncParameter("Backchannel Netmask.", "")>] netmask : string)
        ([<JobFuncParameter("Backchannel Gateway.", "")>] gateway : string)
        ([<JobFuncParameter("Backchannel DNS 1 (Preferred Dns).", "")>] dns1 : string)
        ([<JobFuncParameter("Backchannel DNS 2 (Alternate Dns).", "")>] dns2 : string) =
    //
    setNicProperties (Config.HeadendProvisionEnum.I2HD ||| Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "BackChannel" "setBackChannelNicProperties" "BackChannelNicProperties" (Path.Combine(Config.StateRoot, BACKCHANNEL_NIC_PROPERTIES_XML)) commandId ipAddress netmask gateway dns1 dns2
//
//
//
//
//
[<JobFactory("setTsInNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Set TS_In NIC Properties", "Set TS_In NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsInNicProperties (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("TS_In IP Address.", "")>] ipAddress : string)
        ([<JobFuncParameter("TS_In Netmask.", "")>] netmask : string)
        ([<JobFuncParameter("TS_In Gateway.", "")>] gateway : string)
        ([<JobFuncParameter("TS_In DNS 1 (Preferred Dns).", "")>] dns1 : string)
        ([<JobFuncParameter("TS_In DNS 2 (Alternate Dns).", "")>] dns2 : string) =
    //
    setNicProperties (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "TS_In" "setTsInNicProperties" "TsInNicProperties" (Path.Combine(Config.StateRoot, TS_IN_NIC_PROPERTIES_XML)) commandId ipAddress netmask gateway dns1 dns2
//
//
//
//
[<JobFactory("setTsOutNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Set TS_Out NIC Properties", "Set TS_Out NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsOutNicProperties (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("TS_Out IP Address.", "")>] ipAddress : string)
        ([<JobFuncParameter("TS_Out Netmask.", "")>] netmask : string)
        ([<JobFuncParameter("TS_Out Gateway.", "")>] gateway : string)
        ([<JobFuncParameter("TS_Out DNS 1 (Preferred Dns).", "")>] dns1 : string)
        ([<JobFuncParameter("TS_Out DNS 2 (Alternate Dns).", "")>] dns2 : string) =
    //
    setNicProperties (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "TS_Out" "setTsOutNicProperties" "TsOutNicProperties" (Path.Combine(Config.StateRoot, TS_OUT_NIC_PROPERTIES_XML)) commandId ipAddress netmask gateway dns1 dns2
//
//
//
[<JobFactory("setAlternateTsOutNicProperties", JobQueue.Command)>]
[<JobFactorySummary("Set Alternate_TS_Out NIC Properties", "Set Alternate_TS_Out NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setAlternateTsOutNicProperties (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Alternate_TS_Out IP Address.", "")>] ipAddress : string)
        ([<JobFuncParameter("Alternate_TS_Out Netmask.", "")>] netmask : string)
        ([<JobFuncParameter("Alternate_TS_Out Gateway.", "")>] gateway : string)
        ([<JobFuncParameter("Alternate_TS_Out DNS 1 (Preferred Dns).", "")>] dns1 : string)
        ([<JobFuncParameter("Alternate_TS_Out DNS 2 (Alternate Dns).", "")>] dns2 : string)
        ([<JobFuncParameter("Run SSH server, 0=Disable, 1=Enable (dflt 0).", "0")>] runSSHServer : string) =
    let propFile = Path.Combine(Config.StateRoot, ALT_TS_OUT_NIC_PROPERTIES_XML)
    let provType = Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD
    let nicName = "Alternate_TS_Out"
    let funcName = "setAlternateTsOutNicProperties"
    let xmlRoot = "AlternateTsOutNicProperties"
    //
    let responseDoc, root = createDocument xmlRoot
    let errorsNode = responseDoc.CreateElement("Errors")
    //
    let success =
        if not (isCorrectProvisionType provType) then
            let str = sprintf "%s function is not supported." funcName
            Log.Error str
            appendTextElementIgnore errorsNode "Error" str
            false
        elif String.IsNullOrEmpty(ipAddress) then
            //
            setDHCP nicName funcName errorsNode
        else
            setStaticIP nicName funcName ipAddress netmask gateway dns1 dns2 errorsNode
    //
    if errorsNode.ChildNodes.Count > 0 then root.AppendChild(errorsNode) |> ignore
    //
    if success then
        updateStateFileAlternate xmlRoot propFile ipAddress netmask gateway dns1 dns2 runSSHServer
        appendTextElementIgnore root "Info" "Set NIC properties completed."
    //
    //
    completeCommand commandId success responseDoc |> ignore
    responseDoc
//
//
//
//
//
//
//
//
//
[<JobFactory("setBackChannelNic", JobQueue.Command)>]
[<JobFactorySummary("Set BackChannel NIC", "Set BackChannel NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setBackChannelNic (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    setNic (Config.HeadendProvisionEnum.I2HD ||| Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "BackChannel" "setBackChannelNic" "BackChannelNicProperties" (Path.Combine(Config.StateRoot, BACKCHANNEL_NIC_PROPERTIES_XML)) commandId file
//
//
//
//
//
[<JobFactory("setTsInNic", JobQueue.Command)>]
[<JobFactorySummary("Set TS_In NIC", "Set TS_In NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsInNic (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    setNic (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "TS_In" "setTsInNic" "TsInNicProperties" (Path.Combine(Config.StateRoot, TS_IN_NIC_PROPERTIES_XML)) commandId file
//
//
//
//
//
[<JobFactory("setTsOutNic", JobQueue.Command)>]
[<JobFactorySummary("Set TS_Out NIC", "Set TS_Out NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsOutNic (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    setNic (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD) "TS_Out" "setTsOutNic" "TsOutNicProperties" (Path.Combine(Config.StateRoot, TS_OUT_NIC_PROPERTIES_XML)) commandId file
//
//
//
[<JobFactory("setAlternateTsOutNic", JobQueue.Command)>]
[<JobFactorySummary("Set Alternate_TS_Out NIC", "Set Alternate_TS_Out NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setAlternateTsOutNic (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    let propFile = Path.Combine(Config.StateRoot, ALT_TS_OUT_NIC_PROPERTIES_XML)
    let provType = Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD
    let nicName = "Alternate_TS_Out"
    let funcName = "setAlternateTsOutNic"
    let xmlRoot = "AlternateTsOutNicProperties"
    //
    let responseDoc, root = createDocument xmlRoot
    let errorsNode = responseDoc.CreateElement("Errors")
    //
    let mutable success = false
    let mutable ipAddress = ""
    let mutable netmask = ""
    let mutable gateway = ""
    let mutable dns1 = ""
    let mutable dns2 = ""
    let mutable runSSHServer = ""
    //
    if not (isCorrectProvisionType provType) then
        let str = sprintf "%s function is not supported." funcName
        Log.Error str
        appendTextElementIgnore errorsNode "Error" str
    elif not (File.Exists(file)) then
        let str = sprintf "Error executing %s job. The file '%s' does not exist." funcName file
        Log.Error str
        appendTextElementIgnore errorsNode "Error" str
    else
        //
        let configDoc = new XmlDocument()
        configDoc.Load(file)
        //
        if configDoc.SelectSingleNode(xmlRoot) <> null then
            //
            runSSHServer <- getElement (sprintf "%s/runSSHServer" xmlRoot) configDoc
            ipAddress <- getElement (sprintf "%s/ConfigIpAddress" xmlRoot) configDoc
            if String.IsNullOrEmpty(ipAddress) then
                //
                success <- setDHCP nicName funcName errorsNode
            else
                netmask <- getElement (sprintf "%s/ConfigNetmask" xmlRoot) configDoc
                gateway <- getElement (sprintf "%s/ConfigGateway" xmlRoot) configDoc
                dns1 <- getElement (sprintf "%s/ConfigDns1Address" xmlRoot) configDoc
                dns2 <- getElement (sprintf "%s/ConfigDns2Address" xmlRoot) configDoc
                //
                success <- setStaticIP nicName funcName ipAddress netmask gateway dns1 dns2 errorsNode
        else
            let str = sprintf "Error executing %s job. Invalid file '%s'." funcName file
            Log.Error str
            appendTextElementIgnore errorsNode "Error" str
    //
    if errorsNode.ChildNodes.Count > 0 then root.AppendChild(errorsNode) |> ignore
    //
    if success then
        updateStateFileAlternate xmlRoot propFile ipAddress netmask gateway dns1 dns2 runSSHServer
        appendTextElementIgnore root "Info" "Set NIC properties completed."
    //
    completeCommand commandId success responseDoc |> ignore
    responseDoc
//
//
//
//
//
[<JobFactory("setUtilityNic", JobQueue.Command)>]
[<JobFactorySummary("Set Utility NIC", "Set Utility NIC TCP/IP Properties using a configuration file. If you leave IP address empty, it will be set to DHCP.", JobCategory.I2HDConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setUtilityNic (context : JobContext)
        ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
        ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    setNic (Config.HeadendProvisionEnum.I2HD) "Utility" "setUtilityNic" "UtilityNicProperties" (Path.Combine(Config.StateRoot, UTILITY_PROPERTIES_XML)) commandId file
