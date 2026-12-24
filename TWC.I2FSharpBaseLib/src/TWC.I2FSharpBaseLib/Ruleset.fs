// Ruleset.fs: the IRuleset<'T> implementation handed to the C# side (TWC.I2Libs, rseval).
// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpBaseLib\Ruleset.fs (TWC.I2FSharpBaseLib.pdb).
// Lines of every function match the line table of the shipped PDB.
module TWC.I2.Rulesets.RulesetDef

open System
open System.Collections.Generic
open System.Xml
open TWC.I2.Common
open TWC.I2.Rulesets.RuleEval
open TWC.I2.Rulesets.Intrinsics

let emptyData = new Dictionary<string, XmlDocument>()

let symtab = new SymbolTable()
loadIntrinsics symtab

// a list of rules; evaluates to the result of the first rule that is true
type Ruleset<'T>(rules : Rule<'T> list) =

    interface IRuleset<'T> with

        member x.Dispose () = ()

        member x.AddDefaultModuleGlobal(name, v) = ()

        member x.Evaluate(data) =
            let ctx =
                match data with
                | null -> { symtab = symtab; datatab = emptyData; dataValues = new DataValueMap() }
                | _ ->    { symtab = symtab; datatab = data; dataValues = new DataValueMap() }

            // no rule true: the default of 'T (null for the reference types the callers use)
            let o = evalRuleset ctx rules
            //
            //
            match o with
            | None            -> Unchecked.defaultof<'T>
            | Some(r)         -> r.result
