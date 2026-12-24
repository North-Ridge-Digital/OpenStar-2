// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StoreOCMMovieJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StoreOCMMovie
open System
open System.IO
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Util.DataAccess
open TWC.Util.JobProcessor
open TWC.Util.Logging

//
//
//
//
//
//
//
//
//
//
//
//
//
//
let private createMovieExpirationRecord (mkt : string) (fname : string) =
    let xDoc = new XmlDocument()
    let xRoot = xDoc.AppendChild(xDoc.CreateElement("OCMRecord"))
    //
    let processDate = DateTime.Now
    //
    let xHdr = appendElement xRoot "OCMHdr"
    appendTextElementIgnore xHdr "OCMmkt" mkt
    appendTextElementIgnore xHdr "oPlayTmUTC" (processDate.ToUniversalTime().ToString("yyyyMMddHHmmss"))
    //
    let xData = appendElement xRoot "OCMData"
    appendTextElementIgnore xData "fname" fname
    //
    use dal = new DataAccessLayer()
    dal.Store(xDoc)
//
//
//
[<JobFactory("storeOCMMovieFile", JobQueue.RoutineImage)>]
[<JobFactorySummary("Store OCM movie", "Stores OCM movie file to specified location and updates datastore", JobCategory.Data)>]
let storeOCMMovieJob (context : JobContext)
                     ([<JobFuncParameter("Location. Absolute path where the file is to be stored.", "")>] location : string)
                     ([<JobFuncParameter("File Name. Target filename after processing and renaming.", "")>] fileName : string)
                     ([<JobFuncParameter("File to process. This is the pathname to the volatile file.", "")>] file : string) =
    Log.Infof "orig - storeOCMMovieJob %s %s" file fileName
    //
    //
    let typeArea = fileName.Split('.')
    let mkt = typeArea.[0]
    let newFileName = "LOCM_Movie.ts" // INFERRED: name of this constant local (folded away in the IL)
    //
    Log.Infof "renamed - storeOCMMovieJob %s %s" file newFileName
    //
    //
    createDir location
    //
    let targetFileName = Path.Combine(location, newFileName)
    //
    //
    File.Delete(targetFileName)
    //
    //
    File.Move(file, targetFileName)
    //
    //
    //
    createMovieExpirationRecord mkt targetFileName
