// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\AlternateNetworkFeed.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.AlternateNetworkFeed

open System
open System.IO
open System.Xml
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.I2.JobFactory
open TWC.I2.Common
open TWC.SE.Util
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon
open TWC.I2.FS.StoreData
open TWC.I2.FS.I2ServiceJobs

let GetPath (basePath : string) (filename : string) =
    try
        Path.Combine(basePath, filename)
    with ex ->
        let error = sprintf "GetPath: Exception: '%s'." ex.Message
        Log.Error(error)
        failwith error


let private ANFFlagsPath = GetPath Config.DataRecordDescriptorsRoot "ANFFlags.xml"
let private ANFRecordPath = GetPath Config.DataRecordDescriptorsRoot "ANFRecord.xml"
let private ANFConfigPath = GetPath Config.ConfigRoot "ANFConfig.xml"




let private localSevereState context =
    use dal = new DataAccessLayer ()
    let nextRecord = dal.Get (RECORDTYPE_ANFFLAGS, KEY_ANFCurrent)

    if nextRecord <> null then
        getElement "ANFFlags/LocalSevereEnabled" nextRecord
    else
        "false"


let private loadConfigDoc () =
    let configDoc = XmlDocument ()

    try
        configDoc.Load(ANFConfigPath)

        if configDoc.SelectSingleNode("ANFConfig") = null then
            let error = sprintf "Error in loadConfigDoc: Invalid configuration file '%s'." ANFConfigPath
            failwith error
    with ex ->
                Log.Error(sprintf "loadConfigDoc: Exception: '%s'." ex.Message)

    configDoc


let private useProgramSwitching =
    let mutable bProgramSwitching = false

    try
        let configDoc = loadConfigDoc()
        let programSwitching = getElement "ANFConfig/ProgramSwitching" configDoc

        if not (Boolean.TryParse(programSwitching, &bProgramSwitching)) then
            bProgramSwitching <- false
    with ex ->
            // INFERRED: comments in this file are not from the original; the 7.4.5 log text names getANFConfig
            Log.Error(sprintf "getANFConfig: Exception: '%s'." ex.Message)
            reraise ()

    bProgramSwitching



let private getANFConfig () =
    let mutable bEnableANF = false
    let mutable iPrimaryChannel = 0
    let mutable bProgramSwitching = false
    let mutable bIRDWriteAccess = false
    let mutable bIRDReadAccess = false
    let mutable primaryChannel = ""
    let mutable irdModel = ""
    let mutable ipAddress = ""

    try
        if not (System.IO.File.Exists(ANFConfigPath)) then
            failwith (sprintf "The file '%s' does not exist." ANFConfigPath)

        let configDoc = loadConfigDoc()
        let enableANF = getElement "ANFConfig/EnableANF" configDoc
        let programSwitching = getElement "ANFConfig/ProgramSwitching" configDoc
        let irdWriteAccess = getElement "ANFConfig/IRDWriteAccess" configDoc
        let irdReadAccess = getElement "ANFConfig/IRDReadAccess" configDoc
        primaryChannel <- getElement "ANFConfig/PrimaryChannel" configDoc
        irdModel <- getElement "ANFConfig/IRDModel" configDoc
        ipAddress <- getElement "ANFConfig/IpAddress" configDoc

        if not (Boolean.TryParse(enableANF, &bEnableANF)) then
            failwith "EnableANF Not a valid boolean"
        if not (Int32.TryParse(primaryChannel, &iPrimaryChannel)) then
            failwith "PrimaryChannel Not a valid integer"
        if not (Boolean.TryParse(irdWriteAccess, &bIRDWriteAccess)) then
            failwith "IRDWriteAccess Not a valid boolean"
        if not (Boolean.TryParse(irdReadAccess, &bIRDReadAccess)) then
            failwith "IRDReadAccess Not a valid boolean"
        if not (Boolean.TryParse(programSwitching, &bProgramSwitching)) then
            bProgramSwitching <- false
    with ex ->
                Log.Error(sprintf "getANFConfig: Exception: '%s'." ex.Message)

    (bEnableANF, bProgramSwitching, iPrimaryChannel, primaryChannel, irdModel, ipAddress, bIRDWriteAccess, bIRDReadAccess)


let private isImmediate (dateTime : string) =
    0 = DateTime.SpecifyKind(DateTime.Parse(dateTime), DateTimeKind.Utc)
                .CompareTo(DateTime.MinValue)





let private (|Equals|_|) expected actual =
    if actual = expected then Some() else None





let private channelIsAlreadySwitched dateTime channel ipAddress =
    let dtNow = System.DateTime.Now
    let dateTimeUtc = System.DateTime.SpecifyKind(System.DateTime.Parse(dateTime), System.DateTimeKind.Utc)
    let dateTimeLocal = dateTimeUtc.ToLocalTime()
    let TimeTillSwitch = dateTimeLocal.Subtract(dtNow)

    if TimeTillSwitch.Minutes > 0 then
        Log.Info(sprintf "channelIsAlreadySwitched: %d minutes left until ANF scheduled switch to channel %d"
                     TimeTillSwitch.Minutes channel)
        false
    else
        let currentChannel = AltFeed.GetCurrentChannel(ipAddress)
        match currentChannel with
        | Equals -1 ->
                failwith "channelIsAlreadySwitched: Unable to determine current channel on IRD."
        | Equals channel ->
                Log.Info(sprintf "channelIsAlreadySwitched: IRD Current Channel %d" currentChannel)
                true
        | _ ->
                Log.Info(sprintf "channelIsAlreadySwitched: Incorrect Channel %d, should be %d" currentChannel channel)
                false


