// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundleJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.StarBundleJobs

open System
open System.IO
open System.Xml
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.ProcessMonitor
open TWC.SE.Util.BackChannelEvents
open TWC.I2.FS
open TWC.I2.FS.JobCommon
open TWC.I2.FS.StarBundle.StarBundleInfo
open TWC.I2.FS.StarBundle.VersionInfo
open TWC.I2.FS.StarBundle.Util
open TWC.I2.FS.StarBundle.StarBundleManager

let private proc context (sbi : StarBundleInfo) =
    try
        let allSucceeded = processBundle context sbi
        cleanUpSandbox()
        match allSucceeded with
        | true  -> File.Delete sbi.stagedFileName
        | false -> moveInvalidStarBundleInvalid sbi.stagedFileName
    with e ->
        Log.Errorf "Exception processing starbundle %s %A" sbi.stagedFileName e
        moveInvalidStarBundleInvalid sbi.stagedFileName


[<JobFactory("applyStarBundle", JobQueue.StarBundle)>]
[<JobFactorySummary("Apply StarBundle", "Apply pending StarBundles if the time has come", JobCategory.Data)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let applyStarBundles (context : JobContext) =
    getStagedBundles()
    |> List.choose isBundleReady
    |> List.iter (proc context)


[<JobFactory("stageStarBundle", JobQueue.StarBundle)>]
[<JobFactorySummary("Stage StarBundle", "Stage a StarBundle to be applied.", JobCategory.Data)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let stageStarBundle (context : JobContext)
                    ([<JobFuncParameter("Path to filename to store.", "")>] file : string) =

    let file = moveToStage file
    let info = buildStarBundleInfo file (extractManifest file)
    Log.Infof "Staging StarBundle. File: %s, Type %s, Version: %s, ApplyDate %s" file (info.bundleType.ToString()) info.version info.applyDate
    EventLogger.LogEvent(new StarBundleStageEvent(file, info.version))
    match isBundleReadyInfo file info with
    | Some info -> proc context info
    | None      -> cleanUpSandbox()




[<JobFactory("clearStarBundle", JobQueue.StarBundle)>]
[<JobFactorySummary("Clear StarBundle", "Removes all entries from [Type]Version.xml file and sets it back to empty Versions", JobCategory.Cleanup)>]
let clearStarBundle (context : JobContext)
                    ([<JobFuncParameter("Type of the bundle (Changeset or Managed).", "")>] bundleType : string) =

    let destRoot = getDestinationRoot bundleType

    let newVersions =
        List.fold
          (fun acc (ver : VersionInfo) ->
            try
               Log.Debugf "deleting file %s" ver.name
               File.Delete(Path.Combine(destRoot, ver.name))
               acc
            with e ->
                // INFERRED: comment not from the original; the version entry is kept when the delete fails
                Log.Errorf "could not delete file %s with exception %A" ver.name e
                ver :: acc)
          [] (getAllVersionsOnDisk bundleType)
    saveVersions bundleType newVersions



[<JobFactory("bootstrapStarBundle", JobQueue.StarBundle)>]
[<JobFactorySummary("Bootstrap StarBundle", "Overrides the managed StarBundleDescriptor with an empty one that only has the baseDir property set", JobCategory.Cleanup)>]
let bootstrapStarBundle (context : JobContext)
                        ([<JobFuncParameter("Id of this headend.", "")>] headendId : string) =

    createDir Config.ManagedConfigRoot

    let text = sprintf "<MachineConfig><HeadendId>%s</HeadendId></MachineConfig>" headendId
    let file = Path.Combine(Config.ManagedConfigRoot, "MachineConfig.xml")
    File.WriteAllText(file, text)
    updateZabbixCfg headendId



[<JobFactory("bootstrapStarFlags", JobQueue.StarBundle)>]
[<JobFactorySummary("Bootstrap StarFlags", "Overrides the managed StarFlags file with one that has only the passed in flags", JobCategory.Cleanup)>]
let bootstrapFlag (context : JobContext)
                  ([<JobFuncParameter("Flag to put on this box.", "")>] flag : string) =

    createDir Config.ManagedConfigRoot

    let text = sprintf "<StarFlags><Flag>%s</Flag></StarFlags>" flag

    File.WriteAllText(Path.Combine(Config.ManagedConfigRoot, "StarFlags.xml"), text)











[<JobFactory("resetAllStarBundleVersions", JobQueue.StarBundle)>]
[<JobFactorySummary("Reset All StarBundle Versions", "Reset the StarBundle Versions for all files in the specified catalog type.", JobCategory.Cleanup)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let resetAllStarBundleVersions (context : JobContext)
                               ([<JobFuncParameter("StarBundle Type.", "")>] bType : string) =

    saveVersions bType
       (List.map (fun v -> { v with version = "1" })
                 (getAllVersionsOnDisk bType)
       )













[<JobFactory("resetStarBundleVersions", JobQueue.StarBundle)>]
[<JobFactorySummary("Reset StarBundle Versions", "Resets specific entries from [Type]Version.xml as specified in the reset XML file", JobCategory.Cleanup)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let resetStarBundleVersions (context : JobContext)
                            ([<JobFuncParameter("Reset file.", "")>] file : string) =


    let doc = new XmlDocument()
    doc.Load file
    let bType = XmlUtil.GetAttr(doc.DocumentElement, "type")

    let versOnDisk = getAllVersionsOnDisk bType

    let resetVers =
        doc.SelectNodes("ResetFileVersions/File")
        |> Seq.cast<XmlNode>
        |> Seq.map (fun rn -> { name = XmlUtil.GetAttr(rn, "name"); version = "0"; deleted = false; appliedDate = DateTime.Now.ToString("MM/dd/yyyy hh:mm:ss tt") })
        |> Seq.distinctBy (fun rn -> rn.name)


        |> Seq.filter (fun rv -> List.exists (fun vo -> vo.name = rv.name) versOnDisk)
        |> Seq.toList

    if resetVers.Length > 0 then
        resetVers @ versOnDisk
        |> Seq.distinctBy (fun v -> v.name)
        |> Seq.toList
        |> saveVersions bType




[<JobFactory("getBundleVersions", JobQueue.Command)>]
[<JobFactorySummary("Get Bundle Versions", "Returns info about Managed and ChangeSet StarBundle versions. Leave File parameter empty.")>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let GetBundleVersionsJob (context : JobContext)
                         ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =

    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement("ChangesetInfo"))
    let success, xml =
        ["Changeset"; "Managed"]
        |> List.map (getVersions doc)
        |> keepErrorNodes
        |> Seq.toList
        |> appendErrorNodes doc.DocumentElement

    completeCommand commandId success xml


[<JobFactory("fixVersionFileJob", JobQueue.StarBundle)>]
[<JobFactorySummary("Fix Version Files", "Removes corrupted version files so that this client can continue receiving starbundles.", JobCategory.Status)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let fixVersinFileJob (context : JobContext) =
    let managedFile = VersionInfo.getVersionFileName "Managed"
    let changesetFile = VersionInfo.getVersionFileName "Changeset"

    checkFile managedFile
    checkBackupFile managedFile
    checkFile changesetFile
    checkBackupFile changesetFile

[<JobFactory("changeTimeZone", JobQueue.StarBundle)>]
[<JobFactorySummary("Change TimeZone and send notification", "Changes TimeZone and sends notification of TimeZone change. Restart the processes managed by the I2 Service.")>]
let changeTimeZone (context : JobContext)
                   ([<JobFuncParameter("New TimeZone value", "", false)>] timeZoneString : string) =
    if TimeZoneControl.SetTimeZone(timeZoneString) then
        Log.Infof "TimeZone has been successfully changed to %s." timeZoneString

        if not (File.Exists(Config.ProvisioningFlagPath)) then
            // notify the process monitor
            (createChannel Config.ProcessMonitorUri : II2Process).SendRefreshCachedCultureInfo()
