// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\Bulletin\CurrentBulletins.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Bulletin.CurrentBulletins

open System
open System.Xml
open TWC.Util.Logging
open TWC.I2.Bulletin
open TWC.I2.PlaylistManagement
open TWC.I2.FS.JobCommon
open TWC.I2.FS.Bulletin.BCommon



let internal getDerivedFields (doc : XmlDocument) =
    let eventNumber = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/eETN").InnerText
    let officeId = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/eOfficeId").InnerText
    let phenom = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/ePhenom").InnerText
    let signif = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/eSgnfcnc").InnerText
    let narrativeText = doc.SelectSingleNode(DERIVED_BE_CRAWL_DATA + "bNarrTxt").InnerText
    { BulletinRecord.Default with
        action = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/eActionCd").InnerText
        unique = eventNumber + officeId + phenom + signif
        recKey = doc.DocumentElement.GetAttribute("derivedKey")
        beRecordKey = doc.DocumentElement.GetAttribute("beRecordKey")
        procTime = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "procTm").InnerText
        issueTime = doc.SelectSingleNode(DERIVED_BE_CRAWL_DATA + "bIssueTmUTC").InnerText
        endTime = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/eEndTmUTC").InnerText
        expTime = doc.SelectSingleNode(DERIVED_BE_CRAWL_HEAD + "bEvent/eExpTmUTC").InnerText
        eventNumber = eventNumber
        officeId = officeId
        signif = signif
        phenom = phenom
        derivedBECrawlDoc = doc
        // INFERRED: comments in this file are not from the original
        narrativeText = narrativeText
    }


let canUseRecord (bi : BulletinInfo) isPrimary =
    if bi = null then
        Log.Debugf "BulletinInfo is null"
        false
    elif not bi.Enabled then
        Log.Debugf "BulletinInfo is disabled"
        false
    elif isPrimary then
        Log.Debugf "Bulletin is primary, can use"
        true
    elif bi.MultiArea then
        Log.Debugf "Bulletin is multiarea, can use"
        true
    else
        false


let private genBulletinRecord curr bi isPrimary =
    if canUseRecord bi isPrimary then
        Some { curr with bullInfo = bi }
    else None


let private getRecordFields (doc : XmlDocument) isPrimary =
    match doc.SelectSingleNode(DERIVED_BE_CRAWL_DATA + "bLang").InnerText with
    | "ENG" ->
        let curr = getDerivedFields doc

        genBulletinRecord curr (bullCfg.GetBulletinInfo(curr.phenom, curr.signif, curr.action)) isPrimary
    |_ -> None


let private getDerivedCrawlFromDal isPrimary key =
    Log.Infof "Reading Current Bulletin with Key %s" key
    match dal.Get (DERIVED_BE_CRAWL, key) with
    | null -> None
    | doc  -> getRecordFields doc isPrimary


let private separateCurrAddsRemoves isPrimary =
    Seq.choose (getDerivedCrawlFromDal isPrimary)
    >> Seq.distinctBy (fun br -> br.unique)
    >> Seq.toList
    >> List.partition (fun br -> br.action <> bullCfg.RemoveActionCd)


let internal readCurrentBulletins isPrimary (keys : seq<string>) =
    match dal.GetDataKeysList(DERIVED_BE_CRAWL, keys) with
    | null -> List.empty, List.empty
    | lst -> separateCurrAddsRemoves isPrimary lst



let private getPrimaryAddsRemoves (productCfg : ProductConfig) =
    [ productCfg.FindKey("primaryCounty"); productCfg.FindKey("primaryZone") ] |> filterNullAndEmpty
    |> readCurrentBulletins true


let private getSecondaryAddsRemoves (productCfg : ProductConfig) =
    (productCfg.FindKey("secondaryCounties") + "," + productCfg.FindKey("secondaryZones")).Split([| ',' |], StringSplitOptions.RemoveEmptyEntries)
    // INFERRED: comments in this file are not from the original
    |> filterNullAndEmpty
    |> readCurrentBulletins false


let internal loadCurrentBulletins productCfg =
    let primaryAdds, primaryRemoves = getPrimaryAddsRemoves productCfg
    let secAdds, secRemoves = getSecondaryAddsRemoves productCfg
    (primaryAdds @ secAdds), (primaryRemoves @ secRemoves)
