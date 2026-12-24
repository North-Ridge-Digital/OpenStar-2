// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\PlaylistJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.PlaylistJobs

open System
open System.Collections.Generic
open System.IO
open System.Xml
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.Util.Performance
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.I2.PlaylistManagement
open TWC.I2.WCF
open TWC.I2.JobFactory
open TWC.SE.Util
open TWC.SE.Util.BackChannelEvents
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon
open TWC.I2.FS.Ads
open TWC.I2.FS.AlternateNetworkFeed

let private RCPropName = "RenderController"
let private counterInterface = PerformanceCounterInterface()

let private getRenderController (context : JobContext) =
    let success, value = context.QueueProperties.TryGetValue(RCPropName)

    if success then
        value :?> IRenderController
    else
        Log.Info("establishing connection to RenderController...")
        let renderController : IRenderController = createChannel Config.RenderController.RemotingUri
        context.QueueProperties.Add(RCPropName, renderController)
        renderController


let private sendRenderControlDocument (context : JobContext) path =
    try
        Log.Infof "SendRenderControlDoc(\"%s\")" path

        (getRenderController context).ProcessDoc(path)

    with e ->
        context.QueueProperties.Remove(RCPropName) |> ignore
        Log.Errorf "error communicating with RenderController; %s" (e.ToString())
        reraise ()


let internal executeRenderControlDocument (context : JobContext) (id : string) (doc : XmlDocument) =
    try
        let rcdDir = Path.Combine(Config.VolatileRoot, "RenderControlDocs")
        createDir rcdDir

        let tempFile = Toolbox.GetTempFileName(rcdDir, sprintf "presentation-%s" id, ".xml")
        doc.Save(tempFile)

        sendRenderControlDocument context tempFile

    with e ->
        checkForAdFailure id (e.ToString())


let private checkStartTime startTime presentationId =
    match startTime with
    | "" -> Log.Infof "No start time provided for playlist %s. Assuming now (frame 0)." presentationId
            DateTime.UtcNow.ToString("MM/dd/yyyy HH:mm:ss:00")
    | _ -> startTime


let private getStartTimeWithPreRoll (preRoll : string) =
    let preRoll = if preRoll.Length = 0 then System.TimeSpan.FromSeconds(3.) else System.TimeSpan.Parse preRoll
    let startTime = System.DateTime.UtcNow + preRoll
    startTime.ToString("MM/dd/yyyy HH:mm:ss:00")


type DocType =
    | Run
    | Cancel


let private generateCancelOrRunDoc (docType : DocType) presentationId startTime =
    let docTypeName =
        match docType with
        | Run           -> "RunPlaylist"
        | Cancel        -> "CancelPlaylist"

    let doc, root = createDocument "RenderControl"
    let node = appendElement root docTypeName
    appendAttribute node "id" presentationId
    appendAttribute node "startTime" startTime
    doc


let private generateNoPlaylistDoc () =
    let doc, root = createDocument "RenderControl"
    let node = appendTextElement root "Playlist" "Neither a playlist nor a copy split was generated."
    doc

let private generatedCopySplit () =
    let doc, root = createDocument "RenderControl"
    let node = appendTextElement root "Playlist" "A copy split was generated."
    doc

let private generateCancelDoc = generateCancelOrRunDoc DocType.Cancel
let private generateRunDoc = generateCancelOrRunDoc DocType.Run







let private getDomesticSDHack flavor =
    let checkForDomesticSDFlag =
        (new MachineConfigManager()).GetFlags()
        |> Seq.exists (fun flag -> flag.ToLower() = "domestic_sd_universe")

    match flavor with
    | Match "^(domestic)/(.*)" [a; b] when checkForDomesticSDFlag             -> Some ("domesticSD/" + b)
    | Match "^(domesticAds)/(.*)" [a; b] when checkForDomesticSDFlag          -> Some ("domesticSDAds/" + b)
    | _                                                                       -> Some flavor





