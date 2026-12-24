// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\BackChannelZipInfoJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.BackChannelZipInfoJob
open System
open System.IO
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.SE.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging




let private logRoot = new DirectoryInfo(Config.LogRoot)
let private eventLogRoot = new DirectoryInfo(Config.EventRoot)
let private vizRoot = new DirectoryInfo(Config.VizRoot)
let private vizLogsRoot = new DirectoryInfo(Path.Combine(Config.VizRoot, "NoConsoleLogs"))
//
let private _nowFormatted () = DateTime.Now.ToString("yyyyMMddHHmmss")
let private _nowTicks () = string DateTime.Now.Ticks
let private _yesterday () = DateTime.Now - TimeSpan.FromDays(1.0)
let private _yesterdayFormatted () = _yesterday().ToString("yyyyMMdd")
//
type dateTimeStamps =
    { nowFormatted : String
      nowTicks : String
      yesterdayFormatted : String }
//
//
let private sandbox dtStamps =
    // INFERRED: the original is one expression spanning lines 35-42 (single sequence point)
    let di = new DirectoryInfo(Path.Combine(Config.BackChannelRoot, dtStamps.nowFormatted))
    di.Create()
    di
//
//
//
//
//
let private getSerialNumber (dtStamps : dateTimeStamps) =
    use dal = new DataAccessLayer()
    //
    match dal.Get("identity", "identity").SelectSingleNode("identity/serialNumber")
          |> isNullOrEmptyNode with
    //
    //
    | None -> "NoSerialNumber-" + dtStamps.nowTicks
    | Some sn -> sn
//
//
//
//
//
let private getHeadendId () =
    let mcm = new MachineConfigManager(false)
    mcm.GetHeadendId()
    |> toOption
//
//
//
let private getOutputFileName heId (dtStamps : dateTimeStamps) =
    let serial = getSerialNumber dtStamps
    sprintf "%s-%s.%s.zip" serial heId dtStamps.yesterdayFormatted
    |> combinePath Config.BackChannelRoot
//
//
//
//
let private createSystemStatusDoc dtStamps =
    let sndbox = sandbox dtStamps
    let xml = SystemStatusJobs.getSystemStatusJob (new JobContext())
    File.WriteAllText(Path.Combine(sndbox.FullName, "status.xml"), xml.OuterXml)
//
//
//
let private retreiveSystemEventLogDoc dtStamps (eventLogType : string) =
    let destDir = (sandbox dtStamps).CreateSubdirectory("SystemEventLogs")
    let xml = SystemEventLogJob.getSystemEventLogJob (new JobContext()) eventLogType (_yesterday ())
    File.WriteAllText(Path.Combine(destDir.FullName, sprintf "%s.xml" eventLogType), xml.OuterXml)
//
//
//
//
//
//
//
//
//
let copyFileToSandbox (di : DirectoryInfo) (dest : string) (searchPattern : string) dtStamps =
    let sndbox = sandbox dtStamps
    let path = sndbox.CreateSubdirectory(dest)
    //
    let copyFile (f : FileInfo) =
        //
        let d = path.FullName +
                f.FullName.Replace(di.FullName, "")
        createDirForFile d
        doFileCopy f.FullName d
    //
    di.GetFiles(searchPattern, SearchOption.AllDirectories)
    |> Array.filter (fun f -> f.Refresh(); DateTime.Now.AddDays(-1.0).Day = f.LastWriteTime.AddMinutes(-5.0).Day)
    |> Array.iter copyFile
//
//
//
let private retrieveFiles dtStamps (di : DirectoryInfo) dest searchPattern =
    match di.Exists with
    | false -> ()
    | true -> copyFileToSandbox di dest searchPattern dtStamps
//
//
//
//
let private retreiveSystemEventLogs dtStamps =
    retreiveSystemEventLogDoc dtStamps "System"
    retreiveSystemEventLogDoc dtStamps "Application"
//
//
let retreiveI2LogsLogs dtStamps =
    let retrieveFilesDt = retrieveFiles dtStamps
    retrieveFilesDt logRoot "logs" "*.*"
    retrieveFilesDt eventLogRoot "event" "*.*"
    retrieveFilesDt vizRoot "vizdumps" "*.dmp"
    retrieveFilesDt vizLogsRoot "logs" "*.log"
//
//
let private prepForZip dtStamps =
    createSystemStatusDoc dtStamps
    retreiveSystemEventLogs dtStamps
    retreiveI2LogsLogs dtStamps
//
//
//
//
let private zipFiles dtStamps (outputFileName : string) =
    let sndbox = sandbox dtStamps
    File.Delete(outputFileName)
    //
    Log.Debugf "BackChannelZipInfoJob: zipping files for output: %s from %s" outputFileName sndbox.FullName
    //
    SETools.ZipDirectory(outputFileName, sndbox.FullName)
    sndbox.Delete(true)
//
//
//
let private generateReport heId dtStamps =
    prepForZip dtStamps
    getOutputFileName heId dtStamps
    |> zipFiles dtStamps
//
//
//
[<JobFactory("zipBackChannelInfo", JobQueue.BackChannel)>]
[<JobFactorySummary("Zip BackChannelInfo", "Zips the back channel information into 1 zip file.", JobCategory.Undefined)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let backChannelZipInfoJob (context : JobContext) =
    match getHeadendId () with
    | Some heId ->
        //
        generateReport heId { nowFormatted = _nowFormatted (); nowTicks = _nowTicks (); yesterdayFormatted = _yesterdayFormatted () }
    | None -> Log.Info("this star is not provisioned, no report will be generated")
