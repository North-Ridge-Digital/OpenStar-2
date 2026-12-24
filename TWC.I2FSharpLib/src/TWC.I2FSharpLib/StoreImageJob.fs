// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StoreImageJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StoreImage
open System
open System.IO
open TWC.I2.FS.JobCommon
open TWC.I2.JobFactory
open TWC.I2.PlaylistManagement
open TWC.Util.JobProcessor
open TWC.Util.Logging



let TIFF_IMAGE_TYPE = ".tif"
let TIFF_IMAGE_ALTERNATE_TYPE = ".tiff"
let TIFF_IMAGE_TYPE_UPPER = ".TIF"
let TIFF_IMAGE_ALTERNATE_TYPE_UPPER = ".TIFF"
//
//
[<JobFactory("storePriorityImage", JobQueue.HighPriorityImage)>]
[<JobFactory("storeImage", JobQueue.RoutineImage)>]
[<JobFactorySummary("Store Image", "Cuts and stores an image.", JobCategory.Data)>]
let StoreImageJob (context : JobContext)
                  ([<JobFuncParameter("Image Type.[Radar, Map, etc.]", "")>] imageType : string)
                  ([<JobFuncParameter("Location.[US, PR, HI, AK]", "")>] location : string)
                  ([<JobFuncParameter("Issue time in format: MM/dd/yyyy HH:mm:ss", "")>] issueTime : string)
                  ([<JobFuncParameter("Path to the filename.", "")>] file : string)
                  ([<JobFuncParameter("File Extension, .tiff, .tif, .bfg", "")>] fileExtension : string) =
    try
        let imageTable = new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd")
        imageTable.Find(imageType, location)
        |> toOption
        |> Option.iter (fun i ->
            //
            createDir i.ImageLocation
            //
            if fileExtension.ToUpper() = TIFF_IMAGE_TYPE_UPPER ||
               fileExtension.ToUpper() = TIFF_IMAGE_ALTERNATE_TYPE_UPPER then
                //
                let iTime = DateTime.Parse(issueTime).ToString(i.FileNameDateFormat)
                let newFileName = Path.Combine(i.ImageLocation, iTime + ".tiff")
                let success = // INFERRED: the original has a 93-character sequence point on this line
                    //
                    //
                    if File.Exists(newFileName) then
                        try
                            File.Delete(newFileName)
                            true
                        with e ->
                            Log.Errorf "could not delete file %s %A" newFileName e
                            false
                    else
                        true
                //
                if success then
                    File.Move(file, newFileName)
                else
                    Log.Errorf "Could not move file from %s to %s" file newFileName
            //
            ImageSequence.createImageSequenceFromConfig i
            )
        //
        //
    with
    | :? DirectoryNotFoundException as dne -> Log.Error("Directory Not Found {0}", dne.ToString())
    | :? FileNotFoundException as fne      -> Log.Error("File Not Found {0}", fne.ToString())
    | e -> Log.Error(e.ToString())
