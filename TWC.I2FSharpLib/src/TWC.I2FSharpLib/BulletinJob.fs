// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\BulletinJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Bulletin.Job

open System
open System.IO
open System.Xml
open System.Diagnostics
open System.ServiceModel
open TWC.Util
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.WCF
open TWC.I2.JobFactory
open TWC.I2.PlaylistManagement
open TWC.I2.FS
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon
open TWC.I2.FS.PlaylistJobs
open TWC.I2.FS.Bulletin.BCommon
open TWC.I2.FS.Bulletin.Category







let private generatePlaylist newCrawlInfo (root : XmlNode) =
    let dur = newCrawlInfo.duration.Value * FRAMES_PER_SECOND
    Log.Debugf "Bulletin: new Crawls Doc: %A" (string root.OwnerDocument.OuterXml)
    Log.Debugf "Bulletin: trying to build playlist for duration: %d" dur

    let checkForDomesticSDFlag =
        (new MachineConfigManager()).GetFlags()
        |> Seq.exists (fun flag -> flag.ToLower () = "domestic_sd_universe")

    let flavors =
        if checkForDomesticSDFlag then
            flavorsSD
        else
            flavorsHD

    let playlistParameters = new PlaylistParameters("BulletinCrawl", System.String.Join(";", flavors), dur)
    let playlistBldr = new PlaylistBuilder(dal, playlistParameters)
    match playlistBldr.GeneratePlaylist(new DynamicPlaylistEngine(imageSeqs, cmrs)) with
    | null -> Log.Debugf "Load is null"
    | doc -> // INFERRED: name of the matched document
        let refNodes = doc.DocumentElement.SelectNodes("Window/Scenes/Scene/Refs/Ref")
        if refNodes = null || refNodes.Count = 0 then
            Log.Errorf "Error processing BulletinJob: Failed to properly generate BulletinCrawl playlist due to missing data. Missing Ref node in Render Control doc LoadPlaylist, Render Control doc: %A" (string doc.OuterXml)
        else
            if doc.DocumentElement <> null then importNodeDeepIgnore root doc.DocumentElement


let private setImmediateReplaceFlag newCrawlInfo (root : XmlNode) =
    match root.SelectSingleNode (sprintf "LoadPlaylist/Window[@id='%s']" Config.BulletinCrawlLayer) with
    | null -> ()
    | node ->
        let elem = node :?> XmlElement // INFERRED: local names node, elem
        elem.SetAttribute ("immediateReplace", (if newCrawlInfo.immediateReplace then "true" else "false"))


let private appendRunCommand root =
    let runNode = appendElement root "RunPlaylist"
    appendAttribute runNode "id" "BulletinCrawl"
    let startTime = System.DateTime.UtcNow.ToString "MM/dd/yyyy HH:mm:ss:00"
    appendAttribute runNode "startTime" startTime
    Log.Debugf "Generated a Run command for Bulletin Playlist with Playlist Id %s with Start Time %s" "BulletinCrawl" startTime


let private sendToRenderController (context : JobContext) (d : XmlDocument) =
    match context.Processor with
    | null -> Log.Warnf "BulletinJob: Context's process is null, bulletin playlist not sent - %s" (string d.OuterXml)
    | _ ->
        resetETCounter Config.PerfCtLastPlaylistBuildSuccessMisc
        executeRenderControlDocument context "BulletinCrawl" d
        Log.Infof "BulletinJob:  Sent bulletin playlist - %s" (string d.OuterXml)


let private generateRunCmd root newCrawlInfo =
    generatePlaylist newCrawlInfo root
    setImmediateReplaceFlag newCrawlInfo root
    appendRunCommand root


let private buildAndSendPlaylist newCrawlInfo context =
    let d, root = createDocument "RenderControl"
    match newCrawlInfo.bulletinCrawlsDoc with
    | Some doc -> generateRunCmd root newCrawlInfo
    | None     -> appendAttribute (appendElement root "CancelPlaylist") "id" "BulletinCrawl"
    sendToRenderController context d


