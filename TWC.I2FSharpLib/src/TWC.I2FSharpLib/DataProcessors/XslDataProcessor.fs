// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\XslDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.Xsl

open System.Xml
open System.Xml.XPath
open System.Xml.Xsl
open TWC.Util
open TWC.SE.Util
open TWC.I2.FS.DataProcessor


let getXslArgs () =
    let args = new XsltArgumentList()
    args.AddExtensionObject("urn:DataFormat", new DataFormat())
    args


let getTransform (xslt : string) =
    let xsl = new XslCompiledTransform()
    xsl.Load(Toolbox.GetFilePath(xslt), new XsltSettings(false, true), new XmlUrlResolver())
    xsl


let getRecord (xslt : XslCompiledTransform) (args : XsltArgumentList) ctx (record : IXPathNavigable) =
    SETools.TranslateXmlDocument(record, xslt, args)


let processRecord xslt args ctx record =
    let translated = getRecord xslt args ctx record
    translated.DocumentElement.ChildNodes
    |> Seq.cast<XmlElement>
    |> Seq.map (fun n -> Add (n.Name, n))
    |> Seq.toList
