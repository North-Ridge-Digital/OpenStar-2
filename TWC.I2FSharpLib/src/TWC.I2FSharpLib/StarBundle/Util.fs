// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundle\Util.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.Util

open System
open System.IO
open TWC.Util.Logging
open TWC.I2.Util
open TWC.I2.FS.JobCommon
open TWC.I2.FS.StarBundle.StarBundleInfo

// INFERRED: comments, blank lines and the open list are not from the original (lines follow the PDB)

let private STAR_BUNDLE_EXTENSION = ".zip"






let internal isForThisStar (fa : FileAction) =
    let mcm = MachineConfigManager ()
    let localHeadendId = mcm.GetHeadendId()

    let checkHeadendId () =
        if System.String.IsNullOrEmpty fa.heId then
            true
        elif System.String.IsNullOrEmpty localHeadendId then
            Log.Debug(sprintf "File '%s' is not for this star. Expected headendId: '%s', Local headendId is empty. Skipping" fa.dest fa.heId)
            false
        elif localHeadendId <> fa.heId then
            Log.Debug(sprintf "File '%s' is not for this star. Expected headendId: '%s', Local headendId: '%s'. Skipping" fa.dest fa.heId localHeadendId)
            false
        else
            true


    let checkStarFlags () =
        let flags = fa.starFlags.Split(',')
        if System.String.IsNullOrEmpty fa.starFlags then true
        elif mcm.HasAllFlags flags then true
        else
            Log.Info(sprintf "File '%s' is not for this star. Expected StarFlags: '%s', Local StarFlags: '%s'. Skipping" fa.dest fa.starFlags (mcm.GetFlags() |> Seq.toList |> prettyPrint))
            false

    // INFERRED: the original has no sequence point for the body expression
    checkHeadendId () && checkStarFlags ()


let internal getDestinationRoot (bType : string) =
    match bType.ToLower() with
    | "managed" -> Config.ResolveConfigPath("{ManagedRoot}")
    | "changeset" -> Config.ResolveConfigPath("{VizDataRoot}")
    | _ -> failwith "Invalid type of bundle provided"






let internal getStagedBundles () =
    if not (Directory.Exists Config.StarBundleStaging) then
        raise (DirectoryNotFoundException("StarBundle Staging Directory does not exist and will be created when a bunlde is moved there, cannot get Staged Bundles at this time"))

    let di = DirectoryInfo(Config.StarBundleStaging)
    di.GetFiles("*" + STAR_BUNDLE_EXTENSION)
    |> Seq.map (fun f -> f.FullName)
    |> Seq.toList



let internal moveToStage (file : string) =
    let stagingDir = Config.StarBundleStaging
    createDir stagingDir

    let sbFile = Path.GetFileName(Path.ChangeExtension(file, STAR_BUNDLE_EXTENSION))
    let stagedBundle = Path.Combine(stagingDir, sbFile)

    File.Delete(stagedBundle)
    File.Move(file, stagedBundle)
    stagedBundle



let internal cleanUpSandbox () =
    Log.Debug("cleanup sandbox")
    let dir = Path.Combine(Config.StarBundleStaging, "Sandbox")
    if Directory.Exists dir then Directory.Delete(dir, true)



let internal deleteEmptyDirForFile (file : string) =
    let fi = FileInfo file
    let dirName = fi.DirectoryName
    if Directory.Exists dirName then
        let dirs = Directory.GetDirectories(dirName)
        let files = Directory.GetFiles(dirName)
        if dirs.Length = 0 && files.Length = 0 then Directory.Delete dirName


let internal moveFileToDestination (src : string) (dst : string) =
    let dir = Path.GetDirectoryName(dst)
    createDir dir
    if File.Exists dst then
        File.Delete dst
    File.Move(src, dst)


let internal distinctActionsByLastDestAndHeadend =
    List.rev
    >> Seq.distinctBy (fun fa -> fa.dest, fa.derivedHeId)
    >> Seq.toList
    >> List.rev
