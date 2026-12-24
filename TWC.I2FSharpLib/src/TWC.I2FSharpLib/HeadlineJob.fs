// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\HeadlineJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.HeadlineJob
open System
open System.Threading
open System.Xml
open TWC.I2.Bulletin
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Jobs
open TWC.I2.Util.DataAccess
open TWC.Util
open TWC.Util.JobProcessor
type private HeadlineInfo =
    { hlnType : string
      phenom : string
      signif : string
      action : string
      priority : int
      text : string
      expTime : DateTime
      procTime : DateTime
      vocalCd : string
      vocalSeq : XmlNode }
//
//
//
//
let private elemTxt (node : XmlNode) path = node.SelectSingleNode(path).InnerText
let private elemDateTime (node : XmlNode) (path : string) (fmt : string) (isUTC : bool) = Toolbox.StringToDateTime(node.SelectSingleNode(path).InnerText, fmt, isUTC)
//
//
//
let private lookUpPriority (hlt : HeadlineInfoTable) phenom signif action hlnType =
    let hInfo = hlt.GetBulletinHeadlineInfo(phenom, signif, action, hlnType)
    if hInfo = null then None
    else Some (int hInfo.Priority)
//
//
//
//
//
let private convertDocToOption (hlt : HeadlineInfoTable) (doc : XmlDocument) =
    let hlnType = doc.DocumentElement.GetAttribute("type")
    let phenom = elemTxt doc "DerivedBEHeadline/BEHdr/bEvent/ePhenom"
    let signif = elemTxt doc "DerivedBEHeadline/BEHdr/bEvent/eSgnfcnc"
    let action = elemTxt doc "DerivedBEHeadline/BEHdr/bEvent/eActionCd"
//
//
    Option.map (fun e ->
        { hlnType = hlnType
          phenom = phenom
          signif = signif
          action = action
          priority = e
          text = elemTxt doc "DerivedBEHeadline/BEHdr/bEvent/bHdln/bHdlnTxt"
          expTime = elemDateTime doc "DerivedBEHeadline/BEHdr/bEvent/eExpTmUTC" "yyyyMMddHHmm" false
          procTime = elemDateTime doc "DerivedBEHeadline/BEHdr/procTm" "yyyyMMddHHmmss" false
          vocalCd = elemTxt doc "DerivedBEHeadline/BEHdr/bEvent/bHdln/bVocHdlnCd"
          vocalSeq = doc.SelectSingleNode("DerivedBEHeadline/vocalSeq")
//
        }) (lookUpPriority hlt phenom signif action hlnType)
//
//
//
//
let private loadHeadlines (dal : DataAccessLayer) =
    let now = DateTime.UtcNow
    let hlt = new HeadlineInfoTable()
//
    dal.GetDataKeysList("DerivedBEHeadline", "_ENG")
    |> Seq.map (fun e -> dal.Get("DerivedBEHeadline", e))
    |> Seq.filter (fun d -> d <> null)
    |> Seq.map (convertDocToOption hlt)
    |> Seq.filter Option.isSome
    |> Seq.map Option.get
    |> Seq.filter (fun hl -> hl.expTime >= now)
    |> Seq.toList
//
//
// INFERRED: the local comparer has the function's name so that its closure keeps the original name sortHeadlines@83
let private sortHeadlines hls =
    let sortHeadlines (e1 : HeadlineInfo) (e2 : HeadlineInfo) =
        if e1.hlnType = "Headline" && e2.hlnType = "MarineHeadline" then -1
        elif e1.hlnType = "MarineHeadline" && e2.hlnType = "Headline" then 1
        elif e1.priority <> e2.priority then e2.priority - e1.priority
        elif e1.procTime <> e2.procTime then int (e2.procTime - e1.procTime).Ticks
        else 0
    //
    List.sortWith sortHeadlines hls
//
//
//
let private formatNewHeadlineRec index (hln : HeadlineInfo) =
    let newDoc, root = createDocument hln.hlnType
//
    appendTextElementIgnore root "key" (index.ToString())
    appendTextElementIgnore root "procTm" (hln.procTime.ToString("yyyyMMddHHmmss"))
    appendTextElementIgnore root "expiration" (hln.expTime.ToString("yyyMMddHHmmss"))
    appendTextElementIgnore root "vocalCd" hln.vocalCd
    appendTextElementIgnore root "text" hln.text
    appendTextElementIgnore root "phenomena" hln.phenom
    appendTextElementIgnore root "significance" hln.signif
    appendTextElementIgnore root "priority" (hln.priority.ToString())
    importNodeDeepIgnore root hln.vocalSeq
//
    newDoc
//
//
//
let private formatAndStoreHlns hls (dal : DataAccessLayer) =
    sortHeadlines hls
    |> Seq.distinctBy (fun hi -> hi.text)
    |> Seq.mapi formatNewHeadlineRec
    |> Seq.iter (fun e -> dal.Store(e))
//
//
//
let private getEarliestExpiration (hls : List<HeadlineInfo>) =
    match hls with [] -> None
                 | _ -> Some (List.map (fun e -> e.expTime) hls |> Seq.min)
//
//
let private processHeadlines () =
    let dal = new DataAccessLayer()
//
    let headlines = loadHeadlines dal
//
//
    dal.Delete("Headline")
    dal.Delete("MarineHeadline")
//
//
    let marine, reg = List.partition (fun hln -> hln.hlnType = "MarineHeadline") headlines
    formatAndStoreHlns marine dal
    formatAndStoreHlns reg dal
//
//
    getEarliestExpiration headlines
//
//
let private ctxt : JobContext option ref = ref None
let private enqueueJob () = !ctxt |> Option.iter (fun c -> c.Processor.EnqueueJob("headlineJob"))
let private hlnTimer = new Timer(fun _ -> enqueueJob ())
//
[<JobFactory("headlineJob", JobQueue.HighPriorityData)>]
[<JobFactorySummary("Headline Job", "Get, sort and store bulletin headlines.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
//
type HeadlineJob() =
  inherit Job()


    member private x.RescheduleHeadlineJob (runTime : Option<DateTime>) =
        match runTime with None -> hlnTimer.Change(-1, -1) |> ignore
                         | Some dt ->
            let interval = dt - DateTime.UtcNow
            hlnTimer.Change(interval, TimeSpan.Zero) |> ignore


    override x.Init(context) =
        base.Init(context)
        if Option.isNone !ctxt then ctxt := Some context

    override x.Run(context) =
        base.Run(context)



        x.RescheduleHeadlineJob(processHeadlines())
