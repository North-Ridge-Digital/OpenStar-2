// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\Bulletin\Formatting.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Bulletin.Formatting

open System
open System.Collections.Generic
open System.Xml
open TWC.Util
open TWC.I2.PlaylistManagement
open TWC.I2.Util.DataAccess
open TWC.SE.Audio
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon
open TWC.I2.FS.Bulletin.BCommon

let internal getLabel br =
    if System.String.IsNullOrEmpty br.bullInfo.Label then
        getInnerText br.derivedBECrawlDoc (DERIVED_BE_CRAWL_HEAD + "bEvent/eDesc")
    else
        br.bullInfo.Label


let private tryGetOverrideText br =
    if System.String.IsNullOrEmpty(br.bullInfo.TextElementOverride) then
        br.derivedBECrawlDoc.SelectSingleNode(DERIVED_BE_CRAWL_DATA + "bNarrTxt")
    else
        br.derivedBECrawlDoc.SelectSingleNode(br.bullInfo.TextElementOverride)


let private combineTextNodes (n : XmlNode) =
    n.ChildNodes
    |> Seq.cast<XmlNode>
    |> Seq.filter (fun node -> not (System.String.IsNullOrEmpty(node.InnerText)))
    |> Seq.fold (fun acc node -> acc + node.InnerText.Trim() + " ") ""
    |> trimEnd


let private getBulletinText br =
    match tryGetOverrideText br with
    | null -> ""
    | node -> combineTextNodes node


let internal getText br =
    if not (System.String.IsNullOrEmpty(br.bullInfo.Text)) then
        br.bullInfo.Text
    else
        getBulletinText br


let private getLocationTypeByCode (bLocCd : string) =
    let num = int(bLocCd.Substring(3))
    if bLocCd.ToUpper() = "DCC001" then "nolabel"
    else
        match bLocCd.Substring(0, 3).ToUpper() with
        | "LAC" -> "parishes"
        | "PRC" -> "municipalities"
        | "GUC" | "VIC" -> "nolabel"
        | "VAC" -> if num >= 500 then "nolabel" else "counties"
        | _ -> "counties"


let private findItems name =
    Seq.tryFind (fun (k,v) -> k = name)
    >> function Some(_, v) -> v |> Seq.toList | None -> []



