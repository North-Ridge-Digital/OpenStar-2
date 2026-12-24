#include "videlicet/narration.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet::narration;
namespace fs=std::filesystem;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}

template<class A,class B>
void require_eq(const A& got,const B& want,const std::string& message) {
    if(!(got==want)) {
        std::ostringstream o;
        o<<message;
        throw std::runtime_error(o.str());
    }
}

std::string join(const std::vector<std::string>& v,const char* sep=",") {
    std::string out;
    for(std::size_t i=0;i<v.size();++i) {if(i) out+=sep;out+=v[i];}
    return out;
}

// ---- synthetic configuration ---------------------------------------------------------------------
const char* kClipConfig=R"(<AudioClipConfig>
  <Entry primary="DA" secondary="" dir="domestic/vocalLocal/Periods" mapping="Periods.xml" />
  <Entry primary="X" secondary="" dir="domestic/vocalLocal/Long" mapping="Long.xml" />
  <Entry primary="TH" secondary="" dir="domestic/vocalLocal/Highs" mapping="Highs.xml" />
  <Entry primary="W" secondary="" dir="domestic/vocalLocal/WindMisc" mapping="WindMisc.xml" />
  <Entry primary="W" secondary="R" dir="domestic/vocalLocal/WindSpeed" mapping="WindSpeed.xml" />
  <Entry primary="W-R" secondary="" dir="domestic/vocalLocal/WindDir" mapping="WindDir.xml" />
  <Entry primary="Z" secondary="" dir="domestic/vocalLocal/Gone" mapping="Gone.xml" />
</AudioClipConfig>)";

std::map<std::string,std::string> synthetic_files() {
    return {
        {"AudioClipConfig.xml",kClipConfig},
        {"AudioIntroConfig.xml",R"(<AudioIntroConfig><DaypartForecast><intro><code>DAYPART_DEFAULT1</code><clipPath>domestic/vocalLocal/Default/DAYPART_DEFAULT1.wav</clipPath></intro></DaypartForecast></AudioIntroConfig>)"},
        {"Periods.xml",R"(<AudioMappingTable><Entry key="02" value="TONIGHT.wav" /><Entry key="01" value="TODAY.wav" /></AudioMappingTable>)"},
        {"Long.xml",R"(<AudioMappingTable><Entry key="1201" value="L1201.wav" /><Entry key="1202" value="L1202.wav" /></AudioMappingTable>)"},
        {"Highs.xml",R"(<AudioMappingTable><Entry key="50" value="HIGH_50.wav" /></AudioMappingTable>)"},
        {"WindMisc.xml",R"(<AudioMappingTable><Entry key="9900" value="W9900.wav" /></AudioMappingTable>)"},
        {"WindSpeed.xml",R"(<AudioMappingTable><Entry key="02" value="AT_10_20.wav" /></AudioMappingTable>)"},
        {"WindDir.xml",R"(<AudioMappingTable><Entry key="09" value="W_W.wav" /></AudioMappingTable>)"},
    };
}

AudioConfig synthetic_config(bool sd=false) {
    auto files=synthetic_files();
    return AudioConfig([files](const std::string& name)->std::optional<std::string> {
        const auto found=files.find(name);
        if(found==files.end()) return std::nullopt;
        return found->second;
    },sd);
}

// Clip-duration lookup: path -> (frames at 48 kHz, channels).
InfoProvider durations(std::map<std::string,std::pair<std::uint64_t,unsigned>> table) {
    return [table](const std::string& path)->WavInfo {
        WavInfo info;
        const auto found=table.find(path);
        if(found==table.end()) return info;
        info.exists=true;info.supported=true;info.rate=48000;info.bits=16;info.channels=found->second.second;
        info.data_bytes=found->second.first*info.channels*2u;
        return info;
    };
}
std::uint64_t frames(double seconds) {return static_cast<std::uint64_t>(seconds*48000.0+0.5);}

std::string clip_text(const BuiltClip& c) {
    std::string out;
    for(const auto& p:c.parts) {if(!out.empty()) out+=" ";out+=p.code+":"+p.file;}
    return out;
}

// ---- tests -----------------------------------------------------------------------------------------
void test_xml() {
    const auto root=parse_xml("\xEF\xBB\xBF<?xml version=\"1.0\"?>\n<!-- c --><R a=\"1 &amp; 2\"><E k='v'/><T>x &lt; y</T><T>z</T></R>");
    require(root.name=="R" && *root.attribute("a")=="1 & 2","root attribute with entity");
    require(root.children.size()==3 && *root.children[0].attribute("k")=="v","single-quoted attribute, self-closing tag");
    require(root.children[1].text=="x < y","text entity");
    require(root.descendants("T").size()==2,"descendants in document order");
    bool threw=false;
    try {parse_xml("<A><B></A>");} catch(const std::runtime_error&) {threw=true;}
    require(threw,"mismatched tags are rejected");
}

