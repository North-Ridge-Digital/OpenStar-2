// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\HTDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.HT

open System.Xml
open System.Xml.XPath
open System.Xml.Xsl
open TWC.SE.Util
open TWC.I2.Util




let private getBasinValue (record : XmlElement) =
    match record.SelectSingleNode("HTData/HTBasin") with
    | null      -> ""
    | basinVal -> basinVal.InnerText    // INFERRED: pattern variable name (not in PDB)

let private processRecords (htRecordXsl : XslCompiledTransform) (args : XsltArgumentList) ctx (record : IXPathNavigable) =
    let transformedRecord = SETools.TranslateXmlDocument(record, htRecordXsl, args)
    HurricaneTrackerProcessor.ProcessHTRecord(transformedRecord)
    []


let internal processRecord (htRecordXsl : XslCompiledTransform) (args : XsltArgumentList) ctx (record : XmlElement) =
    match getBasinValue record with
    | "AL" ->
        processRecords htRecordXsl args ctx record
    | _  -> []
