// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\ESDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.ES

open System.Xml
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor


let private getDaysWithRecs : XmlNodeList -> (string * XmlNode) list =
    Seq.cast<XmlNode>
    >> Seq.map (fun node ->
        let valTm = node.SelectSingleNode("ESvalTmLAP").InnerText
        (valTm.Substring(4, 4) + valTm.Substring(0, 2) + valTm.Substring(2, 2), node))
    >> Seq.toList


let private makeDerivedRecord (record : XmlElement) dt (recs : seq<#XmlNode>) =
    let doc = record.OwnerDocument
    let head = record.SelectSingleNode("ESHdr")
    let derivedElement = doc.CreateElement("DerivedAirQuality")
    let dtHead = head.Clone ()
    let h = Seq.head recs
    appendTextElementIgnore dtHead "Date" dt
    appendTextElementIgnore dtHead "Expire" (h.SelectSingleNode("ESexpTmLAP").InnerText)
    derivedElement.AppendChild(dtHead) |> ignore
    recs |> Seq.iter (fun r -> derivedElement.AppendChild(r) |> ignore)
    Some (Add (derivedElement.Name, derivedElement))


let processRecord ctx (record : XmlElement) =
    let bodyNodes = record.SelectNodes("ESData")
    getDaysWithRecs bodyNodes
    |> Seq.groupBy fst
    |> Seq.map (fun (day, days) -> day, days |> Seq.map snd)
    |> Seq.choose (fun (dt, recs) ->
        if Seq.isEmpty recs then None
        else makeDerivedRecord record dt recs)
    |> Seq.toList
