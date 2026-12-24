// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\Bulletin\Common.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Bulletin.BCommon
open System
open System.Collections.Generic
open System.Threading
open System.Xml
open TWC.Util
open TWC.Util.Logging
open TWC.I2.Bulletin
open TWC.I2.PlaylistManagement
open TWC.I2.Util.DataAccess
open TWC.I2.FS.JobCommon
let internal flavorsHD = new System.Collections.Generic.List<string>([| "domestic/BulletinCrawl" |])
let internal flavorsSD = new System.Collections.Generic.List<string>([| "domesticSD/BulletinCrawl" |])
let internal imageSeqs = new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd")
let internal cmrs = new GeoImageTable<CMRDef>("CMRDefs.xml", "CMRDefs.xsd")
let internal bullTimer = ref (new Timer(fun (state : obj) -> enqueJob "bulletinJob"))

let internal FRAMES_PER_SECOND = 30










type BulletinRecord =
    { recKey : string
      beRecordKey : string
      procTime : string
      issueTime : string
      endTime : string
      expTime : string
      eventNumber : string
      officeId : string
      signif : string
      phenom : string
      label : string
      text : string
      audioStyle : int
      derivedBECrawlDoc : XmlDocument
      bullInfo : BulletinInfo
      action : string
      unique : string
      narrativeText : string }



    override x.ToString() =
            sprintf "recKey: %s endTime: %s expTime: %s \n evtNumber: %s officeId: %s signif: %s phenom: %s \n label: %s text: %s narrativeText=%s" x.recKey x.endTime x.expTime x.eventNumber x.officeId x.signif x.phenom x.label x.text x.narrativeText


    static member Default = {
        recKey = ""
        beRecordKey = ""
        procTime = ""
        issueTime = ""
        endTime = ""
        expTime = ""
        eventNumber = ""
        officeId = ""
        signif = ""
        phenom = ""
        label = ""
        text = ""
        audioStyle = -1
        derivedBECrawlDoc = null
        bullInfo = null
        action = ""
        unique = ""
        narrativeText = ""
        }

type CrawlInfo =
    { category : int
      immediateReplace : bool
      nextRun : DateTime option
      duration : int option
      bulletinCrawlsDoc : XmlDocument option
      removes : BulletinRecord list
      adds : BulletinRecord list }


    static member Make cat ir nr dur bcd rems adds = {
        category = cat
        immediateReplace = ir
        nextRun = nr
        duration = dur
        bulletinCrawlsDoc = bcd
        removes = rems
        adds = adds
    }
    static member Default = {
        category = -1
        immediateReplace = false
        nextRun = None
        duration = None
        bulletinCrawlsDoc = None
        removes = []
        adds = []
    }

type LocationDef =
    { locationNames : string list
      singularDesc : string
      pluralDesc : string }


type Loc =
    { key : string
      locName : string }



let DERIVED_BE_CRAWL = "DerivedBECrawl"
let DERIVED_BE_CRAWL_HEAD = "DerivedBECrawl/BEHdr/"
let DERIVED_BE_CRAWL_DATA = "DerivedBECrawl/BEData/"

let dal = new DataAccessLayer ()
let bullCfg = BulletinInfoTable ()
let currCategory = ref -1
let currentCrawlInfo = ref CrawlInfo.Default









let internal bullComparer x y =
    let procTmComparison = DateTime.Compare(Toolbox.StringToDateTime(x.procTime, "yyyyMMddHHmmss", true),
                                            Toolbox.StringToDateTime(y.procTime, "yyyyMMddHHmmss", true))
    let endComparison = DateTime.Compare(Toolbox.StringToDateTime(x.endTime, "yyyyMMddHHmm", true),
                                         Toolbox.StringToDateTime(y.endTime, "yyyyMMddHHmm", true))
    let eventComparison = (int x.eventNumber) - (int y.eventNumber)

    // INFERRED: comments in this file are not from the original; higher priority first, then newest
    if x.bullInfo.Priority > y.bullInfo.Priority then -1 else
    if x.bullInfo.Priority < y.bullInfo.Priority then  1 else
    if procTmComparison    > 0                   then -1 else
    if procTmComparison    < 0                   then  1 else

    if endComparison       < 0                   then -1 else
    if endComparison       > 0                   then  1 else
    if eventComparison     < 0                   then -1 else
    if eventComparison     > 0                   then  1
    else String.Compare(x.recKey, y.recKey)


let internal cancelTimer () =
    if bullTimer.Value <> null then
        bullTimer.Value.Change(System.Threading.Timeout.Infinite, System.Threading.Timeout.Infinite) |> ignore
        bullTimer.Value.Dispose ()
        bullTimer.Value <- null

let private reschedule (runTime : DateTime) =
    Log.Debugf "Bulletin: RunTime: %A" runTime
    if runTime > System.DateTime.UtcNow then
        let interval = runTime - System.DateTime.UtcNow

        let msecs = int interval.TotalMilliseconds + 1000
        bullTimer.Value <- new Timer((fun (state : obj) -> enqueJob "bulletinJob"), null, msecs, Timeout.Infinite)
        Log.Infof "BulletinJob:  rescheduled for - %s" (interval.ToString())


let internal rescheduleBullJob newCrawlInfo =
    match newCrawlInfo.nextRun with
    | Some runTime -> reschedule runTime
    | None -> Log.Infof "BulletinJob:  not rescheduled"


let internal isBulletinCrawlsChanged (a : #XmlNode option) (b : #XmlNode option) =
    match a, b with
    | Some a, Some b -> a.OuterXml <> b.OuterXml
    | None, None -> false
    | _ -> true

let internal checkForCrawlChanges newCrawlInfo =
    let changed = isBulletinCrawlsChanged currentCrawlInfo.Value.bulletinCrawlsDoc newCrawlInfo.bulletinCrawlsDoc
    currentCrawlInfo := newCrawlInfo
    changed


let private setOfKeys =
    Seq.map (fun r -> r.recKey)
    >> Set.ofSeq


let private isHigherThanCurrentCat hiCat =
    hiCat > currCategory.Value



let private containsAnyToRemove removes =
    Set.intersect (setOfKeys removes) (setOfKeys currentCrawlInfo.Value.adds)
    |> Set.isEmpty
    |> not



let private hasNewWithImmediateAction adds =
    (setOfKeys adds) - (setOfKeys currentCrawlInfo.Value.adds)
    |> Seq.map (fun (key:string) -> List.find (fun ak -> ak.recKey = key) adds)
    |> Seq.filter (fun r -> r.bullInfo.ImmediateAction)
    |> Seq.isEmpty
    |> not


let internal isImmediateReplace hiCat removes adds =
    isHigherThanCurrentCat hiCat || containsAnyToRemove removes || hasNewWithImmediateAction adds
