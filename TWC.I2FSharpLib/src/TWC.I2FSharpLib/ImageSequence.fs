// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\ImageSequence.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.ImageSequence

open System
open System.IO
open System.Xml
open TWC.Util
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.I2.JobFactory
open TWC.I2.PlaylistManagement
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.JobCommon
// INFERRED: comments, blank lines and the open list are not from the original (lines follow the PDB)

let private IMAGES_REQUIRED_BY_SCENE = 36

let private calculateLoopTime (imageSequenceDoc : XmlNode) (fileNameDateFormat : string) (imagesInterval : int) =
    let xImage = imageSequenceDoc.SelectNodes("Images/Image")
    let loopTimeSpan =
        if xImage <> null && xImage.Count > 0 then
            let firstTime = Toolbox.StringToDateTime(xImage.[0].Attributes.["issueTime"].Value, fileNameDateFormat, false)
            let lastTime = Toolbox.StringToDateTime(xImage.[xImage.Count - 1].Attributes.["issueTime"].Value, fileNameDateFormat, false)




            let missing = int (Math.Floor((DateTime.Now - lastTime).TotalSeconds / float imagesInterval)) + 1


            lastTime.AddSeconds(float (imagesInterval * missing)) - firstTime
        else
            System.TimeSpan.Zero

    loopTimeSpan.TotalMinutes.ToString()


let private IsNotExpired (dt : DateTime) (expiration : int) =
    DateTime.Now < dt.AddSeconds(float expiration)


let private IsDeleteConditionMet (dt : DateTime) (expiration : int) (deletePadding : int) =
    DateTime.Now > dt.AddSeconds(float (expiration + deletePadding))



let private getFileInfoWithIssueDate (fileNameDateFormat : string) (fileInfo : FileInfo) =
    (Toolbox.StringToDateTime(Path.GetFileNameWithoutExtension(fileInfo.Name), fileNameDateFormat, true).ToLocalTime(), fileInfo)








let private getAttributeInt (node : XmlNode) (name : string) (defaultValue : int) =
    let a = node.Attributes.GetNamedItem(name)
    if a = null then
        defaultValue
    else
        let parsed, value = System.Int32.TryParse(a.InnerText)
        if parsed then value else defaultValue








let private attributeExists (node : XmlNode) (name : string) =
    node.Attributes.GetNamedItem(name) <> null






type private PrecipitationInfo =
    { Available : int
      RainScore : int
      RainDensity : int
      MixScore : int
      MixDensity : int
      SnowScore : int
      SnowDensity : int
      IceScore : int
      IceDensity : int
      TotalScore : int
      TotalDensity : int }


let private noPrecipitationInfo =
    {
      Available = 0
      RainScore = 0
      RainDensity = 0
      MixScore = 0
      MixDensity = 0
      SnowScore = 0
      SnowDensity = 0
      IceScore = 0
      IceDensity = 0
      TotalScore = 0
      TotalDensity = 0
    }



type private RadarImageDetails =
    { FileInfo : FileInfo
      IssueTime : DateTime
      Precipitation : PrecipitationInfo }










let private getPrecipitationInfo (config : ImageSequenceDef) (fullFileName : string) =
    if config.Type = "Radar" then
        try
            let ukey = config.Type + "." + config.Area + "." + Path.GetFileNameWithoutExtension(fullFileName)
            let key = ukey.ToLower()
            let dal = new DataAccessLayer()
            let doc = dal.Get("RadarImageDetails", key)
            let node = if doc = null then null else doc.SelectSingleNode("RadarImageDetails/Precipitation")

            if (node = null) then
                noPrecipitationInfo
            else
                {
                  Available = if (attributeExists node "RainScore") then 1 else 0
                  RainScore = getAttributeInt node "RainScore" 0
                  RainDensity = getAttributeInt node "RainDensity" 0
                  MixScore = getAttributeInt node "MixScore" 0
                  MixDensity = getAttributeInt node "MixDensity" 0
                  SnowScore = getAttributeInt node "SnowScore" 0
                  SnowDensity = getAttributeInt node "SnowDensity" 0
                  IceScore = getAttributeInt node "IceScore" 0
                  IceDensity = getAttributeInt node "IceDensity" 0
                  TotalScore = getAttributeInt node "TotalScore" 0
                  TotalDensity = getAttributeInt node "TotalDensity" 0
                }
        with e ->
            Log.Error(e.Message)
            noPrecipitationInfo
    else
        noPrecipitationInfo











let private getRadarImageDetails (config : ImageSequenceDef) (fileNameDateFormat : string) (fileInfo : FileInfo) =
    { FileInfo = fileInfo
      IssueTime = Toolbox.StringToDateTime(Path.GetFileNameWithoutExtension(fileInfo.Name), fileNameDateFormat, true).ToLocalTime()
      Precipitation = getPrecipitationInfo config fileInfo.FullName }










