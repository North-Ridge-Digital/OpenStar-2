// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\Bulletin\Test.fs (TWC.I2FSharpLib.pdb)
module TWC.I2.FS.Bulletin.Test
open System
open System.Xml
open TWC.Util
open TWC.I2.Bulletin
open TWC.I2.PlaylistManagement
open TWC.I2.Util.DataAccess
open TWC.I2.FS.Bulletin.BCommon
open TWC.I2.FS.Bulletin.Formatting
open TWC.I2.FS.Bulletin.Category
let xml = "<DerivedBECrawl> 
            <BEHdr>
                <bEvent>
                    <eEndTmUTC>201104031211</eEndTmUTC>
                </bEvent>  
                <bLocations> 
                    <bLocCd bLoc=\"Jackson\" bLocTyp=\"C\">FLC063</bLocCd> 
                    <bStCd bSt=\"Florida\">FL</bStCd>
                    <bUTCDiff>-5.00</bUTCDiff>
                    <bTzAbbrv>CDT</bTzAbbrv>
                </bLocations>
            </BEHdr>
        </DerivedBECrawl>"

let derivedDoc = XmlDocument ()
derivedDoc.LoadXml xml


let locations =
    Map.ofList [
                    ("parishes", { locationNames = ["Parish1"]; singularDesc = " Parish"; pluralDesc = " parishes" });
                    ("municipalities", { locationNames = ["Muni1"; "Muni2"]; singularDesc = " Municipality"; pluralDesc = " municipalities" });
                    ("nolabel", { locationNames = ["Foo"; "Boo"; "Moo"]; singularDesc = ""; pluralDesc = "" });
                    ("counties", { locationNames = ["County1"; "County2"; "County3"; "County4"; "County5"; "County6"]; singularDesc = " County"; pluralDesc = " counties" }) ]






[<CompiledName("TestMultipleLocationsString")>]
let testMultipleLocationsString () =
    combineList (Map.find "parishes" locations), combineList (Map.find "municipalities" locations), combineList (Map.find "nolabel" locations), combineList (Map.find "counties" locations)


let now = System.DateTime.Now

let dfltRec = BulletinRecord.Default
let dfltBIn = BulletinInfo ()
dfltBIn.Priority <- 30
dfltBIn.CompressedText <- "THIS IS COMPRESSED TEXT FOR BULLETIN EXPIRE: {EXPIRE} FOR COUNTY {COUNTY} ::"
dfltBIn.CompressedAudioStyle <- 8

let br1 =
    { dfltRec with
        procTime = now.ToString("yyyyMMddHHmmss")
        endTime = (now + TimeSpan.FromMinutes(5.0)).ToString("yyyyMMddHHmm")
        eventNumber = "1"
        text = "UNTIL {EXPIRE} 
THE WEATHER CHANNEL HAS ISSUED FOR BULLETIN1 
UNTIL {EXPIRE} 
...TST FOR COUNTY FOR :: {COUNTY} ::
UNTIL {EXPIRE}
THIS IS ONLY A TST.  NO WARNING IS IN EFFECT UNTIL {EXPIRE} 
"
        derivedBECrawlDoc = derivedDoc
        bullInfo = dfltBIn
    }

let br2 =
    { dfltRec with
        procTime = (now - TimeSpan.FromMinutes(1.0)).ToString("yyyyMMddHHmmss")
        endTime = (now + TimeSpan.FromMinutes(5.0)).ToString("yyyyMMddHHmm")
        eventNumber = "2"
        text = "UNTIL {EXPIRE} 
THE WEATHER CHANNEL HAS ISSUED FOR BULLETIN2 
UNTIL {EXPIRE} 
...TST FOR COUNTY FOR :: {COUNTY} ::  
UNTIL {EXPIRE}
THIS IS ONLY A TST.  NO WARNING IS IN EFFECT UNTIL {EXPIRE} 
"
        derivedBECrawlDoc = derivedDoc
        bullInfo = dfltBIn
    }


[<CompiledName("SortBulletins")>]
let sortBulletins () =
    [br1; br2]
    |> List.sortWith bullComparer
    |> List.toSeq


[<CompiledName("TestCompression")>]
let testCompression () =
    let productCfg = ProductConfig.LoadConfig(Seq.empty, DataViewTimes.BuildDataViewTimes (), new DataAccessLayer ())
    [br1; br2; br1; br2; br1; br2] |> checkForCompression productCfg
    |> List.toSeq




[<CompiledName("TestInShowInterval")>]
let testInShowInterval () =
    dfltBIn.IntervalOnSeconds <- 120
    dfltBIn.IntervalOffSeconds <- 120
    let br = { br1 with issueTime = "201106111200"; bullInfo = dfltBIn }

    let nowInPlay = Toolbox.StringToDateTime ("201106111201", "yyyyMMddHHmm", false)
    let nowNoPlay = Toolbox.StringToDateTime ("201106111203", "yyyyMMddHHmm", false)



    inShowInterval nowInPlay br, inShowInterval nowNoPlay br
