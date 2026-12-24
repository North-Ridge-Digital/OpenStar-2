// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundle\VersionInfo.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.VersionInfo

open System
open System.IO
open System.Xml.Linq
open TWC.Util.Logging
open TWC.I2.Util
open TWC.I2.FS.JobCommon
open TWC.I2.FS.StarBundle.StarBundleInfo

// INFERRED: placement of the two literals (they have no sequence points); comments and blank lines are not from the original
let private VERSION_LOCATION = "State/StarBundleVersions"
let private VERSION_SUFFIX = "Versions.xml"

type VersionInfo =
    { name : string
      version : string
      deleted : bool
      appliedDate : string }





let checkVersion (fa : FileAction) (versions : VersionInfo list) =
    match versions |> List.tryFind (fun i -> i.name = fa.dest) with
    | Some(v) ->

        let actionVersionNewer = uint64 v.version < uint64 fa.version
        if not actionVersionNewer then Log.Debugf "File '%s' is not for this star. Bundle version: '%s' is older then local version'%s'. Skipping" fa.dest fa.version v.version
        actionVersionNewer
    | None -> true



let getVersionFileName bundleType =
    let versionFileLocation = Path.Combine(Config.RootPath, VERSION_LOCATION)
    createDir versionFileLocation
    Path.Combine(versionFileLocation, bundleType + VERSION_SUFFIX)


let private xmlToVersion (ver : XElement) =
    {
        name = attrStr ver "name"
        version = attrStr ver "version"
        deleted = attrBool ver "deleted"
        appliedDate = attrStr ver "appliedDate"
    }


let private versionToXml (ver : VersionInfo) =
    xelem "File"
        [ xatt "name" ver.name
          xatt "version" ver.version
          xatt "deleted" ver.deleted
          xatt "appliedDate" ver.appliedDate

        ]


let private getVersions versionFileName =
    Log.Debugf "%s" versionFileName

    XDocument.Load(versionFileName : string).Element(xname "Versions").Elements()
    |> Seq.toList
    |> List.map xmlToVersion







let getAllVersionsOnDisk bundleType =
    let versionFileName = getVersionFileName bundleType
    if File.Exists versionFileName then
        getVersions versionFileName
    else List.empty


let updateVersion (action : FileAction) (isDeleted : bool) =
    { name = action.dest; version = action.version; deleted = isDeleted; appliedDate = now() }


let saveVersions bundleType (vers : VersionInfo list) =
    let doc = xdoc [xelem "Versions" (List.map versionToXml vers)]
    File.WriteAllText(getVersionFileName bundleType, doc.ToString())
