// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\BEDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.BE

open System.Xml
open TWC.Util
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor
open TWC.I2.FS.DataProcessors.BECommon












let private findMaxExpiration (record : XmlElement) =
    record.SelectNodes("BEHdr/bEvent/eExpTmUTC")
    |> Seq.cast<XmlNode>
    |> Seq.map XmlUtil.GetNodeValue
    |> Seq.max


let private makeDerivedRecord (record : XmlElement) =
    let maxExpiration = findMaxExpiration record
    let doc, root = createDocument "DerivedBERecord"
    root.InnerXml <- record.InnerXml
    let expNode = appendTextElement doc.DocumentElement "bExpTmUTC" maxExpiration
    root.SelectSingleNode("BEHdr").AppendChild(expNode) |> ignore
    Add ("DerivedBERecord", doc.DocumentElement)



let processDerivedBERecord ctx (record : XmlElement) =
    match record.Name with
    | "BERecord" ->
        if issuedByNationalOffice record then
            []
        else
            [makeDerivedRecord record]
    | _ -> []
