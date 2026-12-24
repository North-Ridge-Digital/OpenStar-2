// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\BECommon.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.BECommon

open System.Xml
open System.Xml.Xsl
open TWC.Util.Logging
open TWC.I2.FS.JobCommon
open TWC.I2.FS.DataProcessor



exception InvalidWorkrequestStringException


let internal makeXsltArgumentList pars =
    let args = new XsltArgumentList()
    pars |> List.iter (fun (n, v) -> args.AddParam(n, "", v))
    args


let internal getXslArgs (bEvent : XmlNode) (doc : XmlDocument) (bLocCd : string) (idx : int) headlineType =
    let eOfficeId = bEvent.SelectSingleNode("eOfficeId").InnerText
    let ePhenom = bEvent.SelectSingleNode("ePhenom").InnerText
    let eSgnfcnc = bEvent.SelectSingleNode("eSgnfcnc").InnerText
    let eETN = bEvent.SelectSingleNode("eETN").InnerText
    let langNode = doc.SelectSingleNode("BERecord/BEData/bLang | DerivedBERecord/BEData/bLang")
    let lang = if langNode = null then "ENG" else langNode.InnerText
    Log.Debugf "StoreDerivedBEHeadline with key: %A_%s_%s_%s_%s and type %s" bLocCd eOfficeId eSgnfcnc eETN lang headlineType
    makeXsltArgumentList [("eOfficeId", eOfficeId); ("ePhenom", ePhenom); ("eSgnfcnc", eSgnfcnc); ("eETN", eETN); ("bLocCd", bLocCd); ("eventIndex", string (idx + 1)); ("bLang", lang); ("type", headlineType)]











let internal getWr = function
    | "DerivedBECrawl" -> WorkRequest "bulletinJob"
    | "DerivedBEHeadline" -> WorkRequest "headlineJob"
    | _ -> raise InvalidWorkrequestStringException


let private getDeletes recordType =
    Seq.map (fun key -> Delete (key, recordType))


let private genDeletes (ctx : ProcessingContext) recordName (bEvent : XmlNode) =
    let eOfficeId = bEvent.SelectSingleNode("eOfficeId").InnerText
    let ePhenom = bEvent.SelectSingleNode("ePhenom").InnerText
    let eSgnfcnc = bEvent.SelectSingleNode("eSgnfcnc").InnerText
    let eETN = bEvent.SelectSingleNode("eETN").InnerText
    let wildCard = ".*" + eOfficeId + "_" + ePhenom + "_" + eSgnfcnc + "_" + eETN

    let oldRecords = ctx.dal.GetDataKeysList(recordName, wildCard)
    if not (Seq.isEmpty oldRecords) then
        getWr recordName :: (getDeletes recordName oldRecords |> Seq.toList)
    else
        []


let internal deleteOldRecords ctx (record : XmlElement) recordName =
    match record.SelectNodes("BEHdr/bEvent") with
    | null -> Seq.empty
    | bEvents ->
        Seq.cast<XmlNode> bEvents

        |> Seq.collect (genDeletes ctx recordName)




let internal issuedByNationalOffice (record : XmlElement) =
    match record.Name with
    | "BERecord" ->
        let eOfficeId = record.SelectSingleNode("BEHdr/bEvent/eOfficeId").InnerText
        eOfficeId = "KWNS"



    | _ ->
        false