void test_clip_path_resolution() {
    const auto config=synthetic_config();
    require_eq(config.clip_path("DA","","01").value_or(""),std::string("domestic/vocalLocal/Periods\\TODAY.wav"),
               "Path.Combine inserts a backslash after the forward-slash directory");
    require(!config.clip_path("DA","","99"),"unmapped key");
    require(!config.clip_path("Q","","01"),"unconfigured code");
    std::vector<std::string> log;
    require(!config.clip_path("Z","","1",&log) && log.size()==1 && log[0].find("Gone.xml")!=std::string::npos,"missing mapping table is logged");
    const auto sd=synthetic_config(true);
    require_eq(sd.clip_path("DA","","02").value_or(""),std::string("domesticSD/vocalLocal/Periods\\TONIGHT.wav"),
               "Domestic_SD_Universe rewrites domestic/ to domesticSD/");
    const auto intro=sd.intro("DaypartForecast");
    require(intro.size()==1 && intro[0].code=="DAYPART_DEFAULT1" &&
            intro[0].clips[0]=="domesticSD/vocalLocal/Default/DAYPART_DEFAULT1.wav","intro clip path keeps forward slashes and is rewritten too");
    require(sd.intro("Nope").empty(),"unknown intro section is empty");
}

void test_vocal_code_parsing() {
    const auto config=synthetic_config();
    std::vector<std::string> log;
    // "D2" has no AudioClipConfig entry and is dropped silently; "W09R02" is primary W plus secondary R:
    // the W-R (direction) clip comes first, the speed clip after it.
    const auto seqs=seqs_from_vocal_code(config,"D2:DA02:X1201:TH50:W09R02",&log);
    require_eq(seqs.size(),std::size_t(4),"D2 is dropped: "+std::to_string(seqs.size()));
    require_eq(seqs[0].code,std::string("DA"),"first sequence is DA");
    require_eq(join(seqs[3].clips),std::string("domestic/vocalLocal/WindDir\\W_W.wav,domestic/vocalLocal/WindSpeed\\AT_10_20.wav"),
               "primary clip precedes the secondary clip");
    // Secondary code that does not resolve while the combined primary does: the part is rejected.
    log.clear();
    const auto rejected=seqs_from_vocal_code(config,"W09R77",&log);
    require(rejected.empty() && !log.empty(),"unresolved secondary rejects the part");
    // Combined primary missing: fall back to the plain primary code (W 9900).
    log.clear();
    const auto fallback=seqs_from_vocal_code(config,"W9900R02",&log);
    require_eq(fallback.size(),std::size_t(1),"fallback sequence");
    require_eq(join(fallback[0].clips),std::string("domestic/vocalLocal/WindMisc\\W9900.wav"),"fallback clip is the primary-only clip");
    require(!log.empty() && log[0].find("Falling back")!=std::string::npos,"fallback is logged");
    // Negative values, empty parts, repeated colons.
    const auto edge=seqs_from_vocal_code(config,"::DA01::",nullptr);
    require_eq(edge.size(),std::size_t(1),"empty parts are removed");
}

const char* kTable=R"(<VocalSequence><srcRec>S</srcRec><dstRec>D</dstRec>
<vocalClips><vocalClip maxDuration="6" type="wav"/><vocalClip maxDuration="12" type="wav"/><vocalClip maxDuration="8" type="wav"/></vocalClips>
<clipGroups>
 <clipGroup><entries><entry code="DA" required="true"/><entry code="Q" required="false"/><entry code="X" required="true"/><entry code="TL" required="true"/><entry code="A" required="false"/><entry code="P" required="false"/><entry code="W" required="false"/></entries></clipGroup>
 <clipGroup><entries><entry code="DA" required="true"/><entry code="X" required="true"/><entry code="TH" required="true"/></entries></clipGroup>
 <clipGroup><entries><entry code="DA" required="true"/><entry code="TH" required="true"/></entries></clipGroup>
 <clipGroup><entries><entry code="DAYPART_DEFAULT1" required="true"/></entries></clipGroup>
</clipGroups></VocalSequence>)";

AudioSeq seq(const std::string& code,std::initializer_list<const char*> clips) {
    AudioSeq s;s.code=code;
    for(const auto* c:clips) s.clips.push_back(c);
    return s;
}

