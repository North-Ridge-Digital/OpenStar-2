// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\HeartbeatJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Heartbeat
open System
open System.Globalization
open System.Runtime.InteropServices
open TWC.I2.Common
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.SE.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging
let private orderDesc a b =
    if a > b then a, b
    else b, a

//
//
let private adjustTime (hostDt : DateTime) locDt =
    let mutable st = new SETools.LOCALTIME()
    //
    st.wYear <- int16 hostDt.Year
    st.wMonth <- int16 hostDt.Month
    st.wDay <- int16 hostDt.Day
    st.wHour <- int16 hostDt.Hour
    st.wMinute <- int16 hostDt.Minute
    st.wSecond <- int16 hostDt.Second
    st.wMilliseconds <- int16 hostDt.Millisecond
    //
    if not (SETools.SetLocalTime(ref st)) then
        Log.Error("Failed to set Heartbeat Time with error: {0}",
                  Marshal.GetLastWin32Error())
    else
        Log.Info("Adjusted time to {0} from {1}", st.ToString(), locDt)

//
//
let needTimeAdjustment (time : string) =
    TimeZoneInfo.ClearCachedData()
    CultureInfo.CurrentCulture.ClearCachedData()
    let locDt = DateTime.Now
    //
    let hostDt = DateTime.Parse(time).ToLocalTime()
    //
    let a, b = orderDesc hostDt locDt
    let diff = a.Subtract(b)
    let driftTH = new TimeSpan(0, 0, 0, 0, Config.TimeDriftThreshhold)
    //
    if diff.CompareTo(driftTH) = 1 then
        Choice1Of2 (hostDt, locDt)
    else
        Choice2Of2 (hostDt, locDt)

//
//
let private updateDecoderTime (time : string) =
    let currTime = DateTime.Parse(time)
    let isDst = DateTime.Now.IsDaylightSavingTime()
    let epoch = new DateTime(1970, 1, 1, 0, 0, 0, 0)
    let diff = currTime - epoch
    let unixTime = uint32 diff.TotalSeconds
    //
    if Config.UseTsiiBoard then
        //
        JobCommon.toOption BoardInstance.Instance |> Option.iter (fun b -> b.TsiiBoard.UpdateTime(unixTime, isDst))

//
//
//
[<JobFactory("heartbeat", JobQueue.Heartbeat)>]
[<JobFactorySummary("Heartbeat", "Will run Heartbeat command based on params supplied.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let heartbeatJob (context : JobContext) ([<JobFuncParameter("Host Time.", "")>] time : string) =
    try
        match needTimeAdjustment time with
        | Choice1Of2 ret -> adjustTime (fst ret) (snd ret)
        | _ -> Log.Info("No time adjustment needed")
        //
        updateDecoderTime time
        //
    with
        e -> Log.Error(e.ToString())