let private updateDalWithActiveBulletin newCrawlInfo =
    match newCrawlInfo.bulletinCrawlsDoc with
    | Some doc -> dal.Store doc
    | None     -> dal.Delete ("BulletinCrawls", "active")


let private buildPlaylist newCrawlInfo context startup =
    let changed = checkForCrawlChanges newCrawlInfo // INFERRED: local name
    if changed || startup then
        buildAndSendPlaylist newCrawlInfo context
    else
        Log.Infof "BulletinJob: No changes - bulletin playlist not sent"


let private init () =
    cancelTimer ()
    ProductConfig.ResetMachineConfig ()
    dal.Clear ()
    ProductConfig.LoadConfig(Seq.empty, DataViewTimes.BuildDataViewTimes (), dal)


[<JobFactory("bulletinJob", JobQueue.HighPriorityData)>]
[<JobFactorySummary("Bulletin Job", "Build/Rebuild playlist to scroll active bulletins.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let runBulletin (context : JobContext)
                ([<JobFuncParameter("Executioner Startup Job", false)>] startup : bool) =


    try
        let productCfg = init()
        let newCrawlInfo = buildCrawlInfo System.DateTime.UtcNow productCfg
        updateDalWithActiveBulletin newCrawlInfo
        buildPlaylist newCrawlInfo context startup
        rescheduleBullJob newCrawlInfo
    with e ->
        let next = System.DateTime.UtcNow + System.TimeSpan.FromMinutes 5.0
        rescheduleBullJob { CrawlInfo.Default with nextRun = Some next }
        raise (new Exception("Error processing BulletinJob", e))


let execute (request : string) =
    use factory = new ChannelFactory<IExecutioner>(NetTcpBinding(), Config.Executioner.RemotingUri)
    factory.CreateChannel().ExecuteAsync(request)


[<JobFactory("testBulletinJob", JobQueue.HighPriorityData)>]
[<JobFactorySummary("Test Bulletin Job", "Insert a bulletin record, then start the bulletin job.", JobCategory.Test)>]
[<JobFactorySecurity(JobSecurityLevel.Support, false)>]
let testBulletin (context : JobContext)
                 ([<JobFuncParameter("Filename", "")>] filename : string) =


    try
        filename.Split(Path.PathSeparator)
        |> Array.iter (fun f -> StoreData.storeData context f)
        Log.Info("Executing testBulletinJob for " + filename)
        runBulletin context true
        let doc = XmlDocument()
        doc.Load(filename)
        doc.OuterXml
    with e ->
        e.ToString()


[<JobFactory("runBulletinTester", JobQueue.RoutineData)>]
[<JobFactorySummary("Test Bulletins", "Run the Bulletin Tester.", JobCategory.Test)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let runBulletinTester (context : JobContext)
                      ([<JobFuncParameter("Type", "", false, "SELECT:Flood Warning=flood;Thunderstorm Warning=thunderstorm;Tornado Warning=tornado")>] bulletinType : string)
                      ([<JobFuncParameter("Duration (minutes)", 60)>] duration : int) =



    let filename = Path.Combine(Config.RootPath, "BulletinTester.exe")
    let outputFilename = Toolbox.GetTempFileName(Config.VolatileRoot, "BulletinTesterResult.txt")
    let args = bulletinType + " " + duration.ToString() + " \"" + outputFilename + "\""
    Log.Info("Running the bulletin tester: " + args)
    if File.Exists(filename) then
        try
            let psi =
                new ProcessStartInfo(
                        Arguments = args,
                        CreateNoWindow = false,
                        ErrorDialog = false,
                        FileName = filename,
                        UseShellExecute = false,
                        WorkingDirectory = Config.RootPath
                        )
            let proc = Process.Start(psi)
            proc.WaitForExit() |> ignore
            let result = File.ReadAllText(outputFilename)
            File.Delete(outputFilename)
            result
        with ex ->
            ex.ToString()
    else
        "The Bulletin Tester is not installed."
