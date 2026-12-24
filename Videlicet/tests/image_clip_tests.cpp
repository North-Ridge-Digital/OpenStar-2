#include "videlicet/image_clip.hpp"
#include "videlicet/image_clip_import.hpp"
#include "videlicet/image_clip_update.hpp"
#include "videlicet/image_clip_selection.hpp"
#include "videlicet/image_clip_blend.hpp"
#include "videlicet/image_clip_field.hpp"
#include "videlicet/image_clip_display.hpp"
#include "videlicet/image_clip_storage.hpp"
#include "videlicet/image_clip_mips.hpp"
#include "videlicet/image_clip_loader.hpp"
#include "videlicet/image_clip_conversion.hpp"
#include "videlicet/image_clip_frame_selection.hpp"
#include "videlicet/image_clip_size.hpp"
#include "videlicet/image_clip_scan.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/runtime.hpp"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <source_location>
#include <stdexcept>

using namespace videlicet::runtime::image_clip;
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value) throw std::runtime_error("imageClip assertion at "+std::to_string(at.line()));
}
template<class F> void rejects(F f) {bool caught=false;try {f();}catch(const std::exception&){caught=true;}check(caught);}
const auto numeric=[](std::string_view text)->std::int32_t {return text.empty()?-1:std::stoi(std::string(text));};
FileOptions timed(std::string start="0",std::string end="100") {
    FileOptions options;options.time_mode=true;options.start_time=start;options.end_time=end;return options;
}
void calendars() {
    struct Zone {
        std::string before=std::getenv("TZ")?std::getenv("TZ"):"";
        ~Zone(){_putenv_s("TZ",before.c_str());_tzset();}
    } zone;
    _putenv_s("TZ","UTC0");_tzset();
    check(parse_time("")==-1 && parse_time("2026_09")==-1);
    check(parse_time("1970_01_01_00:00")==-1);
    check(parse_time("2001_09_09_01:46")==0); // epoch minus 40 sec truncates toward zero.
    check(parse_time("2001_09_09_01:47")==0);
    check(parse_time("2001_09_09_01:48")==1);
    check(parse_time("2017_01_02_08:01")==parse_time("2017x01y02z08-01"));
    check(parse_time("2024_02_30_12:00")==parse_time("2024_03_01_12:00")); // CRT normalization.
    const auto utc=parse_time("2026_07_01_12:00");
    _putenv_s("TZ","EST5EDT");_tzset();
    check(parse_time("2026_07_01_12:00")==utc+300); // tm_isdst=0, not automatic DST.
}
void instance_options() {
    using namespace videlicet;
    scene::Scene scene;scene::FunctionPlugin plugin;plugin.name="imageClip";
    plugin.parameters={{"bTimeMode",3,false},{"sStartTime",8,std::string("10")},
        {"sEndTime",8,std::string("30")},{"m_chBaseClipPath",8,std::string("old")},
        {"m_iFirstImage",2,std::uint32_t(0)},{"m_iNofImagesToLoad",2,std::uint32_t(3)},
        {"m_iInternalFormat",5,std::uint32_t(0)}};
    scene.function_plugins={plugin};runtime::Instance a(scene),b(scene);
    a.set_function_bool(0,"bTimeMode",true);a.set_function_string(0,"m_chBaseClipPath","new");
    a.set_function_integer(0,"m_iNofImagesToLoad",1);
    const auto options=file_options(a,0);
    check(options.time_mode && options.base_path=="new" && options.number_to_load==1);
    check(!file_options(b,0).time_mode && file_options(b,0).base_path=="old");
    FileList list;list.read("{\n'a' 5\n'b' 20\n'c' 40\n}\n",options,numeric);
    check(list.entries().size()==3); // Time-range path ignores first/count limits.
    scene.function_plugins[0].name="I2ImageSequence";runtime::Instance marker(scene);
    rejects([&]{(void)file_options(marker,0);});
}
void reading() {
    FileList list;
    FileOptions options;options.first_image=1;options.number_to_load=2;
    list.read("BASE_PATH 'old root'\nTIME_DATA 1\nFORMAT GL_RGB\nVGR_FILE \"geo file\"\n{\n'a' 10\n'b' 20\n'c' 30\n'd' 40\n}\n",options,numeric,
              [](std::string_view value){return "mapped:"+std::string(value);});
    check(list.capacity()==256 && list.entries().size()==2);
    check(list.entries()[0].name=="/b" && list.entries()[0].time==0 && list.entries()[1].time==1);
    check(!list.options().time_mode && list.options().internal_format==4);
    check(list.start_time()==0 && list.end_time()==1 && list.georeference_file()=="mapped:geo file");
    check(list.path(0)=="mapped:old root/b" && !list.path(8));
    check(list.path(1,[](std::string_view path){return std::string(path)+"!";})=="mapped:old root/c!");
    // Header time overrides do not refresh the pre-header invalid-range flag.
    options=timed();options.start_time=options.end_time="";options.first_image=1;options.number_to_load=1;
    list.read("START_TIME 10\nEND_TIME 30\n{\n'a' 5\n'b' 20\n'c' 40\n}\n",options,numeric);
    check(list.entries().size()==1 && list.entries()[0].time==20 && list.start_time()==20 && list.end_time()==20);
    list.read("{\n'a' 1\n'b' 5\n'c' 10\n'd' 10\n'e' 20\n'f' 30\n'g' 40\n}\n",timed("10","20"),numeric);
    check(list.entries().size()==5 && list.entries()[0].time==5 && list.entries()[1].time==10 &&
          list.entries()[2].time==10 && list.entries()[3].time==20 && list.entries()[4].time==30);
    check(list.start_time()==10 && list.end_time()==20);
    // No in-window entry means the predecessor is never flushed.
    list.read("{\n'a' 5\n'b' 30\n'c' 40\n}\n",timed("10","20"),numeric);
    check(list.entries().size()==1 && list.entries()[0].time==30);
    // No sorting: insertion order follows native branches even for backwards input.
    list.read("{\n'a' 30\n'b' 5\n'c' 15\n}\n",timed("10","20"),numeric);
    check(list.entries().size()==3 && list.entries()[0].time==30 && list.entries()[1].time==5 && list.entries()[2].time==15);
    options={};options.first_image=2;
    list.read("NOF_FRAMES 2\n{\n'a'\n'b'\n'c'\n'd'\n'e'\n}\n",options,numeric);
    check(list.entries().size()==2 && list.entries()[0].name=="/c" && list.entries()[1].name=="/d");
    list.read("NOF_FRAMES 513\n{\n'a'\n}\n",{},numeric);check(list.capacity()==1024);
    list.read("{\n'b'\n}\n",{},numeric);check(list.capacity()==1024 && !list.path(1));
    list.read("NOF_FRAMES 4097\n{\n'a'\n}\n",{},numeric);check(list.capacity()==8194);
    // Comments are checked before leading-space trim; quoted strings can end at either quote.
    list.read("# comment\r\nBASE_PATH 'base\"\r\n{\r\n# comment\r\n 'a'\r\n}\r\n",{},numeric);
    check(list.entries().size()==1 && list.path(0)=="base/a");
    const auto original=list.path(0);
    rejects([&]{list.read("NOF_FRAMES 0\n{\n'a'\n}\n",{},numeric);});
    rejects([&]{list.read("{\n  # bad comment\n}\n",{},numeric);});
    rejects([&]{list.read("{\n'"+std::string(259,'a')+"'\n}\n",{},numeric);});
    rejects([&]{list.read(std::string(1023,'x'),{},numeric);});
    check(list.path(0)==original);
    // An empty raw file read makes count zero without clearing the retained allocation.
    list.read("",{},numeric);check(list.entries().empty() && list.path(0)=="/a");
}
void lookup(std::ostream* oracle) {
    unsigned case_id=0;
    for(const auto& values:std::vector<std::vector<int>>{{0,10,20},{5,6,10},{10,10,10,20},
            {30,5,15},{-1,-2,5},{50},{},{10,20,19,40}}) {
        FileList list;std::string text="{\n";
        for(std::size_t i=0;i<values.size();++i) text+="'f"+std::to_string(i)+"' "+std::to_string(values[i])+"\n";
        text+="}\n";auto options=timed();options.invalid_time_range=true;
        list.read(text,options,numeric);
        for(int query=-3;query<65;++query) for(bool closest:{false,true}) for(bool on_time:{false,true}) {
            const auto found=list.find(query,closest,on_time);
            const auto pair=list.bracket(query);
            if(oracle && list.capacity()) {
                *oracle<<case_id<<'\t'<<list.capacity()<<'\t';
                for(std::size_t i=0;i<values.size();++i) {if(i) *oracle<<',';*oracle<<values[i];}
                *oracle<<'\t'<<query<<'\t'<<closest<<'\t'<<on_time<<'\t'<<(found?int(*found):-1)
                       <<'\t'<<pair->first<<'\t'<<pair->second<<'\n';
            }
        }
        ++case_id;
    }
    FileList list;
    list.read("{\n'a' 5\n'b' 6\n'c' 10\n}\n",timed(),numeric);
    check(list.find(8,true,false)==1 && list.find(8,true,true)==0); // On-Time requires >1 improvement.
    check(list.find(6,false,true)==1 && !list.find(7,false));
    check(list.find(-1,false)==3); // Native allocated empty slots have time=-1.
    check(list.bracket(10)==std::pair<std::int32_t,std::int32_t>{6,10});
    check(list.bracket(11)==std::pair<std::int32_t,std::int32_t>{-1,-1});
    check(list.bracket(0)==std::pair<std::int32_t,std::int32_t>{5,5});
    check(list.time_at(0)==0 && list.time_at(.01f)==1 && list.time_at(50)==50 && list.time_at(100)==100);
    check(list.time_at(101)==101 && list.time_at(-.5f)==0); // Not clamped.
    rejects([&]{(void)list.time_at(std::numeric_limits<float>::quiet_NaN());});
    list.read("{\n'a' 10\n'b' 10\n'c' 20\n}\n",timed(),numeric);
    check(list.find(10,false)==0 && list.bracket(10)==std::pair<std::int32_t,std::int32_t>{10,20});
}
// 100078B0: the inline VLN command parser (docs/IMAGE_CLIP_MODES_EVIDENCE.md).
void inline_vln() {
    const TimeParser lenient=[](std::string_view text)->std::int32_t {try {return std::stoi(std::string(text));} catch(const std::exception&) {return -1;}};
    FileOptions options;options.base_path="root";
    std::vector<std::string> probed;
    const auto probe=[&](const std::string& path){probed.push_back(path);return path.find("missing")==std::string::npos;};
    FileList list;bool time_data=false;
    // Two-token lines take their key from the time; one-token lines take the accepted-entry counter. A
    // rejected file consumes nothing, so later counters stay compact.
    auto added=list.read_inline("TIME_DATA 0\n{\n'a.tif' 50\n'missing.tif' 60\n'b.tif'\n'c.tif' 20\n}\n",options,time_data,probe,numeric,
        [](std::string_view p){return "conv:"+std::string(p);});
    check(added==3 && list.entries().size()==3 && list.capacity()==256);
    check(list.entries()[0].name=="/a.tif" && list.entries()[0].time==50);
    check(list.entries()[1].name=="/b.tif" && list.entries()[1].time==1);   // v42 counter: a.tif took 0
    check(list.entries()[2].name=="/c.tif" && list.entries()[2].time==20);
    check(list.options().base_path=="root" && list.path(20)=="root/c.tif" && list.path(20,[](std::string_view v){return "conv:"+std::string(v);})=="conv:root/c.tif");
    check(std::find(probed.begin(),probed.end(),"conv:root/a.tif")!=probed.end());
    check(!time_data && list.valid_keys()==3 && list.earliest_key()==1);       // +188, +20 = smallest key
    // TIME_DATA 1: a line without a time re-parses the previous line's token (stack buffer `String`).
    time_data=false;
    list.read_inline("TIME_DATA 1\n'x' 7\n'y'\n",options,time_data,probe,numeric);
    check(time_data && list.entries().size()==2 && list.entries()[0].time==7 && list.entries()[1].time==7);
    // The caller's carried TIME_DATA state applies to lines without a TIME_DATA directive (a3/a4).
    time_data=true;
    list.read_inline("'p' 4\n'q'\n",options,time_data,probe,numeric);
    check(list.entries().size()==2 && list.entries()[1].time==4);
    // Directives: START_TIME/END_TIME move the window and the stored option strings; BASE_PATH, NOF_FRAMES and
    // FORMAT are NOT directives here, they are tried (and rejected by the probe) as file names.
    probed.clear();time_data=false;
    list.read_inline("# comment\n  \tSTART_TIME 10\nEND_TIME 90\nBASE_PATH 'elsewhere'\nNOF_FRAMES 5\nFORMAT GL_RGB\n{\n'k' 30\n}\n",
                     options,time_data,probe,lenient);
    check(list.start_time()==10 && list.end_time()==90 && list.options().start_time=="10" && list.options().end_time=="90");
    check(std::find(probed.begin(),probed.end(),"root/elsewhere")!=probed.end());
    check(list.entries().size()==2 && list.entries()[0].name=="/elsewhere" && list.entries()[0].time==-1); // this probe accepts it; the real stat would not
    // A line with no quote at all is junk to the native parser and fails stat(): skipped, not fatal.
    list.read_inline("justtext 5\n'ok' 6\n",options,time_data,[&](const std::string& path){return path=="root/ok";},numeric);
    check(list.entries().size()==1 && list.entries()[0].name=="/ok");
    // VGR_FILE sets the georeference sidecar and, being neither brace, is also tried as an entry.
    probed.clear();
    list.read_inline("VGR_FILE 'geo.vgr'\n'm' 1\n",options,time_data,probe,lenient);
    check(list.georeference_file()=="geo.vgr" && list.entries().size()==2 && list.entries()[0].name=="/geo.vgr");
    // The allocation is the number of '\n' characters; capacity starts at 256 and grows like 10006090.
    std::string many;for(int i=0;i<300;++i) many+="'f"+std::to_string(i)+"' "+std::to_string(i)+"\n";
    list.read_inline(many,options,time_data,probe,numeric);
    check(list.entries().size()==300 && list.capacity()==512);
    rejects([&]{list.read_inline("'a' 1\n",options,time_data,{},numeric);});
    rejects([&]{list.read_inline(std::string("a\0b",3),options,time_data,probe,numeric);});
    // Window re-parse (1000B4A0 cases 12/13) does not touch the entries.
    list.read_inline("'a' 1\n",options,time_data,probe,numeric);
    list.set_start("5",numeric);list.set_end("55",numeric);
    check(list.start_time()==5 && list.end_time()==55 && list.entries().size()==1);
    // Numbered table: names with compact keys 0..n-1.
    list.assign_compact(options,{"/s1.tif","/s2.tif","/s3.tif"});
    check(list.entries().size()==3 && list.entries()[2].time==2 && list.path(1)=="root/s2.tif" && list.valid_keys()==3);
}
// 100073D0 / 10007340 / 10004C70: the numbered directory scan.
void numbered_scan() {
    const auto lister=[](std::vector<std::string> names){return DirectoryLister([names](const std::string&){return names;});};
    check(format_padded(7,4)=="0007" && format_padded(0,3)=="000" && format_padded(1234,4)=="1234" && format_padded(5,0)=="");
    check(format_padded(123,2)=="<3" && !format_padded(1,11));                // a value wider than the field: digit 12 + '0' = '<'
    check(format_padded(2000000000,10)=="2000000000");
    // Plain decimal, case-insensitive match, first match relocates the window.
    auto scan=scan_numbered("C:\\clips\\seq3.TIF",lister({"seq1.tif","SEQ3.tif","seq4.tif","seq5.tif","seq7.tif","other.txt"}));
    check(scan && scan->directory=="C:\\clips" && scan->prefix=="seq" && scan->suffix==".TIF" && scan->padding==0);
    check(scan->count==4 && scan->start==3 && scan->highest==7);              // seq3 seq4 seq5 seq7, seq1 lies before the start
    auto range=numbered_range(*scan,0,0);
    check(range.first==3 && range.last==7);                                   // count + first = 7, clamped to the highest match
    range=numbered_range(*scan,1,0);check(range.first==4 && range.last==7);
    range=numbered_range(*scan,0,2);check(range.first==3 && range.last==4);   // explicit count: nof + first - 1
    range=numbered_range(*scan,0,50);check(range.last==7);                    // never above the highest matched number
    check(numbered_name(*scan,5)=="/seq5.TIF");
    // A start number that does not exist snaps to the first match within 10000 numbers.
    scan=scan_numbered("/d/seq1.tif",lister({"seq20.tif","seq21.tif","seq30000.tif"}));
    check(scan && scan->count==2 && scan->start==20 && scan->highest==21);
    // Zero padding: a leading '0' on a run longer than one digit fixes the width; "0" alone does not.
    scan=scan_numbered("/d/frame0001.tif",lister({"frame0001.tif","frame0002.tif","frame0010.tif","frame2.tif"}));
    check(scan && scan->padding==4 && scan->count==3 && scan->start==1 && scan->highest==10);
    check(numbered_name(*scan,3)=="/frame0003.tif");
    scan=scan_numbered("/d/take0.tif",lister({"take0.tif","take1.tif","take2.tif"}));
    check(scan && scan->padding==0 && scan->count==3 && scan->highest==2);
    // The padded scan stops at 10^width - 1 itself: frame9999 is never tried (a native quirk).
    scan=scan_numbered("/d/frame0001.tif",lister({"frame0001.tif","frame9998.tif","frame9999.tif"}));
    check(scan && scan->count==2 && scan->highest==9998);
    // The window is [start, start + 10000): a name 10000 past the first match is not found.
    scan=scan_numbered("/d/a1.tif",lister({"a1.tif","a10000.tif","a10001.tif"}));
    check(scan && scan->count==2 && scan->highest==10000);
    // Gaps do not end the scan.
    scan=scan_numbered("/d/g1.tif",lister({"g1.tif","g5.tif","g900.tif"}));
    check(scan && scan->count==3 && scan->highest==900);
    // The digits are the last run before the end of the name.
    scan=scan_numbered("/d/img2_v01.tif",lister({"img2_v01.tif","img2_v02.tif"}));
    check(scan && scan->prefix=="img2_v" && scan->padding==2 && scan->count==2);
    // Rejections: no directory, slash at 0, no digits, digits at the very start, empty directory, no lister.
    check(!scan_numbered("seq1.tif",lister({"seq1.tif"})));
    check(!scan_numbered("/seq1.tif",lister({"seq1.tif"})));
    check(!scan_numbered("/d/noNumber.tif",lister({"noNumber.tif"})));
    check(!scan_numbered("/d/123.tif",lister({"123.tif"})));
    check(!scan_numbered("/d/seq1.tif",lister({})));
    check(!scan_numbered("/d/seq1.tif",DirectoryLister{}));
    // Nothing found: count 0 (the caller then fails the load).
    scan=scan_numbered("/d/seq1.tif",lister({"other1.tif"}));
    check(scan && scan->count==0);
    // The default lister reads a real directory.
    const auto directory=std::filesystem::temp_directory_path()/"videlicet-numbered-scan-test";
    std::filesystem::create_directories(directory);
    {std::ofstream a(directory/"s1.tif"),b(directory/"s2.tif");}
    auto names=list_directory(directory.string());
    std::sort(names.begin(),names.end());
    check(names==std::vector<std::string>({"s1.tif","s2.tif"}));
    scan=scan_numbered(directory.string()+"/s1.tif");
    check(scan && scan->count==2);
    std::error_code error;
    std::filesystem::remove(directory/"s1.tif",error);std::filesystem::remove(directory/"s2.tif",error);std::filesystem::remove(directory,error);
    check(list_directory((directory/"gone").string()).empty() && list_directory("").empty());
}
int main(int argc,char** argv) {try {
    {
        const std::array<std::int32_t,5> keys{0,2,2,-1,9};
        check(lookup_loaded_frame({},0)==-1);
        check(lookup_loaded_frame(keys,2)==1); // First duplicate, not last.
        check(lookup_loaded_frame(keys,-1)==3); // Allocated tail is searchable.
        check(lookup_loaded_frame(keys,1)==-1 && lookup_loaded_frame(keys,10)==-1);
        LoadedFieldState state;state.first=10;state.count=3;state.ready=true;
        std::int32_t requested=10;std::vector<int> shown;
        LoadedFieldCallbacks callbacks{[]{},[]{},[&]{return requested;},
            [&](auto relative){return lookup_loaded_frame(keys,relative);},
            [&](auto index){shown.push_back(index);}};
        advance_loaded_field(state,1,false,3,false,callbacks);
        requested=11;advance_loaded_field(state,2,false,3,false,callbacks);
        check(state.selection.current==11 && shown==std::vector<int>{0});
        requested=12;advance_loaded_field(state,3,false,3,false,callbacks);
        check(shown==std::vector<int>({0,1}));
        requested=19;advance_loaded_field(state,4,false,3,false,callbacks);
        check(state.selection.current==19 && shown==std::vector<int>({0,1})); // Found slot outside loaded count.
        advance_loaded_field(state,5,false,3,false,callbacks);
        check(shown==std::vector<int>({0,1})); // Unchanged selection does not retry.
    }
    for(int mode:{0,1}) {
        std::vector<std::string> events;
        const std::array<std::filesystem::path,5> paths{"missing.tif","other.txt","broken.tif","one.tif","two.tif"};
        CandidateLoadHooks hooks{
            [&](const auto& p){events.push_back("stat:"+p.string());return p!="missing.tif";},
            [&](const auto& p){events.push_back("eligible:"+p.string());return p!="other.txt";},
            [&](const auto& p){events.push_back("resource:"+p.string());}};
        const ImageImporter importer=[&](const auto& p) {
            events.push_back("import:"+p.string());
            if(p=="broken.tif")throw ImportFailure("decode failed");
            ImportedFrame result;result.pixels.set_format(0x1907);result.pixels.set_size(4,4);
            result.pixels.write(std::vector<std::uint8_t>(48,p=="one.tif"?17:29));return result;
        };
        const auto clip=load_ordinary_candidates(paths,{mode},importer,hooks);
        check(clip.count()==2 && clip.sources==std::vector<std::filesystem::path>{"one.tif","two.tif"});
        check(clip.frame(0)[0]==17 && clip.frame(1)[0]==29 && clip.diagnostics.size()==1);
        check(clip.frame_keys==std::vector<std::int32_t>({0,1}));
        check(clip.lookup(0)==0 && clip.lookup(1)==1 && clip.lookup(2)==-1 && clip.lookup(-1)==-1);
        check(events==std::vector<std::string>{"stat:missing.tif","stat:other.txt","eligible:other.txt",
            "stat:broken.tif","eligible:broken.tif","import:broken.tif",
            "stat:one.tif","eligible:one.tif","import:one.tif","resource:one.tif",
            "stat:two.tif","eligible:two.tif","import:two.tif","resource:two.tif"});
        rejects([&]{load_ordinary_clip(paths,{mode},importer);});
        rejects([&]{load_ordinary_candidates(std::span(paths).first(3),{mode},importer,hooks);});
        events.clear();
        const std::array<std::filesystem::path,1> vbn{"unsupported.VBN"};
        rejects([&]{load_ordinary_candidates(vbn,{mode},importer,hooks);});
        check(events==std::vector<std::string>{"stat:unsupported.VBN"});
        rejects([&]{load_ordinary_candidates(paths,{mode},[](const auto&)->ImportedFrame {
            throw std::runtime_error("unsupported decoder");},hooks);});
        events.clear();
        const std::array<std::filesystem::path,2> mismatched{"one.tif","two.tif"};
        rejects([&]{load_ordinary_candidates(mismatched,{mode},[&](const auto& p) {
            auto frame=importer(p);
            if(p=="two.tif") {frame.pixels.set_size(8,4);frame.pixels.write(std::vector<std::uint8_t>(96,29));}
            return frame;
        },hooks);});
        check(std::find(events.begin(),events.end(),"resource:one.tif")!=events.end());
        check(std::find(events.begin(),events.end(),"resource:two.tif")==events.end());
        // Prebuilt VLN/time table: caller-supplied per-candidate keys (e.g. from
        // FileList::Entry::time) replace the compact successful-frame counter.
        // Skipped candidates (missing/ineligible/broken) still occupy a slot in
        // the parallel key array but do not publish a key themselves.
        const std::array<std::int32_t,5> vln_keys{-100,-200,-300,930,945};
        const auto keyed=load_ordinary_candidates(paths,{mode},importer,hooks,vln_keys);
        check(keyed.frame_keys==std::vector<std::int32_t>({930,945}));
        check(keyed.lookup(930)==0 && keyed.lookup(945)==1 && keyed.lookup(0)==-1);
        rejects([&]{load_ordinary_candidates(paths,{mode},importer,hooks,std::span(vln_keys).first(3));});
    }
    {
        videlicet::scene::Scene source;videlicet::scene::FunctionPlugin plugin;plugin.name="imageClip";
        plugin.parameters={{"iMemoryType",5,std::uint32_t(0)},{"scaleImages",5,std::uint32_t(0)},
            {"m_iAdvance",3,true},{"mipMapImages",3,true}};
        source.function_plugins={plugin};videlicet::runtime::Instance a(source),b(source);
        auto options=ordinary_load_options(a,0);
        check(!options.optimize_memory && options.mipmaps && options.sizing.has_value());
        a.set_function_integer(0,"scaleImages",1);
        options=ordinary_load_options(a,0);check(options.optimize_memory && options.sizing->optimize_memory);
        check(!ordinary_load_options(b,0).optimize_memory);
        const std::array<std::filesystem::path,1> paths{"scene.tif"};
        const auto importer=[](const auto&) {
            ImportedFrame frame;frame.pixels.set_format(0x1908);frame.pixels.set_size(100,70);
            frame.pixels.write(std::vector<std::uint8_t>(28000,57));return frame;
        };
        const auto memory=load_ordinary_clip(paths,options,importer);
        const auto quality=load_ordinary_clip(paths,ordinary_load_options(b,0),importer);
        check(memory.layout().width==128 && memory.layout().height==64 && memory.layout().last_level==3);
        check(quality.layout().width==100 && quality.layout().height==70 && quality.layout().last_level==0);
        a.set_function_bool(0,"m_iAdvance",false);
        check(ordinary_load_options(a,0).optimize_memory); // Independent of the Advanced switch.
        a.set_function_bool(0,"mipMapImages",false);
        const auto no_mips=load_ordinary_clip(paths,ordinary_load_options(a,0),importer);
        check(no_mips.layout().width==128 && no_mips.layout().height==64 && no_mips.layout().last_level==0);
        source.function_plugins[0].parameters.insert(source.function_plugins[0].parameters.end(),{
            {"m_iCropImage",3,true},{"m_fCropLeft",1,10.f},{"m_fCropRight",1,90.f},
            {"m_fCropBottom",1,0.f},{"m_fCropTop",1,100.f},
            {"m_iScaleFactorImage",3,true},{"m_fScaleFactor",1,50.f},
            {"m_iKeepUnder",5,std::uint32_t(0)},{"m_iInternalFormat",5,std::uint32_t(4)},
            {"m_iGeoRef",3,false}});
        videlicet::runtime::Instance operations(source);
        const auto operated=load_ordinary_clip(paths,ordinary_load_options(operations,0),importer);
        // Crop 100x70 to 80x68, then scale 50%; native width alignment remains 40.
        check(operated.layout().width==40 && operated.layout().height==34 && operated.layout().format==0x1907);
        check(operated.frame(0).size()==40*34*3);
        for(auto value:operated.frame(0))check(value==57);
        operations.set_function_bool(0,"m_iGeoRef",true);
        rejects([&]{ordinary_load_options(operations,0);});
        operations.set_function_bool(0,"m_iGeoRef",false);
        operations.set_function_integer(0,"m_iKeepUnder",6);
        rejects([&]{ordinary_load_options(operations,0);});
        operations.set_function_integer(0,"m_iKeepUnder",0);
        operations.set_function_integer(0,"scaleImages",2);
        rejects([&]{ordinary_load_options(operations,0);});
        source.function_plugins[0].parameters.clear();videlicet::runtime::Instance defaults(source);
        check(ordinary_load_options(defaults,0).memory_type==2);
        rejects([&]{load_ordinary_clip(paths,ordinary_load_options(defaults,0),importer);});
    }
    {
        // 10006F50 dispatch: frame_selection_options reads the confirmed
        // parameter names (docs/IMAGE_CLIP_PARAMETERS.md) and select_frame
        // routes to the already-reconstructed indexed/time helpers unchanged.
        videlicet::scene::Scene source;videlicet::scene::FunctionPlugin plugin;plugin.name="imageClip";
        plugin.parameters={{"bTimeMode",3,false},{"playMode",5,std::uint32_t(1)},{"playSpeed",1,100.f},
            {"animPos",2,std::uint32_t(5)},{"m_fAnimPos",1,250.f},{"iChangeTiming",5,std::uint32_t(0)},
            {"m_iBlendImages",3,false},{"m_iBlendImagesMode",5,std::uint32_t(2)}};
        source.function_plugins={plugin};videlicet::runtime::Instance instance(source);
        auto options=frame_selection_options(instance,0);
        check(!options.time_mode && !options.on_time && !options.blending && options.smoothing==2);
        check(options.indexed.mode==1 && options.indexed.speed==100 && options.indexed.image==5 &&
              options.indexed.animation==250.f && options.percent==250.f);
        instance.set_function_bool(0,"bTimeMode",true);
        instance.set_function_integer(0,"iChangeTiming",1);
        instance.set_function_bool(0,"m_iBlendImages",true);
        options=frame_selection_options(instance,0);
        check(options.time_mode && options.on_time && options.blending);
        // Indexed dispatch matches select_indexed_frame directly for equivalent inputs.
        FrameSelectionOptions indexed;indexed.indexed.mode=1;
        indexed.indexed.first=indexed.indexed.available_first=2;indexed.indexed.last=indexed.indexed.available_last=5;
        indexed.indexed.speed=25;
        IndexedSelectionState direct,via_dispatch;direct.current=via_dispatch.current=2;direct.running=via_dispatch.running=true;
        FileList empty_files;
        for(int i=0;i<5;++i)
            check(select_indexed_frame(indexed.indexed,direct)==select_frame(indexed,via_dispatch,empty_files));
        check(direct.current==via_dispatch.current);
        // Time dispatch matches select_time_frame directly for equivalent inputs.
        FileList files;files.read("{\n'a' 10\n'b' 20\n'c' 30\n}\n",timed("10","30"),numeric);
        FrameSelectionOptions time_options;time_options.time_mode=true;time_options.percent=50;
        IndexedSelectionState unused_state;
        check(select_time_frame(files,50,false)==select_frame(time_options,unused_state,files));
        // Blending gate: false leaves the shared BlendState untouched even when supplied.
        BlendState blend;time_options.blending=false;
        check(select_frame(time_options,unused_state,files,&blend)==select_time_frame(files,50,false));
        check(blend.frames==std::array<std::int32_t,2>({-1,-1}));
        time_options.blending=true;
        const auto blended=select_frame(time_options,unused_state,files,&blend);
        check(blend.frames!=std::array<std::int32_t,2>({-1,-1}) && blend.frames[blend.selected]==blended);
    }
    {
        // End-to-end composition of today's pieces: candidate loading with a
        // prebuilt key table, the 10006F50 dispatch, loaded-frame lookup and
        // mip display, driven exactly as PLUGIN_EXEC_PER_FIELD (1000AC80)
        // would via advance_loaded_field. Still not live Instance/GPU
        // attachment; see docs/IMAGE_CLIP_CANDIDATES.md for that remaining gap.
        const std::array<std::filesystem::path,3> paths{"a.tif","b.tif","c.tif"};
        const std::array<std::int32_t,3> keys{0,1,2}; // Trivial prebuilt table for this fixture.
        CandidateLoadHooks hooks{[](const auto&){return true;},[](const auto&){return true;},[](const auto&){}};
        const ImageImporter importer=[](const auto& p) {
            ImportedFrame result;result.pixels.set_format(0x1907);result.pixels.set_size(2,2);
            const std::uint8_t value=p=="a.tif"?10:p=="b.tif"?20:30;
            result.pixels.write(std::vector<std::uint8_t>(12,value));return result;
        };
        const auto clip=load_ordinary_candidates(paths,{0},importer,hooks,keys);
        check(clip.frame_keys==std::vector<std::int32_t>({0,1,2}));
        LoadedFieldState field;field.ready=true;field.count=int(clip.count());field.first=0;
        field.selection.current=0;field.selection.running=true;
        FrameSelectionOptions selection;selection.indexed.mode=0; // Once.
        selection.indexed.first=selection.indexed.available_first=0;
        selection.indexed.last=selection.indexed.available_last=2;
        selection.indexed.speed=100;
        std::vector<std::uint8_t> displayed;
        LoadedFieldCallbacks callbacks{
            []{},[]{},
            [&]{return select_frame(selection,field.selection,FileList{});},
            [&](std::int32_t relative){return clip.lookup(relative);},
            [&](std::int32_t index){
                BlendState unused;
                display_loaded_mips(clip.layout(),clip.frame(index),0,true,false,unused,
                    [&](unsigned,int,int,int,unsigned,std::span<const std::uint8_t> bytes){
                        displayed.assign(bytes.begin(),bytes.end());
                    });
            }};
        // Speed 100 advances one full frame per field call, starting from current=0.
        advance_loaded_field(field,1,false,0,false,callbacks); // 0 -> 1 ("b").
        check(displayed==std::vector<std::uint8_t>(12,20) && field.selection.running);
        advance_loaded_field(field,2,false,0,false,callbacks); // 1 -> 2 ("c").
        check(displayed==std::vector<std::uint8_t>(12,30) && field.selection.running);
        advance_loaded_field(field,3,false,0,false,callbacks); // 2 -> 3: past last, Once mode stops; no redisplay.
        check(displayed==std::vector<std::uint8_t>(12,30) && !field.selection.running);
        advance_loaded_field(field,4,false,0,false,callbacks); // Stopped: select() is not even called again.
        check(displayed==std::vector<std::uint8_t>(12,30) && !field.selection.running);
    }
    for(int mode:{0,1}) {
        const std::array<std::filesystem::path,2> paths{"one.tif","two.tif"};
        OrdinaryLoadOptions options;options.memory_type=mode;options.sizing=SizeOptions{true,false,50};
        const auto importer=[](const auto&) {
            ImportedFrame frame;frame.pixels.set_format(0x1908);frame.pixels.set_size(100,70);
            frame.pixels.write(std::vector<std::uint8_t>(100*70*4,57));return frame;
        };
        const auto reduced=load_ordinary_clip(paths,options,importer);
        check(reduced.layout().width==48 && reduced.layout().height==35 && reduced.selected_size->texture_width==64);
        for(auto pixel:reduced.frame(1))check(pixel==57);
        options.optimize_memory=true;options.sizing=SizeOptions{};
        const auto enlarged=load_ordinary_clip(paths,options,importer);
        check(enlarged.layout().width==128 && enlarged.layout().height==64 && enlarged.layout().last_level==3);
        for(auto pixel:enlarged.frame(1))check(pixel==57);
    }
    {
        auto size=select_size(100,70,{});
        check(size.width==100 && size.height==70 && size.texture_width==128 && size.texture_height==128 && !size.needs_scale);
        size=select_size(103,71,{});check(size.width==100 && size.height==71 && size.needs_scale);
        size=select_size(96,48,{false,true});check(size.width==128 && size.height==64); // Midpoint ties choose upper.
        size=select_size(95,47,{false,true});check(size.width==64 && size.height==32);
        size=select_size(100,70,{true,false,50});check(size.width==48 && size.height==35 && size.needs_scale);
        size=select_size(400,200,{false,false,100,2});check(size.width==124 && size.height==63); // Stored float ratio truncation.
        size=select_size(200,400,{false,false,100,2});check(size.width==60 && size.height==127);
        size=select_size(64,32,{},true);check(size.needs_scale);
        rejects([&]{select_size(1,1,{});});
        rejects([&]{select_size(64,32,{false,false,100,6});});
    }
    {
        const auto r=crop_rect(20,12,{10,90,25,100});
        check(r.left==2 && r.right==18 && r.bottom==3 && r.top==11);
        const auto full=crop_rect(19,13,{});check(full.right==19 && full.top==13);
        rejects([&]{crop_rect(20,12,{80,20,0,100});});
        rejects([&]{crop_rect(20,12,{0,10,0,100});});
        for(int mode:{0,1}) {
            const std::array<std::filesystem::path,2> paths{"first.tif","second.tif"};
            OrdinaryLoadOptions options;options.memory_type=mode;options.crop=CropOptions{10,90,25,100};
            const auto loaded=load_ordinary_clip(paths,options,[](const auto&) {
                ImportedFrame frame;frame.pixels.set_format(0x1909);frame.pixels.set_size(20,12);
                std::vector<std::uint8_t> bytes(240);for(unsigned i=0;i<240;++i)bytes[i]=std::uint8_t(i);
                frame.pixels.write(bytes);return frame;
            });
            check(loaded.layout().width==16 && loaded.layout().height==8 && loaded.count()==2);
            for(unsigned y=0;y<8;++y)for(unsigned x=0;x<16;++x)
                check(loaded.frame(1)[y*16+x]==(y+3)*20+x+2);
        }
    }
    {
        for(unsigned format:{0x1906u,0x1907u,0x1908u,0x1909u,0x190au}) {
            videlicet::runtime::PictureData source;source.set_format(format);source.set_size(256,1);
            const auto channels=source.pixel_size(format);std::vector<std::uint8_t> bytes(256*channels);
            for(unsigned i=0;i<256;++i) {
                bytes[i*channels]=std::uint8_t(i);
                if(format==0x1908)bytes[i*channels+3]=73;
                if(format==0x190a)bytes[i*channels+1]=73;
            }
            source.write(bytes);const auto keyed=key_on_black(source);const auto pixels=keyed.pixels();
            const auto output_channels=keyed.pixel_size(keyed.format());
            for(unsigned i=0;i<256;++i) {
                check(pixels[i*output_channels]==i);
                if(format==0x1907 || format==0x1909)check(pixels[i*output_channels+output_channels-1]==(i?255:0));
                if(format==0x1908)check(pixels[i*output_channels+3]==(i?73:0));
                if(format==0x190a)check(pixels[i*output_channels+1]==(i?0:73));
            }
            check(std::ranges::equal(source.pixels(),bytes));
        }
        const std::array<std::filesystem::path,1> paths{"key.tif"};
        for(int mode:{0,1})for(int selected=1;selected<=6;++selected) {
            const auto clip=load_ordinary_clip(paths,{mode,false,true,selected},[](const auto&) {
                ImportedFrame frame;frame.pixels.set_format(0x1908);frame.pixels.set_size(1,1);
                frame.pixels.write(std::array<std::uint8_t,4>{0,0,0,83});return frame;
            });
            constexpr unsigned expected[]{0,0x1906,0x1909,0x190a,0x1907,0x1908,0x1908};
            check(clip.layout().format==expected[selected]);
            if(selected==6)check(clip.frame(0)[3]==0);
            if(selected==1 || selected==2)check(clip.frame(0)[0]==83);
        }
    }
    {
        // Explicit source/target byte mapping table, deliberately not generic
        // luminance weights or OpenGL's white-RGB alpha expansion.
        const std::array<unsigned,5> formats{0x1906,0x1909,0x190a,0x1907,0x1908};
        const std::array<std::vector<std::uint8_t>,5> inputs{{{17},{17},{17,83},{17,39,61},{17,39,61,83}}};
        const std::array<std::array<std::vector<std::uint8_t>,5>,5> expected{{
            {{{17},{17},{17,17},{17,17,17},{17,17,17,17}}},
            {{{17},{17},{17,255},{17,17,17},{17,17,17,255}}},
            {{{83},{17},{17,83},{17,17,17},{17,17,17,83}}},
            {{{17},{17},{17,255},{17,39,61},{17,39,61,255}}},
            {{{83},{83},{17,83},{17,39,61},{17,39,61,83}}}
        }};
        for(unsigned s=0;s<5;++s)for(unsigned t=0;t<5;++t) {
            videlicet::runtime::PictureData source;source.set_format(formats[s]);source.set_size(1,1);source.write(inputs[s]);
            const auto result=convert_pixels(source,formats[t]);
            check(result.format()==formats[t] && std::ranges::equal(result.pixels(),expected[s][t]));
            check(std::ranges::equal(source.pixels(),inputs[s]));
        }
        for(int mode:{0,1}) {
            const std::array<std::filesystem::path,2> paths{"first.tif","second.tif"};unsigned index=0;
            const auto loaded=load_ordinary_clip(paths,{mode},[&](const auto&) {
                ImportedFrame frame;const unsigned s=index++==0?3:4;
                frame.pixels.set_format(formats[s]);frame.pixels.set_size(1,1);frame.pixels.write(inputs[s]);return frame;
            });
            check(loaded.layout().format==0x1907 && std::ranges::equal(loaded.frame(1),inputs[3]));
        }
    }
    for(int memory_type:{0,1})for(bool optimize_memory:{false,true})for(bool mipmaps:{false,true}) {
        std::array<std::filesystem::path,2> paths{"one.tif","two.tif"};unsigned calls=0;
        const ImageImporter importer=[&](const auto& path) {
            check(path==paths.at(calls++));ImportedFrame frame;
            frame.pixels.set_format(0x1908);frame.pixels.set_size(32,32);
            frame.pixels.write(std::vector<std::uint8_t>(4096,path==paths[0]?17:83));
            frame.diagnostics={"test notice"};return frame;
        };
        const auto clip=load_ordinary_clip(paths,{memory_type,optimize_memory,mipmaps},importer);
        check(calls==2 && clip.count()==2 && clip.layout().last_level==(optimize_memory&&mipmaps?2:0));
        check(clip.sources.size()==2 && clip.diagnostics.size()==2);
        for(auto byte:clip.frame(0))check(byte==17);for(auto byte:clip.frame(1))check(byte==83);
        rejects([&]{clip.frame(2);});
    }
    {
        std::array<std::filesystem::path,2> paths{"one.tif","two.tif"};
        unsigned calls=0;
        const ImageImporter differing=[&](const auto&) {
            ImportedFrame frame;frame.pixels.set_format(0x1908);frame.pixels.set_size(++calls==1?32:16,32);
            frame.pixels.write(std::vector<std::uint8_t>(frame.pixels.recorded_size(),0));return frame;
        };
        rejects([&]{load_ordinary_clip(paths,{},differing);});check(calls==2);
        calls=0;rejects([&]{load_ordinary_clip(paths,{2},differing);});check(calls==0);
    }
    for(unsigned format:{0x1906u,0x1909u,0x190au,0x1907u,0x1908u}) {
        videlicet::runtime::PictureData base;base.set_format(format);base.set_size(32,32);
        const auto channels=base.pixel_size(format);
        std::vector<std::uint8_t> pixels(32*32*channels);
        for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x)for(unsigned c=0;c<channels;++c)
            pixels[(y*32+x)*channels+c]=std::uint8_t((x+y)%2+c*20);
        base.write(pixels);const auto chain=generate_mips(base);
        check(chain.size()==3 && chain[1].width()==16 && chain[2].height()==8);
        for(std::size_t i=0;i<chain[1].pixels().size();++i)check(chain[1].pixels()[i]==(i%channels)*20);
        MipChainView views;for(const auto& mip:chain)views.push_back(mip.pixels());
        std::array<MipChainView,1> frames{views};
        const auto packed=ContiguousFrames::pack(32,32,format,frames);
        const auto array=ArrayFrames::pack(32,32,format,frames);
        check(std::ranges::equal(packed.frame(0),array.frame(0)) && packed.layout().last_level==2);
        base.set_size(31,15);base.write(std::vector<std::uint8_t>(31*15*channels,57));
        check(generate_mips(base).size()==1); // Either dimension below next-level minimum stops.
        base.set_size(17,17);base.write(std::vector<std::uint8_t>(17*17*channels,57));
        const auto odd=generate_mips(base);check(odd.size()==2 && odd[1].width()==8);
        for(auto value:odd[1].pixels())check(value==57);
    }
    {
        std::array<std::uint8_t,16> base{};base.fill(21);
        std::array<std::uint8_t,4> mip{};mip.fill(43);
        std::array<MipChainView,2> chains{MipChainView{base,mip},MipChainView{base,mip}};
        auto array=ArrayFrames::pack(2,2,0x1908,chains);
        check(array.count()==2 && array.stride()==20 && array.layout().last_level==1);
        base.fill(0);mip.fill(0);
        check(array.frame(0)[15]==21 && array.frame(1)[16]==43);
        rejects([&]{array.frame(2);});
        // Unlike mode 0, mode 1 advances by each mip's recorded byte count.
        std::array<std::uint8_t,5> longer{};longer.fill(99);
        chains[1]={std::span(base).first(15),longer};
        auto recorded=ArrayFrames::pack(2,2,0x1908,chains);
        check(recorded.frame(1)[14]==0 && recorded.frame(1)[15]==99);
        chains[1]={base,longer};rejects([&]{ArrayFrames::pack(2,2,0x1908,chains);});
        chains[1]={std::span(base).first(15),mip};rejects([&]{ArrayFrames::pack(2,2,0x1908,chains);});
    }
    {
        std::array<std::uint8_t,17> base{};base.fill(12);
        std::array<std::uint8_t,5> mip{};mip.fill(34);
        std::array<MipChainView,2> frames{MipChainView{base,mip},MipChainView{base,mip}};
        auto packed=ContiguousFrames::pack(2,2,0x1908,frames);
        check(packed.count()==2 && packed.stride()==20 && packed.layout().base_level_bytes==16 && packed.layout().last_level==1);
        base.fill(0);mip.fill(0);
        for(std::size_t i=0;i<2;++i) {
            check(packed.frame(i).size()==20 && packed.frame(i)[0]==12 && packed.frame(i)[15]==12 &&
                  packed.frame(i)[16]==34 && packed.frame(i)[19]==34);
        }
        rejects([&]{packed.frame(2);});
        frames[1].pop_back();rejects([&]{ContiguousFrames::pack(2,2,0x1908,frames);});
        frames[1]={std::span(base).first(15),mip};
        rejects([&]{ContiguousFrames::pack(2,2,0x1908,frames);});
        rejects([&]{ContiguousFrames::pack(0,2,0x1908,frames);});
        rejects([&]{ContiguousFrames::pack(2,2,0x1908,{});});
    }
    {
        LoadedMipLayout layout{8,4,2,128,0x1908};
        std::vector<std::uint8_t> frame(168);BlendState state;
        std::vector<std::size_t> offsets,sizes;std::vector<int> widths,heights;
        const MipUpload upload=[&](unsigned slot,int level,int w,int h,unsigned format,auto bytes) {
            check(slot==1 && level==int(offsets.size()) && format==0x1908);
            offsets.push_back(bytes.data()-frame.data());sizes.push_back(bytes.size());
            widths.push_back(w);heights.push_back(h);
        };
        display_loaded_mips(layout,frame,1,true,true,state,upload);
        check(offsets==std::vector<std::size_t>({0,128,160}) && sizes==std::vector<std::size_t>({128,32,8}));
        check(widths==std::vector<int>({8,4,2}) && heights==std::vector<int>({4,2,1}));
        check(state.ready[0] && state.ready[1]);
        state.ready={false,false};offsets.clear();
        display_loaded_mips(layout,{},1,false,true,state,{});
        check(offsets.empty() && !state.ready[0] && !state.ready[1]);
        rejects([&]{display_loaded_mips(layout,std::span(frame).first(167),1,true,true,state,upload);});
        check(offsets.empty() && !state.ready[0]);
        layout.last_level=-1;
        display_loaded_mips(layout,{},1,true,true,state,upload);
        check(offsets.empty() && state.ready[0] && state.ready[1]);
    }
    {
        LoadedFieldState field;field.ready=true;field.count=3;field.first=10;field.selection.current=10;
        std::vector<int> events;
        LoadedFieldCallbacks callbacks{[&]{events.push_back(1);},[&]{check(field.reload_state==2);events.push_back(2);},
            [&]{events.push_back(3);return 11;},[&](int relative){events.push_back(4);check(relative==1);return relative;},
            [&](int index){events.push_back(10+index);}};
        advance_loaded_field(field,1,false,0,false,callbacks);check(events.empty());
        field.selection.running=true;
        advance_loaded_field(field,2,false,0,false,callbacks);
        check(events==std::vector<int>({1,3,4,11}) && field.selection.current==11);
        events.clear();advance_loaded_field(field,3,false,0,false,callbacks);check(events==std::vector<int>({1,3}));
        events.clear();field.hold=1;field.blend.frames={0,2};field.blend.ready={true,true};
        advance_loaded_field(field,4,false,0,true,callbacks);
        check(events==std::vector<int>({1,10,12}) && field.hold==0 && field.display_slot==1);
        events.clear();field.ready=false;field.reload_enabled=true;field.reload_state=1;
        advance_loaded_field(field,54,false,0,false,callbacks);check(events.empty() && field.reload_state==1);
        advance_loaded_field(field,105,false,0,false,callbacks);check(events==std::vector<int>({2}) && field.reload_state==0);
        field.ready=true;field.reload_enabled=false;field.selection.current=10;field.selection.fraction=0;
        IndexedSelectionOptions options;options.mode=1;options.first=options.available_first=10;options.last=options.available_last=12;
        std::vector<int> shown;
        callbacks.select=[&]{return select_indexed_frame(options,field.selection);};
        callbacks.lookup=[](int relative){return relative;};
        callbacks.display=[&](int index){shown.push_back(index);};
        for(unsigned retrace=106;retrace<111;++retrace)advance_loaded_field(field,retrace,false,1,false,callbacks);
        check(shown==std::vector<int>({1,2,0,1,2}) && field.selection.current==12);
    }
    {
        BlendState slots;
        check(select_blend_pair(slots,10,20)==10 && slots.selected==1 && slots.frames[0]==-1);
        check(select_blend_pair(slots,10,20)==20 && slots.selected==0);
        check(select_blend_pair(slots,10,20)==20 && slots.selected==0); // Reuse both; preserve selection.
        check(select_blend_pair(slots,20,30)==30 && slots.selected==1);
        slots.ready={true,true};
        check(select_blend_pair(slots,40,50)==40 && slots.selected==0 && slots.frames[1]==-1);
        check(slots.ready[0] && slots.ready[1]); // Loader, not selector, manages readiness.
        slots.frames={10,10};slots.selected=0;
        check(select_blend_pair(slots,10,20)==20 && slots.selected==0); // Duplicate hit: slot one wins.
        unsigned published=0;BlendValue value{};
        const BlendPublisher sink=[&](auto update){++published;value=update;};
        slots.frames={20,10};slots.previous_percentage=0;slots.ready={true,false};
        check(!update_blend(slots,12.5f,1,BlendTarget::parameter,sink) && published==0);
        slots.ready[1]=true;
        check(update_blend(slots,12.5f,1,BlendTarget::parameter,sink));
        check(value.percentage==15.625f && value.reversed && slots.previous_percentage==15.625f);
        check(update_blend(slots,12.5f,1,BlendTarget::parameter,sink) && published==2); // Ratio compared to cached PERCENT.
        slots.previous_percentage=0;
        check(update_blend(slots,12.5f,0,BlendTarget::external,sink));
        check(value.percentage==25 && slots.previous_percentage==0);
        for(int n=0;n<=3;++n) {
            float expected=0.25f;for(int i=0;i<n;++i)expected=double(expected)*expected*(3.0-2.0*expected);
            check(update_blend(slots,12.5f,n,BlendTarget::none));
            check(slots.displayed_percentage==float(double(expected)*100));
        }
        slots.previous_percentage=0.25f;check(!update_blend(slots,12.5f,0,BlendTarget::external,sink));
        slots.frames={10,20};slots.previous_percentage=0;
        check(update_blend(slots,12.5f,0,BlendTarget::external,sink) && !value.reversed && value.percentage==75);
        FileList files;files.read("{\n'a' 10\n'b' 20\n'c' 30\n}\n",timed("10","30"),numeric);
        check(select_time_frame(files,25,false)==10 && select_time_frame(files,65,false)==20);
        BlendState times;
        check(select_time_frame(files,50,false,&times)==20);
        check(select_time_frame(files,50,false,&times)==30); // Last inclusive interval at exact boundary.
        check(times.frames[0]==30 && times.frames[1]==20);
        IndexedSelectionOptions options;options.mode=4;options.animation=12.5f;options.last=options.available_last=20;
        IndexedSelectionState state;state.displayed_position=7;
        BlendState animation;
        check(select_indexed_frame(options,state,&animation)==12);
        check(select_indexed_frame(options,state,&animation)==13);
        check(state.displayed_position==7); // Blend helper owns percentage, not the non-blend position field.
    }
    {
        IndexedSelectionOptions options;options.first=options.available_first=2;options.last=options.available_last=5;
        IndexedSelectionState state;state.current=2;state.running=true;options.speed=25;
        for(int i=0;i<3;++i)check(select_indexed_frame(options,state)==2);
        check(select_indexed_frame(options,state)==3 && state.current==2 && state.fraction==0);
        state.current=5;options.speed=100;
        check(select_indexed_frame(options,state)==-1 && !state.running);
        options.mode=1;options.speed=900;state.running=true;
        check(select_indexed_frame(options,state)==2 && state.running); // No modulo overshoot.
        state.backwards=true;state.current=2;
        check(select_indexed_frame(options,state)==5);
        options.mode=2;state.backwards=false;state.current=5;
        check(select_indexed_frame(options,state)==4 && state.backwards);
        state.current=2;check(select_indexed_frame(options,state)==3 && !state.backwards);
        options.mode=3;options.image=4;check(select_indexed_frame(options,state)==4 && state.displayed_position==4);
        options.image=1;check(select_indexed_frame(options,state)==-1);
        options.mode=4;options.animation=5.75f;
        check(select_indexed_frame(options,state)==6 && state.displayed_position==5.75f); // Native allows rounded index past last.
        options.animation=6;check(select_indexed_frame(options,state)==-1);
        options.animation=1.99f;check(select_indexed_frame(options,state)==-1);
        options.mode=2;options.first=options.last=options.available_first=options.available_last=3;
        state.current=3;state.backwards=false;options.speed=100;
        check(select_indexed_frame(options,state)==2 && state.backwards); // No invented one-frame hold.
        options.speed=0;state.fraction=0;state.current=17;
        check(select_indexed_frame(options,state)==17 && state.effective_last==3); // Early return precedes range test.
        options.speed=std::numeric_limits<float>::infinity();rejects([&]{select_indexed_frame(options,state);});
    }
    for(bool resized:{false,true})for(bool reformatted:{false,true})for(bool standalone:{false,true}) {
        auto picture=videlicet::runtime::StillPicture::create_api_image(4,4,0x1908);
        picture->original().write(std::vector<std::uint8_t>(64,11));
        const auto initial=picture->change_state().value();
        videlicet::runtime::PictureData frame;frame.set_format(reformatted?0x1907:0x1908);
        frame.set_size(resized?8:4,4);
        std::vector<std::uint8_t> bytes(frame.recorded_size(),73);frame.write(bytes);
        std::vector<std::string> events;
        FrameUpdateCallbacks callbacks;
        callbacks.object_changed=[&]{events.push_back("changed");};
        callbacks.save_and_attach=[&]{
            check(std::ranges::equal(picture->original().pixels(),bytes));events.push_back("save/attach");
        };
        callbacks.configure_texture=[&]{
            check(std::ranges::equal(picture->original().pixels(),bytes));events.push_back("configure");
            picture->texture_handles().set_handle(7,19); // Configuration can consume/redefine a handle.
        };
        update_frame(*picture,frame,standalone,callbacks);
        std::vector<std::string> expected;
        if(resized)expected.push_back("changed");if(reformatted)expected.push_back("changed");
        expected.push_back("changed");if(!standalone)expected.push_back("save/attach");expected.push_back("configure");
        if(resized || reformatted)expected.push_back("changed");
        check(events==expected);
        check(picture->change_state().value()-initial==unsigned(2*resized+2*reformatted+1+(resized||reformatted)));
        check(picture->texture_handles().must_redefine(7)==(resized||reformatted));
        const auto before=picture->change_state().value();
        rejects([&]{update_frame(*picture,frame,false,{callbacks.object_changed,{},callbacks.configure_texture});});
        check(picture->change_state().value()==before);
        // Failure after publication is not rolled back; configuration is not run.
        bool configured=false;
        rejects([&]{update_frame(*picture,frame,false,{[]{},[]{throw std::runtime_error("save failed");},[&]{configured=true;}});});
        check(!configured && std::ranges::equal(picture->original().pixels(),bytes));
    }
    for(unsigned format:{0x1906u,0x1907u,0x1908u,0x1909u,0x190au}) {
        ImportedFrame original;original.pixels.set_format(format);original.pixels.set_size(256,1);
        const auto channels=videlicet::runtime::PictureData::pixel_size(format);
        std::vector<std::uint8_t> bytes(256*channels);
        for(std::size_t i=0;i<bytes.size();++i)bytes[i]=std::uint8_t(i);
        original.pixels.write(bytes);original.diagnostics={"retained importer diagnostic"};
        unsigned calls=0;
        auto imported=import_frame("frame.tif",[&](const auto& path) {
            check(path=="frame.tif");++calls;return original;
        });
        check(calls==1 && imported.diagnostics==original.diagnostics);
        check(imported.pixels.width()==256 && imported.pixels.height()==1);
        check(imported.pixels.format()==(format==0x1906?0x1908:format));
        const auto data=imported.pixels.pixels();
        if(format==0x1906)for(unsigned i=0;i<256;++i)for(unsigned c=0;c<4;++c)check(data[i*4+c]==i);
        else check(std::ranges::equal(data,bytes));
        imported.pixels.write(std::vector<std::uint8_t>(data.size(),31));
        check(std::ranges::equal(original.pixels.pixels(),bytes));
        check(original.pixels.format()==format); // Import owns its copy.
    }
    bool called=false;
    const ImageImporter unused=[&](const auto&){called=true;return ImportedFrame{};};
    rejects([&]{import_frame("sequence.VbN",unused);});check(!called);
    rejects([&]{import_frame({},unused);});check(!called);
    rejects([&]{import_frame("frame.tif",{});});
    rejects([&]{import_tiff_frame("sequence.vbn");});
    rejects([&]{import_frame("frame.tif",[](const auto&){
        ImportedFrame blank;blank.pixels.set_format(0x1908);blank.pixels.set_size(4,4);return blank;
    });}); // Allocated but uninitialized is not imported imagery.
    calendars();instance_options();reading();inline_vln();numbered_scan();std::ofstream output;
    if(argc==2) {output.open(argv[1]);if(!output) throw std::runtime_error("cannot open oracle fixture");}
    lookup(output.is_open()?&output:nullptr);
    if(output.is_open() && !output) throw std::runtime_error("oracle fixture write failed");
    std::cout<<"imageClip file-list/time lookup tests passed\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
