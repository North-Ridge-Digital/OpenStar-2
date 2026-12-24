// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\I2ServiceJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.I2ServiceJobs

open System
open System.Diagnostics
open System.IO
open System.Xml
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.Util
open TWC.I2.WCF
open TWC.I2.JobFactory
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon





let private updaterConfigPath = Path.Combine(Config.ManagedConfigRoot, "TsiiConfigUpdater.xml")
let private SwDecoderConfigPath = Path.Combine(Config.ConfigRoot, "SwDecoderConfig.xml")

let private pipelineEncoderFile = "PipelineEncoder.cfg"
let private pipelineDecoderFile = "PipelineDecoder.cfg"


let private getDeviceNodeValue deviceType =
    if not (File.Exists(updaterConfigPath)) then
        None
    else
        let deviceNodePath = sprintf "TsiiConfigUpdater/DeviceType[@name='%s']" deviceType
        let updaterConfig = new XmlDocument()
        updaterConfig.Load(updaterConfigPath)
        Some (updaterConfig.SelectSingleNode(deviceNodePath))


let private appendError (parent : XmlNode) (text : string) =
    appendTextElementIgnore parent "Error" text
    Log.Error(text)


let private getDeviceNode (responseRoot : XmlNode) deviceType =
    match getDeviceNodeValue deviceType with
    | Some deviceNode ->
        if deviceNode = null then
            let error = sprintf "Error executing SetTsiiConfig job. %s device doesn't exist in config file" deviceType
            appendError responseRoot error
        toOption deviceNode
    | None ->
        appendError responseRoot "Error executing SetTsiiConfig job. Config file doesn't exist"
        None


let private executeProcess processPath file (responseRoot : XmlNode) deviceType =
    let psi = new ProcessStartInfo(CreateNoWindow = false,
                                   ErrorDialog = false,
                                   FileName = processPath,
                                   UseShellExecute = true,
                                   WorkingDirectory = Config.RootPath,
                                   Arguments = "\"" + file + "\"")





    try
            use updaterProcess = Process.Start(psi)
            updaterProcess.WaitForExit()
            Log.Info("SetTsiiConfig job with device ='{0}' exited with code {1}", deviceType, updaterProcess.ExitCode)
            updaterProcess.ExitCode = 0
    with ex ->
            let error = sprintf "Error executing SetTsiiConfig job with device ='%s': %s" deviceType (ex.ToString())
            appendError responseRoot error
            false





let private setConfig (responseRoot : XmlNode) file deviceType = function
    | None -> false
    | Some deviceNode ->
        //
        executeProcess (XmlUtil.GetAttr(deviceNode, "exe")) file responseRoot deviceType



let private isRebootNeeded = function
    | None -> false
    | Some deviceNode -> Boolean.Parse(XmlUtil.GetAttr(deviceNode, "reboot"))


let private getI2ProcessStatus () =
    let responseDoc = new XmlDocument()
    let tempFile = Toolbox.GetTempFileName(Config.VolatileRoot, "GetI2ProcessStatus")
    let success =
        //
        try
            let i2service : II2Service = createChannel Config.I2Service.RemotingUri
            i2service.WriteStatus(tempFile)
            responseDoc.Load(tempFile)
            true
        with e ->
            let root = responseDoc.AppendChild(responseDoc.CreateElement("GetI2ProcessStatusJob"))
            appendError root (sprintf "Exception occured while executing GetI2ProcessStatusJob: %s" e.Message)
            false

    File.Delete(tempFile)

    responseDoc, success


let generateCancelAllNowDoc presentationId =
    let startTime = DateTime.UtcNow.ToString("MM/dd/yyyy HH:mm:ss:00")
    let doc, root = createDocument "RenderControl"
    let node = appendElement root "CancelPlaylist"
    appendAttribute node "id" presentationId
    appendAttribute node "startTime" startTime

    doc

let private getRenderController (context : JobContext) =
    let success, value = context.QueueProperties.TryGetValue("RenderController")

    if success then
        value :?> IRenderController
    else
        Log.Info("establishing connection to RenderController...")
        let renderController : IRenderController = createChannel Config.RenderController.RemotingUri
        context.QueueProperties.Add("RenderController", renderController)
        renderController

let private sendRenderControlDocument (context : JobContext) path =
    try
        Log.Infof "SendRenderControlDoc(\"%s\")" path

        (getRenderController context).ProcessDoc(path)

    with e ->
        context.QueueProperties.Remove("RenderController") |> ignore
        Log.Errorf "error communicating with RenderController; %s" (e.ToString())
        reraise ()