let private getAllRadarImageDetails (config : ImageSequenceDef) (fileNameDateFormat : string) (di : DirectoryInfo) =
              di.GetFiles("*.tiff") |> Array.map (getRadarImageDetails config fileNameDateFormat)




let private reduceImageSeq (maxImages : int) (imagesInterval : int) (gap : int) (elem : RadarImageDetails) (acc : RadarImageDetails list) =
    let issueTime = elem.IssueTime




    if acc.Length >= maxImages || issueTime.AddSeconds(float ((maxImages + 2) * imagesInterval)) <= DateTime.Now then
        acc
    else
        let lastIssueTime = if List.length acc = 0 then System.DateTime.Now else acc.Item(0).IssueTime

        if issueTime.AddSeconds(float (gap * imagesInterval)) >= lastIssueTime then
            elem :: acc
        else
            acc


let private addImageSeqNode (xImages : XmlNode) (fileNameDateFormat : string) (elem : RadarImageDetails) =
    let xImageRecord = appendElement xImages "Image"
    appendAttribute xImageRecord "path" elem.FileInfo.Name
    appendAttribute xImageRecord "issueTime" (elem.IssueTime.ToString(fileNameDateFormat))


let private addImageTimeNodes (rootNode : XmlNode) (maxImages : int) (imageInterval : int) (radarImageDetails : RadarImageDetails[]) =
    try
        let imageTimesNode = appendElement rootNode "ImageTimes"
        for i in 0 .. radarImageDetails.Length - 1 do
            let name = "ImageTime" + (i + 1).ToString("00")
            let date = radarImageDetails.[i].IssueTime.ToString("yyyyMMddHHmm")
            appendTextElement imageTimesNode name date |> ignore
    with e ->
        Log.Error(e.ToString())
























let rec private expandImageSequenceIndex (imageList : RadarImageDetails list) (expanded : RadarImageDetails[]) (index : int) (imagesInterval : int) =
    try


        if index < expanded.Length then
            if List.isEmpty imageList then


                expanded.[index] <- expanded.[index - 1]
                expandImageSequenceIndex imageList expanded (index + 1) imagesInterval
            else


                let expectedIssueTime = expanded.[0].IssueTime.AddSeconds(float (imagesInterval * index))
                if imageList.Head.IssueTime <= expectedIssueTime then



                    expanded.[index] <- imageList.Head
                    expandImageSequenceIndex imageList.Tail expanded (index + 1) imagesInterval
                else


                    expanded.[index] <- expanded.[index - 1]
                    expandImageSequenceIndex imageList expanded (index + 1) imagesInterval
    with e ->
        Log.Error(e.Message)












let private expandImageSequence (imageSeqItems : RadarImageDetails list) (maxImages : int) (imagesInterval : int) =
    if imageSeqItems.IsEmpty then
        Array.empty
    else
        let imageArray = Array.create IMAGES_REQUIRED_BY_SCENE imageSeqItems.Head
        let interval = imagesInterval * maxImages / imageArray.Length
        expandImageSequenceIndex imageSeqItems.Tail imageArray 1 interval
        imageArray