void test_vocal_sequence_table() {
    const auto table=parse_vocal_sequence(kTable);
    require(table.src_rec=="S" && table.dst_rec=="D","records");
    require(table.max_durations==std::vector<int>({12,8,6}),"slots are sorted longest first (SortVocalClips)");
    require(table.groups.size()==4 && table.groups[0].entries.size()==7 && table.groups[0].entries[1].code=="Q" &&
            !table.groups[0].entries[1].required && table.groups[0].entries[0].required,"groups keep file order and required flags");
}

void test_slot_fitting_and_reuse() {
    const auto table=parse_vocal_sequence(kTable);
    // Two clips: DA 4 s, TH 3.5 s. Group 0 (DA..TL) is invalid (X and TL absent), group 1 (DA,X,TH) lacks X,
    // group 2 (DA,TH) is the first valid one.
    const std::vector<AudioSeq> seqs={seq("DA",{"a/DA.wav"}),seq("TH",{"a/TH.wav"})};
    auto info=durations({{"R\\a/DA.wav",{frames(4.0),2}},{"R\\a/TH.wav",{frames(3.5),2}}});
    const auto r=build_vocal_clips(table,seqs,"R",info);
    require(r.error.empty(),"no error: "+r.error);
    require_eq(r.clips.size(),std::size_t(2),"the 6 s slot has no group that fits and gets no clip");
    require(r.clips[0].max_duration==12 && r.clips[0].milliseconds==7500 && !r.clips[0].shared,"12 s slot builds 7.5 s");
    require(r.clips[1].shared && r.clips[1].milliseconds==7500 && r.clips[1].max_duration==8,"8 s slot reuses it (7.5 s fits)");
}

void test_boundary_reuses_exact_fit() {
    // A phrase of exactly 8.000 s built for the 12 s slot is reused by the 8 s slot: the rebuild test is
    // MaxDuration < built length, strict (VocalClipManager.GenerateVocalClips).
    const auto table=parse_vocal_sequence(kTable);
    const std::vector<AudioSeq> seqs={seq("DA",{"a/DA.wav"}),seq("TH",{"a/TH.wav"})};
    const auto info=durations({{"R\\a/DA.wav",{frames(5.0),2}},{"R\\a/TH.wav",{frames(3.0),2}}});
    const auto r=build_vocal_clips(table,seqs,"R",info);
    require_eq(r.clips.size(),std::size_t(2),"12 and 8 s slots fill; the 6 s slot finds no fitting group");
    require(r.clips[0].milliseconds==8000 && !r.clips[0].shared,"exactly 8 s");
    require(r.clips[1].shared && r.clips[1].max_duration==8,"the 8 s slot reuses the 8.000 s phrase (strict <)");
}

void test_shorter_variant_needs_another_group() {
    const auto table=parse_vocal_sequence(kTable);
    // DA 3 s + X 3 s + TL 3 s = 9 s in group 0 (fits 12 s only); DA + TH = 6.5 s in a later group.
    const std::vector<AudioSeq> seqs={seq("DA",{"a/DA.wav"}),seq("X",{"a/X.wav"}),seq("TL",{"a/TL.wav"}),seq("TH",{"a/TH.wav"})};
    const auto info=durations({{"R\\a/DA.wav",{frames(3.0),2}},{"R\\a/X.wav",{frames(3.0),2}},{"R\\a/TL.wav",{frames(3.0),2}},{"R\\a/TH.wav",{frames(3.5),2}}});
    const auto r=build_vocal_clips(table,seqs,"R",info);
    require_eq(r.clips.size(),std::size_t(2),"12 and 8 s slots built; nothing fits 6 s");
    require(r.clips[0].milliseconds==9000 && r.clips[0].codes.size()==7,"12 s: the first group fits at 9 s");
    // 8 s slot: group 0 is tried again (8 < 9), does not fit, is dropped; group 1 (DA,X,TH) = 9.5 s does not fit 8
    // s either; group 2 (DA,TH) = 6.5 s fits.
    require(r.clips[1].milliseconds==6500 && !r.clips[1].shared && clip_text(r.clips[1])=="DA:R\\a/DA.wav TH:R\\a/TH.wav","8 s slot takes DA,TH");
}

