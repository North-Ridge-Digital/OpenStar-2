// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\JobCommon.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.JobCommon

open System
open System.IO
open System.Net
open System.Text
open System.Xml
open System.Xml.Linq
open System.Diagnostics
open System.ServiceModel
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.I2.WCF
open TWC.I2.FS.XmlProcessor

// INFERRED: comments, blank lines and the open list are not from the original (lines follow the PDB)
let RECORDTYPE_ANFRECORD = "ANFRecord"
let RECORDTYPE_ANFFLAGS = "ANFFlags"
let KEY_ANFCurrent = "Current"
let KEY_ANFNext = "Next"
let XPATH_ANFRECORDKEY = "Data/ANFRecord/Key"
let XPATH_ANFRECORDPresentationID = "Data/ANFRecord/PresentationID"


let xname (n : string)            = XName.op_Implicit n
let xdoc (el : seq<XElement>)     = XDocument(el |> Seq.toList |> List.map (fun x -> box x))
let xelem (s : string) el         = XElement(xname s, box el)
let xatt (a : string) b           = XAttribute(xname a, b) |> box
let xstr s                        = box s

let getInnerText (doc : #XmlNode) (nodeName : string) = doc.SelectSingleNode(nodeName).InnerText


let private getNodeArrtibuteValue (n : XmlNode) =
    if n = null then ""
    else n.Attributes.["value"].Value


let trim (s : string) = s.Trim()


let trimEnd (s : string) = s.TrimEnd()



let getConfigValue name (mpc : XmlDocument) =
    getNodeArrtibuteValue (mpc.SelectSingleNode("//ConfigItem[@key='" + name + "']"))


let time f =
    let sw = new Stopwatch()
    sw.Start()
    let res = f ()
    sw.Stop()
    (res, sw.Elapsed)


let private getString (elem : XAttribute) =
    if elem <> null && elem.Value <> null then elem.Value else ""


let private getBoolean (elem : XAttribute) =
    try
        Convert.ToBoolean(elem.Value)
    with
    | ex -> false


let attrStr (elem : XElement) s = getString (elem.Attribute(xname s))


let attrBool (elem : XElement) s = getBoolean (elem.Attribute(xname s))


let elemAsString (e : XElement) = if e <> null then e.Value else ""





type Log with
    static member Debugf fmt = Printf.kprintf Log.Debug fmt

    static member Infof fmt = Printf.kprintf Log.Info fmt

    static member Warnf fmt = Printf.kprintf Log.Warning fmt

    static member Errorf fmt = Printf.kprintf Log.Error fmt


let prettyPrint (l : 'a list) = List.fold (fun acc (fa : 'a) -> acc + "   " + fa.ToString()) "" l
let prettyPrint2 (l : seq<string>) = String.Join(" ", Seq.toArray l)


let tryFindMin xs =
   if Seq.isEmpty xs then None
   else Some (Seq.min xs)












let private R = Seq.initInfinite (fun x -> x)








let collecti f xs = Seq.zip R xs |> Seq.collect (fun (i, x) -> f i x)

let unique l = l |> Set.ofList |> Set.toList

let distinct l = Seq.distinct l |> Seq.toList

let hasElements xs = not (Seq.isEmpty xs)

let castToList s = Seq.cast s |> Seq.toList




let (|HasElements|Empty|) l =
    match l with
    | h :: t -> HasElements
    | [] -> Empty







let groupTuplesByKey kv =
    kv
    |> Seq.groupBy fst
    |> Seq.map (fun (k, ys) -> k, ys |> Seq.map snd)


let toOption v =
    if v = null then None
    else Some v


let (|NotNull|_|) x = toOption x


let filterNullAndEmpty l =
    l
    |> Seq.filter (fun s -> not (System.String.IsNullOrEmpty(s)))


let combinePath (p1 : string) (p2 : string) = Path.Combine(p1, p2)


let string2Bool (x : string) =
    match x.ToLower () with
    | "true" -> true
    | "false" -> false
    | _ -> failwith "Unexpected Input"



let deleteFile file =
    try
        File.SetAttributes(file, FileAttributes.Normal)
        File.Delete(file)
    with e -> Log.Errorf "could not delete file %s, with exc %A" file e


let toFileInfo (s : string) = new FileInfo(s)


let doFileCopy s d = Log.Debugf "copying file from %s to %s" s d; File.Copy(s, d, true)


let dirName (fi: FileInfo) = fi.DirectoryName
let fileName (fi: FileInfo) = fi.Name



let createDirForFile =
    toFileInfo
    >> dirName
    >> Directory.CreateDirectory
    >> ignore




let createDir =
    Directory.CreateDirectory
    >> ignore



let selectSingleNode (node : string) (doc : XmlDocument) =
    doc.SelectSingleNode node


let isNullOrEmptyNode (v : XmlNode) =
    if v = null then None
    elif v.InnerText = "" then None
    else Some v.InnerText



let makeErrorNodes (doc : XmlDocument) (errRecords : (string * string) []) =
    let errors = appendElement doc.DocumentElement "Errors"
    errRecords
    |> Array.iter (fun (msg, script) ->
        appendAttribute
            (appendTextElement errors "Error" msg)
            "script" script)


let keepErrorNodes s =
    s
    |> Seq.choose (function | Choice2Of2 e -> Some e  | _ -> None)



