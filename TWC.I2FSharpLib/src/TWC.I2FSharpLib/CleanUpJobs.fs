// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\CleanUpJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.CleanUpJobs
open System
open System.IO
open System.Text.RegularExpressions
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.I2.JobFactory
open TWC.I2.FS.JobCommon
type ExpirationType =
    | CreateTime
    | LastWriteTime
    | LastAccessTime
    member x.GetExpTime (fi : FileInfo) =
        match x with
        | CreateTime                 -> fi.CreationTime
        | LastWriteTime              -> fi.LastWriteTime
        | LastAccessTime             -> fi.LastAccessTime

//
//
let private deleteExpiredFile (expiration : TimeSpan) (expirationType : ExpirationType) (fileInfo : FileInfo) =
    let exp = expirationType.GetExpTime fileInfo
    //
    if (DateTime.Now - exp) > expiration then
        try
            Log.Debugf "deleting file %s" fileInfo.FullName
            fileInfo.Attributes <- FileAttributes.Normal
            fileInfo.Delete()
        with e ->
            Log.Errorf "could not delete file %s (skipping this file), %A" fileInfo.FullName e

//
//
let private isOkToDelete (di : DirectoryInfo) =
    if not di.Exists then false
    else
        if di.GetFiles("*.*", SearchOption.AllDirectories).Length = 0 then
            di.Attributes <- FileAttributes.Normal
            true
        else
            false

//
let private filterFiles regex =
    Array.choose (fun (f : FileInfo) -> if Regex.IsMatch(f.FullName, regex) then Some f else None)

let private filterFolders regex =
    List.choose (fun (s : string) -> if regex <> "" && Regex.IsMatch(s, regex) then None else Some s)

//
let private getDirs dirName isRecursive =
    if not (Directory.Exists dirName) then
        Log.Warnf "CleanUpJob: %s does not exist" dirName
        List.empty
    else
        let searchOption = if isRecursive then SearchOption.AllDirectories
                                          else SearchOption.TopDirectoryOnly
        //
        Toolbox.GetFilePath dirName :: (Directory.GetDirectories(Toolbox.GetFilePath dirName, "*", searchOption) |> Array.toList)

//
//
let private deleteEmpties deleteEmptyDirs (dirs : string list) =
    if deleteEmptyDirs then
        dirs
        |> List.iter (fun f ->
            let di = DirectoryInfo f
            if isOkToDelete di then di.Delete(true))

//
//
let cleanDir dirName filePattern isRecursive expiration expirationType deleteEmptyDirs processLimit excludeFolders =
    try
        let dirs = getDirs dirName isRecursive
        //
        dirs
        |> filterFolders excludeFolders
        |> List.fold (fun acc dir ->
            let di = DirectoryInfo dir
            acc @ (di.GetFiles() |> filterFiles filePattern |> Array.toList)) []
        |> List.toArray
        |> (fun a -> if processLimit > 0 then Array.sub a 0 (min dirs.Length processLimit) else a)
        |> Array.iter (fun fi ->
                deleteExpiredFile expiration expirationType fi)
        //
        deleteEmpties deleteEmptyDirs dirs
        //
    with ex ->
        Log.Errorf "cleanDir in %s received exception %s" dirName ex.Message

//
let private logError path (ex : exn) =
    Log.Errorf "ClearCatalogJob: error deleting %s: %s" path ex.Message

//
let private deleteFile (file : FileInfo) =
    try
        if file.Attributes &&& FileAttributes.ReadOnly = FileAttributes.ReadOnly then
            Log.Debugf "ClearCatalogJob: removing ReadOnly attribute %s" file.FullName
            file.Attributes <- FileAttributes.Normal
        //
        Log.Debugf "ClearCatalogJob: deleting %s" file.FullName
        file.Delete()
    with ex ->
        logError file.FullName ex

//
let private deleteDirectory path =
    try
        Log.Debugf "ClearCatalogJob: deleting %s" path
        Directory.Delete path
    with ex ->
        logError path ex

//
//
let rec private deleteFiles deleteDirecory path =
    Directory.GetDirectories(path)
    |> Seq.iter (deleteFiles true)
    //
    (new DirectoryInfo(path)).GetFiles() |> Seq.iter deleteFile
    // INFERRED: one line (the original pipeline spans lines 125-126); kept on 125 so the closure is deleteFiles@125-1
    //
    if deleteDirecory then deleteDirectory path

let private clearCatalog catalog vizDataDir =
    if String.IsNullOrEmpty catalog then
        //
        if (DirectoryInfo(vizDataDir).Attributes &&& FileAttributes.Hidden) <> FileAttributes.Hidden then
            //
            let catalogPath = Path.Combine(Config.VizDataRoot, "ChangesetCatalog.xml")
            if File.Exists catalogPath then File.Delete catalogPath
            //
            deleteFiles false vizDataDir
    else
        let catalogPath = Path.Combine(vizDataDir, catalog)
        if Directory.Exists catalogPath then
            deleteFiles true catalogPath