void test_audio_order_follows_sequence_not_group() {
    const auto table=parse_vocal_sequence(
        R"(<VocalSequence><vocalClips><vocalClip maxDuration="12"/></vocalClips><clipGroups>
           <clipGroup><entries><entry code="DA" required="true"/><entry code="X" required="true"/><entry code="TH" required="true"/></entries></clipGroup>
           </clipGroups></VocalSequence>)");
    // The sequence list order (X, TH, DA) is the playback order; the group lists DA first.
    const std::vector<AudioSeq> seqs={seq("X",{"x.wav"}),seq("TH",{"t.wav"}),seq("DA",{"d.wav"})};
    const auto info=durations({{"R\\x.wav",{frames(1),2}},{"R\\t.wav",{frames(2),2}},{"R\\d.wav",{frames(3),2}}});
    const auto r=build_vocal_clips(table,seqs,"R",info);
    require_eq(r.clips.size(),std::size_t(1),"built");
    require_eq(clip_text(r.clips[0]),std::string("X:R\\x.wav TH:R\\t.wav DA:R\\d.wav"),"playback order is the sequence order");
    require(r.clips[0].parts[1].start==1.0 && r.clips[0].parts[1].end==3.0 && r.clips[0].parts[2].start==3.0,"part times are cumulative");
}

void test_millisecond_rounding_per_clip() {
    // AudioComposer.TotalTime sums TimeSpan values that WaveFileReader.TotalTime rounded to the millisecond:
    // 1.9346875 s -> 1.935 s each. Three of them are 5.805 s, not round(5.804) = 5.804.
    const auto table=parse_vocal_sequence(
        R"(<VocalSequence><vocalClips><vocalClip maxDuration="12"/></vocalClips><clipGroups>
           <clipGroup><entries><entry code="A" required="true"/></entries></clipGroup></clipGroups></VocalSequence>)");
    const std::vector<AudioSeq> seqs={seq("A",{"1.wav","2.wav","3.wav"})};
    std::map<std::string,std::pair<std::uint64_t,unsigned>> t;
    for(const auto* n:{"1.wav","2.wav","3.wav"}) t[std::string("R\\")+n]={92865,2};
    const auto r=build_vocal_clips(table,seqs,"R",durations(t));
    require_eq(r.clips.size(),std::size_t(1),"built");
    require_eq(r.clips[0].milliseconds,std::int64_t(5805),"per-clip millisecond rounding");
    require_eq(format_seconds_n2(1935),std::string("1.94"),"N2 rounds half away from zero");
    require_eq(format_seconds_n2(6505),std::string("6.51"),"6.505 -> 6.51");
    require_eq(format_seconds_n2(6524),std::string("6.52"),"6.524 -> 6.52");
    require_eq(format_seconds_n2(2725),std::string("2.73"),"2.725 -> 2.73");
    require_eq(format_seconds_n2(10829),std::string("10.83"),"10.829 -> 10.83");
    require_eq(format_seconds_n2(0),std::string("0.00"),"zero");
    WavInfo w;w.rate=48000;w.channels=6;w.bits=16;w.data_bytes=313184u*12u;
    require_eq(w.milliseconds(),std::int64_t(6525),"6.524667 s rounds to 6.525 s (TimeSpan.FromSeconds)");
}

void test_required_and_missing_files() {
    const auto table=parse_vocal_sequence(
        R"(<VocalSequence><vocalClips><vocalClip maxDuration="12"/></vocalClips><clipGroups>
           <clipGroup><entries><entry code="DA" required="true"/><entry code="X" required="true"/></entries></clipGroup>
           <clipGroup><entries><entry code="DA" required="true"/><entry code="Q" required="false"/></entries></clipGroup>
           </clipGroups></VocalSequence>)");
    // X is required and its file is missing: group 0 is invalid and group 1 is used.
    {
        const std::vector<AudioSeq> seqs={seq("DA",{"d.wav"}),seq("X",{"x.wav"})};
        const auto r=build_vocal_clips(table,seqs,"R",durations({{"R\\d.wav",{frames(2),2}}}));
        require(r.error.empty() && r.clips.size()==1 && clip_text(r.clips[0])=="DA:R\\d.wav","required miss -> next group");
    }
    // Q is optional and its file is missing: the group is valid (Exists is only checked for required entries),
    // then AudioComposer.AddClip throws and GenerateVocalClips drops the whole record.
    {
        const std::vector<AudioSeq> seqs={seq("DA",{"d.wav"}),seq("Q",{"q.wav"})};
        const auto r=build_vocal_clips(table,seqs,"R",durations({{"R\\d.wav",{frames(2),2}}}));
        require(!r.error.empty() && r.clips.empty(),"optional missing file aborts the record");
        require(r.missing.size()==1 && r.missing[0]=="R\\q.wav","the missing file is listed");
    }
    // Mono file: WaveSourceFactory only accepts 2 or 6 channels, so AddClip throws FormatException.
    {
        const std::vector<AudioSeq> seqs={seq("DA",{"d.wav"})};
        auto info=[](const std::string&)->WavInfo {WavInfo i;i.exists=true;i.supported=false;i.channels=1;i.rate=48000;i.bits=16;i.data_bytes=96000;return i;};
        const auto r=build_vocal_clips(table,seqs,"R",info);
        require(!r.error.empty() && r.clips.empty(),"unsupported format aborts the record");
    }
}

