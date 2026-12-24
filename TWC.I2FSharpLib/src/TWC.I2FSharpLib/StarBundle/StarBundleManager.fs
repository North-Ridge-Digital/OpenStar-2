// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundle\StarBundleManager.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.StarBundleManager

open System
open System.IO
open System.Text.RegularExpressions
open System.Xml
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.SE.Util
open TWC.SE.Util.Zip
open TWC.SE.Util.BackChannelEvents
open TWC.I2.Util
open TWC.I2.FS
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.StarBundle.StarBundleInfo
open TWC.I2.FS.StarBundle.VersionInfo
open TWC.I2.FS.StarBundle.Util
open TWC.I2.FS.StarBundle.LockedCounter
open TWC.I2.FS.StarBundle.StarBundleProcessors

let zipCache = new FileObjectCache<ZipUtility>((fun key -> new ZipUtility(key)), false)
let filesCounter = new LockedCounter("filesCounter")
let thruputCounter = new LockedCounter("throughputCounter")

let preProcessors =
    [ ("^Config[\\\\|/]MachineConfig\\.xml$",        "StarBundleProcessors.McPreProcessing",   fun fa modified -> machineConfigPreProcessing fa modified);
      ("^Config[\\\\|/]MachineProductCfg\\.xml$",    "StarBundleProcessors.MpcPreProcessing",  fun fa modified -> machineProductConfigPreProcessing fa modified);
      ("^Config[\\\\|/]StarFlags\\.xml$",            "StarBundleProcessors.SfPreProcessing",   fun fa modified -> starFlagsPreProcessing fa modified) ]


let postProcessors =
    [ ("^DataViewDescriptors[\\\\|/]Local.*\\.xml$", "StarBundleProcessors.DpGenerate",        fun fa modified -> dpGenerate fa modified);
      ("^Mapping[\\\\|/].*Mapping\\.xml$",           "StarBundleProcessors.MoveMappingToDal",  fun fa modified -> moveMappingToDal fa modified);
      ("^Config[\\\\|/]MachineProductCfg\\.xml$",    "StarBundleProcessors.MpcPostProcessing", fun fa modified -> machineProductConfigPostProcessing fa modified) ]



let private getDestinationFileName (bundleInfo : StarBundleInfo) (dest : string) =
    if Path.IsPathRooted(dest) then
        raise (new Exception(sprintf "Dest path '%s' in bundle '%s-%s' is already rooted" dest (bundleInfo.bundleType.ToString()) bundleInfo.version))

    Path.Combine(getDestinationRoot (bundleInfo.bundleType.ToString()), dest)



let private getExtractedTempFileName (bundleInfo : StarBundleInfo) (src : string) =
    let sandbox = Path.Combine(Config.StarBundleStaging, "Sandbox")
    createDir sandbox
    Path.Combine(sandbox, Path.GetFileNameWithoutExtension(bundleInfo.stagedFileName) + src)



let private extractEntryToSandbox (bundleInfo : StarBundleInfo) (src : string) (zipUtil : ZipUtility) =
    let extractedFile = getExtractedTempFileName bundleInfo src
    File.Delete extractedFile
    zipUtil.Extract(src, extractedFile)
    extractedFile



let private logHookStart (fa : FileAction) (name : string) = function
    | Pre  -> EventLogger.LogEvent(new StarBundlePreProcessBeginEvent(fa.dest, name, fa.version))
    | Post -> EventLogger.LogEvent(new StarBundlePostProcessBeginEvent(fa.dest, name, fa.version))



let private logHookEnd (fa : FileAction) (name : string) (success : bool) = function
    | Pre  -> EventLogger.LogEvent(new StarBundlePreProcessEndEvent(fa.dest, name, fa.version, success))
    | Post -> EventLogger.LogEvent(new StarBundlePostProcessEndEvent(fa.dest, name, fa.version, success))


let private enqueue (context : JobContext) (wr : WorkRequest) (fa : FileAction) =
    let processor = context.Processor
    if processor <> null then context.Processor.Enqueue(wr)
    else
        Log.Debugf "processor is null, cannot call job on destination %s" fa.dest


