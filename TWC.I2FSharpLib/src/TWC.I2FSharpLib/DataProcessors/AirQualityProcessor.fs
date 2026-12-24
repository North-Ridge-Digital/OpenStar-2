// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\AirQualityProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.AirQuality

open System.Xml
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor


let private getDaysWithRecs : XmlNodeList -> (string * XmlNode) list =
    Seq.cast<XmlNode>
    >> Seq.map (fun node ->
        let valTm = node.SelectSingleNode("valid_time_lap").InnerText
        (valTm.Substring(0, 4) + valTm.Substring(5, 2) + valTm.Substring(8, 2), node))
    >> Seq.toList


let private makeDerivedRecord (record : XmlElement) dt (recs : seq<#XmlNode>) =
    let doc = record.OwnerDocument
    let head = record.SelectSingleNode("metadata")
    let derivedElement = doc.CreateElement("AirQuality")
    let dtHead = head.Clone ()
    let h = Seq.head recs
    appendTextElementIgnore dtHead "Date" dt
    appendTextElementIgnore dtHead "ClientKey" (h.SelectSingleNode("../../clientKey").InnerText)
    derivedElement.AppendChild(dtHead) |> ignore
    recs |> Seq.iter (fun r -> derivedElement.AppendChild(r) |> ignore)
    Some (Add (derivedElement.Name, derivedElement))


let processRecord ctx (record : XmlElement) =
    let bodyNodes = record.SelectNodes("airquality/airqualityreport[data_type='F']")
    getDaysWithRecs bodyNodes
    |> Seq.groupBy fst
    |> Seq.map (fun (day, days) -> day, days |> Seq.map snd)
    |> Seq.choose (fun (dt, recs) ->
        if Seq.isEmpty recs then None
        else makeDerivedRecord record dt recs)
    |> Seq.toList