void test_group_order_text_matches_recorded_records() {
    // The stored <audioCodes> order comes from List.Sort (.NET Framework quicksort, unstable for equal Order,
    // and applied again every time the group is validated). Recorded rows from the Pecos unit's DAL:
    //   D2:DA03:X..:S..:Q7815:TL26:W13R04, slot 1 (group DA,Q,X,TL,A,P validated once): P A DA X Q TL
    const auto table=parse_vocal_sequence(
        R"(<VocalSequence><vocalClips><vocalClip maxDuration="12"/></vocalClips><clipGroups>
           <clipGroup><entries><entry code="DA" required="true"/><entry code="Q" required="false"/><entry code="X" required="true"/><entry code="TL" required="true"/><entry code="A" required="false"/><entry code="P" required="false"/></entries></clipGroup>
           </clipGroups></VocalSequence>)");
    const std::vector<AudioSeq> seqs={seq("DAYPART_DEFAULT1",{"i.wav"}),seq("DA",{"d.wav"}),seq("X",{"x.wav"}),seq("S",{"s.wav"}),
                                      seq("Q",{"q.wav"}),seq("TL",{"t.wav"})};
    const auto info=durations({{"R\\d.wav",{frames(1),2}},{"R\\x.wav",{frames(1),2}},{"R\\q.wav",{frames(1),2}},{"R\\t.wav",{frames(1),2}},
                               {"R\\s.wav",{frames(1),2}},{"R\\i.wav",{frames(1),2}}});
    const auto r=build_vocal_clips(table,seqs,"R",info);
    require_eq(r.clips.size(),std::size_t(1),"built");
    require_eq(join(r.clips[0].codes),std::string("P,A,DA,X,Q,TL"),"recorded order of a group sorted once: "+join(r.clips[0].codes));
    // Two slots (12 s and 8 s) with a 9 s phrase: the first group is validated, sorted and built for 12 s, then
    // validated and sorted again for the 8 s slot (8 < 9), fails, and is dropped. The record keeps the twice-sorted
    // order: Pecos D1:DA01:..:TH43:W13R05 slot 0 reads DA Q A P X TH W; for a TL group it is DA Q A P X TL W.
    const auto table2=parse_vocal_sequence(
        R"(<VocalSequence><vocalClips><vocalClip maxDuration="12"/><vocalClip maxDuration="8"/></vocalClips><clipGroups>
           <clipGroup><entries><entry code="DA" required="true"/><entry code="Q" required="false"/><entry code="X" required="true"/><entry code="TL" required="true"/><entry code="A" required="false"/><entry code="P" required="false"/><entry code="W" required="false"/></entries></clipGroup>
           </clipGroups></VocalSequence>)");
    const std::vector<AudioSeq> seqs2={seq("DA",{"d.wav"}),seq("X",{"x.wav"}),seq("TL",{"t.wav"}),seq("W",{"w.wav"})};
    const auto info2=durations({{"R\\d.wav",{frames(3),2}},{"R\\x.wav",{frames(2),2}},{"R\\t.wav",{frames(2),2}},{"R\\w.wav",{frames(2),2}}});
    const auto r2=build_vocal_clips(table2,seqs2,"R",info2);
    require_eq(r2.clips.size(),std::size_t(1),"only the 12 s slot is built");
    require_eq(join(r2.clips[0].codes),std::string("DA,Q,A,P,X,TL,W"),"twice-sorted order: "+join(r2.clips[0].codes));
}