let private getProgramDesc decoderProgram =
    match decoderProgram with
    | "0" ->
        "Primary program"
    | "1" ->
        "Alternate Program"
    | _ ->
        sprintf "Unknown Program '%s'" decoderProgram





let private programIsAlreadySwitched dateTime decoderProgram =
    let dtNow = System.DateTime.Now
    let dateTimeUtc = System.DateTime.SpecifyKind(System.DateTime.Parse(dateTime), System.DateTimeKind.Utc)
    let dateTimeLocal = dateTimeUtc.ToLocalTime()
    let TimeTillSwitch = dateTimeLocal.Subtract(dtNow)
    let programDescription = getProgramDesc decoderProgram

    if TimeTillSwitch.Minutes > 0 then
        Log.Info(sprintf "programIsAlreadySwitched: %d minutes left until ANF scheduled switch to %s"
                     TimeTillSwitch.Minutes programDescription)
        false
    else
        let iDecoderProgram = int(decoderProgram)
        match ProgramSwitcher.CurrentProgram with
        | Equals iDecoderProgram ->
                Log.Debug(sprintf "programIsAlreadySwitched: Current Program %s" programDescription)
                true
        | _ ->
                false


let private generateANFRecordXML recordType key channel decoderProgram dateTime commandID presentationID =
    let doc, rootNode = createDocument "Data"

    let level2Node = rootNode.AppendChild(doc.CreateElement(recordType))

    appendTextElementIgnore level2Node "Key" key
    appendTextElementIgnore level2Node "ChannelNumber" channel
    appendTextElementIgnore level2Node "Program" decoderProgram
    appendTextElementIgnore level2Node "DateTime" dateTime
    appendTextElementIgnore level2Node "CommandID" commandID
    appendTextElementIgnore level2Node "PresentationID" presentationID
    doc, rootNode


let private generateANFFlagsXML recordType key localSevereEnabled displayMode suppressionEnabled procTm =
    let doc, rootNode = createDocument "Data"

    let level2Node = rootNode.AppendChild(doc.CreateElement(recordType))

    appendTextElementIgnore level2Node "Key" key
    appendTextElementIgnore level2Node "LocalSevereEnabled" localSevereEnabled
    appendTextElementIgnore level2Node "DisplayMode" displayMode
    appendTextElementIgnore level2Node "SuppressionEnabled" suppressionEnabled
    appendTextElementIgnore level2Node "procTm" procTm
    doc, rootNode

let private createIBOSSResponseMsg root channelNumber decoderProgram state localSevereEnabled displayMode suppressionEnabled info error isADecoder =
    let mcm = MachineConfigManager ()
    let hid = mcm.GetHeadendId().Trim()
    let unit = AltFeed.GetUnitAddress()

    appendTextElementIgnore root "HID" hid
    appendTextElementIgnore root "ChannelNumber" channelNumber
    appendTextElementIgnore root "Program" decoderProgram
    appendTextElementIgnore root "State" state
    appendTextElementIgnore root "LocalSevereEnabled" localSevereEnabled
    appendTextElementIgnore root "DisplayMode" displayMode
    appendTextElementIgnore root "SuppressionEnabled" suppressionEnabled

    // INFERRED: comments in this file are not from the original; no unit address: report the program only
    if unit = "" then
        appendTextElementIgnore root "Info" ("Program: " + decoderProgram + " " + info)
    else
        let mac = AltFeed.GetMacAddress()

        if isADecoder then
            let irdInfo = "MAC ADDR: " + mac + ", Unit ADDR: " + unit + ", Program: " + decoderProgram
            appendTextElementIgnore root "Info" (irdInfo + " " + info)
        else
            let irdInfo = "MAC ADDR: " + mac + ", Unit ADDR: " + unit + ", Channel: " + channelNumber
            appendTextElementIgnore root "Info" (irdInfo + " " + info)

    appendTextElementIgnore root "Error" error
    ()


let storeAnfDocument context recordType key channel decoderProgram dateTime commandID presentationID =
    let anfDoc, _ = generateANFRecordXML recordType key channel decoderProgram dateTime commandID
                                         presentationID

    storeDocument context anfDoc




let private changeChannel context irdIpAddress channel dateTime commandID presentationID permission =
    let iChannel = int(channel)

    let success = AltFeed.ChangeChannel(irdIpAddress, iChannel, permission)

    if success then
        let currentChannel = AltFeed.GetCurrentChannel(irdIpAddress)
        match currentChannel with
        | Equals -1 ->
            let error = sprintf "changeChannel - Error verifying current IRD channel: %s" (AltFeed.GetIrdError())
            failwith error
        | _ ->
            Log.Info(sprintf "changeChannel: IRD switched to channel %d." currentChannel)
            storeAnfDocument context RECORDTYPE_ANFRECORD KEY_ANFCurrent channel "" dateTime commandID
                             presentationID
    else
        // INFERRED: the IRD reports why the channel change failed


        let error = AltFeed.GetIrdError()
        failwith error
    ()




