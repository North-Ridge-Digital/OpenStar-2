// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\WMDataProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.WM

open System
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor

let private readInnerText (record : XmlElement) =
    record.SelectSingleNode
    >> toOption
    >> Option.map (fun v -> v.InnerText)


let private tmSltToTime = function
    | "M" -> "070000"
    | "A" -> "130000"
    | "E" -> "190000"
    | "N" -> "010000"
    | _ -> raise (Exception("Could not convert char to time slot"))


let private getDiff (d : int) =
    let t = int DateTime.Now.DayOfWeek
    if d > t then d - t
    elif t > d then 7 - (t - d)
    else 0


let private createDerivedRecord t (d : string) (record : XmlNode) =
    let tmSlt = tmSltToTime t

    let dow = Int32.Parse(d) - 1

    let dow = if tmSlt = "N" then dow + 1 else dow
    let date = DateTime.Now.Date.AddDays(float (getDiff dow))
    let doc, root = createDocument "DerivedWMRecord"
    let hdr = copyNode root "WMHdr" record "WMHdr"
    let data = copyNode root "WMData" record "WMData"
    appendTextElementIgnore hdr "locValDay" (date.ToString("yyyyMMdd"))
    appendTextElementIgnore hdr "locValTm" tmSlt
    appendTextElementIgnore hdr "locValDayTm" (date.ToString("yyyyMMdd") + tmSlt)
    [Add ("DerivedWMRecord", doc.DocumentElement)]


let processRecord ctx (record : XmlElement) =
    let procTm = readInnerText record "WMHdr/procTm"
    let tmSlt = readInnerText record "WMHdr/WMtmSlt"
    let dowString = readInnerText record "WMHdr/WMdow"
    match procTm, tmSlt, dowString with
    | Some p, Some t, Some d -> createDerivedRecord t d record
    | _ -> List.empty
