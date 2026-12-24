// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\GetBiosInfoJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.GetBiosInfoJob
open System
open System.Globalization
open System.Management
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.Util.JobProcessor
open TWC.Util.Logging


type private BiosProperty = { outName : string; wmiName : string }
//
//
//
//
//
//
let private simpleBiosProperties = [
    { outName = "Name"; wmiName = "Name" }
    { outName = "Description"; wmiName = "Description" }
    { outName = "Version"; wmiName = "Version" }
    { outName = "Status"; wmiName = "Status" }
    { outName = "SerialNumber"; wmiName = "SerialNumber" }
    { outName = "Manufacturer"; wmiName = "Manufacturer" }
    { outName = "ReleaseDate"; wmiName = "ReleaseDate" }
    { outName = "InstallDate"; wmiName = "InstallDate" }
    //
    ]
//
//
let private addPropertyDataToDoc (root : XmlNode) (outName : string) (property : PropertyData) =
    let value = Convert.ToString(property.Value)
    let value =
        //
        if not (String.IsNullOrEmpty(value)) && property.Type = CimType.DateTime then
            //
            //
            let shortDatePart = value.Substring(0, value.IndexOf("."))
            DateTime.ParseExact(shortDatePart, "yyyyMMddHHmmss", CultureInfo.InvariantCulture).ToShortDateString()
        else
            value
    //
    appendTextElementIgnore root outName value
//
//
let private addSimpleProperties (root : XmlNode) (wmiItem : ManagementBaseObject) =
    simpleBiosProperties
    |> List.filter (fun prop -> wmiItem.Properties.[prop.wmiName] <> null)
    |> List.iter (fun prop -> addPropertyDataToDoc root prop.outName wmiItem.Properties.[prop.wmiName])
//
//
let private addBiosPropertiesToDoc (root : XmlNode) (wmiItem : ManagementBaseObject) =
    wmiItem.Properties.["BIOSVersion"].Value :?> string[]
    |> Array.iter (appendTextElementIgnore root "BIOSVersion")
    //
    addSimpleProperties root wmiItem
//
//
let private addErrorNoodeToDoc (root : XmlNode) (ex : exn) =
    let errorsNode = appendElement root "Errors"
    //
    appendTextElementIgnore (appendElement errorsNode "Error") "Message" ex.Message
//
//
let private buildBiosInfoDoc (root : XmlNode) =
    try
        let biosQuery = new WqlObjectQuery("SELECT * FROM Win32_BIOS")
        use searcher = new ManagementObjectSearcher(biosQuery)
        //
        searcher.Get()
        |> Seq.cast<ManagementBaseObject>
        |> Seq.iter (addBiosPropertiesToDoc root)
        //
        true
    with ex ->
        Log.Error("Exception occured while executing GetBiosInfoJob: {0}", ex.ToString())
        addErrorNoodeToDoc root ex
        false
//
//
//
[<JobFactory("getBiosInfo", JobQueue.Command)>]
[<JobFactorySummary("Get BIOS Info", "Returns information about BIOS installed on the Star. Leave File parameter empty.")>]
[<JobFactorySecurity(JobSecurityLevel.Status)>]
//
let getBiosInfoJob (context : JobContext) ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) =
    let doc, root = createDocument "BIOSInfo"
    let success = buildBiosInfoDoc root
    //
    completeCommand commandId success doc |> ignore
    doc
