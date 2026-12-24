// Original: D:\buildsrc\tags\7.4.5-release\i2\src\lib\I2FSharpLib\TextToSpeechJobs.fs (TWC.I2FSharpLib.pdb)
// Top-level module without a namespace, as in the original (FSharpSignatureData: module TextToSpeechJobs).
module TextToSpeechJobs

open System
open TWC.Util.JobProcessor
open TWC.SE.Audio
open TWC.I2.JobFactory
let internal TextToSpeech text applyRules beep =
    let engine = new TextToSpeechEngine(applyRules, beep)
    let ttsInfo = engine.TextToAudioFile(text)
    if (ttsInfo = null) then None else Some ttsInfo



[<JobFactory("testTextToSpeechJob", JobQueue.RoutineData)>]
[<JobFactorySummary("Test Text-To-Speech", "Translate text to spoken-word audio file.", JobCategory.Test)>]
[<JobFactorySecurity(JobSecurityLevel.Admin)>]
let testTextToSpeech (context : JobContext)
                     ([<JobFuncParameter("Text", false)>] text : string)
                     ([<JobFuncParameter("Beep", false, false)>] beep : bool)
                     ([<JobFuncParameter("ApplyRules", true, false)>] applyRules : bool) =
    match TextToSpeech text applyRules beep with
    | None     -> "No TTS file produced"
    | Some tts     -> tts.Filename + Environment.NewLine + tts.Duration.TotalSeconds.ToString() + " seconds"