let private runHook name hook (fa : FileAction) isDiff context hookType =
    logHookStart fa name hookType
    let success =
        try
            hook fa isDiff
            |> List.iter (fun wr -> enqueue context wr fa)
            true
        with e ->
            Log.Errorf "Exception occured while running StarBundle hook %s on %s: %A" name fa.dest e
            false
    logHookEnd fa name success hookType


let private runHooks (fa : FileAction) isDiff context hookType =
    List.filter (fun (regex, _, _) -> Regex(regex, RegexOptions.IgnoreCase).Match(fa.dest).Success)
    >> List.iter (fun (_,name,hook) -> runHook name hook fa isDiff context hookType)


let private applyAddOrUpdate (fa : FileAction) manifest versOnDisk context zipUtil =
    try
        Log.Infof "doing the add/update action on %s" fa.dest

        let dstFileName = getDestinationFileName manifest fa.dest
        let sandboxFileName = extractEntryToSandbox manifest fa.src zipUtil
        let filesDifferent =
            if File.Exists dstFileName then SETools.CompareFiles(dstFileName, sandboxFileName) |> not else true

        let fa = { fa with sboxFile = sandboxFileName }

        let fsize = (FileInfo sandboxFileName).Length





        Log.Infof "file size (bytes) %d" fsize


        let fileSize = (FileInfo sandboxFileName).Length
        let _, elapsedMovetime = time (fun () ->
            runHooks fa filesDifferent context Pre preProcessors
            moveFileToDestination sandboxFileName dstFileName
            runHooks fa filesDifferent context Post postProcessors
            )

        if elapsedMovetime.TotalMilliseconds > 0.0 then
            Log.Infof "file move rate (bps) %8.2f" (float fileSize / elapsedMovetime.TotalMilliseconds / 1000.0)
            filesCounter.Add (decimal fsize)
            thruputCounter.Add(decimal fileSize / decimal elapsedMovetime.TotalMilliseconds / 1000.0M)

        let versionInfo = updateVersion fa false
        true, Some versionInfo
    with e ->
        Log.Errorf "Exception occured while executing add/update action on %s: %A" fa.dest e
        false, None


let private applyDelete (fa : FileAction) manifest versions context =
    try
        Log.Infof "doing the delete action on %s" fa.dest

        let file = getDestinationFileName manifest fa.dest

        runHooks fa true context Pre preProcessors
        if File.Exists file then
            File.Delete file
        deleteEmptyDirForFile file
        runHooks fa true context Post preProcessors

        true, Some (updateVersion fa true)
    with e ->
        Log.Errorf "Exception occured while executing add/update action on %s: %A" fa.dest e
        false, None


let private filterVersions =
    List.fold (fun acc (uv : VersionInfo) -> List.filter (fun v -> v.name <> uv.name) acc)


let private (|AddOrUpdate|Delete|) (fa : FileAction) =
    if fa.action.Equals("delete", System.StringComparison.CurrentCultureIgnoreCase) then Delete else AddOrUpdate

let private applyAddUpdateOrDeleteAction fa versOnDisk manifest context zipUtil =
    match fa with
    | AddOrUpdate ->

        if checkVersion fa versOnDisk then applyAddOrUpdate fa manifest versOnDisk context zipUtil else true, None
    | Delete ->
        if checkVersion fa versOnDisk then applyDelete fa manifest versOnDisk context else true, None



let private applyActions actions (manifest : StarBundleInfo) context zipUtil =
    let versOnDisk = getAllVersionsOnDisk (manifest.bundleType.ToString())

    let successfulAction, failedActions =
        actions
        |> List.map (fun fa -> applyAddUpdateOrDeleteAction fa versOnDisk manifest context zipUtil)
        |> List.partition (fun (success, versionInfo) -> success)
        |> (fun (succeeded, failed) ->
                List.map snd succeeded, List.map snd failed)
    let updatedVersions =
        successfulAction
        |> List.choose id

    let allSucceeded = failedActions.Length = 0

    let filteredVersions = filterVersions versOnDisk updatedVersions
    filteredVersions @ updatedVersions, allSucceeded


