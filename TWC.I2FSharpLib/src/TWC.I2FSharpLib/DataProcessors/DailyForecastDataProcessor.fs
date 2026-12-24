// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\DailyForecastDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.DailyForecast

open System
open System.Collections
open System.Xml
open TWC.Util
open TWC.I2.Util.DataAccess
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor


let private descriptor () = DataDescriptor.CreateFromDataType("DailyForecast")


let internal getAicNodes () =
    aicCache.Get(audioIntroConfig).SelectNodes("AudioIntroConfig/DaypartForecast/intro")


let private getAudioParser (dfData : XmlElement) (nodeName : string) =
    let doc = dfData.OwnerDocument
    let parentNodeName = nodeName + "/"
    match getDatePartStr dfData (parentNodeName + "fcst_valid_local") with
    | "" ->
        "", null
    | datePartStr ->
        let vcElement = doc.CreateElement("vocalLocal")
        vcElement.SetAttribute("locValDay", datePartStr)
        vcElement.SetAttribute("locValTm", getDateTimeStr dfData (parentNodeName + "fcst_valid_local") "HHmmss")
        let vocalCd = XmlUtil.GetNodeValue(dfData.SelectSingleNode(parentNodeName + "vocal_key"))
        appendTextElementIgnore vcElement "vocalCd" vocalCd
        let vocalSeq = appendElement vcElement "vocalSeq"
        dfData.AppendChild(vcElement) |> ignore
        vocalCd, AudioCodeParser(doc, vocalSeq)





let private createVocalLocal (dfData : XmlElement) nodeName (aicNodes : IEnumerable) =
    let vocalCd, audioParser = getAudioParser dfData nodeName
    match vocalCd with
    | "" -> ()
    | _ ->
        addSimpleAudioSeq audioParser aicNodes
        audioParser.CreateAudioSeqFromVocalCode(vocalCd)


let private createDailyForecastDocument (record : XmlElement) =
    let key = DataAccessLayer.GetKey(record, descriptor () :?> DataRecordDescriptor)
    let doc, root = createDocument "DailyForecast"
    let e = doc.CreateDocumentFragment()
    e.InnerXml <- record.InnerXml
    doc.DocumentElement.AppendChild e |> ignore
    appendTextElementIgnore root "key" key

    appendTextElementIgnore root "procTm" ((getDateTimeFromEpoch record "metadata/expire_time_gmt").ToString("yyyyMMddHHmmss"))
    doc, root


let processRecord (aicNodes : IEnumerable) ctx (record : XmlElement) =
    let doc, root = createDailyForecastDocument record
    root.SelectNodes("forecasts/forecast")
    |> Seq.cast<XmlElement>
    |> Seq.iter (fun dfData ->
        createVocalLocal dfData "day" aicNodes
        createVocalLocal dfData "night" aicNodes)

    [Add (root.Name, root :?> XmlElement)]
