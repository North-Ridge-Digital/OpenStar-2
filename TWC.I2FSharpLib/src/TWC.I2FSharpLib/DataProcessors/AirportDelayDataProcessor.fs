// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\AirportDelayDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.AirportDelay

open System.Xml
open System.Xml.XPath
open System.Xml.Xsl
open TWC.SE.Util
open TWC.I2.AirportDelay






let internal processRecord (airportDelaysXsl : XslCompiledTransform) (args : XsltArgumentList) ctx (record : IXPathNavigable) =
    let transformedRecord = SETools.TranslateXmlDocument(record, airportDelaysXsl, args)
    AirportDelayProcessor.ProcessAirportDelayRecord(transformedRecord)
    []