let internal executeRenderControlDocument (context : JobContext) (id : string) (doc : XmlDocument) =
    let rcdDir = Path.Combine(Config.VolatileRoot, "RenderControlDocs")
    createDir rcdDir

    let tempFile = Toolbox.GetTempFileName(rcdDir, sprintf "presentation-%s" id, ".xml")
    doc.Save(tempFile)

    sendRenderControlDocument context tempFile



[<JobFactory("rebootStar", JobQueue.Command)>]
[<JobFactorySummary("Reboot", "Shutdown the I2 Service and reboot the local machine.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let rebootStarJob (context : JobContext)
                  ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement("RebootI2Service"))
    completeCommand commandId true doc |> ignore

    let i2service : II2Service = createChannel Config.I2Service.RemotingUri
    i2service.ShutdownAndRestartMachine()
    doc


[<JobFactory("restartI2Service", JobQueue.Command)>]
[<JobFactorySummary("Restart I2 Service", "Restart the processes managed by the I2 Service.")>]
let restartI2Service (context : JobContext)
                     ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement("RestartI2Service"))
    completeCommand commandId true doc |> ignore

    let i2service : II2Service = createChannel Config.I2Service.RemotingUri
    i2service.RestartProcesses()
    doc


[<JobFactory("restartProcess", JobQueue.Status)>]
[<JobFactorySummary("Restart Process", "Restarts a process managed by the I2 Service.")>]
let restartProcessJob (context : JobContext)
                      ([<JobFuncParameter("The name of the process to restart.", "")>] processName : string) =
    if processName = System.String.Empty then failwith "ProcessName required"


    (createChannel Config.I2Service.RemotingUri : II2Service).RestartProcess(processName)



