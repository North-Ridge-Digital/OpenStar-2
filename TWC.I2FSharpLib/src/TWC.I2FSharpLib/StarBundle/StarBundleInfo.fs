// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundle\StarBundleInfo.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.StarBundleInfo

open System
open System.IO
open System.Text
open System.Text.RegularExpressions
open System.Xml.Linq
open Printf
open TWC.Util.Logging
open TWC.I2.Util
open TWC.SE.Util.Zip
open TWC.I2.FS.JobCommon
// INFERRED: comments, blank lines and the open list are not from the original (lines follow the PDB)
exception UnknownBundleTypeException of string

type FileAction =
    { action : string
      src : string
      dest : string
      starFlags : string
      heId : string
      derivedHeId : string
      version : string
      sboxFile : string }


    override x.ToString() =
        let sb = StringBuilder ()
        bprintf sb "Action: %s, Src: %s, Dest: %s, StarFlags: %s, HeadendId: %s, Version: %s, Sandbox File: %s \n"
            x.action x.src x.dest x.starFlags x.heId x.version x.sboxFile
        sb.ToString()

type BundleType =
    | Changeset
    | Managed
    override x.ToString() =
        match x with
        | Changeset -> "Changeset"
        | Managed   -> "Managed"


type StarBundleInfo =
    { version : string
      applyDate : string
      bundleType : BundleType
      fileActions : FileAction list
      stagedFileName : string
      manifestFilePath : string }


    member x.IsTimeToProcess =
        System.DateTime.Parse(x.applyDate) < System.DateTime.UtcNow


    override x.ToString() =
        let sb = StringBuilder ()
        bprintf sb "Version: %A \n" x.version
        bprintf sb "ApplyDate: %s \n" x.applyDate
        bprintf sb "BundleType: %A \n" x.bundleType
        bprintf sb "FileActions: \n%s" (prettyPrint x.fileActions)
        bprintf sb "\n"
        sb.ToString ()



let private buildActionList ver =
    let mcm = MachineConfigManager()
    let localHeadendId = mcm.GetHeadendId()

    let getActionListItemOption (x : XElement) =

        let _name = x.Name.LocalName

        let _ver = attrStr x "version"
        let _ver = if _ver = "" then ver else _ver
        let _heId = attrStr x "heId"
        let fa =
            { action = _name
              src = attrStr x "src"
              dest = attrStr x "dest"
              starFlags = attrStr x "starFlags"
              heId = _heId
              derivedHeId = if System.String.IsNullOrEmpty _heId then localHeadendId else _heId
              version = _ver
              sboxFile = ""
            }

        Some fa

    List.choose getActionListItemOption


let private toBundleType (s : string) =
    if s.ToLower() = "managed" then Managed
    elif s.ToLower() = "changeset" then Changeset
    else raise (UnknownBundleTypeException(sprintf "unknown bundle type %s" s))






let internal buildStarBundleInfo (bundleName : string) (manifest : string) =
    Log.Debugf "Build StarBundleInfo for manifest: %s" manifest

    XDocument.Load(manifest) |> fun doc ->

        let root = doc.Root

        let fileActions =
            root.Element(xname "FileActions").Elements() |> Seq.toList
        let ver = elemAsString (root.Element(xname "Version"))
        let actions = buildActionList ver fileActions
        { version = ver
          applyDate = elemAsString (root.Element(xname "ApplyDate"))
          bundleType = toBundleType (elemAsString (root.Element(xname "Type")))
          fileActions = actions
          stagedFileName = bundleName
          manifestFilePath = manifest
        }









let internal moveInvalidStarBundleInvalid (stagedFileName : string) =
    let destFileName = sprintf "%s.%s%s" (Path.GetFileNameWithoutExtension(stagedFileName)) (DateTime.Now.ToString("MM-dd-yyyy hh-mm-ss tt")) (Path.GetExtension(stagedFileName))
    let destPath = Path.Combine(Config.StarBundleInvalidBundles, destFileName)
    File.Delete(destPath)
    File.Move(stagedFileName, destPath)




let private MANIFEST_REGEX = "MetaData[\\\\|/]manifest.xml"




let internal extractManifest (bundleName : string) =
    try
        use zipUtil = new ZipUtility(bundleName)

        let sandbox = Path.Combine(Config.StarBundleStaging, "Sandbox")
        createDir sandbox
        let manifestFile = Path.Combine(sandbox, Path.GetFileNameWithoutExtension(bundleName) + "manifest.xml")

        File.Delete(manifestFile)
        let matches = zipUtil.ExtractAllMatching(new Regex(MANIFEST_REGEX), sandbox)

        if matches = null || matches.Count <= 0 then
            raise (FileNotFoundException(sprintf "Manifest for Bundle %A could not be found" bundleName))

        File.Move(matches.[0], manifestFile)
        manifestFile
    with ex ->
        Log.Error("Exception extracting manifest for bBundle " + bundleName + ": " + ex.ToString())
        moveInvalidStarBundleInvalid bundleName
        raise ex












let internal getStarBundleInfo bundleName =
    extractManifest bundleName
    |> buildStarBundleInfo bundleName


let internal isBundleReadyInfo bundleName (info : StarBundleInfo) =
    if info.IsTimeToProcess then
        Log.Infof "Bundle %s ready to be applied" bundleName
        Some info
    else None









let internal isBundleReady bundleName =
    try
        getStarBundleInfo bundleName |> isBundleReadyInfo bundleName
    with ex -> None
