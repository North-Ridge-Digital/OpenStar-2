// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\ClearANF.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.ClearANF

open System
open System.IO
open TWC.Util.Logging
open TWC.Util.JobProcessor
open TWC.I2.Util
open TWC.I2.Util.DataAccess
open TWC.I2.JobFactory
open TWC.I2.Common
open TWC.SE.Util



let switchToPrimaryProgram =
    if not Config.PlatformIsI2HD then
        // INFERRED: the name; the PDB keeps none, but its 45-column point on this line fixes it at 3 characters
        let res = ProgramSwitcher.SwitchProgram(0, 0)
        Log.Info(sprintf "ClearANF: Primary Program status: %s" (ProgramSwitcher.GetSwitchProgramResult()))





[<JobFactory("clearANF", JobQueue.HighPriorityData)>]
[<JobFactorySummary("ClearANF Job", "Clear all ANF state flags, set IRD to primary channel.")>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let clearANF (context : JobContext) =

    try
        let dal = new DataAccessLayer ()
        let ANFConfigPath = Path.Combine (Config.ConfigRoot, "ANFConfig.xml")


        dal.Delete("ANFRecord")
        dal.Delete("ANFFlags")


        if (File.Exists(ANFConfigPath)) then

            let resetStatus = TWC.SE.Util.AltFeed.ResetChannel(ANFConfigPath)
            if resetStatus.HasValue then
                match resetStatus.Value with
                | 1 -> Log.Info("ClearANF: ANF flags cleared and IRD reset to primary channel.")
                | _ -> Log.Info(sprintf "ClearANF: error accessing IRD: %s" (AltFeed.GetIrdError()))
        else
            Log.Info("ClearANF: ANF not supported; ANFConfig.xml not found")

        switchToPrimaryProgram

    with e ->
        Log.Error("ClearANF: Exception - {0}", e.ToString ())
