// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\ProvisionHeadendJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.ProvisionHeadend
open System
open System.IO
open System.Xml
open prov
open TWC.I2.FS.JobCommon
open TWC.I2.FS.StarBundle.StarBundleJobs
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.SE.Util
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging






let private run headendId tempFile outFile =
    try
        if not (System.String.IsNullOrEmpty(outFile)) then
            Logger.logFile <- tempFile
        //
        Wcf.TEMP_FOLDER <- Config.VolatileRoot
        let localIp = NetworkManagementTools.GetIP("BackChannel")
        File.WriteAllText(Config.ProvisioningFlagPath, "")
        Wcf.StartServer localIp
        let remoteIp = Config.IBossProvisionerAddress
        let he = Wcf.GetHeadendId(localIp, remoteIp, headendId)
        Wcf.BootstrapStarBundle he
        Wcf.CallProvisionerHeadend(localIp, remoteIp, he)
        File.Delete(Config.ProvisioningFlagPath)
        let success = Config.MachineIsProvisioned()
        //
        success, success
    with
    | e ->
        Logger.Error(e.ToString())
        false, false
//
//
//
//
//
[<JobFactory("provisionHeadend", JobQueue.Background)>]
[<JobFactorySummary("Provision headend", "Retreives files from iBoss that are specific to this headend")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let provisionHeadendJob (context : JobContext) ([<JobFuncParameter("HeadendId", "")>] headendId : string) ([<JobFuncParameter("Path to output file name.", "")>] file : string) =
    let tempFileName = Toolbox.GetTempFileName(Config.VolatileRoot, "provision")
    let success, restart = run headendId tempFileName file
    //
    if Wcf.serviceHost <> null then
        Logger.Info("Closing Service")
        Wcf.serviceHost.Close()
        Logger.Info("Closed Service")
    //
    if success then
        Logger.Info("SUCCESS! Finished provisioning...")
    else
        Logger.Error("ERRORS! Errors encountered during provision, please check the above log for more info...")
    //
    if not (System.String.IsNullOrEmpty(file)) then
        File.Delete(file)
        File.Move(tempFileName, file)
    //
    if restart then enqueJob "restartI2Service"
//
//
let private validateHeadendId headendId =
    let mcm = new MachineConfigManager()
    let currHE = mcm.GetHeadendId()
    if currHE <> headendId then
        (false, sprintf "Current Headend %s does not match the passed in headend %s" currHE headendId)
    else
        (true, "")
//
//
let private handleChange (doc : XmlDocument) headendId =
    try
        bootstrapStarBundle (new JobContext()) headendId
        true, doc
    with e -> appendErrorNodes doc.DocumentElement [e.Message]
//
//
//
[<JobFactory("replyToIBoss", JobQueue.Background)>]
[<JobFactorySummary("Send reply to IBoss", "Sends a command reply back to IBoss.")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let replyToIBoss (context : JobContext)
                 ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string)
                 ([<JobFuncParameter("Success or failure of the action.", true)>] success : bool)
                 ([<JobFuncParameter("Response Document.", "")>] response : string) =
    let doc = new XmlDocument()
    try
        doc.LoadXml(response)
    with e -> raise (new Exception(sprintf "Loading response document failed with %s" e.Message, e))
    completeCommand commandId success doc |> ignore
//
//
//
[<JobFactory("changeHeadendId", JobQueue.Background)>]
[<JobFactorySummary("Change Headend", "Changes headend to new value, validating that the current headend is equal to OldHeadendId")>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let changeHeadendIdJob (context : JobContext)
                       ([<JobFuncParameter("Path to filename containing old and new headend id's.", "")>] file : string) =
    let doc = SETools.LoadXmlDocument(file, Seq.empty)
    let oldHeadendId = doc.DocumentElement.Attributes.["oldHeadendId"].Value
    let newHeadendId = doc.DocumentElement.Attributes.["newHeadendId"].Value
    //
    Log.Infof "Got old headend id %s and new headend id %s" oldHeadendId newHeadendId
    //
    match validateHeadendId oldHeadendId with
    | false, msg -> Log.Warning msg
    | _ -> bootstrapStarBundle (new JobContext()) newHeadendId
           enqueJob "restartI2Service"