let private getMatchingLocNodes (record : #XmlNode) =
    let matchingNodes = new List<XmlNode>()

    let bEvent = record.SelectSingleNode "//BEHdr/bEvent"
    let eOfficeId = getInnerText bEvent "eOfficeId"
    let ePhenom = getInnerText bEvent "ePhenom"
    let eSgnfcnc = getInnerText bEvent "eSgnfcnc"
    let eETN = getInnerText bEvent "eETN"
    let identifier = System.String.Format("{0}_{1}_{2}_{3}", eOfficeId, ePhenom, eSgnfcnc, eETN)

    let dal = new DataAccessLayer()
    let keys = dal.GetDataKeysList (DERIVED_BE_CRAWL)

    for key in keys do
        if (key.IndexOf(identifier) >= 0) then
            let dr = dal.Get(DERIVED_BE_CRAWL, key)
            if dr <> null then
                let nodeEventMatch = dr.SelectSingleNode "//DerivedBECrawl/BEHdr/bEvent"
                let eActionCd = getInnerText nodeEventMatch "eActionCd"
                if eActionCd <> bullCfg.RemoveActionCd && eActionCd <> "CAN" then
                    let nodes = dr.SelectNodes("//DerivedBECrawl/BEHdr/bLocations")
                    if nodes <> null then
                        for (node : XmlNode) in nodes do
                            matchingNodes.Add(node)
    matchingNodes


let private buildLocPairs (record : #XmlNode) =
    record.SelectNodes("//BEHdr/bLocations")
    |> Seq.cast<XmlNode>
    |> Seq.append (getMatchingLocNodes record)
    |> Seq.map (fun n ->
            // INFERRED: comments in this file are not from the original; (location type, location name)
            (getLocationTypeByCode (n.SelectSingleNode("bLocCd").InnerText.ToUpper()),
             n.SelectSingleNode("bLocCd").Attributes.["bLoc"].Value))
    |> Seq.toList
    |> Seq.distinct
    |> groupTuplesByKey

let combineList (ld : LocationDef) =
    let rec _combineList = function
        | [] -> ""
        | h :: [] -> h + ld.singularDesc
        | a :: b :: c :: [] -> a + ", " + b + ", and " + c + ld.pluralDesc
        | h :: i :: [] -> h + " and " + i + ld.pluralDesc
        | h :: t -> h + ", " + _combineList t
    _combineList ld.locationNames


let private combineNonPrimaryLocations (v : LocationDef) acc =
    match v.locationNames with
    | _ :: _ ->
        let part = if System.String.IsNullOrEmpty acc then "" else " and "
        acc + part + combineList v
    | _ -> acc


let combineLocations countyReplaceStr primaryKey =
    Map.fold (fun acc key loc ->
        if key <> primaryKey then combineNonPrimaryLocations loc acc
        else acc) countyReplaceStr





let private getLocations keyLocListPairs =
    Map.ofList [ ("parishes", { locationNames = findItems "parishes" keyLocListPairs; singularDesc = ""; pluralDesc = "" })
                 ("municipalities", { locationNames = findItems "municipalities" keyLocListPairs; singularDesc = ""; pluralDesc = "" })
                 ("nolabel", { locationNames = findItems "nolabel" keyLocListPairs; singularDesc = ""; pluralDesc = "" })
                 ("counties", { locationNames = findItems "counties" keyLocListPairs; singularDesc = ""; pluralDesc = "" }) ]



let private substituteExpiration (record : XmlNode) (text : string) =
    if text.Contains "{EXPIRE}" then
        let dtStr = (Toolbox.StringToDateTime(getInnerText record "//BEHdr/bEvent/eEndTmUTC", "yyyyMMddHHmm", true)).ToString("h:mm tt")
        text.Replace("{EXPIRE}", dtStr)
    else
        text


let private substituteCounty (record : XmlNode) (productCfg : ProductConfig) (text : string) =
    if text.Contains "{COUNTY}" then
        let keyLocListPairs = buildLocPairs record
        let locations = getLocations keyLocListPairs
        let primaryKey = getLocationTypeByCode(productCfg.FindKey("primaryCounty"))
        let countyReplaceStr = combineList locations.[primaryKey]
        let cs = combineLocations countyReplaceStr primaryKey locations
        text.Replace("{COUNTY}", cs)
    else
        text


let internal macroSub br productCfg =
    let record = br.derivedBECrawlDoc
    br.text
    |> substituteExpiration record
    |> substituteCounty record productCfg


let private appendBulletinNodes (root : XmlNode) (idx : int) add =
    let b = appendElement root "Bulletin"
    appendAttribute b "index" (string idx)
    appendAttribute b "derivedKey" add.recKey
    appendTextElementIgnore b "Label" add.label
    appendTextElementIgnore b "Text" add.text
    appendTextElementIgnore b "VisualStyle" (string add.bullInfo.VisualStyle)
    appendTextElementIgnore b "AudioStyle" (string add.audioStyle)
    appendTextElementIgnore b "Priority" (string add.bullInfo.Priority)
    appendTextElementIgnore b "Phenomena" (string add.bullInfo.Phenomena)
    appendTextElementIgnore b "Significance" (string add.bullInfo.Significance)
    let ttsInfo = TextToSpeechJobs.TextToSpeech add.text true true
    if not (ttsInfo = None) then
        appendTextElementIgnore b "TtsAudioClip" ttsInfo.Value.Filename
        let seconds = System.Math.Ceiling(ttsInfo.Value.Duration.TotalSeconds)
        appendTextElementIgnore b "TtsAudioClipSeconds" (string (int seconds))

let internal formatBulletinCrawls adds (nextRun : DateTime) =
    let doc, root = createDocument "BulletinCrawls"
    appendAttribute root "key" "active"
    appendAttribute root "expiration" (nextRun.ToString("yyyyMMddHHmmss"))
    adds |> List.iteri (fun idx add -> appendBulletinNodes root idx add)
    doc
