// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\UpgradeJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.UpgradeJobs
open System
open System.IO
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.I2.WCF
open TWC.Util.JobProcessor
open TWC.Util.Logging

let private buildErrorNode (file : string) (error : string) =
    let errMsg = sprintf "GetInstalledProductsJob: Error reading %s : %s" file error
    Log.Error errMsg
    //
    let doc = new XmlDocument()
    let root = doc.CreateElement("Errors")
    let errorsNode = doc.AppendChild(root)
    //
    let errNode = doc.CreateElement("Error")
    let msgNode = doc.CreateElement("Message")
    msgNode.AppendChild(doc.CreateTextNode(errMsg)) |> ignore
    errNode.AppendChild(msgNode) |> ignore
    errorsNode.AppendChild(errNode) |> ignore
    doc
//
//
//
let private getInstalledProductOrErrorDoc (file : string) =
        try
            let doc = new XmlDocument()
            doc.Load file
            doc
        with
        | ex ->      buildErrorNode file ex.Message
//
//
//
//
[<JobFactory("getInstalledProducts", JobQueue.Command)>]
[<JobFactorySummary("Get Installed Products", "Gets products from the System\\Upgrades\\Catalogs.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let getInstalledProducts (context : JobContext)
                         ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement("SystemUpgradeCatalogs"))
    //
    Directory.GetFiles(Config.UpgradesCatalogRoot, "*.xml")
    |> Array.map getInstalledProductOrErrorDoc
    |> Array.toSeq
    |> Seq.iter (fun e -> root.AppendChild(doc.ImportNode(e.DocumentElement, true)) |> ignore)
    //
    completeCommand commandId true doc
//
//
//
[<JobFactory("cancelUpgrade", JobQueue.Admin)>]
[<JobFactorySummary("Cancel Upgrade", "Removes a stored or staged new release.", JobCategory.Install)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let cancelUpgradesJob (context : JobContext)
                      ([<JobFuncParameter("Release to cancel.", "")>] releaseName : string) =
    if releaseName = System.String.Empty then failwith "ReleaseName required"
    //
    let storePath = Path.Combine(Config.SystemRoot, "Upgrades\\Pending\\" + releaseName + ".zip")
    let stagePath = Path.Combine(Config.SystemRoot, "Upgrades\\" + releaseName + ".zip")
    //
    if File.Exists storePath then File.Delete storePath |> ignore
    if File.Exists stagePath then File.Delete stagePath |> ignore
//
//
[<JobFactory("displayUpgrades", JobQueue.Status)>]
[<JobFactorySummary("Display Upgrades", "Displays a list of pending upgrades.", JobCategory.Install)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let displayUpgradesJob (context : JobContext) =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement("PendingUpgrades"))
    //
    let dir = Path.Combine(Config.SystemRoot, "Upgrades\\")
    Directory.GetFiles(dir, "*.zip")
    |> Seq.toList
    |> List.iter (fun f -> appendTextElementIgnore root "Upgrade" (Path.GetFileName(f)))
    doc
//
//
[<JobFactory("storeUpgrade", JobQueue.Admin)>]
[<JobFactorySummary("Store Upgrade", "Puts the upgrade file to Managed\\System\\Upgrades\\Pending directory", JobCategory.Install)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let storeUpgradeJob (context : JobContext)
                    ([<JobFuncParameter("Path to filename to store.", "")>] file : string)
                    ([<JobFuncParameter("New filename to store as.", "")>] releaseName : string) =
    //
    if releaseName = System.String.Empty then failwith "ReleaseName required"
    //
    let destDir = Path.Combine(Config.SystemRoot, "Upgrades\\Pending\\")
    let dest = Path.Combine(destDir, releaseName + ".zip")
    //
    if not (Directory.Exists destDir) then Directory.CreateDirectory destDir |> ignore
    if File.Exists dest then File.Delete dest |> ignore
    File.Move(file, dest)
//
//
//
[<JobFactory("stageUpgrade", JobQueue.Admin)>]
[<JobFactorySummary("Stage Upgrade", "Stages new release.", JobCategory.Install)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let stageUpgradeJob (context : JobContext)
                    ([<JobFuncParameter("Release to stage.", "")>] releaseName : string)
                    ([<JobFuncParameter("Install Immediately?", false)>] installImmediately : bool) =
    if releaseName = System.String.Empty then failwith "ReleaseName required"
    //
    let storePath = Path.Combine(Config.SystemRoot, "Upgrades\\Pending\\" + releaseName + ".zip")
    let stagePath = Path.Combine(Config.SystemRoot, "Upgrades\\" + releaseName + ".zip")
    //
    if File.Exists stagePath then File.Delete stagePath |> ignore
    File.Move(storePath, stagePath)
    //
    if installImmediately then (createChannel Config.I2Service.RemotingUri : II2Service).InstallUpdate(releaseName)
//
//
//
[<JobFactory("installUpgrades", JobQueue.Admin)>]
[<JobFactorySummary("Install Upgrades", "Installs new releases.", JobCategory.Install)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let installUpgradesJob (context : JobContext) =
    (createChannel Config.I2Service.RemotingUri : II2Service).InstallUpdates()
