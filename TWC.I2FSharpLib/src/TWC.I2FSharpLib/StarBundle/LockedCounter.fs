// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\StarBundle\LockedCounter.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.StarBundle.LockedCounter

open System

// INFERRED: comments and blank lines are not from the original (lines follow the PDB)


type LockedCounter(counterType : obj) =

    let _lock = new System.Object()
    let mutable count = 0
    let mutable sum = 0.0M


    let updateState i =
        sum <- sum + i
        count <- count + 1


    member this.CounterType = counterType



    member this.Add(i : decimal) =
        lock _lock (fun () ->
            updateState i
            )


    member this.GetCount =
        count

    member this.GetSum =
        sum

    member this.ResetCount =
        lock _lock (fun () ->
            sum <- 0.0M
            count <- 0
        )
