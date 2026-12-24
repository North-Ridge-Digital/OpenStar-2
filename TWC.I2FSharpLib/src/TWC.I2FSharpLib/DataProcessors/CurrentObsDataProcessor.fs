// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\CurrentObsDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.CurrentObservations

open System
open System.Collections
open System.Xml
open TWC.Util
open TWC.I2.Util.DataAccess
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor

let private descriptor () = DataDescriptor.CreateFromDataType("CurrentObservations")


let getAicNodes () =
    aicCache.Get(audioIntroConfig).SelectNodes("AudioIntroConfig/CurrentObservations/intro")



let private createVocalSequence (doc : XmlDocument) (aicNodes : IEnumerable) =
    let procTm = getProcTm (doc.DocumentElement) "metadata/expire_time_gmt"
    appendTextElementIgnore doc.DocumentElement "procTm" procTm
    let xVocalSeq = appendElement doc.DocumentElement "vocalSeq"
    let audioParser = AudioCodeParser (doc, xVocalSeq)
    addSimpleAudioSeq audioParser aicNodes

    audioParser.CreateAudioSeqFromVocalCode(
        XmlUtil.GetNodeValue(doc.SelectSingleNode("//observation/vocal_key")))
    Some (Add (doc.DocumentElement.Name, doc.DocumentElement))


let private createFromNull recordKey (sDay : string) sObsProcTm actualsKey sTemp =
    let current, rootNode = createDocument "DerivedActualsRecord"
    let ACHdr = appendElement rootNode "ACHdr"
    appendTextElementIgnore ACHdr "ACid" recordKey
    appendTextElementIgnore ACHdr "ACobsDt" (sDay.Substring(4, 4) + sDay.Substring(0, 4))
    appendTextElementIgnore ACHdr "procTm" sObsProcTm
    appendTextElementIgnore ACHdr "key" actualsKey
    let ACData = appendElement rootNode "ACData"
    appendTextElementIgnore ACData "ACloTmpF" sTemp
    appendTextElementIgnore ACData "AChiTmpF" sTemp
    let ACprcp = appendElement ACData "ACprcp"
    current


let private setup (record : XmlElement) (ctx : ProcessingContext) =
    let sDay = getDatePartStr record "observation/obs_time_local"
    let sTemp = record.SelectSingleNode("observation/imperial/temp").InnerText
    let sObsProcTm = getProcTm record "metadata/expire_time_gmt"

    if String.IsNullOrEmpty(sDay) || String.IsNullOrEmpty(sTemp) || String.IsNullOrEmpty(sObsProcTm) then None
    else
        let recordKey = DataAccessLayer.GetKey(record, descriptor () :?> DataRecordDescriptor)
        let actualsKey = recordKey + "-" + sDay
        let current = ctx.dal.Get("DerivedActualsRecord", actualsKey)
        Some (sDay, sTemp, sObsProcTm, recordKey, actualsKey, current)


let private tempChanged (sTemp : string) (t : XmlNode) =
    if int sTemp < int t.InnerText then
        t.InnerText <- sTemp
        true
    else false


let private getChangedTemps (current : XmlDocument) sTemp =
    let ACloTmpF = current.DocumentElement.SelectSingleNode("ACData/ACloTmpF")
    let AChiTmpF = current.DocumentElement.SelectSingleNode("ACData/AChiTmpF")
    tempChanged sTemp ACloTmpF, tempChanged sTemp AChiTmpF


let private createActualsRecord ctx record =
    let changed, current =
        match setup record ctx with
        | Some (sDay, sTemp, sObsProcTm, recordKey, actualsKey, null) ->
            Choice1Of3 (createFromNull recordKey sDay sObsProcTm actualsKey sTemp), null
        | Some (sDay, sTemp, sObsProcTm, recordKey, actualsKey, current) ->


            let changedLow, changedHi = getChangedTemps current sTemp
            Choice2Of3 (changedLow && changedHi), current
        | None -> Choice3Of3 false, null

    match changed with
    | Choice1Of3 curr -> Some (Add (curr.DocumentElement.Name, curr.DocumentElement))
    | Choice2Of3 flag -> if flag then Some (Add (current.DocumentElement.Name, current.DocumentElement)) else None
    | Choice3Of3 _    -> None


let processRecord (aicNodes : IEnumerable) (ctx : ProcessingContext) (record : XmlElement) =
    let (doc, _) = createDocument "CurrentObservations"
    let e = doc.CreateDocumentFragment()
    e.InnerXml <- record.InnerXml
    doc.DocumentElement.AppendChild e |> ignore
    let vocals = createVocalSequence doc aicNodes
    let actuals = createActualsRecord ctx record
    [vocals; actuals] |> List.choose id
