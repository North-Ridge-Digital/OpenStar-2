// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\Ads.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Ads

open System
open System.Globalization
open System.Xml
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.SE.Util.BackChannelEvents
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon











let checkForAdFailure playlistId error =
    use dal = new DataAccessLayer()
    let adAuditRecord = dal.Get("AdAudit", playlistId)

    if adAuditRecord <> null then
        let headendId = getElement "AdAudit/HeadendId" adAuditRecord
        let tagInstanceId = getElement "AdAudit/TagInstanceId" adAuditRecord
        let adDecisionId = getElement "AdAudit/AdDecisionId" adAuditRecord
        let mediaNumber = getElement "AdAudit/MediaNumber" adAuditRecord

        let ibossDateTime = DateTime.UtcNow.ToString("MM/dd/yyyy hh:mm:ss.ff tt")

        EventLogger.LogEvent(new PlaylistAdEvent(playlistId, false, headendId, tagInstanceId, ibossDateTime, adDecisionId, mediaNumber, error))



let private generateAdAuditData (doc : XmlDocument) (rootNode : XmlNode) presentationId headendId tagInstanceId
                                mediaNumber adDecisionId playlistRunDateTime status adType =

        let level2Node = rootNode.AppendChild(doc.CreateElement("AdAudit"))
        appendTextElementIgnore level2Node "Key" presentationId
        appendTextElementIgnore level2Node "HeadendId" headendId
        appendTextElementIgnore level2Node "TagInstanceId" tagInstanceId
        appendTextElementIgnore level2Node "MediaNumber" mediaNumber
        appendTextElementIgnore level2Node "AdDecisionId" adDecisionId
        appendTextElementIgnore level2Node "Error" status
        appendTextElementIgnore level2Node "Type" adType
        appendTextElementIgnore level2Node "PlaylistRunDateTime" playlistRunDateTime



let getSuffix (prefix : string) (sourceString : string) =
    if sourceString.StartsWith(prefix) then
        sourceString.Substring(prefix.Length)
    else
        ""



let generateAdAuditXML presentationId (tagInstanceId : string) playlistRunDateTime mediaNumber status adType =
    let doc, rootNode = createDocument "Data"
    let mcm = new MachineConfigManager()
    let headendId = mcm.GetHeadendId().Trim()

    match tagInstanceId with
    | "" ->
        generateAdAuditData doc rootNode presentationId headendId "" mediaNumber "" playlistRunDateTime status adType
    | _ ->

        use dal = new DataAccessLayer()
        let key = headendId + "-" + tagInstanceId
        let adDecision = dal.Get("AdDecisionRecord", key)

        match adDecision with
        | null ->
            generateAdAuditData doc rootNode presentationId headendId tagInstanceId mediaNumber "" playlistRunDateTime status adType
        | _ ->




            generateAdAuditData doc rootNode presentationId headendId tagInstanceId (getElement "AdDecisionRecord/MediaNumber" adDecision) (getElement "AdDecisionRecord/AdDecisionId" adDecision) playlistRunDateTime status adType

    doc




let checkForAdAuditStore (context : JobContext) presentationId tagInstanceId (flavor : string) status =
    try
        let mediaNumber = getSuffix "domesticads/tag" (flavor.ToLower())

        if tagInstanceId <> "" || mediaNumber <> "" then
            let playlistRunDateTime = DateTime.UtcNow.ToString("yyyyMMddHHmmssff")


            StoreData.storeDocument context (generateAdAuditXML presentationId tagInstanceId playlistRunDateTime mediaNumber status "")
    with e ->
        Log.Error(sprintf "storeAdInformation - Exception occured while storing Ad Information for playlist %s: %s"
                      presentationId (e.ToString()))






let newAdStartTime startTime =
        if startTime = "" then DateTime.UtcNow.ToString("yyyyMMddHHmmssff")
        else
            let dateTime = DateTime.ParseExact(startTime, "MM/dd/yyyy HH:mm:ss:ff", CultureInfo.InvariantCulture)
            dateTime.ToString("yyyyMMddHHmmssff")




let checkForAdAuditRunTimeUpdate (context : JobContext) presentationId playlistRunDateTime =
    try
        use dal = new DataAccessLayer()
        let AdAuditRecord = dal.Get("AdAudit", presentationId)

        if AdAuditRecord <> null then
            let headendId = getElement "AdAudit/HeadendId" AdAuditRecord
            let tagInstanceId = getElement "AdAudit/TagInstanceId" AdAuditRecord
            let adDecisionId = getElement "AdAudit/AdDecisionId" AdAuditRecord
            let mediaNumber = getElement "AdAudit/MediaNumber" AdAuditRecord
            let loadStatus = getElement "AdAudit/Error" AdAuditRecord
            let adType = getElement "AdAudit/Type" AdAuditRecord


            let dsFormat = newAdStartTime playlistRunDateTime

            let doc, rootNode = createDocument "Data"



            match loadStatus with
            | "No Load." ->

                generateAdAuditData doc rootNode presentationId headendId tagInstanceId mediaNumber adDecisionId dsFormat "" adType
            | _ ->

                generateAdAuditData doc rootNode presentationId headendId tagInstanceId mediaNumber adDecisionId dsFormat loadStatus adType


            StoreData.storeDocument context doc

    with e ->
        Log.Error(sprintf "PlaylistJobs - Exception occured while storing Ad Start time for playlist %s: %s" presentationId (e.ToString()))




let checkForAdAuditTypeUpdate (context : JobContext) presentationId newAdType =
    try
        use dal = new DataAccessLayer()
        let AdAuditRecord = dal.Get("AdAudit", presentationId)

        if AdAuditRecord <> null then
            let headendId = getElement "AdAudit/HeadendId" AdAuditRecord
            let tagInstanceId = getElement "AdAudit/TagInstanceId" AdAuditRecord
            let adDecisionId = getElement "AdAudit/AdDecisionId" AdAuditRecord
            let mediaNumber = getElement "AdAudit/MediaNumber" AdAuditRecord
            let loadStatus = getElement "AdAudit/Error" AdAuditRecord
            let runTime = getElement "AdAudit/PlaylistRunDateTime" AdAuditRecord
            let doc, rootNode = createDocument "Data"

            generateAdAuditData doc rootNode presentationId headendId tagInstanceId mediaNumber adDecisionId runTime loadStatus newAdType


            StoreData.storeDocument context doc

    with e ->
        Log.Error(sprintf "PlaylistJobs - Exception occured while storing new Ad Type for playlist %s: %s" presentationId (e.ToString()))
