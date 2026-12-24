// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StoreMediaJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StoreMedia

open System
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.JobFactory
open TWC.I2.FS.JobCommon


[<JobFactory("storeMediaFile", JobQueue.RoutineImage)>]
[<JobFactorySummary("Store copy split", "Stores copy split files to specified location", JobCategory.Data)>]
let storeMediaJob (context : JobContext)
                  ([<JobFuncParameter("Location. Absolute path where the file is to be stored.", "")>] location : string)
                  ([<JobFuncParameter("File Name. Name of the file on the filesys.", "")>] fileName : string)
                  ([<JobFuncParameter("File.", "")>] file : string) =
    Log.Infof "storeMediaJob %s %s" file fileName

    createDir location

    let wellKnownTempFileName = System.IO.Path.Combine(location, System.IO.Path.GetFileName(fileName) + ".temp")

    System.IO.File.Delete wellKnownTempFileName
    System.IO.File.Move (file, wellKnownTempFileName)