let buildErrorNodes (root : XmlNode) (os : seq<string>) =
    let errors = appendElement root "Errors"
    os
    |> Seq.iter
        (fun r ->

            appendTextElementIgnore (appendElement errors "Error") "Message" r)
    errors.OwnerDocument


let appendErrorNodes (root : XmlNode) (l : string list) =
    match l with
    | HasElements -> false, buildErrorNodes root l
    | _ -> true, root.OwnerDocument


let createChannel<'a> (addr : string) =
    ChannelFactory<'a>.CreateChannel(new NetTcpBinding(), new EndpointAddress(new Uri(addr)))







let getDal (context : JobContext) (dalName : string) =
    try
        let found, dal = context.QueueProperties.TryGetValue(dalName)
        if found then
            (dal :?> DataAccessLayer)
        else

            let dal = new DataAccessLayer()
            context.QueueProperties.[dalName] <- dal
            dal
    with
    | ex ->
        new DataAccessLayer()






let enqueJob (jr : string) =
    try
        let executioner = createChannel<IExecutioner> Config.Executioner.RemotingUri
        executioner.ExecuteAsync jr
    with _ -> ()


let getHeadendId () =
    let dal = new DataAccessLayer()
    let systemRecord = dal.Get("system", "system")
    isNullOrEmptyNode (systemRecord.SelectSingleNode("system/headendId"))




let populateIBOSSCommandURL (url : string) (commandId : string) (success : bool) =
    let purl = match getHeadendId () with
               | Some hid -> url.Replace("{headendId}", hid)
               | None -> url

    purl.Replace("{commandId}", commandId).Replace("{result}", (sprintf "%b" success).ToLower())



let getIBOSSCommandURL (commandId : string) (success : bool) =
    let systemRecord = new XmlDocument()
    systemRecord.Load(Path.Combine(Config.ManagedConfigRoot, "CommandConfig.xml"))
    let node = isNullOrEmptyNode (systemRecord.SelectSingleNode("CommandConfig/ResponseURL"))
    match node with
    | Some(u) -> populateIBOSSCommandURL u commandId success
    | _ -> System.String.Empty


let sendIBOSSResponse (commandId : string) (success : bool) (response : XmlDocument) =
    let url = getIBOSSCommandURL commandId success

    let request = WebRequest.Create(url)
    request.Method <- "Post"
    request.ContentType <- "text/plain"

    let msg = match response with
              | null -> System.String.Empty
              | _ -> response.OuterXml
    let payload = Encoding.UTF8.GetBytes msg

    let postData = request.GetRequestStream ()
    Log.Info (sprintf "Sending IBOSS update for commandId [%s]: url[%s] postData[%s]" commandId url msg)
    postData.Write(payload, 0, payload.Length)
    postData.Close ()
    request.GetResponse () |> ignore


let completeCommand (commandId : string) (success : bool) (response : #XmlDocument) =
    if commandId <> System.String.Empty then
        Log.Info(if success
                 then "Command '" + commandId + "' Executed Successfully"
                 else "Command '" + commandId + "' Executed with Errors"
                 )
        try
            sendIBOSSResponse commandId success response
            Log.Info(sprintf "IBOSS status update from CommandId [%s] successfully sent to IBOSS" commandId)
        with e -> Log.Errorf "Error Communicating with IBoss for commandId %s with Exception %s" commandId (e.ToString())


    response


let (|Match|_|) (pattern : string) (input : string) =
    let m = System.Text.RegularExpressions.Regex.Match(input, pattern, System.Text.RegularExpressions.RegexOptions.IgnoreCase)
    if m.Success then Some (List.tail [ for g in m.Groups -> g.Value ]) else None


let now () = DateTime.Now.ToString("MM/dd/yyyy hh:mm:ss tt")

let utcNow () = DateTime.UtcNow.ToString("MM/dd/yyyy hh:mm:ss tt")

let private replaceHeadendIdInZabbix (headendId : string) (zabbixCfg : string) =
    let writeLinesToFile path (lines : string[]) = File.WriteAllLines(path, lines)
    File.ReadAllLines(zabbixCfg)
    |> Seq.map(fun line -> if line.StartsWith("Hostname") then sprintf "Hostname = %s" headendId else line)
    |> Seq.toArray
    |> writeLinesToFile zabbixCfg


let private restartService (svcName : string) =
    use service = new System.ServiceProcess.ServiceController(svcName)
    service.Stop()
    service.WaitForStatus(System.ServiceProcess.ServiceControllerStatus.Stopped, System.TimeSpan.FromSeconds(1.))
    service.Start()
    service.WaitForStatus(System.ServiceProcess.ServiceControllerStatus.Running, System.TimeSpan.FromSeconds(1.))


let updateZabbixCfg (headendId : string) =
    let zabbixCfg = Path.Combine(Config.ZabbixPath, "zabbix_agentd.conf")

    if File.Exists(zabbixCfg) then

        replaceHeadendIdInZabbix headendId zabbixCfg
        restartService "Zabbix Agent"
    else ()


let isCorrectProvisionType (provType : Config.HeadendProvisionEnum) =
    provType.HasFlag(Config.HeadendProvisionType)


let getElement (node : string) (doc : XmlDocument) =
    let el = doc.SelectSingleNode(node)
    if el <> null then el.InnerText
    else ""

let setElement (node : string) (doc : XmlDocument) (value : string) =
    let xmlnode = doc.SelectSingleNode(node)
    if xmlnode <> null then
        xmlnode.InnerText <- value
        true
    else
        false