void test_derived_record_text() {
    const auto table=parse_vocal_sequence(
        R"(<VocalSequence><vocalClips><vocalClip maxDuration="12"/><vocalClip maxDuration="6"/></vocalClips><clipGroups>
           <clipGroup><entries><entry code="HE" required="true"/></entries></clipGroup></clipGroups></VocalSequence>)");
    const std::vector<AudioSeq> seqs={seq("HE",{"he.wav"})};
    const auto r=build_vocal_clips(table,seqs,"R",durations({{"R\\he.wav",{92865,2}}}));
    const auto xml=derived_record_xml("HeadlineVocalClips","0","20161228173440","HE048",r,[](const BuiltClip&){return std::string("C:\\V\\a.wav");});
    require_eq(xml,std::string("<HeadlineVocalClips><key>0</key><procTm>20161228173440</procTm><vocalCd>HE048</vocalCd><vocalClips>"
        "<vocalClip index=\"0\" duration=\"1.94\">C:\\V\\a.wav</vocalClip><vocalClip index=\"1\" duration=\"1.94\">C:\\V\\a.wav</vocalClip></vocalClips>"
        "<audioClipGroups><audioCodes index=\"0\"><audioCode>HE</audioCode></audioCodes><audioCodes index=\"1\"><audioCode>HE</audioCode></audioCodes>"
        "</audioClipGroups></HeadlineVocalClips>"),"derived record text equals the DAL's HeadlineVocalClips row layout");
}

void test_pick_variant() {
    // VizI2Audio.ResolveAudioClip: length*30 <= span (frames); truncation takes the first clip.
    require(pick_variant({10.83,7.03,4.60},300,false)==std::optional<std::size_t>(1),"7.03 s = 210.9 frames fits 300");
    require(pick_variant({10.83,7.03,4.60},100,false)==std::nullopt,"nothing fits 100 frames");
    require(pick_variant({10.83,7.03,4.60},100,true)==std::optional<std::size_t>(0),"truncate takes the first");
    require(pick_variant({4.0,4.0},120,false)==std::optional<std::size_t>(0),"exact fit (120 frames)");
}

// ---- real configuration (skipped when no unit is mounted) -----------------------------------------------
struct RealUnit {
    Unit unit;
    std::string label;
    bool sd=false;
    fs::path built_clips; // Volatile\VocalClips
};

std::vector<RealUnit> find_units() {
    std::vector<RealUnit> out;
    // Drive letters are not stable between sessions and one of them can be a unit that must never be read (the
    // fan-built SD unit), so this never scans letters on its own: set VIDELICET_I2_UNITS to ';'-separated unit
    // roots (e.g. "D:\;L:\") to run the real-unit comparisons. Without it the section is skipped.
    std::vector<std::string> roots;
    if(const char* env=std::getenv("VIDELICET_I2_UNITS")) {
        std::string text=env;std::size_t at=0;
        while(at<=text.size()) {const auto semi=text.find(';',at);const auto part=text.substr(at,semi==std::string::npos?std::string::npos:semi-at);if(!part.empty()) roots.push_back(part);if(semi==std::string::npos) break;at=semi+1;}
    }
    for(const auto& root:roots) {
        std::error_code ec;
        const fs::path base=fs::path(root)/"Program Files (x86)";
        const auto managed=base/"TWC"/"i2"/"Managed";
        const auto audio=base/"vizrt"/"viz"/"data"/"audio";
        if(!fs::is_directory(managed/"AudioConfig",ec) || !fs::is_directory(audio,ec)) continue;
        RealUnit u;
        u.unit.managed=managed;u.unit.audio_root=audio;
        u.sd=AudioConfig::sd_universe_from_star_flags(managed/"Config"/"StarFlags.xml");
        u.label=root+(u.sd?" (SD)":" (HD)");
        u.built_clips=base/"TWC"/"i2"/"Volatile"/"VocalClips";
        // Needs the phrase folders (a few units carry only the AudioConfig).
        if(!fs::is_directory(audio/(u.sd?"domesticSD":"domestic")/"vocalLocal",ec)) continue;
        out.push_back(std::move(u));
    }
    return out;
}

struct Expect {
    Kind kind;
    const char* code;
    std::vector<const char*> lengths;     // vocalClip index -> "N2" duration of the DAL row
    std::vector<std::vector<const char*>> groups;
};