let private buildImageSequence (config : ImageSequenceDef) (di : DirectoryInfo) (xRoot : XmlNode) (fileNameDateFormat : string) (expiration : int) (deletePadding : int) (maxImages : int) (imagesInterval : int) (gap : int) =
    Log.Debug("Creating image sequence " + config.Type.ToString() + "." + config.Area.ToString())
    let xImages = appendElement xRoot "Images"
    let matches = getAllRadarImageDetails config fileNameDateFormat di

    let deleteList, remainingList = matches |> Array.partition (fun rid -> IsDeleteConditionMet rid.IssueTime expiration deletePadding)
    deleteList |> Array.iter (fun rid -> try rid.FileInfo.Delete() with e -> Log.Errorf "could not delete file %s %A" rid.FileInfo.Name e)

    let activeList =
        remainingList
         |> Array.filter (fun rid -> IsNotExpired rid.IssueTime expiration)
         |> Array.sortBy (fun rid -> rid.IssueTime)

    let imageSeqItems = Array.foldBack (reduceImageSeq maxImages imagesInterval gap) activeList []
    if imageSeqItems.IsEmpty then
        Log.Info("The image sequence " + config.Type.ToString() + "." + config.Area.ToString() + " has no images.")
    let expandedImageSequence = expandImageSequence imageSeqItems maxImages imagesInterval
    expandedImageSequence |> Array.iter (addImageSeqNode xImages fileNameDateFormat)
    addImageTimeNodes xRoot maxImages imagesInterval expandedImageSequence

    let sum = List.fold (fun acc r -> { Available = acc.Available + r.Precipitation.Available
                                        RainScore = acc.RainScore + r.Precipitation.RainScore
                                        RainDensity = acc.RainDensity + r.Precipitation.RainDensity
                                        MixScore = acc.MixScore + r.Precipitation.MixScore
                                        MixDensity = acc.MixDensity + r.Precipitation.MixDensity
                                        SnowScore = acc.SnowScore + r.Precipitation.SnowScore
                                        SnowDensity = acc.SnowDensity + r.Precipitation.SnowDensity
                                        IceScore = acc.IceScore + r.Precipitation.IceScore
                                        IceDensity = acc.IceDensity + r.Precipitation.IceDensity
                                        TotalScore = acc.TotalScore + r.Precipitation.TotalScore
                                        TotalDensity = acc.TotalDensity + r.Precipitation.TotalDensity

                                       })
                        noPrecipitationInfo
                        imageSeqItems

    if sum.Available > 0 then

        let rainScore = sum.RainScore / sum.Available
        let rainDensity = sum.RainDensity / sum.Available
        let mixScore = sum.MixScore / sum.Available
        let mixDensity = sum.MixDensity / sum.Available
        let snowScore = sum.SnowScore / sum.Available
        let snowDensity = sum.SnowDensity / sum.Available
        let iceScore = sum.IceScore / sum.Available
        let iceDensity = sum.IceDensity / sum.Available
        let totalScore = sum.TotalScore / sum.Available
        let totalDensity = sum.TotalDensity / sum.Available

        XmlUtil.CreateElement(xRoot, "RainScore", rainScore) |> ignore
        XmlUtil.CreateElement(xRoot, "RainDensity", rainDensity) |> ignore
        XmlUtil.CreateElement(xRoot, "MixScore", mixScore) |> ignore
        XmlUtil.CreateElement(xRoot, "MixDensity", mixDensity) |> ignore
        XmlUtil.CreateElement(xRoot, "SnowScore", snowScore) |> ignore
        XmlUtil.CreateElement(xRoot, "SnowDensity", snowDensity) |> ignore
        XmlUtil.CreateElement(xRoot, "IceScore", iceScore) |> ignore
        XmlUtil.CreateElement(xRoot, "IceDensity", iceDensity) |> ignore
        XmlUtil.CreateElement(xRoot, "TotalScore", totalScore) |> ignore
        XmlUtil.CreateElement(xRoot, "TotalDensity", totalDensity) |> ignore

        Log.Debug("In ImageSequence.fs: final sum.Available = " + sum.Available.ToString())
        Log.Debug("In ImageSequence.fs: final RainScore     = " + rainScore.ToString() + ", RainDensity   = " + rainDensity.ToString())
        Log.Debug("In ImageSequence.fs: final MixScore      = " + mixScore.ToString() + ", MixDensity    = " + mixDensity.ToString())
        Log.Debug("In ImageSequence.fs: final SnowScore     = " + snowScore.ToString() + ", SnowDensity   = " + snowDensity.ToString())
        Log.Debug("In ImageSequence.fs: final IceScore      = " + iceScore.ToString() + ", IceDensity    = " + iceDensity.ToString())
        Log.Debug("In ImageSequence.fs: final TotalScore    = " + totalScore.ToString() + ", TotalDensity  = " + totalDensity.ToString())

        if rainDensity < 5 then
            XmlUtil.CreateElement(xRoot, "SummerLegend", 0) |> ignore
        else
            XmlUtil.CreateElement(xRoot, "SummerLegend", 1) |> ignore


        let brrr = mixScore + snowScore + iceScore
        if brrr < 1 then
            XmlUtil.CreateElement(xRoot, "WinterLegend", 0) |> ignore
        else
            XmlUtil.CreateElement(xRoot, "WinterLegend", 1) |> ignore

    else
        XmlUtil.CreateElement(xRoot, "WinterLegend", 1) |> ignore
        XmlUtil.CreateElement(xRoot, "SummerLegend", 1) |> ignore

let private appendRootElements (xRoot : XmlNode) (gap : int) (imagesInterval : int) (imageSequenceType : string) (imageSequenceName : string) (fileNameDateFormat : string) =
    let processDate = System.DateTime.Now
    let expirationOffset = float (gap * imagesInterval)
    let expirationDate = processDate.AddSeconds(expirationOffset)
    appendTextElementIgnore xRoot "Key" (imageSequenceType + "." + imageSequenceName)
    appendTextElementIgnore xRoot "CreatedDate" (processDate.ToString("yyyyMMddHHmmss"))
    appendTextElementIgnore xRoot "ExpirationDate" (expirationDate.ToString("yyyyMMddHHmmss"))
    appendTextElementIgnore xRoot "FileNameDateFormat" fileNameDateFormat


