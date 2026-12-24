// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\ChangePasswordJob.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.ChangePasswordJob
open System
open System.DirectoryServices.AccountManagement
open System.IO
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.JobFactory
open TWC.I2.Util
open TWC.SE.Util
open TWC.Util.JobProcessor
open TWC.Util.Logging



exception UserNotFoundException of string
//
//
//
//
//
//
//
//
let loadXml file =
    try
        let xsd = Path.Combine(Config.XmlSchemaRoot, "Passwords.xsd")
        Some (SETools.LoadXmlDocument(file,
                                      xsd))
    with
    | e ->
        Log.Error("Loading of passwords document failed with {0}", e.ToString())
        None
//
//
//
//
//
//
//
//
//
let changePassword (usr : string) (pswd : string) =
    try
        use ctxt = new PrincipalContext(ContextType.Machine)
        let user = UserPrincipal.FindByIdentity(ctxt, usr)
        //
        if user <> null then
            user.SetPassword(pswd)
            Choice1Of2 ""
        else
            Choice2Of2 (sprintf "User %s does not exist" usr)
    with
    | e ->
        Log.Error("Exception occured while executing ChangePassword: {0}", e.ToString())
        Choice2Of2 e.Message
//
//
//
//
//
//
let mapToType (node : XmlNode) =
    (node.["UserName"].InnerText, node.["Password"].InnerText)
//
//
//
//
//
//
//
let changePasswords (docOpt : XmlDocument option) =
    let responseDoc, root = createDocument "ChangePassword"
    match docOpt with
    | Some doc ->
        doc.DocumentElement.ChildNodes
        |> Seq.cast<XmlNode>
        //
        |> Seq.map mapToType
        |> Seq.map (fun (f, s) -> changePassword f s)
        |> keepErrorNodes
        |> Seq.toList
        |> appendErrorNodes root
    | None -> true, responseDoc
//
//
//
//
//
//
[<JobFactory("changePassword", JobQueue.Command)>]
[<JobFactorySummary("Change User Password", "Changes user's password to a new value", JobCategory.Undefined)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let changePasswordJob (context : JobContext) ([<JobFuncParameter("IBOSS command ID.", "", true)>] commandId : string) ([<JobFuncParameter("Path to filename containing passwords.", "")>] file : string) =
    loadXml file
    |> changePasswords
    //
    //
    |> fun (success, response) -> completeCommand commandId success response
