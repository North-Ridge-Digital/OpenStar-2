// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\DataProcessors\BEMarine.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.DataProcessors.BEMarine

open System
open System.Text.RegularExpressions
open System.Xml
open TWC.I2.FS.JobCommon
open TWC.I2.FS.XmlProcessor
open TWC.I2.FS.DataProcessor
open TWC.I2.FS.DataProcessors.BECommon


let private r = new Regex("^(\\.(?<Daypart>[a-zA-Z ]+?)\\.{3})?(?<Text>.*)", RegexOptions.Compiled)


let private getNarrTxtAndLangNode (record : #XmlNode) =
    match record.SelectSingleNode("BEData/bLang") with
    | null     -> toOption (record.SelectSingleNode("BEData/bNarrTxt[@bNarrTxtLang='en-US']")), "ENG"
    | langNode -> toOption (record.SelectSingleNode("BEData/bNarrTxt")), langNode.InnerText


let private getLineParts (line : string) =
    let mc = r.Matches(line)
    (mc.[0].Groups.["Daypart"].Value, mc.[0].Groups.["Text"].Value)


let private insertDaypartMarkers =
    Seq.fold (fun acc line ->
        match getLineParts line with
        | "", _ -> acc + line
        | daypart, text -> acc + "[Daypart]" + daypart + "[Text]" + text
    ) ""


let private selectValidDayparts (text : string) =
    text.Split([|"[Daypart]"|], StringSplitOptions.RemoveEmptyEntries)
    |> Seq.ofArray
    |> Seq.map (fun fullString -> fullString.Split([|"[Text]"|], StringSplitOptions.RemoveEmptyEntries))
    |> Seq.filter (fun splitStrArr -> splitStrArr.Length = 2)
    |> Seq.map (fun twoPartArr -> (twoPartArr.[0], twoPartArr.[1]))
    |> Seq.filter (fun (daypart, text) -> daypart <> "" && text <> "")


let private formatWithLowerCase (text : string) =
    Regex.Split(text, "\\.\\.\\.")
    |> Array.fold (fun acc tp ->
        if acc = "" then tp
        else acc + ", " + (Char.ToLower(tp.[0])).ToString() + tp.Substring(1)) ""


let private addDaypartTextGroupNode (doc : XmlDocument) (idx : 'a) daypart txt (newNarrTxtNode : XmlNode) =
    let groupNode = doc.CreateElement("Group")
    appendAttribute groupNode "index" (idx.ToString())
    let daypartNode = appendTextElement groupNode "Daypart" daypart
    let text = formatWithLowerCase txt
    let textNode = appendTextElement groupNode "Text" text
    groupNode.AppendChild textNode |> ignore
    newNarrTxtNode.AppendChild groupNode |> ignore


let private makeMarineAdds (doc : XmlDocument) (lang : string) (eventNode : XmlNode) (record : #XmlNode) (newNarrTxtNode : #XmlNode) =
    Seq.map (fun (bLocCd : XmlNode) ->
        let rootNode = doc.CreateElement("DerivedBEMarine")
        appendAttribute rootNode "derivedKey" (bLocCd.InnerText + "_" + lang)
        let node = doc.CreateElement("eExpTmUTC")
        node.AppendChild(doc.CreateTextNode(eventNode.SelectSingleNode("eExpTmUTC").InnerText)) |> ignore
        rootNode.AppendChild node |> ignore
        rootNode.AppendChild(doc.ImportNode(record.SelectSingleNode("BEData/bHdln"), true)) |> ignore
        rootNode.AppendChild(newNarrTxtNode.Clone()) |> ignore
        Add ("DerivedBEMarine", rootNode))


let private formatDayparts (doc : XmlDocument) (narrTxtNode : #XmlNode) =
    let newNarrTxtNode = doc.CreateElement("bNarrTxt")
    narrTxtNode.SelectNodes("bLn")
    |> Seq.cast<XmlNode>
    |> Seq.map (fun n -> n.InnerText)
    |> insertDaypartMarkers
    |> selectValidDayparts
    |> Seq.iteri (fun idx (daypart, text) -> addDaypartTextGroupNode doc idx daypart text newNarrTxtNode)
    newNarrTxtNode


let private makeDerivedMarine (narrTxtNode : XmlNode) (doc : XmlDocument) (record : XmlElement) lang (eventNode : XmlNode) =
    let newNarrTxtNode = formatDayparts doc narrTxtNode
    record.SelectNodes("BEHdr/bLocations/bLocCd")
    |> Seq.cast<XmlNode>
    |> makeMarineAdds doc lang eventNode record newNarrTxtNode


let private generateMarineRecords (record : XmlElement) (eventNode : XmlNode) =
    let narrTxtNodeOpt, lang = getNarrTxtAndLangNode record
    let doc = XmlDocument ()
    match narrTxtNodeOpt
          |> Option.map (fun narrTxtNode -> makeDerivedMarine narrTxtNode doc record lang eventNode)
      with
    | Some derivedActions -> derivedActions |> Seq.toList
    | _ -> []


let internal processBEMarine ctx (record : XmlElement) =
    if issuedByNationalOffice record then
        []
    else
        match record.SelectSingleNode("BEHdr/bEvent[ePhenom = 'MA' and eSgnfcnc='F'][last()]") with
        | null -> []
        | eventNode -> generateMarineRecords record eventNode