let private getPlaylist (context : JobContext) (playlistParameters : PlaylistParameters) =
    ProductConfig.ResetMachineConfig()

    Log.Debug("In getPlaylist: " + playlistParameters.ToString())





    let playlistValues = new System.Collections.Generic.Dictionary<string, string>()
    playlistValues.["flavor"] <- playlistParameters.Flavor
    playlistValues.["logo"] <- playlistParameters.Logo
    playlistValues.["tagInstanceId"] <- playlistParameters.TagInstanceId
    let dal = new DataAccessLayer(playlistValues)

    let playlistBuilder = new PlaylistBuilder(dal, context, playlistParameters)
    let playlist = playlistBuilder.GeneratePlaylist()
    let res =
        // INFERRED: the PDB places the Some case on line 147 and the null case on line 148
        match playlist with null -> None | _ -> Some playlist
    let cleanupRes = match playlistBuilder.CleanupPlaylist with
                     | null -> None
                     | _ -> Some playlistBuilder.CleanupPlaylist
    dal.Clear()
    res, playlistBuilder.CopySplitWasGenerated, cleanupRes


let private makeRenderControlDocument (playlist : XmlDocument option) =
    if playlist.IsSome then
        let renderControl = playlist.Value.CreateElement("RenderControl")
        let docRoot = playlist.Value.DocumentElement
        playlist.Value.RemoveChild(docRoot) |> ignore
        renderControl.AppendChild(docRoot) |> ignore
        playlist.Value.AppendChild(renderControl) |> ignore
    playlist





let private generatePlaylist (context : JobContext) (playlistParameters : PlaylistParameters) =
    let f = getDomesticSDHack playlistParameters.Flavor
    if f.IsSome then
        playlistParameters.Flavor <- f.Value
        Log.Info("running playlist builder: " + playlistParameters.ToString())
        let pl, wasCopySplit, cleanup = getPlaylist context playlistParameters
        (makeRenderControlDocument pl, wasCopySplit, makeRenderControlDocument cleanup)
    else
        (None, false, None)


let resetETCounter (counterName : string) =
    try
        counterInterface.ResetET(counterName, Config.PerfCtI2ClientCategory)
    with ex ->()


