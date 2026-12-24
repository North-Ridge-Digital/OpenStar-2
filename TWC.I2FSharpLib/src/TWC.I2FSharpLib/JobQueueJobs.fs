// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\JobQueueJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.JobQueueJobs

open System
open System.Collections.Generic
open System.Text.RegularExpressions
open System.Xml
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.JobFactory
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon



let getJobDetails (q : IJobQueue) =
    q.GetJobDetails() |> Seq.toList


let getQueueByName (c : JobContext) (queueName : string) =
    let l = new List<IJobQueue>()
    let queue = c.Processor.GetQueue(queueName)
    l.Add queue
    l |> Seq.toList



let getQueues (c : JobContext) queueName =
    if queueName = System.String.Empty then
        c.Processor.GetQueues() |> Seq.toList
    else
        getQueueByName c queueName


let removeJobById (jd : JobDetails) (queue : IJobQueue) (id : uint64) =
    if jd.Id = id then
        queue.Remove(id)
        true
    else
        false


let findWorkRequest (jd : JobDetails) =
    jd.Attributes.Find(fun (obj : KeyValuePair<string,string>) -> obj.Key = "WorkRequest")
    |> fun kvp -> Log.Debugf "Returning value from findWorkRequest: %s " kvp.Value; kvp.Value


let removeJobByWorkRequest (jd : JobDetails) (queue : IJobQueue) (regEx : Regex) =
    if regEx.IsMatch(findWorkRequest(jd)) then
        Log.Info("removing from queue with id: {0}", jd.Id)
        queue.Remove(jd.Id)
        true
    else
        false




let removeJob (queue : IJobQueue) (id : uint64) (regEx : Regex) =
    queue.GetJobDetails() |> Seq.toList
    |>
       (if id > 0UL then
           List.fold (fun count jd -> if removeJobById jd queue id then count + 1 else count) 0
        else
           List.fold (fun count jd -> if removeJobByWorkRequest jd queue regEx then count + 1 else count) 0)



let removeJobsFromQueue queues id regEx =
       List.fold (fun accum q -> accum + removeJob q id regEx) 0 queues


let createOutputDoc removed =
    let result = new XmlDocument()
    let root = result.AppendChild(result.CreateElement("CancelJob"))
    appendAttribute root "jobsCanceled" (removed.ToString())
    result


let appendJobDesc (doc : XmlDocument) (e : XmlElement) (j : JobDetails) =
    let jelem = doc.CreateElement("Job")
    e.AppendChild(jelem) |> ignore
    jelem.SetAttribute("id", j.Id.ToString())
    jelem.SetAttribute("running", j.Running.ToString())
    jelem.SetAttribute("workRequest", findWorkRequest(j))


let appendQueueDesc (doc : XmlDocument) (e : XmlElement) (q : IJobQueue) =
    let qelem = doc.CreateElement("Queue")
    e.AppendChild(qelem) |> ignore
    qelem.SetAttribute("name", q.Name)
    qelem.SetAttribute("priority", System.Enum.GetName(typeof<System.Threading.ThreadPriority>, q.Priority))


    q.GetJobDetails() |> Seq.toList
    |> List.iter (fun j -> appendJobDesc doc qelem j)



[<JobFactory("cancelJob", JobQueue.Admin)>]
[<JobFactorySummary("Cancel Job", "Cancels a job given either an id or a work request. QueueName is not required", JobCategory.JobManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let CancelJob (context : JobContext)
              ([<JobFuncParameter("JobID to cancel.", 0UL)>] jobToCancelId : uint64)
              ([<JobFuncParameter("WorkRequest to cancel.", "")>] cancelWorkRequest : string)
              ([<JobFuncParameter("Name of the Queue.", "")>] queueName : string) =
    let regEx = new Regex(cancelWorkRequest)

    let queues = getQueues context queueName

    createOutputDoc (removeJobsFromQueue queues jobToCancelId regEx)




[<JobFactory("clearQueueJob", JobQueue.Admin)>]
[<JobFactorySummary("Clear Queue", "Clears a queue.", JobCategory.JobManagement)>]
let clearQueueJob (context : JobContext) ([<JobFuncParameter("Name of the Queue.", "")>] queueName : string) =
    if queueName = System.String.Empty then failwith "QueueName required"

    let q = context.Processor.GetQueue(queueName)
    q.GetJobDetails()
    |> Seq.iter (fun d -> q.Remove(d.Id))


[<JobFactory("getQueueStatus", JobQueue.Admin)>]
[<JobFactorySummary("Queue Status", "Report the status of the job queues in the Executioner process.", JobCategory.JobManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
let getQueueStatusJob (context : JobContext) =
    let doc = new XmlDocument()
    let e = doc.CreateElement("Queues")
    doc.AppendChild(e) |> ignore

    context.Processor.GetQueues() |> Seq.toList

    |> List.iter (fun q -> appendQueueDesc doc e q)

    doc