// DerivedObsVocalClips / DerivedDaypartCompositeFcstVocalClips / HeadlineVocalClips rows read from the units' own
// DAL (tests/recon/narration_dal_truth.py). Pecos NM, Jan 2017 (i2Jr, SD).
const std::vector<Expect> kPecosSd={
    {Kind::observation,"OT41:OX3400",{"4.31","4.31","4.31"},{{"CC_INTRO2","OT","OX"},{"CC_INTRO2","OT","OX"},{"CC_INTRO2","OT","OX"}}},
    {Kind::daypart_composite,"D2:DA03:X3000300023:S300023:Q7815:TL26:W13R04",{"8.82","5.34","5.34"},
        {{"DA","P","A","X","Q","TL","W"},{"P","A","DA","X","Q","TL"},{"P","A","DA","X","Q","TL"}}},
    {Kind::daypart_composite,"D1:DA01:X3400340012:S340013:TH43:W13R05",{"7.11","7.11","3.15"},
        {{"DA","Q","A","P","X","TH","W"},{"DA","Q","A","P","X","TH","W"},{"P","A","DA","Q","X","TH"}}},
    {Kind::daypart_composite,"D2:DA02:X3000300023:S300022:TL28:W13R03",{"6.51","6.51","2.80"},
        {{"DA","Q","A","P","X","TL","W"},{"DA","Q","A","P","X","TL","W"},{"P","A","DA","Q","X","TL"}}},
    {Kind::daypart_composite,"D3:DA10:X3200301031:S341033:TH45:W12R06",{"6.96","6.96","3.91"},
        {{"DA","Q","A","P","S","TH","W"},{"DA","Q","A","P","S","TH","W"},{"P","A","DA","Q","S","TH"}}},
    {Kind::headline,"HE048",{"1.94","1.94","1.94"},{{"HE"},{"HE"},{"HE"}}},
};
// Atlanta, Dec 2024 (HD i2xD and SD i2Jr units): the composite rows of the HD unit's DAL.
const std::vector<Expect> kAtlantaHd={
    {Kind::daypart_composite,"D3:DA06:X1200110032:S120033:TH63:W09R02:P9091:A6021",{"10.83","7.03","4.60"},
        {{"DA","Q","S","TH","W","P","A"},{"DA","Q","S","TH","P","A"},{"Q","DA","S","TH","A"}}},
    {Kind::daypart_composite,"D2:DA02:X1100110021:S110023:TL50:W09R02:P9071",{"9.78","5.98","5.98"},
        {{"DA","Q","A","X","TL","W","P"},{"A","Q","DA","X","TL","P"},{"A","Q","DA","X","TL","P"}}},
    {Kind::daypart_composite,"D4:DA07:X2600260042:S260042:TL60:W09R02",{"6.52","6.52","2.73"},
        {{"DA","Q","A","P","X","TL","W"},{"DA","Q","A","P","X","TL","W"},{"P","A","DA","Q","X","TL"}}},
};
const std::vector<Expect> kAtlantaSd={
    {Kind::observation,"OT52:OX2600",{"4.28","4.28","4.28"},{{"CC_INTRO2","OT","OX"},{"CC_INTRO2","OT","OX"},{"CC_INTRO2","OT","OX"}}},
    {Kind::daypart_composite,"D1:DA01:X1100120011:S120014:TH62:W09R03:P9081",{"11.30","7.63","4.52"},
        {{"DA","Q","A","X","TH","W","P"},{"DA","Q","A","X","TH","P"},{"A","Q","DA","S","TH","P"}}},
    {Kind::daypart_composite,"D3:DA08:X1100120032:S120031:TH66:W09R03:P9091:A6031:Q5050",{"8.95","6.52","2.80"},
        {{"DA","S","TH","P","A","Q"},{"DA","S","TH","A","Q"},{"DA","S","TH"}}},
    {Kind::daypart_composite,"D2:DA02:X1100110024:S110021:TL60:W09R02:P9071",{"10.24","6.44","4.69"},
        {{"DA","Q","A","X","TL","W","P"},{"DA","Q","A","X","TL","P"},{"A","Q","DA","S","TL","P"}}},
};

int real_checks=0;

void check_expectations(const RealUnit& u,const std::vector<Expect>& rows) {
    for(const auto& row:rows) {
        const auto n=plan_narration(u.unit,row.kind,row.code);
        require(n.built.error.empty(),u.label+" "+row.code+": "+n.built.error);
        require_eq(n.built.clips.size(),row.lengths.size(),u.label+" "+row.code+": slot count");
        for(std::size_t i=0;i<row.lengths.size();++i) {
            require_eq(format_seconds_n2(n.built.clips[i].milliseconds),std::string(row.lengths[i]),
                       u.label+" "+row.code+": slot "+std::to_string(i)+" length "+format_seconds_n2(n.built.clips[i].milliseconds));
            std::vector<std::string> want;
            for(const auto* c:row.groups[i]) want.push_back(c);
            require_eq(join(n.built.clips[i].codes),join(want),u.label+" "+row.code+": slot "+std::to_string(i)+" audioCodes "+join(n.built.clips[i].codes));
            ++real_checks;
        }
    }
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
}

