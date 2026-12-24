// RuleEval.fs: values, expressions and the evaluator of the i2 product rules.
// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpBaseLib\RuleEval.fs (TWC.I2FSharpBaseLib.pdb).
// Lines of every function and closure match the line table of the shipped PDB.
module TWC.I2.Rulesets.RuleEval

open System
open System.Collections.Generic
open System.Text
open System.Xml

type Numeric =
    | Integer of int
    | Float of float

type Value =
    | Number of Numeric
    | String of string
    | Boolean of bool
    | Date of DateTime
    | Time of DateTime
    | ValueList of Value list

type UnaryFn = Context -> Value -> Value
and BinaryFn = Context -> Value -> Value -> Value
and NaryFn = Context -> Value list -> Value

and SymTabEntry =
    | UnaryFnEntry of UnaryFn
    | BinaryFnEntry of BinaryFn
    | NaryFnEntry of NaryFn

and SymbolTable = Dictionary<string, SymTabEntry>
and DataTable = IDictionary<string, XmlDocument>
and DataValueMap = Dictionary<string, Value option>

// evaluation context: the function table, the data documents by source name, and the field values read so far
and Context =
    { symtab : SymbolTable;
      datatab : DataTable;
      dataValues : DataValueMap }

and Expr =
    | Value of Value
    | FieldRef of string * string * string      // source, name, type
    | AndExpr of Expr * Expr
    | OrExpr of Expr * Expr
    | UnaryFnCall of string * UnaryFn * Expr
    | BinaryFnCall of string * BinaryFn * Expr * Expr
    | NaryFnCall of string * NaryFn * Expr list

//
// value accessors
//
//
//
//
//
//
//
//
//
let stringVal value =
    match value with String s -> s
                     | _ -> failwith "not a String"


let numberVal value =
    match value with Number n -> n
                     | _ -> failwith "not a Number"


let booleanVal value =
    match value with Boolean b -> b
                     | _ -> failwith "not a Boolean"


let timeVal value =
    match value with Time t -> t
                     | _ -> failwith "not a Time"


let dateVal value =
    match value with Date d -> d
                     | _ -> failwith "not a Date"


let valueListVal value =
    match value with ValueList l -> l
                     | _ -> failwith "not a ValueList"

//
// parsing of literal and data values
//
//
let parseString s  = String s
let parseKeyword s = String s
let parseDate s =
        let parsedOk, parsedDate = DateTime.TryParse(s)
        if parsedOk then
            Date parsedDate
        else
            Date DateTime.MinValue

let parseTime s =
        let parsedOk, parsedDate = DateTime.TryParse(s)
        if parsedOk then
            Time parsedDate
        else
            Time DateTime.MinValue

let parseBoolean s =
        let parsedOk, parsedBool = Boolean.TryParse(s)
        if parsedOk then
            Boolean parsedBool
        else
            Boolean false

let parseNumber (s : String) =
    if s.Contains(".") then
        let parsedOk, parsedDbl = Double.TryParse(s)
        if parsedOk then
            Number(Float parsedDbl)
        else
            Number(Float 0.0)
    else
        let parsedOk, parsedInt = Int32.TryParse(s)
        if parsedOk then
            Number(Integer parsedInt)
        else
            Number(Integer 0)

//
// a list value is written as comma separated elements
//
//
//
//
//
//
//
let parseValueList (elemParser : string -> Value) (str : String) =
    let parts = str.Split([|','|]) |> Array.toList |> List.map (fun e -> e.Trim())
    ValueList(List.map elemParser parts)

//
let parseValue tname (s : String) =
    match tname with
    | "String"           -> parseString s
    | "Keyword"          -> parseKeyword s
    | "Date"             -> parseDate s
    | "Time"             -> parseTime s
    | "Number"           -> parseNumber s
    | "Boolean"          -> parseBoolean s
    | "StringList"       -> parseValueList parseString s
    | _                  -> failwithf "unknown field type (%s)" tname

//
let getElemText (elem : XmlElement) (childName : string) =
    elem.SelectSingleNode(childName).InnerText

//
let getValueElem (elem : XmlElement) = getElemText elem "Value"