let switchPrograms context channel decoderProgram dateTime commandID presentationID =
    let programDescription = getProgramDesc decoderProgram
    let newProgram = int(decoderProgram)

    // INFERRED: comments in this file are not from the original
    Log.Info(sprintf "switchPrograms: new program request for %s %s" programDescription decoderProgram)

    match ProgramSwitcher.SwitchProgram(newProgram, newProgram) with
    | ProgramSwitcher.SwitchProgramResults.SwitchProgramRc_OK ->
        Log.Info(sprintf "switchPrograms: Decoder switched to %s." programDescription)
        storeAnfDocument context RECORDTYPE_ANFRECORD KEY_ANFCurrent channel decoderProgram dateTime commandID presentationID
    | ProgramSwitcher.SwitchProgramResults.SwitchProgramRc_NotNeeded ->
        Log.Info(sprintf "switchPrograms: Decoder already switched to %s." programDescription)
        storeAnfDocument context RECORDTYPE_ANFRECORD KEY_ANFCurrent channel decoderProgram dateTime commandID presentationID
    | _ ->
        let error = ProgramSwitcher.GetSwitchProgramResult()
        failwith error





let private storeANFFlags context key localSevereEnabled displayMode suppressionEnabled =
    let anfDoc, _ = generateANFFlagsXML RECORDTYPE_ANFFLAGS key localSevereEnabled displayMode
                                        suppressionEnabled
                                        (DateTime.Now.ToString("yyyyMMddHHmmss"))

    try
        storeDocument context anfDoc

        Log.Info(sprintf "ANFFlags for %s updated: localSevereEnabled = %s, displayMode = %s, suppressionEnabled = %s"
                     key localSevereEnabled displayMode suppressionEnabled)
    with ex ->
                let message = sprintf "StoreANFFlags ERROR - '%s'." ex.Message
                failwith message
    anfDoc


let private updateLocalSevereEnabled context localSevereEnabled =
    let mutable displayMode = "0"
    let mutable suppressionEnabled = "false"

    use dal = new DataAccessLayer ()
    let nextRecord = dal.Get (RECORDTYPE_ANFFLAGS, KEY_ANFCurrent)

    if nextRecord <> null then
        displayMode <- getElement "ANFFlags/DisplayMode" nextRecord
        suppressionEnabled <- getElement "ANFFlags/SuppressionEnabled" nextRecord

    storeANFFlags context KEY_ANFCurrent localSevereEnabled displayMode suppressionEnabled


let private updateSuppressionEnabled context suppressionEnabled =
    let mutable displayMode = "0"
    let mutable localSevereEnabled = "false"

    use dal = new DataAccessLayer ()
    let nextRecord = dal.Get (RECORDTYPE_ANFFLAGS, KEY_ANFCurrent)

    if nextRecord <> null then
        displayMode <- getElement "ANFFlags/DisplayMode" nextRecord
        localSevereEnabled <- getElement "ANFFlags/LocalSevereEnabled" nextRecord

    storeANFFlags context KEY_ANFCurrent localSevereEnabled displayMode suppressionEnabled




let private createANFParametersDoc file =
    if not (System.IO.File.Exists(ANFRecordPath)) then
        failwith (sprintf "createANFParametersDoc The file '%s' does not exist." ANFRecordPath)

    if not (System.IO.File.Exists(file)) then
        failwith (sprintf "createANFParametersDoc The file '%s' does not exist." file)

    let cmdParametersDoc = XmlDocument ()
    cmdParametersDoc.Load(file)

    if cmdParametersDoc.SelectSingleNode("SetANFDisplay") = null then
        failwith (sprintf "createANFParametersDoc: Invalid configuration file '%s'." file)

    cmdParametersDoc



let private cancelLdlAndSidebar context =
    let cancelLdlDoc = generateCancelAllNowDoc "ldl"
    Log.Infof "Cancel doc for ldl is %A" cancelLdlDoc.OuterXml

    // INFERRED: comments in this file are not from the original
    executeRenderControlDocument context "ldl" cancelLdlDoc



    let cancelSidebarDoc = generateCancelAllNowDoc "sidebar"
    Log.Infof "Cancel doc for sidebar is %A" cancelSidebarDoc.OuterXml


    executeRenderControlDocument context "sidebar" cancelSidebarDoc

    ()





let private checkLdlAndSidebar context requestedState =
    let currentLocalSevere = localSevereState context

    if currentLocalSevere <> requestedState then
        cancelLdlAndSidebar context
    ()




let clearANFModes context =
    checkLdlAndSidebar context "false"
    storeANFFlags context KEY_ANFCurrent "false" "0" "false" |> ignore



let private changeToPrimaryChannel context ipAddress channel dateTime commandId writePermission =
    clearANFModes context
    changeChannel context ipAddress channel dateTime commandId "" writePermission



let private changeToPrimaryProgram context channel decoderProgram dateTime commandId =
    clearANFModes context
    switchPrograms context channel decoderProgram dateTime commandId ""




let recordANFModes parametersDoc context =
    let localSevereEnabled = getElement "SetANFDisplay/LocalSevereEnabled" parametersDoc
    let displayMode = getElement "SetANFDisplay/DisplayMode" parametersDoc
    let suppressionEnabled = getElement "SetANFDisplay/SuppressionEnabled" parametersDoc
    checkLdlAndSidebar context localSevereEnabled
    storeANFFlags context KEY_ANFCurrent localSevereEnabled displayMode suppressionEnabled |> ignore

    localSevereEnabled, displayMode, suppressionEnabled





