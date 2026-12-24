// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\MiscJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.MiscJobs

open System
open System.Xml
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.JobFactory
open TWC.I2.FS.JobCommon


[<JobFactory("xmlFileViewerJob", JobQueue.Background)>]
[<JobFactorySummary("XML File Viewer", "Dumps the contents of an XML file to the Remote Management screen.  QueueName is not required")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let xmlFileViewerJob (context : JobContext) ([<JobFuncParameter("Path of the XML file to open.", 0)>] path : string) =
    let doc = new XmlDocument()

    try
        doc.Load(path)
    with e ->
        let errorNode = doc.AppendChild(doc.CreateElement("Error"))
        let error = sprintf "Could not open %s: %s" path (e.ToString())
        errorNode.AppendChild(doc.CreateTextNode(error)) |> ignore

    doc



[<JobFactory("logMessage", JobQueue.Background)>]
[<JobFactorySummary("Log Message", "logs a message to the log file.")>]
let logMessage (context : JobContext) ([<JobFuncParameter("The message to log.", "")>] message : string) =
    Log.Infof "JOB: LogMessage executed from Queue '%s' : '%s'" (context.JobQueueName()) message
