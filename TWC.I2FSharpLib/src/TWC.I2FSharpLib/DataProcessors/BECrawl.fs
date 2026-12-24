// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\BECrawl.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.BECrawl

open System.Xml
open System.Xml.Xsl
open TWC.SE.Util
open TWC.I2.FS.JobCommon
open TWC.I2.FS.DataProcessor
open TWC.I2.FS.DataProcessors.BECommon





let private transformDocument (doc : XmlDocument) (bEvent : XmlNode) (bLocCd : string) (crawlXsl : XslCompiledTransform) =
    let langNode = doc.SelectSingleNode("BERecord/BEData/bLang | DerivedBERecord/BEData/bLang")
    let lang = if langNode = null then "ENG" else langNode.InnerText
    let args = makeXsltArgumentList [("eOfficeId", bEvent.SelectSingleNode("eOfficeId").InnerText);
                                     ("ePhenom",   bEvent.SelectSingleNode("ePhenom").InnerText);
                                     ("eSgnfcnc",  bEvent.SelectSingleNode("eSgnfcnc").InnerText);
                                     ("eETN",      bEvent.SelectSingleNode("eETN").InnerText);
                                     ("bLocCd",    bLocCd);
                                     ("bLang",     lang)
                                    ]
    SETools.TranslateXmlDocument(doc, crawlXsl, args)


let private makeDerivedRecords doc bEvent crawlXsl =
    Seq.choose (fun bLocCd ->
        let transformedDoc = transformDocument doc bEvent bLocCd crawlXsl
        match transformedDoc.SelectSingleNode("DerivedBECrawl/BEData/bLang") with
        | null -> None
        | _ -> Some (Add ("DerivedBECrawl", transformedDoc.DocumentElement)))



let private storeDerivedBECrawl ctx (record : XmlNode) selectedLocations crawlXsl =
    let doc = XmlDocument ()
    doc.AppendChild(doc.ImportNode(record, true)) |> ignore
    doc.DocumentElement.SelectNodes("BEHdr/bEvent")
    |> Seq.cast<XmlNode>
    |> Seq.collect (fun bEvent -> makeDerivedRecords doc bEvent crawlXsl selectedLocations)


let private chooseSelectedLocations (record : XmlElement) (interestLocations : string) =
    record.SelectNodes("BEHdr/bLocations/bLocCd")
    |> Seq.cast<XmlNode>
    |> Seq.choose (fun bLocCd ->
        if interestLocations.Contains(bLocCd.InnerText + ",") then Some bLocCd.InnerText
        else None)


let internal processCrawl (mpc : XmlDocument) (crawlXsl : XslCompiledTransform) (ctx : ProcessingContext) (record : XmlElement) =
    if issuedByNationalOffice record then
        []
    else
        let primaryCounty     = getConfigValue "primaryCounty"     mpc
        let secondaryCounties = getConfigValue "secondaryCounties" mpc
        let primaryZone       = getConfigValue "primaryZone"       mpc
        let secondaryZones    = getConfigValue "secondaryZones"    mpc
        let interestLocations = primaryCounty + "," + secondaryCounties + "," + primaryZone + "," + secondaryZones
        let interestLocations = interestLocations.Replace(" ", "")
        let selectedLocations = chooseSelectedLocations record interestLocations

        let deletes = deleteOldRecords ctx record "DerivedBECrawl"
        if not (Seq.isEmpty selectedLocations) then
            let crawls = storeDerivedBECrawl ctx record selectedLocations crawlXsl
            WorkRequest "bulletinJob" :: (Seq.concat [deletes; crawls] |> Seq.toList)
        else
            deletes |> Seq.toList