let private processANFCommandsNow anfProcessingType root (responseDoc : XmlDocument) context ipAddress decoderProgram dateTime channel iChannel iPrimaryChannel commandId parametersDoc writePermission =
    Log.Info(sprintf "Processing %s: IRD IP %s DateTime %s Channel %s CommandId %s"
                 anfProcessingType ipAddress dateTime channel commandId)

    match iChannel with
    | Equals iPrimaryChannel ->

        changeToPrimaryChannel context ipAddress channel dateTime commandId writePermission
        createIBOSSResponseMsg root channel decoderProgram "true" "false" "0" "false" "" "" false
    | _ ->

        changeChannel context ipAddress channel dateTime commandId "" writePermission

        let localSevereEnabled, displayMode, suppressionEnabled =
            recordANFModes parametersDoc context

        createIBOSSResponseMsg root channel decoderProgram "true" localSevereEnabled displayMode suppressionEnabled "" "" false

    Log.Info(sprintf "Sending ANF IBOSS status update from %s." anfProcessingType)
    completeCommand commandId true responseDoc |> ignore



let private validDecoderProgram decoderProgram channel =
    match decoderProgram with
    | "0" ->
        decoderProgram
    | "1" ->
        decoderProgram
    | _ ->
        failwith "Program switching disabled in IBOSS."




let private processDecoderANFCommandsNow anfProcessingType root (responseDoc : XmlDocument) context decoderProgram dateTime channel commandId parametersDoc =
    let programDescription = getProgramDesc decoderProgram

    match decoderProgram with
    | "0" ->
        Log.Info(sprintf "Processing %s: DateTime %s Program switch to %s. CommandId %s"
                     anfProcessingType dateTime programDescription commandId)

        changeToPrimaryProgram context channel decoderProgram dateTime commandId

        createIBOSSResponseMsg root channel decoderProgram "true" "false" "0" "false" "" "" true
    | _ ->
        Log.Info(sprintf "Processing %s: DateTime %s Program switch to %s. CommandId %s"
                     anfProcessingType dateTime programDescription commandId)

        switchPrograms context channel decoderProgram dateTime commandId ""
        let localSevereEnabled, displayMode, suppressionEnabled =
            recordANFModes parametersDoc context

        createIBOSSResponseMsg root channel decoderProgram "true" localSevereEnabled displayMode suppressionEnabled "" "" true

    Log.Info(sprintf "Sending ANF IBOSS status update from %s." anfProcessingType)
    completeCommand commandId true responseDoc |> ignore





let private storeScheduledANF useDecoder channel decoderProgram dateTime commandId context paramDoc =
    storeAnfDocument context RECORDTYPE_ANFRECORD KEY_ANFNext channel decoderProgram dateTime commandId ""

    if useDecoder then
        // INFERRED: comments in this file are not from the original; the program switch stores no ANF flags
        Log.Info(sprintf "Request for change to %s pending till after %s UTC." (getProgramDesc decoderProgram) dateTime)
    else
    Log.Info(sprintf "Request for change to IRD channel %s pending till after %s UTC." channel dateTime)



    let localSevereEnabled = getElement "SetANFDisplay/LocalSevereEnabled" paramDoc
    let displayMode = getElement "SetANFDisplay/DisplayMode" paramDoc
    let suppressionEnabled = getElement "SetANFDisplay/SuppressionEnabled" paramDoc
    storeANFFlags context KEY_ANFNext localSevereEnabled displayMode suppressionEnabled |> ignore


let private getANFParameters file =
    let paramDoc = createANFParametersDoc file
    let dateTime = getElement "SetANFDisplay/DateTime" paramDoc
    let channel = getElement "SetANFDisplay/ChannelNumber" paramDoc
    let iChannel = int channel
    let decoderProgram = getElement "SetANFDisplay/Program" paramDoc

    dateTime, channel, iChannel, decoderProgram, paramDoc





// INFERRED: comments in this file are not from the original.
// A Star with IRD read access but no write access is a "slave": another Star switches the
// shared IRD, and this one only waits for the channel and reports.


let checkIfClientIsASlave bIRDWriteAccess bIRDReadAccess =
    if bIRDReadAccess then not bIRDWriteAccess
    elif bIRDWriteAccess then false
    else failwith "This Star has no IRD write access."




let sendSlaveIBOSSResponse anfProcessingType root (responseDoc : XmlDocument) context ipAddress channel iChannel iPrimaryChannel decoderProgram status info error commandId paramDoc =
   let localSevereEnabled, displayMode, suppressionEnabled =
       recordANFModes paramDoc context

   let currentChannel = AltFeed.GetCurrentChannel(ipAddress)
   Log.Info(sprintf "sendSlaveIBOSSResponse: current channel: %i" currentChannel)

   createIBOSSResponseMsg root channel decoderProgram status localSevereEnabled displayMode suppressionEnabled info error false

   Log.Info(sprintf "Sending ANF IBOSS slave status (channel %s) update from %s." channel anfProcessingType)
   completeCommand commandId true responseDoc |> ignore


let waitForChildChannel ipAddress iChannel =
    let mutable retries = 0
    let mutable currentChannel = AltFeed.GetCurrentChannel(ipAddress)

    while currentChannel <> iChannel && retries < 10 do
            Log.Info(sprintf "WaitForChildChannel switch to channel %d" iChannel)
            System.Threading.Thread.Sleep(10000)
            currentChannel <- AltFeed.GetCurrentChannel(ipAddress)
            retries <- retries + 1

    (currentChannel = iChannel)








