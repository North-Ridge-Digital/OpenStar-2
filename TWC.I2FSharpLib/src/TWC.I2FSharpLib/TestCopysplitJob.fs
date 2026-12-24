// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\TestCopysplitJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.TestCopysplitJob
open System
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.WCF
open TWC.I2.JobFactory
[<JobFactory("testCopysplit", JobQueue.HighPriority)>]
[<JobFactorySummary("Test Copysplit", "Send a copysplit file to the T2 offline decoder.", JobCategory.PlaylistManagement)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let testCopySplit (context : JobContext)
                  ([<JobFuncParameter("File or list of files separated by | character to enqueue into the board.", "")>] file : string)
                  ([<JobFuncParameter("Copysplit start time.", "")>] startTime : string)
                  ([<JobFuncParameter("Copysplit start frame.", 0)>] startFrame : int)
                  ([<JobFuncParameter("Copysplit play duration seconds.", 0)>] durationSeconds : int)
                  ([<JobFuncParameter("Copysplit play duration frames.", 0)>] durationFrames : int)
                  ([<JobFuncParameter("Copysplit playlist id.", 0)>] playlistId : string)
                  ([<JobFuncParameter("Number of times to loop playback.", 1)>] repeat : int) =
    let dpi = new DataPumpInterface()
    let dp = dpi.GetDataPump(context)

    file.Split([| '|' |], StringSplitOptions.RemoveEmptyEntries)
    |> Array.map (fun f -> f.Trim())
    |> Array.iter (fun f -> for x in 1 .. repeat do dp.EnqueueFile(f, uint64 playlistId))

    dpi.SetupInputSwitch(context, startTime, startFrame, durationSeconds, durationFrames, playlistId)