[<JobFactory("cancelPres", JobQueue.HighPriority)>]
[<JobFactorySummary("Cancel Playlist", "Cancels a playlist which has been loaded or is running in the RenderController.", JobCategory.PlaylistManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let cancelPlaylistJob (context : JobContext)
                      ([<JobFuncParameter("Presentation Id.", "")>] presentationId : string)
                      ([<JobFuncParameter("Start Time.", "")>] startTime : string)
                      ([<JobFuncParameter("State.", "")>] state : string) =


    let lowercasePresentationId = presentationId.ToLower()

    Log.Infof "Got A Cancel for Playlist Id %s with Cancel Time of %s, state = %s." lowercasePresentationId startTime state


    let cancelDoc = generateCancelDoc lowercasePresentationId (checkStartTime startTime lowercasePresentationId)

    Log.Infof "Cancel doc is %A" cancelDoc.OuterXml




    if state = "" then
        executeRenderControlDocument context lowercasePresentationId cancelDoc
    elif state = "ANF" then
        let ipAddress, iPrimaryChannel = getIRDInfo()
        let iChannel = AltFeed.GetCurrentChannel(ipAddress)
        if iChannel > 0 && iChannel <> iPrimaryChannel then
                      executeRenderControlDocument context lowercasePresentationId cancelDoc
                  else ()
    cancelDoc


let flavorType flavor =
    match flavor with
    | Match "^(domestic/LDL)(.*)" [a; b] -> "ldl"
    | Match "^(domestic/nationalLDL)(.*)" [a; b] -> "ldl"
    | Match "^(domestic/Sidebar)(.*)" [a; b] -> "sidebar"
    | Match "^(domestic/Bulletin)(.*)" [a; b] -> "Misc"
    | Match "^(domestic/)(.*)" [a; b] -> "LOT8"
    | Match "^(domesticAds/)(.*)" [a; b] -> "Misc"
    | _ -> "Misc"


let resetPerformanceCountersForPlaylist flavor =
    Log.Debugf "Resetting counter for [%s]." flavor
    match flavorType flavor with
    | "ldl"                            -> resetETCounter Config.PerfCtLastPlaylistBuildSuccessLDL
    | "sidebar"                            -> resetETCounter Config.PerfCtLastPlaylistBuildSuccessSidebar
    | "LOT8" -> resetETCounter Config.PerfCtLastPlaylistBuildSuccessLOT8
    | "Misc" -> resetETCounter Config.PerfCtLastPlaylistBuildSuccessMisc
    | _ -> resetETCounter Config.PerfCtLastPlaylistBuildSuccessMisc


[<JobFactory("loadPres", JobQueue.HighPriority)>]
[<JobFactorySummary("Load Playlist", "Creates a playlist using the PlaylistBuilder which is then loaded into the RenderController.", JobCategory.PlaylistManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let loadPlaylistJob (context : JobContext)
                    ([<JobFuncParameter("Flavor.", "")>] flavor : string)
                    ([<JobFuncParameter("Id of the Playlist.", "")>] presentationId : string)
                    ([<JobFuncParameter("Duration of the Presentation.", 0)>] duration : int)
                    ([<JobFuncParameter("Logo.", "")>] logo : string)
                    ([<JobFuncParameter("TagInstanceId.", "")>] tagInstanceId : string)
                    ([<JobFuncParameter("Iteration.", 0)>] iteration : int) =
    let lowercasePresentationId = presentationId.ToLower()

    checkForAnfTime(context, flavor, lowercasePresentationId, logo)
    Log.Infof "Got A Load for Playlist Id %s." lowercasePresentationId

    resetETCounter Config.PerfCtLastPlaylistLoadReceived

    checkForAdAuditStore context lowercasePresentationId tagInstanceId flavor "No Load."


    let playlistParameters = new PlaylistParameters(lowercasePresentationId, flavor, duration, iteration, logo, tagInstanceId)
    let playlist, wasCopySplit, cleanup = generatePlaylist context playlistParameters

    let result =
        if playlist.IsSome then
            resetPerformanceCountersForPlaylist flavor
            executeRenderControlDocument context lowercasePresentationId playlist.Value
            playlist.Value
        else if wasCopySplit then
            checkForAdAuditTypeUpdate context lowercasePresentationId "Copy Split"
            resetPerformanceCountersForPlaylist flavor
            generatedCopySplit()
        else
            generateNoPlaylistDoc()

    if cleanup.IsSome then
        executeRenderControlDocument context lowercasePresentationId cleanup.Value
        cleanup.Value
    else
        result



[<JobFactory("runPres", JobQueue.HighPriority)>]
[<JobFactorySummary("Run Playlist", "Runs a playlist with the RenderController.", JobCategory.PlaylistManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let runPlaylistJob (context : JobContext)
                   ([<JobFuncParameter("Presentation Id.", "")>] presentationId : string)
                   ([<JobFuncParameter("Start Time.", "")>] startTime : string) =

    let lowercasePresentationId = presentationId.ToLower()

    EventLogger.LogEvent(new PlaylistRunEvent(lowercasePresentationId, startTime))
    resetETCounter Config.PerfCtLastPlaylistRunReceived


    let runStartTime = checkStartTime startTime lowercasePresentationId
    let runDoc = generateRunDoc lowercasePresentationId runStartTime
    Log.Infof "Got A Run for Playlist Id %s with Start Time %s" lowercasePresentationId startTime
    checkForAdAuditRunTimeUpdate context lowercasePresentationId runStartTime

    let loadInfo = LoadInfo()
    loadInfo.PresentationId <- lowercasePresentationId
    loadInfo.SetupInputSwitch(context, runStartTime)


    executeRenderControlDocument context lowercasePresentationId runDoc

    activateANFRequest(context, lowercasePresentationId)





[<JobFactory("loadRunPres", JobQueue.HighPriority)>]
[<JobFactorySummary("Load and Run Playlist", "Creates a playlist using the PlaylistBuilder which is then loaded into the RenderController and Runs", JobCategory.PlaylistManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let loadRunPlaylistJob (context : JobContext)
                       ([<JobFuncParameter("Flavor.", "")>] flavor : string)
                       ([<JobFuncParameter("Id of the Playlist.", "")>] presentationId : string)
                       ([<JobFuncParameter("Duration of the Presentation.", 0)>] duration : int)
                       ([<JobFuncParameter("Logo.", "")>] logo : string)
                       ([<JobFuncParameter("TagInstanceId.", "")>] tagInstanceId : string)
                       ([<JobFuncParameter("PreRoll", "")>] preRoll : string)
                       ([<JobFuncParameter("Iteration", 0)>] iteration : int) =
    let lowercasePresentationId = presentationId.ToLower()

    checkForAdAuditStore context lowercasePresentationId tagInstanceId flavor "No Load."


    let playlistParameters = new PlaylistParameters(lowercasePresentationId, flavor, duration, iteration, logo, tagInstanceId, preRoll)
    let playlist, wasCopySplit, cleanup = generatePlaylist context playlistParameters


    let runStartTime = getStartTimeWithPreRoll preRoll
    checkForAdAuditRunTimeUpdate context lowercasePresentationId runStartTime


    let result =
        if playlist.IsSome then
            let runPlaylist = generateRunDoc lowercasePresentationId runStartTime
            importNodeDeepIgnore playlist.Value.DocumentElement (runPlaylist.SelectSingleNode("RenderControl/RunPlaylist"))
            resetPerformanceCountersForPlaylist flavor
            executeRenderControlDocument context lowercasePresentationId playlist.Value
            playlist.Value
        else if wasCopySplit then
            checkForAdAuditTypeUpdate context lowercasePresentationId "Copy Split"
            Log.Debugf "resetting counter [%s]." flavor
            resetPerformanceCountersForPlaylist flavor

            let loadInfo = LoadInfo()
            loadInfo.PresentationId <- lowercasePresentationId
            loadInfo.SetupInputSwitch(context, runStartTime)
            generatedCopySplit()
        else
            generateNoPlaylistDoc()

    if cleanup.IsSome then
        executeRenderControlDocument context lowercasePresentationId cleanup.Value
        cleanup.Value
    else
        result


[<JobFactory("testLocalJob", JobQueue.HighPriority)>]
[<JobFactorySummary("Test Local", "This job will run a 2 minute local with flavor M", JobCategory.Test)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let testLocalJob (context : JobContext) =
    loadRunPlaylistJob context "domestic/M" "12345" 3600 "" ""


[<JobFactory("testLdlJob", JobQueue.HighPriority)>]
[<JobFactorySummary("Test Ldl", "This job will run a 2 minute lower display line with flavor C.", JobCategory.Test)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let testLdlJob (context : JobContext) =
    loadRunPlaylistJob context "domestic/LdlC" "ldl" 27000 "" ""





[<JobFactory("runRenderScript", JobQueue.HighPriority)>]
[<JobFactorySummary("Execute RenderScript.", "Send render-script file to RenderController for execution.  Dynamic playlist logic is bypassed.", JobCategory.PlaylistManagement)>]
let runRenderScriptJob (context : JobContext)
                       ([<JobFuncParameter("The render-script file to run.", "")>] file : string) =
    sendRenderControlDocument context file






[<JobFactory("updateVizDpFilesJob", JobQueue.HighPriority)>]
[<JobFactorySummary("Execute UpdateVizDpFilesJob", "Sends command to RenderController to update dp files.", JobCategory.PlaylistManagement)>]
let updateVizDpFilesJob (context : JobContext)
                        ([<JobFuncParameter("Dp file path.", "")>] dpFilePath : string) =
    let doc, root = createDocument "RenderControl"
    let id = "UpdateVizDpFilesJob" + DateTime.Now.ToString("HHmmssff")

    let updateVizDpFilesNode = appendElement root "UpdateVizDpFiles"
    appendAttribute updateVizDpFilesNode "id" id

    let dpFileNode = appendElement updateVizDpFilesNode "DpFile"
    appendAttribute dpFileNode "path" dpFilePath

    executeRenderControlDocument context id doc