let processAnfUsingIRD root responseDoc context ipAddress dateTime channel iChannel iPrimaryChannel decoderProgram commandId paramDoc bIRDWriteAccess bIRDReadAccess =
    if isImmediate dateTime then


        if checkIfClientIsASlave bIRDWriteAccess bIRDReadAccess then

            let isChildChannel = waitForChildChannel ipAddress iChannel

            if isChildChannel then
                sendSlaveIBOSSResponse
                    "setANFDisplay" root responseDoc context ipAddress channel iChannel iPrimaryChannel decoderProgram (isChildChannel.ToString()) "" "" commandId paramDoc
            else
                failwith ("IRD not on proper channel (" + iChannel.ToString() + ")")

        else
            processANFCommandsNow
                "setANFDisplay" root responseDoc context ipAddress decoderProgram dateTime channel iChannel iPrimaryChannel commandId paramDoc bIRDWriteAccess

    else
        // INFERRED: the switch time has passed, or the IRD is already on the requested channel
        if checkIfClientIsASlave bIRDWriteAccess bIRDReadAccess then

            let isChildChannel = waitForChildChannel ipAddress iChannel

            if isChildChannel then
                sendSlaveIBOSSResponse
                    "setANFDisplay Update" root responseDoc context ipAddress channel iChannel iPrimaryChannel decoderProgram (isChildChannel.ToString()) "" "" commandId paramDoc
            else
                failwith ("IRD not on proper channel (" + iChannel.ToString() + ")")

        else
            if channelIsAlreadySwitched dateTime iChannel ipAddress then

                processANFCommandsNow
                    "setANFDisplay Update" root responseDoc context ipAddress decoderProgram dateTime channel iChannel iPrimaryChannel commandId paramDoc bIRDWriteAccess
            else
                storeScheduledANF
                    false channel decoderProgram dateTime commandId context paramDoc



let processAnfUsingDecoder root responseDoc context ipAddress dateTime channel iChannel iPrimaryChannel program commandId paramDoc =
    let decoderProgram = validDecoderProgram program channel
    if isImmediate dateTime then

        processDecoderANFCommandsNow "setANFDisplay" root responseDoc context decoderProgram dateTime channel commandId paramDoc

    else
        if programIsAlreadySwitched dateTime decoderProgram then

            processDecoderANFCommandsNow "setANFDisplay Update" root responseDoc context decoderProgram dateTime channel commandId paramDoc
        else

            storeScheduledANF true channel decoderProgram dateTime commandId context paramDoc




let private scheduleANFRequest useDecoder file root responseDoc context ipAddress iPrimaryChannel commandId bEnableANF bIRDWriteAccess bIRDReadAccess =
    if not bEnableANF then
        failwith "ANF is disabled on this Star."

    let dateTime, channel, iChannel, decoderProgram, paramDoc = getANFParameters file

    if useDecoder then

        processAnfUsingDecoder root responseDoc context ipAddress dateTime channel iChannel iPrimaryChannel decoderProgram commandId paramDoc

    else
        processAnfUsingIRD root responseDoc context ipAddress dateTime channel iChannel iPrimaryChannel decoderProgram commandId paramDoc bIRDWriteAccess bIRDReadAccess




let private sendErrorToIBoss jobName error commandId root (responseDoc : XmlDocument) useDecoder =
    Log.Error(sprintf "Error executing %s job: Exception - '%s'." jobName error)
    createIBOSSResponseMsg root "Unknown" "" "false" "Unknown" "0" "Unknown" "" error useDecoder
    if commandId <> null then
        Log.Info(sprintf "%s sending ANF IBOSS status update." jobName)
        completeCommand commandId false responseDoc |> ignore



let private getANFProcessingOption (searchString : string) =
    let anfProcessingConfigPath = Path.Combine(Config.ManagedConfigRoot, "AnfProcessingConfig.xml")

    let configDoc = XmlDocument ()

    if not (System.IO.File.Exists(anfProcessingConfigPath)) then
        Log.Error(sprintf "getANFProcessingOption Error: The file '%s' does not exist." anfProcessingConfigPath)
    else
        configDoc.Load(anfProcessingConfigPath)

    configDoc.SelectSingleNode(searchString)









let private isAFullScreenFlavor (flavor : string) =
    if not (String.IsNullOrWhiteSpace(flavor)) then

        let searchFlavor = flavor.ToLower()
        let searchString = sprintf "/ANFProcessingConfig/FullScreenFlavors[Flavor='%s']" searchFlavor

        if getANFProcessingOption searchString = null then

            Log.Info(sprintf "ANF waiting for cover. Flavor %s is not a full screen flavor " searchFlavor)
            false
        else true

    else
        Log.Info(sprintf "ANF waiting for cover. Flavor %s is not a full screen flavor " flavor)
        false


let getIRDInfo () =
    let mutable iPrimaryChannel = 0
    let mutable ipAddress = ""

    try
        if not (System.IO.File.Exists(ANFConfigPath)) then
            failwith (sprintf "The file '%s' does not exist." ANFConfigPath)

        let configDoc = loadConfigDoc()
        let primaryChannel = getElement "ANFConfig/PrimaryChannel" configDoc
        ipAddress <- getElement "ANFConfig/IpAddress" configDoc

        if not (Int32.TryParse(primaryChannel, &iPrimaryChannel)) then
                failwith (sprintf "Not a valid integer: PrimaryChannel = %s." primaryChannel)
    with ex ->
                Log.Info(sprintf "getIRDInfo: Exception: '%s'." ex.Message)

    ipAddress, iPrimaryChannel





let private clearChannelANFModeFlags channel context =
    let ipAddress, iPrimaryChannel = getIRDInfo()
    let currentChannel = AltFeed.GetCurrentChannel(ipAddress)

    if currentChannel > 0 && currentChannel <> iPrimaryChannel then
        // INFERRED: comments in this file are not from the original
        if int channel = iPrimaryChannel then
            let currentLocalSevere = localSevereState context

            if currentLocalSevere = "true" then
                cancelLdlAndSidebar context
                System.Threading.Thread.Sleep(100)

            // switching back to the primary channel: clear the ANF mode flags
            storeANFFlags context KEY_ANFCurrent "false" "0" "false" |> ignore






