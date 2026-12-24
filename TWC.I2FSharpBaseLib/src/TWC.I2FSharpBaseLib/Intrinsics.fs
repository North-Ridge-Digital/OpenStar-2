// Intrinsics.fs: the functions a product rule can call (<Function name="..."> in the rule XML).
// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpBaseLib\Intrinsics.fs (TWC.I2FSharpBaseLib.pdb).
// Lines of every function and closure match the line table of the shipped PDB.
module TWC.I2.Rulesets.Intrinsics

open System
open System.Text.RegularExpressions
open TWC.I2.Rulesets.RuleEval

//
let rs_not (ctx : Context) v =
    match v with Boolean(r) -> Boolean(not r)
                 | _ -> failwith "not: requires a boolean"

let rs_numericBoolOp iop dop (ctx : Context) left right =
    let l,r = numberVal left, numberVal right
    match l,r with
    | Float(a), Float(b)              -> Boolean(dop a b)
    | Float(a), Integer(b)            -> Boolean(dop a (float b))
    | Integer(a), Float(b)            -> Boolean(dop (float a) b)
    | Integer(a), Integer(b)          -> Boolean(iop a b)

let rs_numericOp iop dop (ctx : Context) left right =
    let l,r = numberVal left, numberVal right
    match l,r with
    | Float(a), Float(b)              -> Number(Float(dop a b))
    | Float(a), Integer(b)            -> Number(Float(dop a (float b)))
    | Integer(a), Float(b)            -> Number(Float(dop (float a) b))
    | Integer(a), Integer(b)          -> Number(Integer(iop a b))

// true when any element of values is an element of items
//
let rec rs_contains' items values =
    match values with []   -> false
                    | h::t -> if List.exists (fun e -> h = e) items then true else rs_contains' items t

