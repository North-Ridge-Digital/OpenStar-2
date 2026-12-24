// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\TestJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.TestJob

open System
open System.Threading
open TWC.Util.JobProcessor
open TWC.Util.Logging
open TWC.I2.JobFactory
open TWC.I2.FS.JobCommon
[<JobFactory("test", JobQueue.RoutineData)>]
[<JobFactorySummary("Test", "Test job that logs the fact that it is running.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let test (context : JobContext)
         ([<JobFuncParameter("Time to sleep.", 0)>] wait : int)
         ([<JobFuncParameter("String value.", "")>] booga : string)
         ([<JobFuncParameter("Boolean value.", true)>] doom : bool)
         ([<JobFuncParameter("Integer value.", 0)>] intval : int)
         ([<JobFuncParameter("Float value.", 0.0f)>] floatval : float) =
    Log.Infof "JOB: TestJob executed from Queue '%s' for '%s'; sleeping %d secs" (context.JobQueueName()) context.WorkRequest wait

    System.Threading.Thread.Sleep(1000 * wait)