//
//
//
//
[<JobFactory("cleanUpAltVolatileJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Alternative Volatile Directory", "Removes old files from the alternative volatile directory.(D-Drive)", JobCategory.Cleanup)>]
let cleanUpAltVolatileJob (context : JobContext) =
    cleanDir Config.AltVolatileRoot ".*" true (TimeSpan.FromDays(1.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpEventsJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Events", "Removes old files from the Events directory.", JobCategory.Cleanup)>]
let cleanUpEventsJob (context : JobContext) =
    cleanDir (Path.Combine(Config.RootPath, "Events")) ".*" true (TimeSpan.FromDays(10.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpImageCutsJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Derived Image Cuts", "Removes old image cuts from the Data/ImageCuts directory.", JobCategory.Cleanup)>]
let cleanUpImageCutsJob (context : JobContext) =
    cleanDir Config.ImageCutsRoot ".*" true (TimeSpan.FromHours(6.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpLogsJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Logs", "Removes old files from the logs directory.", JobCategory.Cleanup)>]
let cleanUpLogsJob (context : JobContext) =
    cleanDir Config.LogRoot ".*" true (TimeSpan.FromDays(11.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpMoviesFolderJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Movie Directory", "Removes old files from the movies directory.(D:/TWC/I2/Movies)", JobCategory.Cleanup)>]
let cleanUpMoviesFolderJob (context : JobContext) =
    cleanDir "D:\\TWC\\I2\\Movies" ".*" false (TimeSpan.FromHours(20.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpNoConsoleLogsJob", JobQueue.Background)>]
[<JobFactorySummary("Clean viz NoConsole Logs", "Removes old files from the viz logs directory.", JobCategory.Cleanup)>]
let cleanUpNoConsoleLogsJob (context : JobContext) =
    cleanDir Config.VizNoConsoleLogsRoot ".*" true (TimeSpan.FromDays(11.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpVizRuntimeScenesJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Viz runtime scenes", "Removes all of the temporary .peak files in the _rumtime directories.", JobCategory.Cleanup)>]
let cleanUpVizRuntimeScenesJob (context : JobContext) =
    cleanDir Config.VizSceneRoot "^.*[\\\\|/]_runtime[\\\\|/].*\\.peak$" true (TimeSpan.FromHours(1.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpVocalClipsJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Vocal Clips", "Removes old files from the Volatile/VocalClips directory.", JobCategory.Cleanup)>]
let cleanUpVocalClipsJob (context : JobContext) =
    cleanDir (Path.Combine(Config.VolatileRoot, "VocalClips")) ".*" true (TimeSpan.FromHours(1.0)) LastAccessTime false 0 ""


[<JobFactory("cleanUpVolatileJob", JobQueue.Background)>]
[<JobFactorySummary("Clean Volatile", "Removes old files from the volatile directory.", JobCategory.Cleanup)>]
let cleanUpVolatileJob (context : JobContext) =
    cleanDir Config.VolatileRoot ".*" true (TimeSpan.FromDays(1.0)) LastWriteTime false 0 ""


[<JobFactory("cleanUpInvalidStarBundlesJob", JobQueue.Background)>]
[<JobFactorySummary("Clean InvalidStarBundles", "Removes old files from the InvalidStarBundles directory.", JobCategory.Cleanup)>]
let cleanUpInvalidStarBundlesJob (context : JobContext) =
    cleanDir Config.StarBundleInvalidBundles ".*" true (TimeSpan.FromDays(10.0)) LastWriteTime false 0 ""


[<JobFactory("clearData", JobQueue.Background)>]
[<JobFactorySummary("Clear Data", "Deletes all files in the Data directory tree.", JobCategory.Cleanup)>]
let clearDataJob (context : JobContext) =
    cleanDir Config.DataRoot ".*" true TimeSpan.Zero CreateTime true 0 ""
    createDir Config.DataRoot


[<JobFactory("clearOrigImages", JobQueue.Background)>]
[<JobFactorySummary("Clear Images", "Deletes all files in the Data/Image folder that are older than 1 day.", JobCategory.Cleanup)>]
let clearImagesJob (context : JobContext) =
    cleanDir Config.ImageRoot ".*" true (TimeSpan.FromDays(1.0)) CreateTime false 0 ""
    createDir Config.ImageRoot


[<JobFactory("cleanDALJob", JobQueue.Background)>]
[<JobFactorySummary("Clean DAL", "Removes expired entries from the Data Access Layer.", JobCategory.Cleanup)>]
let cleanDalJob (context : JobContext)
                ([<JobFuncParameter("Allows to specify that only specific record type will be deleted. Omitted or empty string mean all records", "", true)>]
                 recordType : string) =
    use dal = new DataAccessLayer()
    //
    if recordType <> "" then
        dal.Clean recordType
    else
        [ "BNRecord"
          "DerivedActualsRecord"
          "DerivedDaypartCompositeFcstVocalClips"
          "DerivedDaypartFcstVocalClips"
          "DerivedObsVocalClips"
          "DerivedWMRecord"
          "HeadlineVocalClips"
          "DerivedAirQuality"
          "DerivedBERecord" ]
        |> List.iter dal.Clean

//
//
//
[<JobFactory("clearCatalog", JobQueue.Background)>]
[<JobFactorySummary("Clear Catalog", "Deletes all files in a catalog directory tree.", JobCategory.Cleanup)>]
let clearCatalogJob (context : JobContext) ([<JobFuncParameter("The Catalog name", "")>] catalog : string) =
    Directory.GetDirectories(Config.VizDataRoot)
    |> Seq.iter (clearCatalog catalog)