[<JobFactory("getI2ProcessStatus", JobQueue.Command)>]
[<JobFactorySummary("Get I2Process Status", "Shows the status of processes managed by the I2 Service. Leave File parameter empty.")>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let getI2ProcessStatusJob (context : JobContext)
                          ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    let responseDoc, success = getI2ProcessStatus ()

    completeCommand commandId success responseDoc


[<JobFactory("setTsiiConfig", JobQueue.Command)>]
[<JobFactorySummary("Set Tsii Config", "Set Tsii Config", JobCategory.I2HDConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsiiConfigJob (context : JobContext)
                     ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                     ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string)
                     ([<JobFuncParameter("Device Type.", "")>] deviceType : string) =

    let responseDoc, root = createDocument "SetTsiiConfig"

    let mutable success = false
    let mutable deviceNode = None

    if not (isCorrectProvisionType Config.HeadendProvisionEnum.I2HD) then
        let error = sprintf "%s setTsiiConfigJob function is not supported." deviceType
        Log.Error(error)
        appendTextElementIgnore root "Error" error
    else
        deviceNode <- getDeviceNode root deviceType
        success <- setConfig root file deviceType deviceNode

    completeCommand commandId success responseDoc |> ignore

    if success && (isRebootNeeded deviceNode) then

        (createChannel Config.I2Service.RemotingUri : II2Service).ShutdownAndRestartMachine()

    responseDoc


let private setConfigFromText (context : JobContext) (fileContents : string) (configType : string) =
    let tempFile = Toolbox.GetTempFileName(Config.VolatileRoot, configType + "TsiiConfig")
    File.WriteAllText(tempFile, fileContents)
    setTsiiConfigJob context "" tempFile configType






[<JobFactory("setTsiiEncoderConfig", JobQueue.Command)>]
[<JobFactorySummary("Set Tsii Encoder Config", "Sends config values to configure Encoder Board", JobCategory.I2HDConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsiiEncoderConfig (context : JobContext)
                         ([<JobFuncParameter("BOARD_TYPE", "1", true)>]
                          boardType : string)
                         ([<JobFuncParameter("BRD_IP_GATEWAY, in the form of ip", "")>]
                          boardIpGateway : string)
                         ([<JobFuncParameter("BRD_IP_BROADCAST, in the form of ip", "")>]
                          boardIpBroadcast : string)
                         ([<JobFuncParameter("BRD_IP_MASK, ex.(255.255.252.0)", "")>]
                          boardIpMask : string)
                         ([<JobFuncParameter("BRD_IP_ADDR, in the form of ip", "")>]
                          boardIpAddress : string)
                         ([<JobFuncParameter("BRD_IP_TYPE, either 'static' or 'dynamic'", "")>]
                          boardIpType : string)
                         ([<JobFuncParameter("UDP_OUT, in the form 'udp:[ip address]:port'", "")>]
                          udpOut : string)
                         ([<JobFuncParameter("TSTORM_ENC_TTL (dflt 10)", "10")>]
                          tStormEncoderTTL : string)
                         ([<JobFuncParameter("TSTORM_ENC_AUD_DELAY (dflt -3920)", "-3920")>]
                          tStormEncoderAudDelay : string)
                         ([<JobFuncParameter("TSTORM_ENC_TSRATE (dflt 15000000)", "15000000")>]
                          tStormEncoderTSRate : string)
                         ([<JobFuncParameter("TSTORM_ENC_AUD_PID (dflt 33)", "33")>]
                          tStormEncoderAudPid : string)
                         ([<JobFuncParameter("TSTORM_ENC_VID_PID (dflt 32)", "32")>]
                          tStormEncoderVidPid : string)
                         ([<JobFuncParameter("TSTORM_ENC_PMT_PID (dflt 31)", "31")>]
                          tStormEncoderPmtPid : string)
                         ([<JobFuncParameter("TSTORM_ENC_DPI_PID (dflt 220)", "220")>]
                          tStormEncoderDpiPid : string) =



    setConfigFromText context
        ("<encoderConfig> \r\n      <key name=\"BOARD_TYPE\">1</key> \r\n      <key name=\"TSTORM_ENC_PMT_PID\">" + tStormEncoderPmtPid + "</key> \r\n      <key name=\"TSTORM_ENC_VID_PID\">" + tStormEncoderVidPid + "</key> \r\n      <key name=\"TSTORM_ENC_AUD_PID\">" + tStormEncoderAudPid + "</key>\r\n      <key name=\"TSTORM_ENC_DPI_PID\">" + tStormEncoderDpiPid + "</key> \r\n      <key name=\"TSTORM_ENC_TSRATE\">" + tStormEncoderTSRate + "</key> \r\n      <key name=\"TSTORM_ENC_AUD_DELAY\">" + tStormEncoderAudDelay + "</key> \r\n      <key name=\"TSTORM_ENC_TTL\">" + tStormEncoderTTL + "</key> \r\n      <key name=\"UDP_OUT\">" + udpOut + "</key> \r\n      <key name=\"BRD_IP_TYPE\">" + boardIpType + "</key> \r\n      <key name=\"BRD_IP_ADDR\">" + boardIpAddress + "</key> \r\n      <key name=\"BRD_IP_MASK\">" + boardIpMask + "</key> \r\n      <key name=\"BRD_IP_BROADCAST\">" + boardIpBroadcast + "</key> \r\n      <key name=\"BRD_IP_GATEWAY\">" + boardIpGateway + "</key>\r\n       \r\n    </encoderConfig>")
        "encoder"


















// INFERRED: the configuration text is written with \r\n escapes on one line; the PDB has one sequence point per body,
// so whether the original used a multi-line literal is not recoverable (string values are exact).
[<JobFactory("setTsiiDecoderConfig", JobQueue.Command)>]
[<JobFactorySummary("Set Tsii Decoder Config", "Sends config values to configure Decoder Board", JobCategory.I2HDConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setTsiiDecoderConfig (context : JobContext)
                         ([<JobFuncParameter("BOARD_TYPE", "0", true)>] boardType : string)
                         ([<JobFuncParameter("UDP_SRC_ADDR, in the form of ip", "")>] udpSrcAddress : string)
                         ([<JobFuncParameter("BRD_IP_GATEWAY, in the form of ip", "")>] boardIpGateway : string)
                         ([<JobFuncParameter("BRD_IP_BROADCAST, in the form of ip", "")>] boardIpBroadcast : string)
                         ([<JobFuncParameter("BRD_IP_MASK, in the form of ip", "")>] boardIpMask : string)
                         ([<JobFuncParameter("BRD_IP_ADDR, in the form of ip", "")>] boardIpAddress : string)
                         ([<JobFuncParameter("BRD_IP_TYPE, either 'static' or 'dynamic'", "")>] boardIpType : string)
                         ([<JobFuncParameter("UDP_IN, in the form 'udp:[ip address]:port'", "")>] udpIn : string)
                         ([<JobFuncParameter("TSTORM_DFLT_BKG_VID_SRC (dflt 2)", "2")>] tStormDfltBKGVideoSrc : string)
                         ([<JobFuncParameter("TSTORM_ONL_DEC_DAT_PID (dflt 1561)", "1561")>] tStormOnlineDecoderDATPid : string)
                         ([<JobFuncParameter("TSTORM_ONL_DEC_PCR_PID (dflt 208)", "208")>] tStormOnlineDecoderPCRPid : string)
                         ([<JobFuncParameter("TSTORM_ONL_DEC_VID_PID (dflt 208)", "208")>] tStormOnlineDecoderVideoPid : string)
                         ([<JobFuncParameter("TSTORM_ONL_DEC_AUD_PID (dflt 210)", "210")>] tStormOnlineDecoderAudioPid : string)
                         ([<JobFuncParameter("TSTORM_ONL_DEC_DPI_PID (dflt 220)", "220")>] tStormOnlineDecoderDPIPid : string) =

    setConfigFromText context
        ("<decoderConfig> \r\n      <key name=\"BOARD_TYPE\">0</key> \r\n      <key name=\"TSTORM_ONL_DEC_AUD_PID\">" + tStormOnlineDecoderAudioPid + "</key> \r\n      <key name=\"TSTORM_ONL_DEC_VID_PID\">" + tStormOnlineDecoderVideoPid + "</key> \r\n      <key name=\"TSTORM_ONL_DEC_PCR_PID\">" + tStormOnlineDecoderPCRPid + "</key> \r\n      <key name=\"TSTORM_ONL_DEC_DAT_PID\">" + tStormOnlineDecoderDATPid + "</key>\r\n      <key name=\"TSTORM_ONL_DEC_DPI_PID\">" + tStormOnlineDecoderDPIPid + "</key> \r\n      <key name=\"TSTORM_DFLT_BKG_VID_SRC\">" + tStormDfltBKGVideoSrc + "</key> \r\n      <key name=\"UDP_IN\">" + udpIn + "</key> \r\n      <key name=\"BRD_IP_TYPE\">" + boardIpType + "</key> \r\n      <key name=\"BRD_IP_ADDR\">" + boardIpAddress + "</key> \r\n      <key name=\"BRD_IP_MASK\">" + boardIpMask + "</key> \r\n      <key name=\"BRD_IP_BROADCAST\">" + boardIpBroadcast + "</key> \r\n      <key name=\"BRD_IP_GATEWAY\">" + boardIpGateway + "</key> \r\n      <key name=\"UDP_SRC_ADDR\">" + udpSrcAddress + "</key> \r\n    </decoderConfig>")
        "decoder"
let appendTextValue (str : byref<string>) (name : string) (value : string) =
    if str = null then str <- ""
    if not (System.String.IsNullOrEmpty value) then str <- str + name + "=" + value + "\r\n"

let appendElementValue (str : byref<string>) (name : string) (doc : XmlDocument) (nodePath : string) =
    let node = doc.SelectSingleNode(nodePath)
    if node <> null then appendTextValue &str name node.InnerText


[<JobFactory("setPipelineEncoderConfig", JobQueue.Command)>]
[<JobFactorySummary("Set Pipeline Encoder Config", "Sends config values from a file to configure Encoder", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setPipelineEncoderConfig (context : JobContext)
                             ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                             ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =

    let responseDoc, root = createDocument "SetPipelineEncoderConfig"

    let mutable error = ""
    let mutable success = false

    if not (isCorrectProvisionType (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD)) then
        error <- "setPipelineEncoderConfig function is not supported."
    elif not (Directory.Exists(Config.PipelineRoot)) then
        error <- sprintf "Error executing setPipelineEncoderConfig job. The directory '%s' does not exist." Config.PipelineRoot
    elif not (File.Exists(file)) then
        error <- sprintf "Error executing setPipelineEncoderConfig job. The file '%s' does not exist." file
    else
        let configDoc = new XmlDocument()
        configDoc.Load(file)

        if configDoc.SelectSingleNode("EncoderConfig") <> null then

            let mutable str = ""

            appendElementValue &str "--encoutpmtpid" configDoc "EncoderConfig/pipelineEncoderPmtPid"
            appendElementValue &str "--encoutvidpid" configDoc "EncoderConfig/pipelineEncoderVidPid"
            appendElementValue &str "--encoutaudpid" configDoc "EncoderConfig/pipelineEncoderAudPid"
            appendElementValue &str "--encouttotbps" configDoc "EncoderConfig/pipelineEncoderTSRate"
            appendElementValue &str "--encoutttl" configDoc "EncoderConfig/pipelineEncoderTTL"
            appendElementValue &str "--encout" configDoc "EncoderConfig/udpOut"
            appendElementValue &str "--videofmt" configDoc "EncoderConfig/videofmt"
            appendElementValue &str "--encoutvidbps" configDoc "EncoderConfig/encOutVidBps"
            appendElementValue &str "--encoutvidbpshd" configDoc "EncoderConfig/encOutVidBpsHd"
            appendElementValue &str "--encoutvidpidhd" configDoc "EncoderConfig/encOutVidPidHd"
            appendElementValue &str "--encoutaudpidhd" configDoc "EncoderConfig/encOutAudPidHd"
            appendElementValue &str "--encoutpgm" configDoc "EncoderConfig/encOutPgm"
            appendElementValue &str "--encoutpgmhd" configDoc "EncoderConfig/encOutPgmHd"
            appendElementValue &str "--dolbycert" configDoc "EncoderConfig/dolbyCert"
            appendElementValue &str "--emaudbsmod" configDoc "EncoderConfig/emaudbsmod"
            appendElementValue &str "--emaudlang" configDoc "EncoderConfig/emaudlang"
            appendElementValue &str "--encoutemaudpid" configDoc "EncoderConfig/encoutemaudpid"


            let keyNodes = configDoc.SelectNodes("EncoderConfig/key")
            if keyNodes <> null then
                let str2 = ref ""
                keyNodes
                |> Seq.cast<XmlNode>
                |> Seq.iter (fun keyNode -> let name = keyNode.Attributes.["name"].Value
                                            if name <> null then
                                                let mutable str3 = !str2
                                                appendTextValue &str3 ("--" + name) keyNode.InnerText
                                                str2 := str3)
                str <- str + !str2

            File.WriteAllText(Path.Combine(Config.PipelineRoot, pipelineEncoderFile), str)
            appendTextElementIgnore root "Info" "Encoder parameters have been saved."
            success <- true

        else
            error <- sprintf "Error executing setPipelineEncoderConfig job. Invalid encoder file '%s'." file

    if success = false then
        Log.Error(error)
        appendTextElementIgnore root "Error" error

    completeCommand commandId success responseDoc


[<JobFactory("setPipelineDecoderConfig", JobQueue.Command)>]
[<JobFactorySummary("Set Pipeline Decoder Config", "Sends config values from a file to configure Decoder", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setPipelineDecoderConfig (context : JobContext)
                             ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                             ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =

    let responseDoc, root = createDocument "SetPipelineDecoderConfig"

    let mutable error = ""
    let mutable success = false

    if not (isCorrectProvisionType (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD)) then
        error <- "setPipelineDecoderConfig function is not supported."
    elif not (Directory.Exists(Config.PipelineRoot)) then
        error <- sprintf "Error executing setPipelineDecoderConfig job. The directory '%s' does not exist." Config.PipelineRoot
    elif not (File.Exists(file)) then
        error <- sprintf "Error executing setPipelineDecoderConfig job. The file '%s' does not exist." file
    else
        let configDoc = new XmlDocument()
        configDoc.Load(file)

        if configDoc.SelectSingleNode("DecoderConfig") <> null then

            let mutable str = ""

            appendElementValue &str "--bcstpgm" configDoc "DecoderConfig/pipelineDecoderProgramNumber"
            appendElementValue &str "--bcstinvidpid" configDoc "DecoderConfig/pipelineDecoderVideoPid"
            appendElementValue &str "--bcstinaudpid" configDoc "DecoderConfig/pipelineDecoderAudioPid"
            appendElementValue &str "--twcdatapid" configDoc "DecoderConfig/pipelineDecoderDATPid"
            appendElementValue &str "--nielsensupport" configDoc "DecoderConfig/enableNielsenSupport"
            appendElementValue &str "--nielsenmodedef" configDoc "DecoderConfig/defaultNielsenMode"
            appendElementValue &str "--nielsensiddef" configDoc "DecoderConfig/defaultNielsenSid"
            appendElementValue &str "--dpiin" configDoc "DecoderConfig/dpiin"
            appendElementValue &str "--cirrus" configDoc "DecoderConfig/enableCompositeOut"
            appendElementValue &str "--dpigpi" configDoc "DecoderConfig/dpiGpi"
            appendElementValue &str "--bcstin" configDoc "DecoderConfig/udpIn"
            appendElementValue &str "--bcstinsrc" configDoc "DecoderConfig/udpSrcAddress"
            appendElementValue &str "--h264" configDoc "DecoderConfig/h264"
            appendElementValue &str "--dpiopts" configDoc "DecoderConfig/dpiOpts"
            appendElementValue &str "--dpidur" configDoc "DecoderConfig/dpiDur"
            appendElementValue &str "--nielsensidhd" configDoc "DecoderConfig/NielsenSidHd"
            appendElementValue &str "--nielsensidanf" configDoc "DecoderConfig/anfNielsenSid"

            let keyNodes = configDoc.SelectNodes("DecoderConfig/key")
            if keyNodes <> null then
                let str2 = ref ""
                keyNodes
                |> Seq.cast<XmlNode>
                |> Seq.iter (fun keyNode -> let name = keyNode.Attributes.["name"].Value
                                            if name <> null then
                                                let mutable str3 = !str2
                                                appendTextValue &str3 ("--" + name) keyNode.InnerText
                                                str2 := str3)
                str <- str + !str2

            File.WriteAllText(Path.Combine(Config.PipelineRoot, pipelineDecoderFile), str)
            appendTextElementIgnore root "Info" "Decoder parameters have been saved."
            success <- true
        else
            error <- sprintf "Error executing setPipelineDecoderConfig job. Invalid decoder file '%s'." file

    if success = false then
        Log.Error(error)
        appendTextElementIgnore root "Error" error

    completeCommand commandId success responseDoc


[<JobFactory("setPipelineEncoderParameters", JobQueue.Command)>]
[<JobFactorySummary("Set Pipeline Encoder Parameters", "Sends config values to configure Encoder", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setPipelineEncoderParameters (context : JobContext)
                                 ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                                 ([<JobFuncParameter("Encoder output PMT PID (dflt 31)", "31")>] pipelineEncoderPmtPid : string)
                                 ([<JobFuncParameter("Encoder output video PID (dflt 32)", "32")>] pipelineEncoderVidPid : string)
                                 ([<JobFuncParameter("Encoder output audio PID (dflt 33)", "33")>] pipelineEncoderAudPid : string)
                                 ([<JobFuncParameter("Encoder output total bits/sec, valid range: 3.0 to 9.0 MBps (dflt 4500000)", "4500000")>] pipelineEncoderTSRate : string)
                                 ([<JobFuncParameter("Encoder multicast output mc-ttl (dflt 16)", "16")>] pipelineEncoderTTL : string)
                                 ([<JobFuncParameter("Encoder output, in the form of 'udp:[ip address]:port'", "")>] udpOut : string)
                                 ([<JobFuncParameter("Video Format Option", "")>] videoFmt : string)
                                 ([<JobFuncParameter("SD Encoder ES bps", "")>] encOutVidBps : string)
                                 ([<JobFuncParameter("HD Encoder ES bps", "")>] encOutVidBpsHd : string)
                                 ([<JobFuncParameter("HD Video PID", "48")>] encOutVidPidHd : string)
                                 ([<JobFuncParameter("HD Audio PID", "49")>] encOutAudPidHd : string)
                                 ([<JobFuncParameter("SD Program number", "1")>] encOutPgm : string)
                                 ([<JobFuncParameter("HD Program number", "2")>] encOutPgmHd : string)
                                 ([<JobFuncParameter("Certified Dolby", "-1")>] dolbyCert : string) =





    let mutable str = ""

    appendTextValue &str "--encoutpmtpid" pipelineEncoderPmtPid
    appendTextValue &str "--encoutvidpid" pipelineEncoderVidPid
    appendTextValue &str "--encoutaudpid" pipelineEncoderAudPid
    appendTextValue &str "--encouttotbps" pipelineEncoderTSRate
    appendTextValue &str "--encoutttl" pipelineEncoderTTL
    appendTextValue &str "--encout" udpOut
    appendTextValue &str "--videofmt" videoFmt
    appendTextValue &str "--encoutvidbps" encOutVidBps
    appendTextValue &str "--encoutvidbpshd" encOutVidBpsHd
    appendTextValue &str "--encoutvidpidhd" encOutVidPidHd
    appendTextValue &str "--encoutaudpidhd" encOutAudPidHd
    appendTextValue &str "--encoutpgm" encOutPgm
    appendTextValue &str "--encoutpgmhd" encOutPgmHd
    appendTextValue &str "--dolbycert" dolbyCert

    let responseDoc, root = createDocument "setPipelineEncoderParameters"

    let mutable error = ""
    let mutable success = false

    if not (isCorrectProvisionType (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD)) then
        error <- "setPipelineEncoderParameters function is not supported."
    elif not (Directory.Exists(Config.PipelineRoot)) then
        error <- sprintf "Error executing setPipelineEncoderParameters job. The directory '%s' does not exist." Config.PipelineRoot
    else
        File.WriteAllText(Path.Combine(Config.PipelineRoot, pipelineEncoderFile), str)
        appendTextElementIgnore root "Info" "Encoder parameters have been saved."
        success <- true

    if success = false then
        Log.Error(error)
        appendTextElementIgnore root "Error" error

    completeCommand commandId success responseDoc


[<JobFactory("setPipelineDecoderParameters", JobQueue.Command)>]
[<JobFactorySummary("Set Pipeline Decoder Parameters", "Sends config values to configure Decoder", JobCategory.I2JRConfiguration)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setPipelineDecoderParameters (context : JobContext)
                                 ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                                 ([<JobFuncParameter("MPEG program number, valid range: 1 to 255", "2")>] pipelineDecoderProgramNumber : string)
                                 ([<JobFuncParameter("Decoder input video PID (dflt 0)", "0")>] pipelineDecoderVideoPid : string)
                                 ([<JobFuncParameter("Decoder input audio PID (dflt 0)", "0")>] pipelineDecoderAudioPid : string)
                                 ([<JobFuncParameter("TWC UDP data PID, -1 to disable (dflt 1561)", "1561")>] pipelineDecoderDATPid : string)
                                 ([<JobFuncParameter("Enable Nielsen Support (dflt 0)", "0")>] enableNielsenSupport : string)
                                 ([<JobFuncParameter("Default Nielsen Mode (dflt 3)", "3")>] defaultNielsenMode : string)
                                 ([<JobFuncParameter("Default Nielsen SID", "")>] defaultNielsenSid : string)
                                 ([<JobFuncParameter("DPI PID list, contains 0 to 8 PIDs, separated by colons, e.g. '50:51:52:220:221:260:261:262'", "")>] dpiPidList : string)
                                 ([<JobFuncParameter("Enable output to Cirrus, 1=Enable (dflt 1)", "1")>] enableCompositeOut : string)
                                 ([<JobFuncParameter("DPI PID for GPI, this PID is selected from the DPI PID list", "0")>] gpiPid : string)
                                 ([<JobFuncParameter("Broadcast input, in the form of 'udp:[ip address]:port'", "")>] udpIn : string)
                                 ([<JobFuncParameter("Broadcast input source IP, in the form of IP address", "")>] udpSrcAddress : string)
                                 ([<JobFuncParameter("Input is h.264 (1 for h.264, 0 for MPEG)", "0")>] h264 : string)
                                 ([<JobFuncParameter("DPI options", "0")>] dpiOpts : string)
                                 ([<JobFuncParameter("DPI default duration (secs)", "60")>] dpiDur : string)
                                 ([<JobFuncParameter("HD Nielsen SID (SD/PC,<sid>,<check>)", "FD,3601,CZ")>] nielsenSidHd : string)
                                 ([<JobFuncParameter("Nielsen SID for ANF (SD/PC,<sid>,<check>)", "FD,2271,VB")>] anfNielsenSid : string) =






    let mutable str = ""

    appendTextValue &str "--bcstpgm" pipelineDecoderProgramNumber
    appendTextValue &str "--bcstinvidpid" pipelineDecoderVideoPid
    appendTextValue &str "--bcstinaudpid" pipelineDecoderAudioPid
    appendTextValue &str "--twcdatapid" pipelineDecoderDATPid
    appendTextValue &str "--nielsensupport" enableNielsenSupport
    appendTextValue &str "--nielsenmodedef" defaultNielsenMode
    appendTextValue &str "--nielsensiddef" defaultNielsenSid
    appendTextValue &str "--dpiin" dpiPidList
    appendTextValue &str "--cirrus" enableCompositeOut
    appendTextValue &str "--dpigpi" gpiPid
    appendTextValue &str "--bcstin" udpIn
    appendTextValue &str "--bcstinsrc" udpSrcAddress
    appendTextValue &str "--h264" h264
    appendTextValue &str "--dpiopts" dpiOpts
    appendTextValue &str "--dpidur" dpiDur
    appendTextValue &str "--nielsensidhd" nielsenSidHd
    appendTextValue &str "--nielsensidanf" anfNielsenSid

    let responseDoc, root = createDocument "setPipelineDecoderParameters"

    let mutable error = ""
    let mutable success = false

    if not (isCorrectProvisionType (Config.HeadendProvisionEnum.I2JR ||| Config.HeadendProvisionEnum.I2XD)) then
        error <- "setPipelineDecoderParameters function is not supported."
    elif not (Directory.Exists(Config.PipelineRoot)) then
        error <- sprintf "Error executing setPipelineDecoderParameters job. The directory '%s' does not exist." Config.PipelineRoot
    else
        File.WriteAllText(Path.Combine(Config.PipelineRoot, pipelineDecoderFile), str)
        appendTextElementIgnore root "Info" "Decoder parameters have been saved."
        success <- true

    if success = false then
        Log.Error(error)
        appendTextElementIgnore root "Error" error

    completeCommand commandId success responseDoc


[<JobFactory("setAdDecisionData", JobQueue.Command)>]
[<JobFactorySummary("Set Ad Decision Data", "Stores Ad Decision Data.")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setAdDecisionData (context : JobContext)
                      ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                      ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =

    let responseDoc, root = createDocument "setAdDecisionData"

    try

        StoreData.storeData context file
        appendTextElementIgnore root "Info" "Completed."

    with
        | ex ->
            appendTextElementIgnore root "Error" (ex.ToString())
            completeCommand commandId false responseDoc |> ignore

    responseDoc


[<JobFactory("setSWDecoderConfig", JobQueue.Command)>]
[<JobFactorySummary("Set Software Decoder Configuration", "Set software decoder configuration settings using a file.")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setSWDecoderConfig (context : JobContext)
                       ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                       ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =

    let responseDoc, root = createDocument "SwDecoderConfig"

    let mutable error = ""
    let mutable success = false

    if not (File.Exists(file)) then
        error <- sprintf "Error executing setSWDecoderConfig job. The file '%s' does not exist." file
    else
        try

            let configDoc = new XmlDocument()
            configDoc.Load(file)

            if configDoc.SelectSingleNode("SwDecoderConfig") <> null then

                if not (Directory.Exists(Config.ConfigRoot)) then
                    Directory.CreateDirectory(Config.ConfigRoot) |> ignore

                File.Copy(file, SwDecoderConfigPath, true)
                Log.Info("Received software decoder configuration.")

                appendTextElementIgnore root "Info" "Software decoder configuration has been saved."

                success <- true

            else
                error <- sprintf "Error executing setSWDecoderConfig job. Invalid configuration file '%s'." file

        with
            | ex -> error <- sprintf "Error executing setSWDecoderConfig job. Exception: '%s'." ex.Message

    if success = false then
        Log.Error(error)
        appendTextElementIgnore root "Error" error

    completeCommand commandId success responseDoc


let private executeIRDProcess (file : string) =
    let psi = new ProcessStartInfo(CreateNoWindow = false,
                                   ErrorDialog = false,
                                   UseShellExecute = false,
                                   WorkingDirectory = Path.Combine(Config.RootPath, "IRD"),
                                   FileName = file,
                                   RedirectStandardOutput = true)




    Log.Debug("Config.RootPath = " + Config.RootPath)
    Log.Debug("file = " + file)


    try
            use irdProcess = Process.Start(psi)
            let giveUp = System.DateTime.Now.AddSeconds(15.0)

            let output = irdProcess.StandardOutput.ReadToEnd()
            let mutable exited = irdProcess.WaitForExit(250)
            while not exited && DateTime.Now < giveUp do
                exited <- irdProcess.WaitForExit(250)
            if exited then
                Log.Info("IRDInstaller exited with file ='{0}' exited with code {1}", file, irdProcess.ExitCode)
                output
            else
               irdProcess.Kill()
               Log.Error("IRDInstaller with file ='{0}' did not terminate", file)
               output
    with ex ->
            let error = String.Format("Error executing IRDInstaller with file ='{0}': {1}", file, ex.Message)
            Log.Error(error)
            error


[<JobFactory("configureIRD", JobQueue.Command)>]
[<JobFactorySummary("Configure IRD", "Configure the IRD", JobCategory.Undefined)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let configureIRDJob (context : JobContext)
                    ([<JobFuncParameter("File to use", "", true, "SelectFile:..\\..\\..\\..\\..\\..\\IrdInstaller\\InstallFiles:*.bat:.\\IRD")>]
                     file : string) =



    executeIRDProcess (Path.Combine(Config.RootPath, file))