let private clearProgramANFModeFlags program context =
    if program = "0" then
        let currentLocalSevere = localSevereState context
        if currentLocalSevere = "true" then
            cancelLdlAndSidebar context
            System.Threading.Thread.Sleep(100)

        // INFERRED: comments in this file are not from the original; back on the primary program: clear the ANF mode flags
        storeANFFlags context KEY_ANFCurrent "false" "0" "false" |> ignore
    else ()




let private startIrdANF context nextRecord presentationId =
        let newChannel = getElement "ANFRecord/ChannelNumber" nextRecord
        clearChannelANFModeFlags newChannel context

        storeAnfDocument context RECORDTYPE_ANFRECORD KEY_ANFNext newChannel (getElement "ANFRecord/Program" nextRecord)
                         (getElement "ANFRecord/DateTime" nextRecord)
                         (getElement "ANFRecord/CommandID" nextRecord)
                         presentationId
        Log.Info(sprintf "ANF Activating IRD Channel change to channel %s, during presentation %s."
                     newChannel presentationId)




let private startDecoderANF context nextRecord presentationId =
        let newChannel = getElement "ANFRecord/ChannelNumber" nextRecord
        let newProgram = getElement "ANFRecord/Program" nextRecord
        clearProgramANFModeFlags newProgram context

        storeAnfDocument context RECORDTYPE_ANFRECORD KEY_ANFNext newChannel newProgram
                         (getElement "ANFRecord/DateTime" nextRecord)
                         (getElement "ANFRecord/CommandID" nextRecord)
                         presentationId
        Log.Info(sprintf "ANF Activating Decoder Program switch to %s, during presentation %s."
                     (getProgramDesc newProgram) presentationId)



let private startANFOnNextFullScreenFlavor nextRecord context presentationId flavor =
    let dtNow = System.DateTime.Now
    let dateTime = getElement "ANFRecord/DateTime" nextRecord
    let dateTimeUtc = System.DateTime.SpecifyKind(System.DateTime.Parse(dateTime), System.DateTimeKind.Utc)
    let dateTimeLocal = dateTimeUtc.ToLocalTime()
    let minutes = dateTimeLocal.Subtract(dtNow).Minutes

    // INFERRED: comments in this file are not from the original
    if minutes <= 0 && isAFullScreenFlavor flavor then

        // the presentation that activates the change
        if useProgramSwitching then
            startDecoderANF context nextRecord presentationId
        else
            startIrdANF context nextRecord presentationId







let checkForAnfTime (context, flavor, presentationId, logo) =
    try
        if not (System.IO.File.Exists(ANFRecordPath)) then
            failwith (sprintf "The file '%s' does not exist." ANFRecordPath)

        let playlistValues = new System.Collections.Generic.Dictionary<string, string>()
        playlistValues.["flavor"] <- flavor
        playlistValues.["logo"] <- logo
        use dal = new DataAccessLayer (playlistValues)
        let nextRecord = dal.Get (RECORDTYPE_ANFRECORD, KEY_ANFNext)

        if nextRecord <> null then
            startANFOnNextFullScreenFlavor nextRecord context presentationId flavor
    with ex ->
                Log.Error(sprintf "checkForAnfTime: Exception: '%s'." ex.Message)
    ()




let private activateNextANFFlags context =
    use dal = new DataAccessLayer ()
    let nextRecord = dal.Get (RECORDTYPE_ANFFLAGS, KEY_ANFNext)

    if nextRecord <> null then

        let localSevereEnabled = getElement "ANFFlags/LocalSevereEnabled" nextRecord
        let displayMode = getElement "ANFFlags/DisplayMode" nextRecord
        let suppressionEnabled = getElement "ANFFlags/SuppressionEnabled" nextRecord
        let currentRecord = storeANFFlags context KEY_ANFCurrent localSevereEnabled displayMode suppressionEnabled
        dal.Delete(RECORDTYPE_ANFFLAGS, KEY_ANFNext)
        localSevereEnabled, displayMode, suppressionEnabled
    else
        let currentRecord = dal.Get (RECORDTYPE_ANFFLAGS, KEY_ANFCurrent)
        if currentRecord <> null then
            let localSevereEnabled = getElement "ANFFlags/LocalSevereEnabled" currentRecord
            let displayMode = getElement "ANFFlags/DisplayMode" currentRecord
            let suppressionEnabled = getElement "ANFFlags/SuppressionEnabled" currentRecord
            localSevereEnabled, displayMode, suppressionEnabled
        else
            "false", "0", "false"


let private getChannelChangeDelay () =
    let channelChangeDelayValue = 10000
    let node = getANFProcessingOption "ANFProcessingConfig/ProcessingOptions/ANFChannelChangeDelay[1]"

    if node <> null then
        let channelChangeDelayValue = (int node.InnerText)
        channelChangeDelayValue
    else
        // INFERRED: comments in this file are not from the original; default delay
        channelChangeDelayValue





let private changeToScheduledANFChannel context ipAddress channel dateTime commandId writePermission =
    let currentLocalSevere = localSevereState context
    changeChannel context ipAddress channel dateTime commandId "" writePermission

    // INFERRED: comments in this file are not from the original
    let localSevereEnabled, displayMode, suppressionEnabled = activateNextANFFlags context

    if currentLocalSevere <> localSevereEnabled then
        cancelLdlAndSidebar context

    localSevereEnabled, displayMode, suppressionEnabled




