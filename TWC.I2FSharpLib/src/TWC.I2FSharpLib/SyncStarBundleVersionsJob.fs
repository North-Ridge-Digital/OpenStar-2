// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\SyncStarBundleVersionsJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.SyncStarBundleVersionsJob
open System
open System.IO
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.JobFactory
open TWC.Util.JobProcessor


let private dontDelete = [ "scene\\i2"
                           "shapes\\"
                           "device\\"
                           "image\\clipimages\\"
                           "image\\dynamic\\"
                           "config\\machineconfig.xml"
                           //
                         ]
//
//
type private Version = { lcName : string; version : uint64; name : string; deleted : bool }
//
//
//
//
//
//
//
//
let private getAttribute (attributes : XmlAttributeCollection) (name : string) (dflt : string) =
    let node = attributes.GetNamedItem(name)
    if node <> null then node.Value else dflt
//
//
let private createVersion (n : XmlNode) =
    let a = n.Attributes
    let getAttrib = getAttribute a
    { lcName = (getAttrib "name" "unknown").ToLower()
      version = Convert.ToUInt64(getAttrib "version" "0")
      name = getAttrib "name" "unknown"
      deleted = string2Bool (getAttrib "deleted" "false")
      //
    }
//
//
let private loadXML (path : string) =
    let doc = new XmlDocument()
    doc.Load(path)
    doc
//
//
//
let private eliminateDuplicates vers =
    List.sort vers
    |> List.fold (fun m v -> Map.add v.lcName v m) Map.empty
    |> Map.toList
    |> List.fold (fun l (k, v) -> v :: l) []
//
//
let private loadVersions verPath =
    let doc = loadXML verPath
    doc.DocumentElement.SelectNodes("File")
    |> Seq.cast<XmlNode>
    |> Seq.toList
    |> List.map createVersion
    |> eliminateDuplicates
//
//
//
let private getAllFiles (dir : string) =
    Directory.GetFiles(dir, "*", SearchOption.AllDirectories) |> Seq.toList
    |> List.map (fun s -> s.Remove(0, dir.Length).ToLower())
//
//
let private removeFilesNotInVersion vers files (root : string) =
    files
    |> List.filter (fun name -> not (List.exists (fun v -> v.lcName = name) vers))
    |> List.filter (fun (name : string) -> not (List.exists (fun dd -> name.StartsWith(dd)) dontDelete))
    |> List.iter (fun f -> File.Delete(root + f))
//
//
let private filterVersionsNotOnDisk vers files =
    vers |> List.filter (fun v -> List.exists (fun name -> name = v.lcName) files)
//
//
let private appendFileElement (doc : XmlDocument) (parent : XmlNode) v =
    let elem = doc.CreateElement("File")
    elem.SetAttribute("name", v.name)
    elem.SetAttribute("version", Convert.ToString(v.version))
    if v.deleted then elem.SetAttribute("deleted", sprintf "%b" v.deleted)
    parent.AppendChild(elem) |> ignore
//
//
let private writeVersionDoc (versionPath : string) activeVers deletedVers =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement("Versions"))
    //
    deletedVers @ activeVers
    |> List.sort
    |> List.iter (fun v -> appendFileElement doc root v)
    doc.Save(versionPath)
//
//
let private syncTree versionPath rootPath =
    let activeVers, deletedVers = loadVersions versionPath |> List.partition (fun v -> not v.deleted)
    let allFilesOnDisk = getAllFiles rootPath
    removeFilesNotInVersion activeVers allFilesOnDisk rootPath
    //
    writeVersionDoc versionPath (filterVersionsNotOnDisk activeVers allFilesOnDisk) deletedVers
//
[<JobFactory("syncStarBundleVersions", JobQueue.StarBundle)>]
[<JobFactorySummary("Sync StarBundle Versions Job", "Sync StarBundleVersion(s) with whats on disk", JobCategory.Data)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let SyncStarBundleVersionsJob (context : JobContext) =
    //
    syncTree "c:\\Program Files\\TWC\\I2\\State\\StarBundleVersions\\ManagedVersions.xml" "c:\\Program Files\\TWC\\i2\\managed\\"
    //
    syncTree "c:\\Program Files\\TWC\\I2\\State\\StarBundleVersions\\ChangeSetVersions.xml" "c:\\Program Files\\vizrt\\viz\\data\\"
    //
    GC.Collect()