let rs_contains (ctx : Context) items values =
    Boolean(rs_contains' (valueListVal items) (valueListVal values))

let rs_notContains (ctx : Context) items values =
    rs_not ctx (rs_contains ctx items values)

let rs_strEqual (ctx : Context) left right =
    let l,r = stringVal left, stringVal right
    Boolean(l.CompareTo(r) = 0)

let rs_strLength (ctx : Context) s =
    let sval = stringVal s
    Number(Integer(String.length sval))

let rs_startsWith (ctx : Context) left right =
    let l,r = stringVal left, stringVal right
    Boolean(l.StartsWith(r))

let rs_endsWith (ctx : Context) left right =
    let l,r = stringVal left, stringVal right
    Boolean(l.EndsWith(r))

let rs_strContains (ctx : Context) left right =
    let l,r = stringVal left, stringVal right
    Boolean(l.Contains(r))

let rs_notStrContains (ctx : Context) left right =
    rs_not ctx (rs_strContains ctx left right)

let rs_strMatches (ctx : Context) left right =
    let lhs, rhs = stringVal left, stringVal right
    let m = Regex.Match(lhs, rhs)
    Boolean(m.Success)

let rs_notStrEqual (ctx : Context) left right =
    let l = stringVal left
    let r = stringVal right
    Boolean(l <> r)

let rs_dateBefore (ctx : Context) left right =
    let l = dateVal left
    let r = dateVal right
    Boolean(l.CompareTo(r) < 0)

let rs_dateOnOrBefore (ctx : Context) left right =
    let l = dateVal left
    let r = dateVal right
    Boolean(l.CompareTo(r) <= 0)

let rs_dateAfter (ctx : Context) left right =
    let l,r = dateVal left, dateVal right
    Boolean(l.CompareTo(r) > 0)

let rs_dateOnOrAfter (ctx : Context) left right =
    let l,r = dateVal left, dateVal right
    Boolean(l.CompareTo(r) >= 0)

let rs_timeBefore (ctx : Context) left right =
    let l,r = timeVal left, timeVal right
    Boolean(l.TimeOfDay.CompareTo(r.TimeOfDay) < 0)

let rs_timeOnOrBefore (ctx : Context) left right =
    let l,r = timeVal left, timeVal right
    Boolean(l.TimeOfDay.CompareTo(r.TimeOfDay) <= 0)

let rs_timeAfter (ctx : Context) left right =
    let l,r = timeVal left, timeVal right
    Boolean(l.TimeOfDay.CompareTo(r.TimeOfDay) > 0)

let rs_timeOnOrAfter (ctx : Context) left right =
    let l,r = timeVal left, timeVal right
    Boolean(l.TimeOfDay.CompareTo(r.TimeOfDay) >= 0)

let rs_exists (ctx : Context) src name =
    let res = loadDataText ctx (stringVal src) (stringVal name)
    match res with
    | None          -> Boolean(false)
    | Some(v)       -> Boolean(v <> "")

let identity v = v

let loadIntrinsics (symtab : SymbolTable) =
    // the names are the function names of the rule XML
    symtab.["greaterThan"]      <- BinaryFnEntry((rs_numericBoolOp (>) (>)))
    symtab.["greaterThanEqual"] <- BinaryFnEntry((rs_numericBoolOp (>=) (>=)))
    symtab.["lessThan"]         <- BinaryFnEntry((rs_numericBoolOp (<) (<)))
    symtab.["lessThanEqual"]    <- BinaryFnEntry((rs_numericBoolOp (<=) (<=)))
    symtab.["equal"]            <- BinaryFnEntry((rs_numericBoolOp (=) (=)))
    symtab.["notEqual"]         <- BinaryFnEntry((rs_numericBoolOp (<>) (<>)))

    symtab.["plus"]             <- BinaryFnEntry((rs_numericOp (+) (+)))
    symtab.["minus"]            <- BinaryFnEntry((rs_numericOp (-) (-)))
    symtab.["multiply"]         <- BinaryFnEntry((rs_numericOp (*) (*)))
    symtab.["divide"]           <- BinaryFnEntry((rs_numericOp (/) (/)))

    symtab.["strContains"]      <- BinaryFnEntry(rs_strContains)
    symtab.["notStrContains"]   <- BinaryFnEntry(rs_notStrContains)
    symtab.["strMatches"]       <- BinaryFnEntry(rs_strMatches)
    symtab.["startsWith"]       <- BinaryFnEntry(rs_startsWith)
    symtab.["endsWith"]         <- BinaryFnEntry(rs_endsWith)
    symtab.["strEqual"]         <- BinaryFnEntry(rs_strEqual)
    symtab.["strLength"]        <- UnaryFnEntry(rs_strLength)
    symtab.["strNotEquals"]     <- BinaryFnEntry(rs_notStrEqual)

    symtab.["contains"]         <- BinaryFnEntry(rs_contains)
    symtab.["notContains"]      <- BinaryFnEntry(rs_notContains)

    symtab.["not"]              <- UnaryFnEntry(rs_not)
    symtab.["if"]               <- UnaryFnEntry((fun ctx e -> identity e))
    symtab.["dateBefore"]       <- BinaryFnEntry(rs_dateBefore)
    symtab.["dateOnOrBefore"]   <- BinaryFnEntry(rs_dateOnOrBefore)
    symtab.["dateAfter"]        <- BinaryFnEntry(rs_dateAfter)
    symtab.["dateOnOrAfter"]    <- BinaryFnEntry(rs_dateOnOrAfter)
    symtab.["timeBefore"]       <- BinaryFnEntry(rs_timeBefore)
    symtab.["timeOnOrBefore"]   <- BinaryFnEntry(rs_timeOnOrBefore)
    symtab.["timeAfter"]        <- BinaryFnEntry(rs_timeAfter)
    symtab.["timeOnOrAfter"]    <- BinaryFnEntry(rs_timeOnOrAfter)

    symtab.["exists"]           <- BinaryFnEntry(rs_exists)