let moveManifestToVolatile (manifest : StarBundleInfo) =
    let starBundleVolataileRoot = Path.Combine(Config.VolatileRoot, "StarBundleManifests")
    let manifestSavePath = Path.Combine(starBundleVolataileRoot, Path.GetFileName(manifest.manifestFilePath))
    if not (Directory.Exists(starBundleVolataileRoot)) then Directory.CreateDirectory starBundleVolataileRoot |> ignore
    File.Delete manifestSavePath
    File.Move(manifest.manifestFilePath, manifestSavePath)



let internal processBundle (context : JobContext) (manifest : StarBundleInfo) =
    Log.Infof "Processing Bundle %s" manifest.stagedFileName
    Log.Debugf "bundle: \n%s" (manifest.ToString())
    try
        let actions =
            manifest.fileActions
            |> distinctActionsByLastDestAndHeadend
            |> List.filter isForThisStar

        if actions.IsEmpty then
            Log.Infof "There were no actions defined for this star"
        else
            Log.Infof "Distinct actions for this star: \n%s" (prettyPrint actions)

        filesCounter.ResetCount
        thruputCounter.ResetCount

        let zipUtil = zipCache.Get manifest.stagedFileName

        let (rets, allSucceeded), elapsedMovetime = time (fun () -> applyActions actions manifest context zipUtil)
        Log.Infof "applyActions %s" (elapsedMovetime.ToString("dd\\.hh\\:mm\\:ss\\.ff"))

        if filesCounter.GetCount > 0 then
            let deciCounter = decimal filesCounter.GetCount
            Log.Infof "Files processed %d" filesCounter.GetCount
            Log.Infof "File size avg %8.2M" (filesCounter.GetSum / deciCounter)
            Log.Infof "File BPS avg %8.2M" (thruputCounter.GetSum / deciCounter)

        saveVersions (manifest.bundleType.ToString()) rets
        moveManifestToVolatile manifest
        allSucceeded
    finally
        if zipCache <> null then zipCache.Clear ()




let listPendingStarBundles () =
    getStagedBundles () |> List.map (fun fn ->

        (new FileInfo(fn)).Name)




let listFileVersions bundleType =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement(sprintf "%sVersions" bundleType))

    let appendEl (vi : VersionInfo) =
        let el = doc.CreateElement "FileVersion"
        appendAttribute el "name" vi.name
        appendAttribute el "version" vi.version
        appendAttribute el "deleted" (vi.deleted.ToString())
        appendAttribute el "appliedDate" vi.appliedDate
        root.AppendChild el |> ignore

    getAllVersionsOnDisk bundleType
    |> List.iter appendEl
    doc



let internal getVersions (doc : XmlDocument) vType =
    try
        let vers = listFileVersions vType
        if vers.DocumentElement <> null then
            let info = doc.ImportNode(vers.DocumentElement, true)
            doc.DocumentElement.AppendChild info |> ignore
        Choice1Of2 ""
    with e ->

        Log.Errorf "Exception occured while executing GetStarBundleVersionsJob: %A" e
        Choice2Of2 e.Message


let internal checkFile file =
    try
        if not (File.Exists(file)) then
            Log.Warnf "StarBundle Version file does not exist: %s" file
        else
            let doc = new XmlDocument()
            doc.Load file
            Log.Debugf "Loaded Starbundle version file successfully %s" file
    with
    | :? XmlException as xe ->
        Log.Errorf "ERROR LOADING XML FROM STARBUNDLE VERSION FILE : %s, EXCEPTION: %A" file xe
        deleteFile file
    | e ->
        Log.Errorf "EXCEPTION LOADING STARBUNDLE VERSION FILE %s, %A" file e
        deleteFile file


let internal checkBackupFile file =
    let backupFile = file + ".backup"
    if File.Exists(file) then
        Log.Debugf "Save Starbundle version backup file %s" backupFile
        doFileCopy file backupFile
    else
        Log.Warnf "Restore StarBundle version file from backup: %s" file
        doFileCopy backupFile file
        checkFile file
    System.GC.Collect()
