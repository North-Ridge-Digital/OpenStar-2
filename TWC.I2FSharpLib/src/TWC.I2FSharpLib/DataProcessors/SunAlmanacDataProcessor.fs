// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\SunAlmanacDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.SunAlmanac

open System
open System.Xml
open TWC.Util.Logging
open TWC.I2.Util
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor
exception InvalidPhaseKeyException of string
exception InvalidDaypartException of string


type MoonPhaseProps =
    { icon : string;
      phase : string;
      date : string }



let private createMoonPhase (mpNode : XmlNode) (mpProp : MoonPhaseProps) =
    let moonPhaseNode = appendElement mpNode "MoonPhase"
    let dateNode = appendTextElement moonPhaseNode "date" mpProp.date
    let iconNode = appendTextElement moonPhaseNode "icon" mpProp.icon
    let phaseNode = appendTextElement moonPhaseNode "phase" mpProp.phase
    ()


let private pad n =
    if n < 0 then raise (InvalidDaypartException "Daypart cannot be less than 0")
    sprintf "%02d" n


let private getMoonPhaseProp lat (sDay : string) = function
    | 0.0 -> { icon = "NEW"; phase = "NEW MOON"; date = sDay }
    | 0.5 -> { icon = "WAXING_CRESCENT"; phase = "WAXING CRESCENT"; date = sDay }
    | 1.0 -> { icon = "FIRST"; phase = "FIRST QUARTER"; date = sDay }
    | 1.5 -> { icon = "WAXING_GIBBOUS"; phase = "WAXING GIBBOUS"; date = sDay }
    | 2.0 -> { icon = "FULL"; phase = "FULL MOON"; date = sDay }
    | 2.5 -> { icon = "WANING_GIBBOUS"; phase = "WANING GIBBOUS"; date = sDay }
    | 3.0 -> { icon = "LAST"; phase = "LAST QUARTER"; date = sDay }
    | 3.5 -> { icon = "WANING_CRESCENT"; phase = "WANING CRESCENT"; date = sDay }
    | _ -> raise (InvalidPhaseKeyException "Create Almanac record: Phase Keys outside [0.0-3.5] are invalid")


let private createDFData (dfData : XmlElement) (sDay : string) =
    let DFData = dfData.OwnerDocument.CreateElement("AlmanacData")
    DFData.SetAttribute("date", sDay.Substring(4, 4) + sDay.Substring(0, 4))
    DFData.SetAttribute("locValDay", sDay)
    DFData.SetAttribute("sunrise", getDateTimeStr dfData "sunrise" "hh:mm:ss tt")
    DFData.SetAttribute("sunset", getDateTimeStr dfData "sunset" "hh:mm:ss tt")
    DFData.SetAttribute("moonrise", getDateTimeStr dfData "moonrise" "hh:mm:ss tt")
    DFData.SetAttribute("moonset", getDateTimeStr dfData "moonset" "hh:mm:ss tt")
    // INFERRED: lines 55-58 carry no code in the PDB (likely comments/blank lines in the original)



    DFData

// INFERRED: placement; the PDB has no line information for isPhaseInThePast (and nothing calls it)
let private isPhaseInThePast (phase : DateTime) y m d =
    phase.Year < y || (phase.Year = y && phase.Month < m) || (phase.Year = y && phase.Month = m && phase.Day < d)


let private buildMoonPhaseRec (phase : DateTime) lat phaseKey =
    let phaseYear = string phase.Year
    let phaseMonth = pad phase.Month
    let phaseDay = pad phase.Day
    let sDay = phaseYear + phaseMonth + phaseDay
    Some (getMoonPhaseProp lat sDay phaseKey)





let private getDateParts (sDay : string) =
    int (sDay.Substring(0, 4)), int (sDay.Substring(4, 2)), int (sDay.Substring(6, 2))


let private createMoonPhaseProperties sDay (phaseTimes : MoonPhase list) =
    let y,m,d = getDateParts sDay
    // INFERRED: comment not from the original; y, m and d are computed but not used by the binary
    phaseTimes
    |> List.choose (fun mp ->
        buildMoonPhaseRec mp.Date 1.0f mp.Phase)



let private createAlmanacRecord (dfData : XmlElement) phaseTimes =
    let sDay = getLocValDay dfData ""
    if String.IsNullOrEmpty(sDay) then
        Log.Warnf "createAlmanacRecord: sDay = [%s], NO DfData created." sDay
        None
    else

        let DFData = createDFData dfData sDay
        let moonPhaseNode = appendElement DFData "MoonPhases"
        let moonPhaseNodes = createMoonPhaseProperties sDay phaseTimes
        if moonPhaseNodes.Length >= 5 then
            Seq.take 5 moonPhaseNodes |> Seq.toList
        else
            []
        |> List.iter (createMoonPhase moonPhaseNode)
        Some DFData


let private getPhaseTimes () =
    let now = System.DateTime.Now
    let curTime = new DateTime(now.Year, now.Month, now.Day, 3, 0, 0)
    MoonPhaseProcessor.CalcPhases(curTime, 4) |> Seq.toList


let private appendKeyElements (record : XmlElement) sProcTmVal =
    let (_, rootNode) = createDocument "DerivedAlmanacRecord"
    let DFHdr = appendElement rootNode "DFHdr"
    let recordKey = record.SelectSingleNode("clientKey").InnerText
    let coopId = appendTextElement DFHdr "coopId" recordKey
    let procTm = appendTextElement DFHdr "procTm" sProcTmVal
    let key = appendTextElement DFHdr "key" recordKey
    rootNode


let private createDerivedRecord (record : XmlElement) sProcTmVal =
    let phaseTimes = getPhaseTimes ()
    let rootNode = appendKeyElements record sProcTmVal
    record.SelectNodes("forecasts/forecast")
    |> Seq.cast<XmlElement>
    |> Seq.iter (fun dfData ->
        createAlmanacRecord dfData phaseTimes
        |> Option.iter (fun dfData -> importNodeDeep rootNode dfData |> ignore))
    [Add (rootNode.Name, rootNode :?> XmlElement)]


let processRecord ctx (record : XmlElement) =
    match getProcTimeValue record with
    | "" -> []
    | sProcTmVal -> createDerivedRecord record sProcTmVal