let private changeToScheduledANFProgram context channel decoderProgram dateTime commandId =
    let currentLocalSevere = localSevereState context
    switchPrograms context channel decoderProgram dateTime commandId ""

    // INFERRED: comments in this file are not from the original
    let localSevereEnabled, displayMode, suppressionEnabled = activateNextANFFlags context

    if currentLocalSevere <> localSevereEnabled then
        cancelLdlAndSidebar context

    localSevereEnabled, displayMode, suppressionEnabled




let private prepareForANF nextRecord =
    let channelChangeDelayValue = getChannelChangeDelay()
    Log.Info(sprintf "prepareForANF: Waiting %d milliseconds for ANF 'cover' to begin." channelChangeDelayValue)
    System.Threading.Thread.Sleep(channelChangeDelayValue)

    let channel = getElement "ANFRecord/ChannelNumber" nextRecord
    let iChannel = int channel
    let dateTime = getElement "ANFRecord/DateTime" nextRecord
    let commandId = getElement "ANFRecord/CommandID" nextRecord
    let decoderProgram = getElement "ANFRecord/Program" nextRecord

    channel, iChannel, decoderProgram, dateTime, commandId





let private completeANFChannelChange dal nextRecord context =
    let _, _, iPrimaryChannel, _, _, ipAddress, bIRDWriteAccess, _ =
        getANFConfig()

    let channel, iChannel, decoderProgram, dateTime, commandId = prepareForANF nextRecord
    let responseDoc, root = createDocument "SetANFDisplay"

    try
        match iChannel with
        | Equals iPrimaryChannel ->
            changeToPrimaryChannel context ipAddress channel dateTime commandId
                                   bIRDWriteAccess
            createIBOSSResponseMsg root channel decoderProgram "true" "false" "0" "false" "" "" false
        | _ ->
            let localSevereEnabled, displayMode, suppressionEnabled =
                changeToScheduledANFChannel context ipAddress channel dateTime commandId
                                            bIRDWriteAccess
            createIBOSSResponseMsg root channel decoderProgram "true" localSevereEnabled displayMode suppressionEnabled "" "" false

        completeCommand commandId true responseDoc |> ignore

    with e ->
        createIBOSSResponseMsg root channel decoderProgram "false" "false" "0" "false" "" (e.ToString()) false
        completeCommand commandId false responseDoc |> ignore
        storeANFFlags context KEY_ANFCurrent "false" "0" "false" |> ignore
        reraise ()





let private completeANFProgramChange dal nextRecord context =
    let _, _, _, _, _, _, _, _ =
        getANFConfig()

    let channel, _, decoderProgram, dateTime, commandId = prepareForANF nextRecord
    let responseDoc, root = createDocument "SetANFDisplay"

    try
        match decoderProgram with
        | "0" ->
            changeToPrimaryProgram context channel decoderProgram dateTime commandId
            createIBOSSResponseMsg root channel decoderProgram "true" "false" "0" "false" "" "" true
        | _ ->
            let localSevereEnabled, displayMode, suppressionEnabled =
                changeToScheduledANFProgram context channel decoderProgram dateTime commandId
            // INFERRED: comments in this file are not from the original
            createIBOSSResponseMsg root channel decoderProgram "true" localSevereEnabled displayMode suppressionEnabled "" "" true

        completeCommand commandId true responseDoc |> ignore

    with e ->
        createIBOSSResponseMsg root channel decoderProgram "false" "false" "0" "false" "" (e.ToString()) true
        completeCommand commandId false responseDoc |> ignore
        storeANFFlags context KEY_ANFCurrent "false" "0" "false" |> ignore
        reraise ()




let private completeANFChange useDecoder dal nextRecord context =
    if useDecoder then
        Log.Info("completeANFProgramChange in progress")
        completeANFProgramChange dal nextRecord context

    else
        Log.Info("completeANFChannelChange in progress")
        completeANFChannelChange dal nextRecord context


let processANFFail failReason nextRecord =
    let responseDoc, root = createDocument "SetANFDisplay"
    if nextRecord <> null then
        let commandId = getElement "ANFRecord/CommandID" nextRecord
        let channel = getElement "ANFRecord/ChannelNumber" nextRecord
        let decoderProgram = getElement "ANFRecord/Program" nextRecord
        createIBOSSResponseMsg root channel decoderProgram "false" "false" "0" "false" "" failReason false
        sendIBOSSResponse commandId false responseDoc









let activateANFRequest (context, presentationId) =
    try
        if not (System.IO.File.Exists(ANFRecordPath)) then
            failwith (sprintf "The file '%s' does not exist." ANFRecordPath)

        use dal = new DataAccessLayer ()
        let nextRecord = dal.Get (RECORDTYPE_ANFRECORD, KEY_ANFNext)

        if nextRecord <> null
           && not (String.IsNullOrWhiteSpace(presentationId))
           && getElement "ANFRecord/PresentationID" nextRecord = presentationId then

                try
                    completeANFChange useProgramSwitching dal nextRecord context
                with ex ->
                    // INFERRED: comments in this file are not from the original; the request is dropped either way
                    Log.Error(sprintf "completeANFChange: Exception: '%s'." ex.Message)

                dal.Delete(RECORDTYPE_ANFRECORD, KEY_ANFNext)
    with ex ->

            Log.Error(sprintf "activateANFRequest: Exception: '%s'." ex.Message)
    ()



