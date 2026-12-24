// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\TNDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.TN

open System.Xml
open System.Xml.XPath
open System.Xml.Xsl
open TWC.SE.Util
open TWC.I2.Util.DataAccess
open TWC.I2.TrafficIncident
open TWC.I2.FS.DataProcessor







let internal processRecord (trafficIncidentsXsl : XslCompiledTransform) (args : XsltArgumentList) ctx (record : IXPathNavigable) =
    let dal = new DataAccessLayer ()
    dal.Delete "DerivedTNRecord"

    let incidents = SETools.TranslateXmlDocument(record, trafficIncidentsXsl, args)
    let filteredIncidents = TrafficIncidentProcessor.GetPrioritizedIncidents(incidents)
    filteredIncidents.DocumentElement.ChildNodes
    |> Seq.cast<XmlElement>
    |> Seq.map (fun (n : XmlElement) -> Add (n.Name, n))
    |> Seq.toList