let private writeVlnFormattedLine (sw : StreamWriter) (fileNameDateFormat : string) (xImage : XmlNode) =
    let fileName = Path.GetFileName(xImage.Attributes.["path"].Value)
    let issueTime =
        (Toolbox.StringToDateTime(xImage.Attributes.["issueTime"].Value, fileNameDateFormat, false)).ToString("yyyy_MM_dd_HH:mm")
    sw.Write(sprintf "'%s' %s" fileName issueTime)
    sw.WriteLine ()


let private writeVlnFormattedImages (sw : StreamWriter) (imageSequenceDoc : XmlDocument) =
    let fileNameDateFormat = imageSequenceDoc.SelectSingleNode("ImageSequenceRecord/FileNameDateFormat").InnerText
    let xImages = imageSequenceDoc.SelectNodes("ImageSequenceRecord/Images/Image")

    if xImages <> null then
        xImages
        |> Seq.cast<XmlNode>
        |> Seq.iter (writeVlnFormattedLine sw fileNameDateFormat)






let createImageSequenceFromConfig (config : ImageSequenceDef) =
    let xDoc = new XmlDocument()
    let xRoot = xDoc.AppendChild(xDoc.CreateElement("ImageSequenceRecord"))
    appendRootElements xRoot config.Gap config.Interval config.Type config.Area config.FileNameDateFormat

    let di = new DirectoryInfo(config.ImageLocation)

    if di.Exists then
        try
            buildImageSequence config di xRoot config.FileNameDateFormat config.Expiration config.DeletePadding
                               config.MaxImages config.Interval config.Gap
        with | ex -> Log.Error(ex.Message)


    let loopValidTime = calculateLoopTime xRoot config.FileNameDateFormat config.Interval
    appendTextElementIgnore xRoot "LoopValidTime" loopValidTime

    use dal = new DataAccessLayer()
    dal.Store(xDoc)
    System.GC.Collect()







let createImageSequenceFromTypeLocation (imageType : string) (imageArea : string) =
    let imageTable = new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd")
    let isd = imageTable.Find(imageType, imageArea)
    if isd <> null then createImageSequenceFromConfig isd









let createVln (imageSequenceDoc : XmlDocument) (imageSequenceType : string) (imageSequenceName : string) (imageLocation : string) =
    let imageSeqPath = Path.Combine(Config.VolatileRoot, "ImageSeq")
    if not (Directory.Exists imageSeqPath) then Directory.CreateDirectory imageSeqPath |> ignore

    let vizFilePrefix = imageSequenceType + "." + imageSequenceName
    let vizFile = Toolbox.GetTempFileName(imageSeqPath, vizFilePrefix, ".vln")

    use sw = new StreamWriter(vizFile)
    sw.WriteLine(sprintf "BASE_PATH '%s'" imageLocation)
    sw.WriteLine("TIME_DATA 1")
    sw.WriteLine("{")
    if imageSequenceDoc <> null then writeVlnFormattedImages sw imageSequenceDoc
    sw.WriteLine("}")
    vizFile


let private reprocessIfExpired (imageSequenceRecord : XmlDocument) (isd : ImageSequenceDef) =
    let createdDate = imageSequenceRecord.SelectSingleNode("ImageSequenceRecord/CreatedDate").InnerXml
    let seqCreatedDate = Toolbox.StringToDateTime(createdDate, "yyyyMMddHHmmss", false)

    let expInSeconds = float (isd.Interval * 2)
    if System.DateTime.Now - seqCreatedDate > System.TimeSpan.FromSeconds(expInSeconds) then
        createImageSequenceFromConfig isd


let private createImageSequence (isd : ImageSequenceDef) =
    use dal = new DataAccessLayer()
    let sequence = dal.Get("ImageSequenceRecord", isd.Type + "." + isd.Area)

    if sequence <> null then
        reprocessIfExpired sequence isd
    else
        createImageSequenceFromConfig isd




[<JobFactory("makeImageSequence", JobQueue.RoutineImage)>]
[<JobFactorySummary("Update Image Sequences", "Remakes any image sequences needed.")>]
let imageSequenceJob (context : JobContext) ([<JobFuncParameter("Type of image sequence. For example: Radar.US, or Radar.PR (Optional)", "")>] imageType : string) =
    let imageTable = new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd")

    (
        if String.IsNullOrEmpty(imageType) then
            Seq.toList imageTable.All
        else
            let typeArea = imageType.Split('.')
            let isd = imageTable.Find(typeArea.[0], typeArea.[1])
            if isd = null then
                []
            else
                [isd]
    )

    |> List.iter createImageSequence