// The unit's built VocalClip files (Volatile\VocalClips, Dec 2024) against files this module writes.
void check_built_files(const RealUnit& u,const std::vector<std::pair<Expect,std::vector<const char*>>>& rows) {
    // A fresh directory per call: file names are content hashes, so a stale file from an earlier run must never
    // be mistaken for output.
    static int call=0;
    // Written under the working directory (ctest runs this in the build directory), never the system temp.
    const auto out=fs::current_path()/"narration_test_out"/("call_"+std::to_string(++call));
    fs::remove_all(out);
    fs::create_directories(out);
    struct Cleanup {fs::path dir;~Cleanup() {std::error_code ec;fs::remove_all(dir,ec);}} cleanup{out};
    for(const auto& [row,files]:rows) {
        const auto n=build_narration(u.unit,row.kind,row.code,out);
        require(n.built.error.empty(),u.label+" "+row.code+": "+n.built.error);
        for(std::size_t i=0;i<files.size();++i) {
            const auto real=u.built_clips/files[i];
            if(!fs::exists(real)) continue;
            const auto mine=slurp(n.files[i]),theirs=slurp(real);
            require(mine.size()==theirs.size(),u.label+" "+row.code+": slot "+std::to_string(i)+" size "+std::to_string(mine.size())+" vs "+std::to_string(theirs.size()));
            require(mine==theirs,u.label+" "+row.code+": slot "+std::to_string(i)+" bytes differ from "+files[i]);
            ++real_checks;
        }
    }
}

void test_real_units() {
    const auto units=find_units();
    if(units.empty()) {std::cout<<"narration real-unit checks skipped (no unit mounted)\n";return;}
    bool saw_hd=false,saw_sd=false;
    for(const auto& u:units) {
        // Configuration parses and every table is found.
        const auto config=AudioConfig::from_directory(u.unit.managed/"AudioConfig",u.sd);
        require(config.entries().size()>=29,u.label+": AudioClipConfig entries");
        for(const auto& e:config.entries()) require(config.mapping(e.mapping)!=nullptr,u.label+": mapping table "+e.mapping);
        require(config.intro("CurrentObservations").size()==4 && config.intro("DaypartForecast").size()==1,u.label+": intro sections");
        // The 7-day default phrase, the one narration clip the engine already played.
        const auto dir=u.sd?"domesticSD":"domestic";
        require(fs::exists(u.unit.audio_root/dir/"vocalLocal"/"Cantore"/"Default_Phrases_7Day_Fcast"),u.label+": default phrase folder");
        if(u.sd) {
            saw_sd=true;
            check_expectations(u,kPecosSd);
            check_expectations(u,kAtlantaSd);
            check_built_files(u,{
                {kAtlantaSd[0],{"VocalClipKQDKM4.wav"}},
                {kAtlantaSd[1],{"VocalClipV2M4I4.wav","VocalClipPEP18G.wav","VocalClipFWWGUC.wav"}},
                {kAtlantaSd[2],{"VocalClipXAMGYJ.wav","VocalClip665XX4.wav","VocalClipVY6XIU.wav"}},
                {kAtlantaSd[3],{"VocalClipAJSDY2.wav","VocalClipNN7Q2V.wav","VocalClipL1Y1FP.wav"}},
            });
        } else {
            saw_hd=true;
            check_expectations(u,kAtlantaHd);
            check_built_files(u,{
                {kAtlantaHd[0],{"VocalClipOHSBBU.wav","VocalClipZDGQHX.wav","VocalClipEJHCAS.wav"}},
                {kAtlantaHd[1],{"VocalClipJNA7JR.wav","VocalClipODOZ1S.wav","VocalClipODOZ1S.wav"}},
                {kAtlantaHd[2],{"VocalClipPNHDFC.wav","VocalClipPNHDFC.wav","VocalClip0TV8WP.wav"}},
            });
        }
    }
    std::cout<<"narration real-unit checks: "<<real_checks<<" slot/file comparisons on "<<units.size()<<" unit(s)"
             <<(saw_hd?" HD":"")<<(saw_sd?" SD":"")<<'\n';
}

} // namespace

int main() {
    try {
        test_xml();
        test_clip_path_resolution();
        test_vocal_code_parsing();
        test_vocal_sequence_table();
        test_slot_fitting_and_reuse();
        test_boundary_reuses_exact_fit();
        test_shorter_variant_needs_another_group();
        test_audio_order_follows_sequence_not_group();
        test_millisecond_rounding_per_clip();
        test_required_and_missing_files();
        test_group_order_text_matches_recorded_records();
        test_derived_record_text();
        test_pick_variant();
        test_real_units();
    } catch(const std::exception& ex) {
        std::cerr<<"FAIL: "<<ex.what()<<'\n';
        return 1;
    }
    std::cout<<"narration tests passed\n";
    return 0;
}
