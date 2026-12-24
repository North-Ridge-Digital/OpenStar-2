// tsii_driver_upgrader: updates the TSII PCI card driver (tsii_bus.inf) with devcon and removes
// the older driver packages from the driver store. Original: tsii_driver_upgrader.exe (no PDB shipped).
// File name Program.fs: the implicit module is `Program`, its initializer `<StartupCode$tsii_driver_upgrader>.$Program`.
// INFERRED: all comments. Lines are placed so that the closure names of the original
// (getDriverInfo@19, system@43, doregex@49, printt@64, cmd@70, details@86, installDriver@87,
// installDriver@90-1) come out the same.

open System
open System.Diagnostics
open System.Text.RegularExpressions

let fmt (m : Match) =
    (m.Groups.[1].Value.Trim(), m.Groups.[2].Value.Trim())

let getDriverInfo (s : string) =
    let r = new Regex("Inf file is ([^\\n]*)\\n.*?Driver version is ([0-9]+\\.[0-9]+\\.[0-9]+)[^\\n]*\\n", RegexOptions.Singleline)
    let ms = r.Matches(s) |> Seq.cast<Match>
    printfn "cnt = %d" (Seq.length ms)
    ms |> Seq.map fmt

// run a command with cmd.exe and return its standard output;
// a non-zero exit code raises with the command's standard error
let system cmd =
    let p = new Process()
    p.StartInfo.FileName <- "c:\\Windows\\System32\\cmd.exe"
    p.StartInfo.Arguments <- "/C " + cmd
    p.StartInfo.UseShellExecute <- false
    p.StartInfo.RedirectStandardOutput <- true
    p.StartInfo.RedirectStandardError <- true
    p.StartInfo.CreateNoWindow <- false
    let started = p.Start()
    let output = p.StandardOutput.ReadToEnd()
    p.WaitForExit()








    if p.ExitCode <> 0 then
        failwith (sprintf "cmd '%s' failed; error code = %d\n%s\n" cmd p.ExitCode (p.StandardError.ReadToEnd()))
    output


// INFERRED: unused by main (debug helper)
let doregex pattern str =
    printfn "##%s %s##" pattern str
    let r = new Regex(pattern)
    let m = r.Match(str)
    printfn "match = %s" m.Groups.[0].Value
    m.Groups

let deletePackage (fName, date) =
    printfn "Driver Package Delete: %s\n" fName
    let cmd = sprintf "devcon -f dp_delete \"%s\"" fName
    printfn "Deleting package: %s\n" cmd
    let output = system cmd
    ()

// fName = the driver store package (oemNN.inf), v = its driver version
let printt (f, v) =
    printfn "Details: '%s' '%s'" f v

let installDriver driverName driverFile ver =
    printfn "Driver Update\n"
    // install the new driver
    //
    let cmd = sprintf "devcon update \"%s\" \"%s\"" driverFile driverName
    printfn "Running cmd: %s\n" cmd
    let output = system cmd

    printfn "Driver Verification\n"
    let cmd = sprintf "devcon drivernodes \"%s\"" driverName
    printfn "Running cmd: %s\n" cmd
    let output = system cmd
    let info = getDriverInfo output

    // every package whose version is not the new one is deleted
    printfn "Removing old driver packages\n"
    //
    //
    //
    //
    let details = info |> Seq.filter (fun (f, v) -> v <> ver)
    details |> Seq.iter (fun (f, v) -> printt (f, v))


    details |> Seq.iter (fun (f, v) -> deletePackage (f, v))

[<EntryPoint>]
let main (args : string[]) =
    printfn "Tsii_Driver_Upgrader starting...\n"
    printfn "arg count: %d\n" args.Length
    if args.Length <> 1 then
        failwith "Error: Expected version argument"
    let ver = args.[0]
    printfn "Driver Version: %s\n" ver
    installDriver "PCI\\VEN_104C&DEV_B801" "c:\\Program Files\\TWC\\tsiiDriverInstaller\\tsii_bus.inf" ver
    printfn "Tsii_Driver_Upgrader completed...\n"
    0
