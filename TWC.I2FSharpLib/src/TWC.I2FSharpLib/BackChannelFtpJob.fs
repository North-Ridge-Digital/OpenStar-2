// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\BackChannelFtpJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.BackChannelFtpJob
open System
open System.IO
open System.Net
open System.Threading
open System.Xml.Linq
open TWC.I2.FS.JobCommon
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.I2.Util.SFTP
open TWC.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging




type private I2BackChannelConfig =
    { destinationMachineName : string
      destinationDirectory : string
      userName : string
      passwordFile : string
      maxNumberOfRetries : int
      resendInterval : int
      deleteOlderThanDays : float
      timeout : int }
//
//
//
let private bcConfigFile = Path.Combine(Config.ManagedConfigRoot, "BackChannelConfig.xml")
let private uploadDir = new DirectoryInfo(Config.BackChannelRoot)
let private getString (elem:XElement) str = elem.Element(XName.op_Implicit str).Value
let private docElem (doc:XDocument) = doc.Element(XName.op_Implicit "I2BackChannelConfig")
//
//
//
//
//
let private mapToType elem =
    { destinationMachineName = getString elem "DestinationMachineName"
      destinationDirectory = getString elem "DestinationDirectory"
      userName = getString elem "UserName"
      passwordFile = getString elem "PasswordFile"
      maxNumberOfRetries = int (getString elem "MaxNumberOfRetries")
      resendInterval = int (getString elem "ResendInterval")
      deleteOlderThanDays = float (getString elem "DeleteOlderThanDays")
      timeout = int (getString elem "Timeout")
    }
//
//
//
//
//
let private makeZipFile () =
    Log.Info "BackChannelFtpJob: generating new zip file"
    BackChannelZipInfoJob.backChannelZipInfoJob (new JobContext())
//
//
//
//
let private getBackChannelCfg () =
    Log.Info "BackChannelFtpJob: getting config file"
    XDocument.Load(bcConfigFile)
    |> docElem
    |> mapToType
//
//
//
//
let private cleanUpOldFiles cfg =
    Log.Info "BackChannelFtpJob: cleaning up old files which failed previous uploads"
    //
    let removeOldFile (f : FileInfo) =
        Log.Debugf "BackChannelFtpJob: checking if file is too old: %s" f.FullName
        let expired = DateTime.Now - TimeSpan.FromDays(cfg.deleteOlderThanDays)
        if f.CreationTime < expired then
            Log.Infof "BackChannelFtpJob: File %s is older than %f days, not going to retry to send it, deleting" f.Name cfg.deleteOlderThanDays
            File.Delete(f.FullName)
    //
    uploadDir.GetFiles("*.zip")
    |> Array.iter removeOldFile
//
//
//
//
//
let private makeRandomDueTime min max cfg =
    let rnd = new Random()
    let ret = rnd.Next(cfg.resendInterval * min / 100, cfg.resendInterval * max / 100)
    Log.Debugf "BackChannelZipInfoJob: random sleeping seconds: %d" ret
    ret
//
//
//
let private wait min max cfg =
    makeRandomDueTime min max cfg
    |> float
    |> TimeSpan.FromSeconds
    |> Thread.Sleep
//
//
//
//
let private getUploadRequestInfo fName cfg =
    let remoteFilePath =
        "sftp://" + cfg.destinationMachineName + cfg.destinationDirectory + "/" + fName
    //
    let uploadRequest = new SFtpWebRequest(remoteFilePath)
    uploadRequest.Timeout <- cfg.timeout
    uploadRequest.Credentials <- new NetworkCredential(cfg.userName, cfg.passwordFile)
    uploadRequest.Method <- "STOR"
    uploadRequest
//
//
//
//
let private upload (f : FileInfo) cfg =
    let uploadRequest = getUploadRequestInfo f.Name cfg
    use uploadRequestStream = uploadRequest.GetRequestStream()
    use uploadFileStream = File.Open(f.FullName, FileMode.Open)
    //
    Toolbox.CopyStream(uploadFileStream, uploadRequestStream)
    Log.Infof "BackChannelFtpJob.upload: calling uploadRequestStream.Close for %s" f.Name
    uploadRequestStream.Close()
    Log.Infof "BackChannelFtpJob.upload: uploadRequestStream.Close for %s COMPLETE" f.Name
    //
    Log.Info "BackChannelFtpJob: calling uploadRequest.GetResponse"
    //
    let response = uploadRequest.GetResponse() :?> SFtpWebResponse
    //
    match response.StatusCode with
    | FtpStatusCode.ClosingData ->
            Log.Infof "BackChannelFtpJob: file upload succeeded for %s" f.Name
            true
    | _ ->    false
//
//
let private doUpload (f : FileInfo) cfg =
    if upload f cfg then
        Log.Infof "BackChannelFtpJob: doUpload succeeded deleting %s" f.Name
        f.Delete()
        true
    else
        Log.Infof "BackChannelFtpJob: doUpload FAILED for %s" f.Name
        false
//
//
//
let rec private uploadFiles attempt cfg =
    Log.Info "BackChannelFtpJob: waiting to upload files"
    //
    wait 10 100 cfg
    //
    Log.Info "BackChannelFtpJob: uploading files"
    //
    if uploadDir.GetFiles("*.zip")
       |> Array.fold (fun acc f -> if acc then doUpload f cfg else false) true then
        //
        Log.Info "BackChannelFtpJob: all files uploaded successfully"
    else
        if attempt < cfg.maxNumberOfRetries then uploadFiles (attempt + 1) cfg
        else Log.Warning "BackChannelFtpJob: reached max number of attempts trying to send backchannel, some files did not upload"
//
//
//
//
//
//
[<JobFactory("ftpBackChannelFile", JobQueue.BackChannel)>]
[<JobFactorySummary("Initiate backchannel information FTP", "Tries to send accumulated backchannel files using ftp, retries until configurable max is reached.", JobCategory.Undefined)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let backChannelFtpJob (context : JobContext) =
    makeZipFile ()
    let cfg = getBackChannelCfg ()
    cleanUpOldFiles cfg
    uploadFiles 1 cfg
