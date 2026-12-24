// XmlRulsetParser.fs: reads a <Ruleset> (product, flavor, config rules) into RuleEval rules.
// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpBaseLib\XmlRulsetParser.fs (TWC.I2FSharpBaseLib.pdb).
// Lines of every function and closure match the line table of the shipped PDB.
module TWC.I2.Rulesets.XmlParser

open System
open System.Xml
open TWC.I2.Rulesets.RuleEval
open TWC.I2.Rulesets.RulesetDef


// <Literal type="..."><Value>text</Value></Literal>
let loadLiteralFromXml (elem : XmlElement) =
    parseValue (elem.GetAttribute("type")) (getValueElem elem)

// child elements, without the editor's <GuiProperties>
let getChildElements (elem : XmlElement) =
    elem.ChildNodes
        |> Seq.cast<XmlNode>
        |> Seq.filter (fun e -> e.NodeType = XmlNodeType.Element && e.Name <> "GuiProperties")
        |> Seq.cast<XmlElement>
        |> Seq.toList

//
let lookupFunction (symtab : SymbolTable) fname =
    let found, f = symtab.TryGetValue(fname)
    if not found then failwithf "undefined function '%s'" fname
    else f

// <Function name="..."> with its argument expressions as child elements
let rec loadFnFromXml (symtab : SymbolTable) (elem : XmlElement) =
    let fname = elem.GetAttribute("name")
    let children = getChildElements elem
    if fname = "and" then
        AndExpr(loadExprFromXml symtab (List.head children), loadExprFromXml symtab (List.nth children 1))
    elif fname = "or" then
        OrExpr(loadExprFromXml symtab (List.head children), loadExprFromXml symtab (List.nth children 1))
    else
        let stent = lookupFunction symtab fname
        match stent with
        | UnaryFnEntry(f)   -> UnaryFnCall(fname, f, loadExprFromXml symtab (List.head children))
        | BinaryFnEntry(f) ->
                BinaryFnCall(fname, f, loadExprFromXml symtab (List.head children), loadExprFromXml symtab (List.nth children 1))
        | NaryFnEntry(f) ->
                NaryFnCall(fname, f, List.map (fun e -> loadExprFromXml symtab e) children)

// <Literal>, <Field source=".." name=".." type=".."/> or <Function>
and loadExprFromXml (symtab : SymbolTable) (elem : XmlElement) =
    match elem.Name with
    | "Literal"    -> Value(loadLiteralFromXml elem)
    | "Field"      ->
            FieldRef(elem.GetAttribute("source"), elem.GetAttribute("name"), elem.GetAttribute("type"))
    | "Function"   -> loadFnFromXml symtab elem
    | _            -> failwithf "unknown element type %s" elem.Name

//
let loadRuleExprFromXml (symtab : SymbolTable) (elem : XmlElement) =
    let ex = elem.SelectSingleNode("Function")

    loadFnFromXml symtab (ex :?> XmlElement)

// <Rule><Code><Function>..</Function></Code><resultName>..</resultName></Rule>
let loadRuleFromXml (symtab : SymbolTable) (elem : XmlElement) (resultName : string) (resultParser : XmlElement -> 'a) =
    let ex = elem.SelectSingleNode("Code/Function")
    let rx = elem.SelectSingleNode(resultName)
    let exprXml = ex :?> XmlElement
    let resXml  = rx :?> XmlElement
    { expr = loadExprFromXml symtab exprXml; result = resultParser resXml }

// the rules of the first <Ruleset> of the document
let loadRulesetFromXml (symtab : SymbolTable) (doc : XmlDocument) (resultName : string) (resultParser : XmlElement -> 'a) =
    doc.SelectNodes("//Ruleset[position() = 1]/Rule")
        |> Seq.cast<XmlElement>
        |> Seq.map (fun e -> loadRuleFromXml symtab e resultName resultParser)
        |> Seq.toList

// the result parser of the .NET callers
type ParserDelegate<'T> = delegate of XmlNode -> 'T

//
let parseRulesetXmlDoc (doc : XmlDocument) (resultName : string) (resultParser : ParserDelegate<'T>) =
    let invoke (callback:ParserDelegate<'T>) xn = callback.Invoke(xn)
    let rules = loadRulesetFromXml symtab doc resultName (invoke resultParser)
    new Ruleset<'T>(rules)

//
let parseRulesetXml (xml : string) (resultName : string) (resultParser : ParserDelegate<'T>) =
    let doc = new XmlDocument()
    doc.LoadXml(xml)
    parseRulesetXmlDoc doc resultName resultParser