let private setProgramLocalSevereEnableOn context =
    match ProgramSwitcher.CurrentProgram with
    | 0 ->
        let failReason = sprintf "setStateJob: ANFON IGNORED - Decoder is not switched to ANF program."
        let responseDoc, root = createDocument "setStateJob"
        appendTextElementIgnore root "Error" failReason
        Log.Info failReason
        responseDoc
    | _ ->
        checkLdlAndSidebar context "true"
        let responseDoc = updateLocalSevereEnabled context "true"
        responseDoc



let private setChannelLocalSevereEnableOn context =
        let ipAddress, iPrimaryChannel = getIRDInfo()
        let iChannel = AltFeed.GetCurrentChannel(ipAddress)
        Log.Info(sprintf "IRD current channel is %d, primary channel is %d" iChannel iPrimaryChannel)

        if iChannel > 0 && iChannel <> iPrimaryChannel then

            checkLdlAndSidebar context "true"
            let responseDoc = updateLocalSevereEnabled context "true"
            responseDoc
        else
            let failReason = sprintf "setStateJob: ANFON IGNORED - IRD is not switched to ANF channel."
            let responseDoc, root = createDocument "setStateJob"
            appendTextElementIgnore root "Error" failReason
            Log.Info failReason
            responseDoc



let private setLocalSevereEnabledOn useDecoder context =
    let allowANFFlagsTesting = getANFProcessingOption "ANFProcessingConfig/ProcessingOptions[AllowANFFlagsTesting='true']"

    if allowANFFlagsTesting <> null then

        Log.Info(sprintf "setStateJob: Testing of ANFFlags enabled.")
        updateLocalSevereEnabled context "true"
    else
        // INFERRED: comments in this file are not from the original
        if useDecoder then
            setProgramLocalSevereEnableOn context
        else
            setChannelLocalSevereEnableOn context





[<JobFactory("setANFDisplay", JobQueue.Command)>]
[<JobFactorySummary("Set ANF Display Mode", "Set ANF Display Mode using a configuration file.")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setANFDisplay (context : JobContext) ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    let mcm = MachineConfigManager ()

    let responseDoc, root = createDocument "SetANFDisplay"


    let bEnableANF, bProgramSwitching, iPrimaryChannel, _, _, ipAddress, bIRDWriteAccess, bIRDReadAccess =
        getANFConfig()

    try

        if bProgramSwitching && Config.PlatformIsI2HD then
            // INFERRED: comments in this file are not from the original
            failwith "ANF ProgramSwitching is not available on I2HD"
        else
            Log.Info(sprintf "ANF ProgramSwitching mode is %s" (bProgramSwitching.ToString()))


        scheduleANFRequest bProgramSwitching file root responseDoc context ipAddress iPrimaryChannel commandId bEnableANF bIRDWriteAccess bIRDReadAccess

    with ex ->
                sendErrorToIBoss "setANFDisplay" ex.Message commandId root responseDoc bProgramSwitching

    responseDoc





[<JobFactory("setANFConfig", JobQueue.Command)>]
[<JobFactorySummary("Set ANF Configuration", "Set ANF configuration settings using a file.")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setANFConfig (context : JobContext) ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) ([<JobFuncParameter("Path of the file to process.", "", true)>] file : string) =
    let responseDoc, root = createDocument "SetANFConfig"

    let mutable error = ""
    let mutable success = false

    try
        if not (System.IO.File.Exists(file)) then
            error <- sprintf "The file '%s' does not exist." file
            failwith error

        if not (Directory.Exists(Config.ConfigRoot)) then
            Directory.CreateDirectory(Config.ConfigRoot) |> ignore

        File.Copy(file, ANFConfigPath, true)
        let configDoc = loadConfigDoc()

        Log.Info("Received ANFConfig: EnableANF={0}, PrimaryChannel={1}, IRDModel={2}, IpAddress={3}, IRDWriteAccess={4}, IRDReadAccess={5}.",
                 getElement "ANFConfig/EnableANF" configDoc,
                 getElement "ANFConfig/PrimaryChannel" configDoc,
                 getElement "ANFConfig/IRDModel" configDoc,
                 getElement "ANFConfig/IpAddress" configDoc,
                 getElement "ANFConfig/IRDWriteAccess" configDoc,
                 getElement "ANFConfig/IRDReadAccess" configDoc)

        appendTextElementIgnore root "Info" "ANF settings have been saved."

        success <- true

    with ex ->
                error <- sprintf "Error executing setANFConfig job. Exception: '%s'." ex.Message

    if success = false then
        Log.Error error
        appendTextElementIgnore root "Error" error

    completeCommand commandId success responseDoc



[<JobFactory("setState", JobQueue.HighPriority)>]
[<JobFactorySummary("Set State", "Sets the ANF state to on or off", JobCategory.PlaylistManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let setStateJob (context : JobContext) ([<JobFuncParameter("State Type.", "")>] stateType : string) =
    Log.Infof "setStateJob: Got a set state command of %s" stateType

    match stateType with
    | "ANFOFF" ->
       checkLdlAndSidebar context "false"
       updateLocalSevereEnabled context "false"

    | "ANFON" ->
       // INFERRED: comments in this file are not from the original
       // ANFON is ignored unless the IRD is on an ANF channel / the decoder on the ANF program (or flags testing is allowed)
       setLocalSevereEnabledOn useProgramSwitching context
    | _ ->

        let failReason = sprintf "setStateJob: %s IGNORED - Invalid value." stateType
        let responseDoc, root = createDocument "setStateJob"
        appendTextElementIgnore root "Error" failReason
        Log.Info failReason
        responseDoc
