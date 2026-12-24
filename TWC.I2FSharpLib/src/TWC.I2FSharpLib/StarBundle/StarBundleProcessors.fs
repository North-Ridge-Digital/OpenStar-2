// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundle\StarBundleProcessors.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.StarBundleProcessors

open System
open System.IO
open System.Collections.Generic
open System.Xml.Linq
open System.Xml.XPath
open System.Xml.Xsl
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.SE.Util.BackChannelEvents
open TWC.I2.FS.JobCommon
open TWC.I2.FS.StarBundle.StarBundleInfo
type HookType =
    | Pre
    | Post


type KVPair =
    { key : string
      value : string }




type WR =
    { job : string
      parameters : KVPair list }

// INFERRED: comments, blank lines and the open list are not from the original (lines follow the PDB)

let private toConfigItem (node : XElement) =
    {
        key = attrStr node "key"
        value = attrStr node "value"
    }


let private makeWorkRequest (wr : WR) =
    let dpWr = WorkRequest ()
    dpWr.JobName <- wr.job
    wr.parameters
    |> List.iter (fun p -> dpWr.Parameters.Add(p.key, p.value))
    dpWr


let private findInItems key = List.tryFind (fun i -> i.key = key)

let private getValue itemOpt = match itemOpt with | Some item -> item.value | None -> ""

let private loadConfigItems (file : string) =
    XDocument.Load(file).XPathSelectElements("//Config/ConfigDef/ConfigItems/ConfigItem")

    |> Seq.map toConfigItem
    |> Seq.toList


let getdpFilePath =
    Path.GetFileNameWithoutExtension
    >> fun dpType -> Path.Combine(Config.VizRoot, "config-twc-local-") + dpType.Substring(5).ToLower() + ".dp"


let private deleteBERecords () =
    use dal = new DataAccessLayer()
    dal.Delete("DerivedBECrawl")
    dal.Delete("DerivedBEHeadline")
    dal.Delete("DerivedBEMarine")


let private areSimpleNodeValuesDifferent nodeName oldConfigItemsNode newConfigItemsNode =
    let newValue = getValue (findInItems nodeName newConfigItemsNode)
    let oldValue = getValue (findInItems nodeName oldConfigItemsNode)
    newValue <> oldValue


let private areListNodeValuesDifferent nodeName oldConfigItemsNode newConfigItemsNode =
    let newValues = getValue (findInItems nodeName newConfigItemsNode)
    let oldValues = getValue (findInItems nodeName oldConfigItemsNode)

    let oldValuesList = Set.ofArray (oldValues.Split([| ','; ' ' |], StringSplitOptions.RemoveEmptyEntries))
    let newValuesList = Set.ofArray (newValues.Split([| ','; ' ' |], StringSplitOptions.RemoveEmptyEntries))
    let listIntercet = Set.intersect oldValuesList newValuesList

    newValuesList.Count <> listIntercet.Count


let private isPrimaryCountyDifferent oldConfigItemsNode newConfigItemsNode =
    areSimpleNodeValuesDifferent "primaryCounty" oldConfigItemsNode newConfigItemsNode


let private isPrimaryZoneDifferent oldConfigItemsNode newConfigItemsNode =
    areSimpleNodeValuesDifferent "primaryZone" oldConfigItemsNode newConfigItemsNode


let private isPrimaryMarineZoneDifferent oldConfigItemsNode newConfigItemsNode =
    areSimpleNodeValuesDifferent "primaryMarineZone" oldConfigItemsNode newConfigItemsNode


let private areSecondaryCountiesDifferent oldConfigItemsNode newConfigItemsNode =
    areListNodeValuesDifferent "secondaryCounties" oldConfigItemsNode newConfigItemsNode


let private areSecondaryZonesDifferent oldConfigItemsNode newConfigItemsNode =
    areListNodeValuesDifferent "secondaryZones" oldConfigItemsNode newConfigItemsNode


let private setFlagIfReProcessingRequired oldMpc newMpc =
    if isPrimaryCountyDifferent oldMpc newMpc
       || isPrimaryZoneDifferent oldMpc newMpc
       || isPrimaryMarineZoneDifferent oldMpc newMpc
       || areSecondaryCountiesDifferent oldMpc newMpc
       || areSecondaryZonesDifferent oldMpc newMpc then

        File.WriteAllText(Path.Combine(Config.StarBundleStaging, "ReprocessBERecordsFlag"), "")



let private bulletinPreProcessing (oldItems : KVPair list) (newItems : KVPair list) =
    if List.isEmpty newItems then
        deleteBERecords ()

    elif not (List.isEmpty oldItems) then
        setFlagIfReProcessingRequired oldItems newItems


let private checkIfTimeZoneChanged oldItems newItems (tz : KVPair) =
    if areSimpleNodeValuesDifferent "timeZone" oldItems newItems then
        Log.Infof "New TimeZone value is different from one in MachineProductConfig. New Value: %s" tz.value
        Some tz.value
    else
        None

let private checkTimeZone oldItems newItems =
    newItems
    |> List.tryFind (fun ci -> ci.key = "timeZone")
    |> Option.bind (checkIfTimeZoneChanged oldItems newItems)




