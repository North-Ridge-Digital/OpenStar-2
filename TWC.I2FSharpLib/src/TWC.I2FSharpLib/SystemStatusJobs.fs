// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\SystemStatusJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.SystemStatusJobs
open System
open System.IO
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.I2.Util.Python
open TWC.Util.JobProcessor
open TWC.Util.Logging


//
//
//
//
//
//
let private scripts () =
    let di = new DirectoryInfo(Config.StatusScriptsRoot)
    if di.Exists then
        di.GetFiles("*.py")
    else Array.empty
//
//
//
//
//
let private getFile (file : string) = new FileInfo(file)
//
//
//
//
//
let private xmlDoc () =
    let d = new XmlDocument()
    let root = d.CreateElement("ClientInfo")
    let root = d.AppendChild(root)
    d
//
//
//
//
let private runScript (doc : XmlDocument) (fi : FileInfo) =
    let msg =
        try
            let res = PythonRunner.RunScriptWithoutLeaking(fi.FullName, doc)
            ""
        with e ->
            Log.Error("Exception happened when running system status script '{0}'.\n{1}", fi.Name, e.ToString())
            e.Message
    //
    msg, fi.Name
//
//
//
//
let private getStatus (scripts : FileInfo[]) =
    let doc = xmlDoc ()
    let getStatus = scripts
                    |> Array.map (runScript doc)
                    |> Array.choose (fun (msg, fName) -> if msg = "" then None else Some (msg, fName))
    if hasElements getStatus then makeErrorNodes doc getStatus // INFERRED: local named like the function to keep the closure name getStatus@64
    doc
//
//
//
//
//
//
//
[<JobFactory("getSystemStatus", JobQueue.Status)>]
[<JobFactorySummary("Get System Status", "Gets Various system hardware and software information through a series of python scripts.", JobCategory.Status)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getSystemStatusJob (context : JobContext) =
    scripts () |> getStatus
//
//
//
//
//
//
//
[<JobFactory("getEncoderDecoderHealth", JobQueue.Status)>]
[<JobFactorySummary("Get Encoder and Decoder Health", "Gets health of the encoder and decoder through a series of python scripts.", JobCategory.Status)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getEncoderDecoderStatusJob (context : JobContext) =
    if isCorrectProvisionType Config.HeadendProvisionEnum.I2HD then
        //
        [| getFile (Path.Combine(Config.StatusScriptsRoot, "encoderboardhealth.py")); getFile (Path.Combine(Config.StatusScriptsRoot, "decoderboardhealth.py")) |]
        |> getStatus
    else
        //
        let doc = xmlDoc ()
        let info = appendElement doc.DocumentElement "FunctionInfo"
        let msg = "getEncoderDecoderHealth function is not supported."
        Log.Debug msg
        appendTextElementIgnore info "Info" msg
        doc
