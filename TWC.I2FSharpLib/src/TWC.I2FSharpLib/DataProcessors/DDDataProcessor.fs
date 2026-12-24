// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\DDDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.DD

open System.Collections
open System.Xml
open TWC.Util
open TWC.I2.Util.DataAccess
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor


let private descriptor () = DataDescriptor.CreateFromDataType("DerivedDDRecord")


let internal getAicNodes () =
    aicCache.Get(audioIntroConfig).SelectNodes("AudioIntroConfig/DDRecord/intro")


let private getAudioParser (doc : XmlDocument) (ddData : XmlElement) =
    ddData.SetAttribute("locValDay", ddData.SelectSingleNode("locValDay").InnerText)
    ddData.SetAttribute("locValTm", ddData.SelectSingleNode("locValTm").InnerText)
    let vocalCd = XmlUtil.GetNodeValue(ddData.SelectSingleNode("audioCd"))
    appendTextElementIgnore ddData "vocalCd" vocalCd
    let xVocalSeq = appendElement ddData "vocalSeq"
    vocalCd, AudioCodeParser(doc, xVocalSeq)


let private createDDDocument (record : XmlElement) =
    let key = DataAccessLayer.GetKey(record, descriptor () :?> DataRecordDescriptor)
    let doc, root = createDocument "DerivedDDRecord"
    let e = doc.CreateDocumentFragment()
    e.InnerXml <- record.InnerXml
    doc.DocumentElement.AppendChild e |> ignore

    appendTextElementIgnore root "key" key
    appendTextElementIgnore root "procTm" (record.SelectSingleNode("DDHdr/procTm").InnerText)
    doc, root


let processRecord (aicNodes : IEnumerable) ctx (record : XmlElement) =
    let doc, root = createDDDocument record
    root.SelectNodes("DDData")
    |> Seq.cast<XmlElement>
    |> Seq.iter (fun ddData ->
        let vocalCd, audioParser = getAudioParser doc ddData
        addSimpleAudioSeq audioParser aicNodes
        audioParser.CreateAudioSeqFromVocalCode(vocalCd))

    [Add (root.Name, root :?> XmlElement)]
