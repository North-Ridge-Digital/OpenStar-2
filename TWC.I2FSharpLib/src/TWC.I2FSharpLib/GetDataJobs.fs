// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\GetDataJobs.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.GetDataJobs
open System
open System.Xml
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Util.DataAccess
open TWC.Util.JobProcessor



let private addDataType root recordType name =
    appendAttribute (appendTextElement root "RecordType" name) "type" recordType
//
//
//
//
[<JobFactory("getData", JobQueue.Status)>]
[<JobFactorySummary("Get Data Record", "Retrieve a record from the Data Access Layer.", JobCategory.Data)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getDataJob (context : JobContext)
               ([<JobFuncParameter("The record type to retrieve.", "")>] recordType : string)
               ([<JobFuncParameter("The record's key.", "")>] key : string) =
    use dal = new DataAccessLayer()
    let doc = dal.Get(recordType, key)
    //
    if doc <> null then
        doc
    else
        let doc, root = createDocument "RecordNotFound"
        appendTextElementIgnore root "RecordType" recordType
        appendTextElementIgnore root "Key" key
        doc
//
//
//
[<JobFactory("getDataKeys", JobQueue.Status)>]
[<JobFactorySummary("Get Data Keys", "Retrieve an Xml document listing all the keys for a particular DataRecord type.", JobCategory.Data)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getDataKeysJob (context : JobContext)
                   ([<JobFuncParameter("The record type to retrieve.", "")>] recordType : string) =
    let doc, root = createDocument "RecordKeys"
    appendAttribute root "type" recordType
    //
    use dal = new DataAccessLayer()
    let keys = dal.GetDataKeysList(recordType)
    //
    if keys <> null then
        keys
        |> Seq.iter (appendTextElementIgnore root "RecordKey")
    //
    doc
//
//
[<JobFactory("getDataTypes", JobQueue.Status)>]
[<JobFactorySummary("Get Data Types", "Retrieve an Xml document listing all the DataRecord and DataView types in DAL.", JobCategory.Data)>]
[<JobFactorySecurity(JobSecurityLevel.Support)>]
let getDataTypesJob (context : JobContext) =
    let doc, root = createDocument "RecordTypes"
    //
    use dal = new DataAccessLayer()
    dal.GetDataRecordTypes()
    |> Seq.iter (addDataType root "DataRecord")
    //
    dal.GetDataViewTypes()
    |> Seq.iter (addDataType root "DataView")
    //
    doc
