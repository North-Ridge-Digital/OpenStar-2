// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\BEHeadline.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.BEHeadline

open System.Collections
open System.Xml
open System.Xml.Xsl
open TWC.Util
open TWC.Util.Logging
open TWC.SE.Util
open TWC.I2.Util.DataAccess
open TWC.I2.FS.JobCommon
open TWC.I2.FS.DataProcessor
open TWC.I2.FS.DataProcessors.BECommon




let private addDerivedHeadline bLocCd (bEvent : XmlNode) (idx : int) (doc : XmlDocument) (headlineType : string) (headlineXsl : XslCompiledTransform) =
    let args = getXslArgs bEvent doc bLocCd idx headlineType
    let transformedDoc = SETools.TranslateXmlDocument(doc, headlineXsl, args)
    let xVocalSeq = transformedDoc.CreateElement("vocalSeq")
    transformedDoc.SelectSingleNode("DerivedBEHeadline").AppendChild(xVocalSeq) |> ignore
    let audioParser = AudioCodeParser (transformedDoc, xVocalSeq)
    let vocalCd = XmlUtil.GetNodeValue(transformedDoc.SelectSingleNode("DerivedBEHeadline/BEHdr/bEvent/bHdln/bVocHdlnCd"))
    audioParser.CreateAudioSeqFromVocalCode(vocalCd)
    Add ("DerivedBEHeadline", transformedDoc.DocumentElement)


let private storeDerivedBEHeadline ctx (record : XmlNode) (foundLocations : seq<string>) headlineType headlineXsl =
    let doc = XmlDocument ()
    doc.AppendChild(doc.ImportNode(record, true)) |> ignore
    try
        doc.DocumentElement.SelectNodes("BEHdr/bEvent")
        |> Seq.cast<XmlNode>
        |> collecti (fun idx bEvent ->
            foundLocations
            |> Seq.map (fun bLocCd -> addDerivedHeadline bLocCd bEvent idx doc headlineType headlineXsl))
    with e ->
        Log.Errorf "could not store derived be headline %A" e
        Seq.empty


let private separateLandAndMarineLocations primaryCounty primaryZone primaryMarineZone (locations : IEnumerable) =
    let locs =
        locations
        |> Seq.cast<XmlNode>
        |> Seq.map (fun loc -> loc.InnerText)

    let landLocs = locs |> Seq.filter (fun loc -> loc = primaryCounty || loc = primaryZone)
    let marineLocs = locs |> Seq.filter ((=) primaryMarineZone)
    landLocs, marineLocs


let private getMatchingLocations primaryCounty primaryZone primaryMarineZone (record : XmlElement) =
    match record.SelectNodes("BEHdr/bLocations/bLocCd") with
    | null -> Seq.empty, Seq.empty
    | locs -> separateLandAndMarineLocations primaryCounty primaryZone primaryMarineZone locs


let internal processHeadline (mpc : XmlDocument) (headlineXsl : XslCompiledTransform) (ctx : ProcessingContext) (record : XmlElement) =
    if issuedByNationalOffice record then
        []
    else
        let primaryCounty     = getConfigValue "primaryCounty"     mpc
        let primaryZone       = getConfigValue "primaryZone"       mpc
        let primaryMarineZone = getConfigValue "primaryMarineZone" mpc
        let landLocs, marineLocs = getMatchingLocations primaryCounty primaryZone primaryMarineZone record

        let deletes = deleteOldRecords ctx record "DerivedBEHeadline"
        if not (Seq.isEmpty landLocs) || not (Seq.isEmpty marineLocs) then
            let landAdds   = storeDerivedBEHeadline ctx record landLocs   "Headline"       headlineXsl
            let marineAdds = storeDerivedBEHeadline ctx record marineLocs "MarineHeadline" headlineXsl
            WorkRequest "headlineJob" :: (Seq.concat [deletes; landAdds; marineAdds] |> Seq.toList)
        else
            deletes |> Seq.toList
