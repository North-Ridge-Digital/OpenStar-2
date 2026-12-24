// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\ReProcessBERecordJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.ReProcessBERecordJob

open System
open System.Collections.Generic
open System.Xml
open TWC.Util
open TWC.Util.JobProcessor
open TWC.I2.Util.DataAccess
open TWC.I2.JobFactory
open TWC.I2.FS.XmlProcessor
[<JobFactory("reProcessBERecordsJob", JobQueue.StarBundle)>]
[<JobFactorySummary("Reprocess BERecords", "Generate DerivedBECraws, DerivedBEHeadline, and DerivedBEMarine based on previously saved DerivedBERecords", JobCategory.JobManagement)>]
let processBERecord (context : JobContext) =
    let doc, root = createDocument "Data"
    use dal = new DataAccessLayer()

    let keys = dal.GetDataKeysList("DerivedBERecord")
    let derivedBERecords = dal.Get("DerivedBERecord", keys, false)
    dal.Clear()
    derivedBERecords
    |> Seq.map (fun kvp -> kvp.Value)
    |> Seq.toList
    |> List.sortBy (fun x -> XmlUtil.GetNodeValue(x.SelectSingleNode("DerivedBERecord/BEHdr/procTm")))
    |> List.filter ((<>) null)
    |> List.iter (fun node -> importNodeDeepIgnore doc.DocumentElement node.DocumentElement)

    StoreData.storeDocument context doc

    GC.Collect()
