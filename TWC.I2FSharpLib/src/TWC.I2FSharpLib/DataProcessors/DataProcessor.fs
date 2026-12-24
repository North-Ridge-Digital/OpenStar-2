// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\DataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessor
open System
open System.Collections
open System.Globalization
open System.IO
open System.Xml
open TWC.Util
open TWC.I2.Util
open TWC.I2.Util.DataAccess
exception InvalidDateTimeException of string
exception InvalidNodeNameException of string

type Action =
    | Add of string * XmlElement
    | Delete of string * string
    | WorkRequest of string


type ProcessingContext =
    { dal : DataAccessLayer;
      recType : string }




let audioIntroConfig = Path.Combine(Config.AudioConfigRoot, "AudioIntroConfig.xml")


let internal getAicXml () =
    let aicXml = new XmlDocument()
    aicXml.Load(audioIntroConfig)
    aicXml


let aicCache = FileObjectCache (fun key -> getAicXml ())



let checkForDomesticSDFlag =
    (new MachineConfigManager()).GetFlags()
    |> Seq.exists (fun flag -> flag.ToLower() = "domestic_sd_universe")



let getClipPath (configClipPath : string) =
    match checkForDomesticSDFlag with
    | true -> configClipPath.Replace("domestic/", "domesticSD/")
    | false -> configClipPath



let internal addSimpleAudioSeq (audioCodeParser : AudioCodeParser) (aicNodes : IEnumerable) =
    Seq.cast<XmlNode> aicNodes
    |> Seq.iter (fun aicNode ->
        audioCodeParser.AddSimpleAudioSeq(aicNode.SelectSingleNode("code").InnerText, getClipPath (aicNode.SelectSingleNode("clipPath").InnerText)))


let getMachineProductCfg () =
    let mpc = Path.Combine(Config.ManagedConfigRoot, "MachineProductCfg.xml")
    let prodCfg = new XmlDocument()
    prodCfg.Load(mpc)
    prodCfg



let getDatePartStr (dfData : XmlElement) (nodeName : string) =
    match dfData.SelectSingleNode(nodeName) with
    | null -> ""
    | node ->
        let dtStr = node.InnerText
        dtStr.Substring(0,4) + dtStr.Substring(5,2) + dtStr.Substring(8,2)




let getDateTimeStr (dfData : XmlElement) (nodeName : string) (outFormat : string) =
    let nodeStr = dfData.SelectSingleNode(nodeName).InnerText
    if String.IsNullOrEmpty nodeStr || nodeStr.Length < "yyyy-MM-ddTHH:mm:ss".Length then
        ""
    else
        try
            let dt = DateTime.ParseExact(nodeStr.Substring(0, "yyyy-MM-ddTHH:mm:ss".Length), "yyyy-MM-ddTHH:mm:ss", CultureInfo.InvariantCulture)
            dt.ToString(outFormat).ToLower()
        with ex ->
            raise (InvalidDateTimeException("getTimePartStr unable to parse " + nodeName + ": value " + nodeStr + " -> " + ex.ToString()))


let getDateTimeFromEpoch (record : XmlElement) (nodeName : string) =
    let xn = record.SelectSingleNode(nodeName)
    if xn = null then
        raise (InvalidNodeNameException(nodeName + " is not a valid node name."))
    else
        let secs = float xn.InnerText
        let epoch = new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc)
        epoch.AddSeconds(secs)


let getProcTm (record : XmlElement) (nodeName : string) =
    (getDateTimeFromEpoch record nodeName).ToString("yyyyMMddHHmmss")



let getProcTimeValue (record : XmlElement) =
    match (getDateTimeFromEpoch record "forecasts/forecast/expire_time_gmt").ToString("yyyyMMddHHmmss") with
    | null -> ""
    | value -> value

let getLocValDay (record : XmlElement) (parentNode : string) =
    getDatePartStr record (parentNode + "fcst_valid_local")

let getLocValTm (dfData : XmlElement) (parentNode : string) =
    getDateTimeStr dfData (parentNode + "fcst_valid_local") "HHmmss"
