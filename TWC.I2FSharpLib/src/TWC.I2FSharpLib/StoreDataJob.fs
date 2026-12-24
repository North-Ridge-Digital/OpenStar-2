// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StoreDataJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StoreData
open System
open System.IO
open System.Xml
open System.Xml.XPath
open System.Xml.Xsl
open TWC.Util.Logging
open TWC.I2.FS.DataProcessor
open TWC.I2.FS.DataProcessors
open TWC.I2.FS.JobCommon
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.SE.Util
open TWC.Util
open TWC.Util.JobProcessor
let xslArgs = Xsl.getXslArgs()
let ac p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "DerivedActuals.xsl"))) xslArgs p x
let df p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "DerivedDFRecord.xsl"))) xslArgs p x
let id p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "Indexes.xsl"))) xslArgs p x
let tf p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "DerivedTFRecord.xsl"))) xslArgs p x
let ad p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "AdDecisionRecord.xsl"))) xslArgs p x
//
let dailyForecast p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "DailyForecast.xsl"))) xslArgs p x
let hourlyForecast p (x : IXPathNavigable) = Xsl.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "HourlyForecast.xsl"))) xslArgs p x
//
let private xslCache = new FileObjectCache<XslCompiledTransform>(fun key -> Xsl.getTransform key)
//
//
//
let private getProcessors = function
    | "ACRecord"    -> [ac]
    | "BERecord"    ->
        let mpc = getMachineProductCfg ()
        [
            BE.processDerivedBERecord
            BEHeadline.processHeadline mpc (xslCache.Get(Path.Combine(Config.XslRoot, "BEHeadline.xsl")))
            BECrawl.processCrawl mpc (xslCache.Get(Path.Combine(Config.XslRoot, "BECrawl.xsl")))
            BEMarine.processBEMarine
        ]
    | "DDRecord"    -> [DD.processRecord (DD.getAicNodes ())]
    | "DFRecord"    -> [Almanac.processRecord; df]
    | "ESRecord"    -> [ES.processRecord]
    | "IDRecord"    -> [id]
    | "MORecord"    -> [MO.processRecord (MO.getAicNodes ())]
    | "WMRecord"    -> [WM.processRecord]
    | "TFRecord"    -> [tf]
    | "TNRecord"    -> [TN.processRecord (xslCache.Get(Path.Combine(Config.XslDataProcessorsRoot, "DerivedTNRecord.xsl"))) xslArgs]
    | "HTRecord"    -> [HT.processRecord (xslCache.Get(Path.Combine(Config.XslDataProcessorsRoot, "DerivedHTRecord.xsl"))) xslArgs]
    | "AdDecisionRecord" -> [ad]
    | "AirportDelays" -> [AirportDelay.processRecord (Xsl.getTransform (Path.Combine(Config.XslDataProcessorsRoot, "AirportDelays.xsl"))) xslArgs]
    | "CurrentObservations" -> [CurrentObservations.processRecord (CurrentObservations.getAicNodes ())]
    | "DailyForecast" -> [DailyForecast.processRecord (DailyForecast.getAicNodes ()); SunAlmanac.processRecord]
    | "HourlyForecast" -> [hourlyForecast]
    | "AirQuality" -> [AirQuality.processRecord]
    | _                 -> [fun _ x -> [Add (x.Name, x)]]
//
//
//
let private getRecType (doc : XmlDocument) =
    try
        doc.DocumentElement.ChildNodes.[0].Name
    with
        e -> raise (new Exception(sprintf "Exception getting record type: %A" e, e))
//
//
let splitActions (actions : Action seq) =
    Seq.choose (function Add (s, x)    -> Some(s,x) | _ -> None) actions,
    Seq.choose (function Delete (s, x) -> Some(s,x) | _ -> None) actions,
    Seq.choose (function WorkRequest s -> Some s | _ -> None) actions
    // INFERRED: the original ends on this line (PDB: one sequence point at 72:5-72:23, closures at 69-71)
//
//
let private exec f =
    groupTuplesByKey >> (fun g -> Seq.iter f g)
//
//
//
//
//
let private execWorkRequests wrs = function
    | Some (proc : JobProcessor) ->
           Seq.iter proc.EnqueueJob (Seq.distinct wrs)
    | None -> ()
//
//
//
//
let private tryExecWorkRequests (context : JobContext) wrs =
       execWorkRequests wrs (toOption context.Processor)
//
//
let private processElement context (origElement : #XmlNode) processor =
    try
        processor context origElement
    with e ->
        Log.Errorf "exception during processing of record %s: %A" origElement.Name e
        []
//
//
let private procElement context ps origElement =
    Seq.collect (processElement context origElement) ps
//
//
let private procElements processors context =
    Seq.collect (procElement context processors)
//
//
let private procDocument (doc : XmlDocument) processors context =
    doc.DocumentElement.ChildNodes
    |> Seq.cast
    //
    |> Seq.collect (procElement context processors)
    //
    |> Seq.toList
//
//
let processDocument doc (jobCtx : JobContext) =
    let elType = getRecType doc
    let processors = getProcessors elType
    let procCtx = { dal = new DataAccessLayer(); recType = elType }
    let actions, procTimerElapsed = time (fun () -> procDocument doc processors procCtx)
    let adds, deletes, workRequests = splitActions actions
    let _, deleteTimerElapsed = time (fun () -> exec procCtx.dal.Delete deletes)
    let _, storeTimerElapsed = time (fun () -> exec procCtx.dal.StoreData adds)
    tryExecWorkRequests jobCtx workRequests
    elType, procTimerElapsed, storeTimerElapsed, deleteTimerElapsed
//
//
//
let storeDocument (context : JobContext) doc =
    let (recType, procTimerElapsed, storeTimerElapsed, deleteTimerElapsed), totalTimerElapsed = time (fun () -> processDocument doc context)
    Log.Infof "timing StoreData(%s, %s) : total-time = %A, proc-time = %A, store-time = %A, del-time = %A"
        recType context.Description totalTimerElapsed procTimerElapsed storeTimerElapsed deleteTimerElapsed
//
//
//
[<JobFactory("storeData", JobQueue.RoutineData)>]
[<JobFactory("storePriorityData", JobQueue.HighPriorityData)>]
[<JobFactorySummary("Store Data", "Stores Xml data into the DataAccess layer.", JobCategory.Data)>]
let storeData (context : JobContext) ([<JobFuncParameter("Path of the file to process.", "")>] file : string) =
    let doc = new XmlDocument()
    doc.Load(file)
    storeDocument context doc
