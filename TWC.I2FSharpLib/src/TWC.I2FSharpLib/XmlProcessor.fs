// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\XmlProcessor.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.XmlProcessor

open System.Xml
let createDocument (rootName : string) =
    let doc = new XmlDocument()
    let root = doc.AppendChild(doc.CreateElement(rootName))
    doc, root

// INFERRED: comments in this file are not from the original
let appendAttribute (parent : XmlNode) (name : string) (value : string) =
    let doc = parent.OwnerDocument
    let child = doc.CreateAttribute(name)
    child.Value <- value
    ignore (parent.Attributes.Append(child))

//
let appendElement (parent : XmlNode) (name : string) =
    let doc = parent.OwnerDocument
    let child = doc.CreateElement(name)
    parent.AppendChild(child)

let appendTextElement (parent : XmlNode) (name : string) (value : string) =
    let child = appendElement parent name
    let xmlnode = child.AppendChild(child.OwnerDocument.CreateTextNode(value))
    child

let importNode (parent : XmlNode) (foreignNode : XmlNode) (deep : bool) =
    let doc = parent.OwnerDocument
    parent.AppendChild(doc.ImportNode(foreignNode, deep))

let importNodeDeep (parent : XmlNode) (foreignNode : XmlNode) =
    importNode parent foreignNode true

let appendTextElementIgnore (parent : XmlNode) (name : string) (value : string) =
    appendTextElement parent name value |> ignore

let importNodeIgnore (parent : XmlNode) (foreignNode : XmlNode) (deep : bool) =
    importNode parent foreignNode deep |> ignore

let importNodeDeepIgnore (parent : XmlNode) (foreignNode : XmlNode) =
    importNodeDeep parent foreignNode |> ignore

let copyNode (targetParentNode : XmlNode) (targetName : string) (sourceParentNode : XmlNode) (sourceName : string) =
    let targetNode = appendElement targetParentNode targetName
    let sourceNode = sourceParentNode.SelectSingleNode(sourceName)
    if sourceNode <> null then
        targetNode.InnerXml <- sourceNode.InnerXml
    targetNode

let copyNodeIgnore (targetParentNode : XmlNode) (targetName : string) (sourceParentNode : XmlNode) (sourceName : string) =
    copyNode targetParentNode targetName sourceParentNode sourceName |> ignore