let machineProductConfigPreProcessing (fa : FileAction) (modified : bool) =
    Log.Infof "in mpcPreProcessing %s %s %b" fa.action fa.dest modified

    let newConfigNodes = loadConfigItems fa.sboxFile

    let oldVersion = Path.Combine(Config.ManagedRoot, fa.dest)
    let oldConfigNodes =
        if modified && File.Exists(oldVersion) then
            let oldConfigNodes = loadConfigItems oldVersion

            let newKeys = newConfigNodes |> List.map (fun n -> n.key) |> Set.ofList
            let oldKeys = oldConfigNodes |> List.map (fun n -> n.key) |> Set.ofList

            let removed = Set.difference oldKeys newKeys |> Set.toList
            let added   = Set.difference newKeys oldKeys |> Set.toList
            let common  = Set.union oldKeys newKeys |> Set.toList
            let changed = common |> List.choose (fun v -> if (findInItems v oldConfigNodes) <> (findInItems v newConfigNodes) then Some v else None)

            added   |> List.iter (fun a -> EventLogger.LogEvent(IdentityChangeEvent(a, "", getValue (findInItems a newConfigNodes))))
            removed |> List.iter (fun r -> EventLogger.LogEvent(IdentityChangeEvent(r, getValue (findInItems r newConfigNodes), "")))
            changed |> List.iter (fun c -> EventLogger.LogEvent(IdentityChangeEvent(c, getValue (findInItems c oldConfigNodes), getValue (findInItems c newConfigNodes))))
            oldConfigNodes
        else List.empty

    let timeZoneUpdated =
        if modified then
            bulletinPreProcessing oldConfigNodes newConfigNodes
            checkTimeZone oldConfigNodes newConfigNodes
        else
            None

    let defaultWorkRequests = [ makeWorkRequest { job = "bulletinJob"; parameters = [] }; makeWorkRequest { job = "headlineJob"; parameters = [] } ]
    Option.fold (fun _ timeZone -> defaultWorkRequests @ [ makeWorkRequest { job = "changeTimeZone"; parameters = [ { key = "TimeZoneString"; value = timeZone } ] } ]) defaultWorkRequests timeZoneUpdated



let starFlagsPreProcessing (fa : FileAction) (modified : bool) =
    Log.Infof "in sfPreProcessing %s %s %b %s" fa.action fa.dest modified fa.sboxFile

    let oMcm = MachineConfigManager ()
    let nMcm = MachineConfigManager(fa.sboxFile, null, false)

    let oFlags = oMcm.GetFlags() |> Set.ofSeq
    let nFlags = nMcm.GetFlags() |> Set.ofSeq

    let oldF = Set.difference oFlags nFlags
    let newF = Set.difference nFlags oFlags

    EventLogger.LogEvent(KeywordChangeEvent(List<string>(oldF), List<string>(newF)))
    List.empty


let machineConfigPreProcessing (fa : FileAction) (modified : bool) =
    Log.Infof "in mcPreProcessing %s %s %b %s" fa.action fa.dest modified fa.sboxFile

    if modified then

        let mcm = MachineConfigManager ()
        let oldHeadendId = mcm.GetHeadendId()

        let newHeadendId =
            XDocument.Load(fa.sboxFile).Root.Element(xname "HeadendId").Value



        if newHeadendId <> oldHeadendId then
            EventLogger.LogEvent(IdentityChangeEvent("headendId", oldHeadendId, newHeadendId))
    List.empty


let dpGenerate (fa : FileAction) (modified : bool) =
    Log.Infof "in dpGenerate post %s %s %b" fa.action fa.dest modified

    let outputDp = getdpFilePath fa.dest
    if fa.action = "Delete" then
        File.Delete outputDp
    else
        let transform = XslCompiledTransform()
        transform.Load(Path.Combine(Config.XslRoot, "Viz-dp.xsl"))
        let inputUri = Path.Combine(Config.ManagedRoot, fa.dest)
        let args = XsltArgumentList()
        args.AddParam("Type", "", Path.GetFileNameWithoutExtension(fa.dest))
        use results = new StreamWriter(outputDp)
        transform.Transform(inputUri, args, results)

    [ makeWorkRequest { job = "updateVizDpFilesJob"; parameters = [ { key = "DpFilePath"; value = outputDp } ] } ]


let moveMappingToDal (fa : FileAction) (modified : bool) =
    Log.Infof "in moveMappingToDal post %s %s %b" fa.action fa.dest modified

    if String.Compare(fa.action, "delete", true) <> 0 then
        let descriptorPath = Path.Combine(Config.DataRecordDescriptorsRoot, "Mapping.xml")
        if not (File.Exists descriptorPath) then
            let defaultXml = "<DataRecordDescriptor><Key><XPath>@name</XPath></Key></DataRecordDescriptor>"
            createDir Config.DataRecordDescriptorsRoot
            File.WriteAllText(descriptorPath, defaultXml)

        use dal = new DataAccessLayer()

        dal.Store(Path.Combine(Config.ManagedRoot, fa.dest))
    List.empty


let postProcessBERecords () =
    let flag = Path.Combine(Config.StarBundleStaging, "ReprocessBERecordsFlag")
    if File.Exists flag then
        Log.Infof "Re-process BERecords"
        File.Delete flag
        deleteBERecords ()
        [ makeWorkRequest { job = "reProcessBERecordsJob"; parameters = [] } ]
    else
        List.empty


let machineProductConfigPostProcessing (fa : FileAction) (modified : bool) =
    Log.Infof "in machineProductConfigPostProcessing post %s %s %b" fa.action fa.dest modified
    postProcessBERecords ()
