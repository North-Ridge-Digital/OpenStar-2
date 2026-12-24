// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\SystemEventLogJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.SystemEventLogJob
open System
open System.Diagnostics
open System.Xml
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.Util.JobProcessor


//
//
//
//
let private addEventNode (parentNode : XmlNode) (entry : EventLogEntry) =
    let eventNode = appendElement parentNode "Event"
    appendTextElementIgnore eventNode "RecordNumber" (entry.Index.ToString())
    appendTextElementIgnore eventNode "MachineName" entry.MachineName
    appendTextElementIgnore eventNode "CategoryNumber" (entry.CategoryNumber.ToString())
    appendTextElementIgnore eventNode "Category" entry.Category
    appendTextElementIgnore eventNode "Source" entry.Source
    appendTextElementIgnore eventNode "EventCode" ((int entry.EntryType).ToString())
    appendTextElementIgnore eventNode "EventType" (entry.EntryType.ToString())
    appendTextElementIgnore eventNode "EventID" (entry.EventID.ToString())
    appendTextElementIgnore eventNode "Message" entry.Message
    appendTextElementIgnore eventNode "TimeGenerated" (entry.TimeGenerated.ToString())
//
//
let private createEventLogRoot (logType : string) (logDate : DateTime) =
    let doc, root = createDocument "EventLog"
    appendAttribute root "type" (logType.Replace(" ", ""))
    appendAttribute root "date" (logDate.ToShortDateString())
    doc, root
//
//
let private appendEventLogEntries (root : XmlNode) (logDate : DateTime) (events : EventLogEntryCollection) =
    events
    |> Seq.cast<EventLogEntry>
    |> Seq.filter (fun entry -> logDate.Date - entry.TimeGenerated.Date = TimeSpan.FromDays(0.0))
    |> Seq.iter (addEventNode root)
//
//
let private getEventLog (logType : string) (logDate : DateTime) =
    use aLog = new EventLog(logType)
    let doc, root = createEventLogRoot logType logDate
    appendEventLogEntries root logDate aLog.Entries
    //
    doc
//
//
//
[<JobFactory("getSystemEventLog", JobQueue.Status)>]
[<JobFactorySummary("Get System Event Log", "Gets entries from system's EventLog.", JobCategory.Status)>]
let getSystemEventLogJob (context : JobContext)
        ([<JobFuncParameter("EventLog type.", "")>] eventLogType : string)
        ([<JobFuncParameter("EventLog date as (MM/dd/yyyy).", "")>] eventLogDate : DateTime) =
    getEventLog eventLogType eventLogDate