//
// data values: a field "name" of source "src" is the text of the element at path name
// (dots become slashes) under the document element of the data document src
//
let loadDataText (context : Context) (src : string) (name : string) =
    let found, r = context.datatab.TryGetValue(src)

    if not found then
        None
    else
        // the field name is a dotted path below the document element
        //
        let fpath = name.Replace('.', '/')
        let node = r.DocumentElement.SelectSingleNode(fpath)
        match node with
        | null            -> None
        | _               -> Some(node.InnerText)

//
let loadDataValue context src name tname =
    let res = loadDataText context src name
    match res with
    | Some(t)       -> Some(parseValue tname t)
    | None          -> None

//
let getDataValue (context : Context) src name tname =
    let fname = src + "." + name
    let found, v = context.dataValues.TryGetValue(fname)
    if found then
        v
    else
            let valOpt = loadDataValue context src name tname
            context.dataValues.Add(fname, valOpt)
            valOpt

//
//
let optionVal opt src name tname =
    match opt with Some(v) -> v
                   | None -> failwithf "RuleEval - required value missing: source=%s, name=%s, type=%s" src name tname

// evaluation
let rec evalExpr (context : Context) (ast : Expr) =
    match ast with
    | Value(v)                              -> v
    | FieldRef(src, name, tname)            -> optionVal (getDataValue context src name tname) src name tname
    //
    | UnaryFnCall(_, f, arg)                -> f context (evalExpr context arg)
    | BinaryFnCall(_, f, arg1, arg2)        -> f context (evalExpr context arg1) (evalExpr context arg2)
    | NaryFnCall(_, f, args)                -> f context (List.map (fun e -> evalExpr context e) args)
    // and/or evaluate their second operand only when needed
    //
    //
    | AndExpr(e1, e2) ->
            if (booleanVal (evalExpr context e1)) then
                       evalExpr context e2 else Boolean(false)
    //
    | OrExpr(e1, e2) ->
            if (booleanVal (evalExpr context e1)) then
                      Boolean(true) else evalExpr context e2

//
// a rule: a boolean expression and the result it selects
//
type Rule<'T> =
    { expr : Expr;
      result : 'T }

//
let stringBuilderAppend (sb : StringBuilder) (s : string) =
    let u = sb.Append(s)
    ()

let stringBuilderAppendWith (sb : StringBuilder) (f : 'a -> string) v =
    let u = sb.Append(f(v))
    ()

let formatList f l =
    let sb = new StringBuilder()
    let fmt = stringBuilderAppendWith sb f
    List.iter (fun e -> fmt e) l
    sb.ToString()

// pretty printing
let pprintNumeric n =
    match n with
    | Float f           -> f.ToString()
    | Integer i         -> i.ToString()

//
let rec pprintValue v =
    match v with
    | Number n           -> pprintNumeric n
    | String s           -> s
    | Boolean b          -> b.ToString()
    | Date d             -> d.ToString("MM/dd/yyyy")
    | Time t             -> t.ToString("HH:mm:ss")
    | ValueList vl       -> "[" + (formatList (fun e -> pprintValue e + " ") vl) + "]"

//
let rec pprintExpr expr =
    match expr with
    | Value v                               -> pprintValue v
    | FieldRef(src, name, _)                -> sprintf "%s.%s" src name
    | AndExpr(e1, e2)                       -> sprintf "and(%s, %s)" (pprintExpr e1) (pprintExpr e2)
    | OrExpr(e1, e2)                        -> sprintf "or(%s, %s)" (pprintExpr e1) (pprintExpr e2)
    | UnaryFnCall(name, _, e)               -> sprintf "%s(%s)" name (pprintExpr e)
    | BinaryFnCall(name, _, e1, e2)         -> sprintf "%s(%s, %s)" name (pprintExpr e1) (pprintExpr e2)
    | NaryFnCall(name, _, el)               -> sprintf "%s(%s)" name (formatList (fun e -> pprintExpr e + ", ") el)

//
let evalRule context (rule : Rule<'a>) =
    let exprResult = evalExpr context rule.expr
    match exprResult with
    | Boolean(b)      -> b
    | _               -> failwithf "RuleEval - invalid rule: evaluates to a result of type %A; Boolean required" exprResult

//
// the result of a ruleset is the first rule that evaluates to true
let evalRuleset context (rules : Rule<'a> list) =
    List.tryFind (fun r -> evalRule context r) rules
