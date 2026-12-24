// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\Bulletin\Category.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Bulletin.Category

open System
open TWC.Util
open TWC.I2.PlaylistManagement
open TWC.I2.FS.JobCommon
open TWC.I2.FS.Bulletin.BCommon
open TWC.I2.FS.Bulletin.Formatting
open TWC.I2.FS.Bulletin.CurrentBulletins
let private getRecordExpiration br =
    Toolbox.StringToDateTime(br.expTime, "yyyyMMddHHmm", false)


let private getRecordIssueTime br =
    Toolbox.StringToDateTime(br.issueTime, "yyyyMMddHHmm", false)



let private expired now br =
    getRecordExpiration br < now


let internal inShowInterval now br =
    let issueTime = getRecordIssueTime br
    let showLen = System.TimeSpan.FromSeconds(float br.bullInfo.IntervalOnSeconds)
    let noShowLen = System.TimeSpan.FromSeconds(float br.bullInfo.IntervalOffSeconds)
    let issueTime = if issueTime > now then now else issueTime

    let rec _inShowInterval (minTime : DateTime) =
        let showUntilTime = minTime + showLen
        let stopShowTime = showUntilTime + noShowLen
        if br.bullInfo.IntervalOnSeconds = 0 && now > issueTime && not (expired now br) then
            Choice1Of3 None
        elif now >= minTime && now <= showUntilTime then
            Choice2Of3 showUntilTime
        elif now > showUntilTime && now <= stopShowTime then
            Choice3Of3 stopShowTime
        else
            _inShowInterval stopShowTime
    _inShowInterval issueTime


let private getMaxDisplayTime br =
    let calcExp = getRecordIssueTime br
    if br.bullInfo.MaxDisplaySeconds > 0 then Some (calcExp.AddSeconds (float br.bullInfo.MaxDisplaySeconds)) else None


let private underMaxDisplay now br =
    match getMaxDisplayTime br with
    | Some max -> now < max
    | None -> true


let private canShow now br =
    let inShow =
        match inShowInterval now br with
        | Choice3Of3 _ -> false
        | _ -> true
    not (expired now br) && inShow && underMaxDisplay now br








let determineHighestCategory now =
    List.filter (fun br -> expired now br |> not)
    >> List.sortBy (fun br -> br.bullInfo.Category)
    >> List.rev
    >> List.tryFind (canShow now)
    >> function
        | Some br -> br.bullInfo.Category
        | None -> -1


let private setCmprAttribs br =
    if not (System.String.IsNullOrEmpty(br.bullInfo.CompressedText)) then
        { br with text = br.bullInfo.CompressedText; audioStyle = br.bullInfo.CompressedAudioStyle }
    else
        br


let internal checkForCompression productCfg (newActiveBulletins : BulletinRecord list) =
    if newActiveBulletins.Length >= bullCfg.CompressThreshold then
        newActiveBulletins
        |> List.map (fun br ->
            let b = setCmprAttribs br
            { b with text = macroSub b productCfg })
    else
        newActiveBulletins


let private getNextInterval = function
    | Choice2Of3 x -> Some x
    |_ -> None



let private getMinExpForRecord now br =
    let expirationTime = getRecordExpiration br
    let showIntervals = inShowInterval now br
    let nextIntervalOpt = getNextInterval showIntervals
    let possibleExpirations = [ Some expirationTime; nextIntervalOpt ] |> List.choose id
    let possibleExpirations = Option.fold (fun _ d -> d :: possibleExpirations) possibleExpirations (getMaxDisplayTime br)
    possibleExpirations
    |> tryFindMin


let private getMinExpForCurrentCat now =
    Seq.choose (getMinExpForRecord now)
    >> tryFindMin




let private getMinExpForHighCat now =
    Seq.choose (fun br ->
        match inShowInterval now br with
        | Choice3Of3 x -> Some x
        |_ -> None)
    >> tryFindMin


let private minDtOpt (a : DateTime option) (b : DateTime option) =
    if a.IsSome && b.IsSome then
        if a.Value < b.Value then a else b
    elif a.IsNone && b.IsSome then
        b
    elif a.IsSome && b.IsNone then
        a
    else None



let private getCurrAndHigherCatBulls now hiCat =
    List.filter (fun br -> expired now br |> not)
    >> List.partition (fun br -> br.bullInfo.Category = hiCat)


let private getNewActiveBulletins now productCfg =
    List.filter (canShow now)
    >> List.map (fun br ->
        let br = { br with label = getLabel br; text = getText br; audioStyle = br.bullInfo.AudioStyle }
        { br with text = macroSub br productCfg })


let filterDuplicates =
    Seq.distinctBy (fun br -> br.label, br.text)
    >> Seq.toList


let buildHighCatListWithExp adds productCfg hiCat now =
    let myCatBulletins, higherCats = getCurrAndHigherCatBulls now hiCat adds
    let newActiveBulletins = getNewActiveBulletins now productCfg myCatBulletins

    newActiveBulletins |> filterDuplicates
    |> checkForCompression productCfg
    |> List.sortWith bullComparer, minDtOpt (getMinExpForCurrentCat now newActiveBulletins) (getMinExpForHighCat now higherCats)


let getPlayDuration (expTime : DateTime option) (now : DateTime) =
    if expTime.IsSome && expTime.Value > now then
        let dur = expTime.Value - System.DateTime.UtcNow // INFERRED: local name
        Some (int dur.TotalSeconds)
    else
        None


let internal buildCrawlInfo now productCfg =
    let adds, removes = loadCurrentBulletins productCfg
    let hiCat = determineHighestCategory now adds

    currCategory := hiCat

    let hiCatList, expTime = buildHighCatListWithExp adds productCfg hiCat now
    let dur = getPlayDuration expTime now
    let exp = Option.fold (fun _  dt -> dt) System.DateTime.MaxValue expTime
    let doc = if hiCatList = List.empty then None else Some (formatBulletinCrawls hiCatList exp)

    CrawlInfo.Make hiCat (isImmediateReplace hiCat removes adds) expTime dur doc removes hiCatList
