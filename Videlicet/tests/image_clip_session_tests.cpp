#include "videlicet/image_clip_session.hpp"
#include "videlicet/image_clip_loader.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/still_picture.hpp"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <fstream>
#include <process.h>
#include <iostream>
#include <memory>
#include <source_location>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet;
using namespace videlicet::runtime;
using namespace videlicet::runtime::image_clip;
namespace {
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value) throw std::runtime_error("imageClip session assertion at line "+std::to_string(at.line()));
}
namespace fs=std::filesystem;
struct Shown {std::uint32_t field;int index;std::uint8_t first_byte;bool vgr;unsigned width;bool blended;float percentage;int other;};
// One imageClip on a scene-owned plugin. Frames are fake: "f<N>.tif" imports as a 4x4 RGBA
// frame filled with N, "big<N>.tif" as 8x8. The list file is real; frames need no files.
struct Fixture {
    fs::path directory;
    std::unique_ptr<Instance> instance;
    std::unique_ptr<Session> session;
    std::vector<Shown> shown;
    std::vector<std::string> log;
    std::function<bool(const fs::path&)> importable_override;
    DirectoryLister directory_listing;
    std::vector<std::string> listed_directories;
    std::uint32_t field_number=0;
    static std::atomic<int>& counter() {static std::atomic<int> value{0};return value;}

    static std::string list(const fs::path& directory,const std::vector<std::string>& names) {
        std::string text="BASE_PATH '"+directory.string()+"'\nTIME_DATA 1\n{\n";
        int minute=10;
        for(const auto& name:names) text+="'"+name+"' 2009_06_04_16:"+std::to_string(minute++)+"\n";
        return text+"}\n";
    }
    fs::path write_list(const std::string& file,const std::vector<std::string>& names) {
        const auto path=directory/file;
        std::ofstream out(path,std::ios::binary);
        out<<list(directory,names);
        return path;
    }
    fs::path write_raw(const std::string& file,const std::string& text) {
        const auto path=directory/file;
        std::ofstream out(path,std::ios::binary);
        out<<text;
        return path;
    }
    // in_container: the plugin sits on a container that owns a saved created picture ("#8409", as on every corpus clip) and
    // frames reach it through the default display path instead of a test hook.
    explicit Fixture(int memory_type=2,unsigned frames=36,const std::vector<std::string>& explicit_names={},bool in_container=false) {
        directory=fs::temp_directory_path()/("videlicet-imageclip-session-"+std::to_string(std::uint64_t(::_getpid()))+"-"+std::to_string(++counter()));
        fs::create_directories(directory);
        std::vector<std::string> names=explicit_names;
        if(names.empty()) for(unsigned i=0;i<frames;++i) names.push_back("f"+std::to_string(i)+".tif");
        const auto path=write_list("clip.vln",names);
        scene::Scene source;
        scene::FunctionPlugin plugin;plugin.name="imageClip";
        const auto u=[](unsigned v){return std::uint32_t(v);};
        plugin.parameters={
            {"imageLoadFileName",7,path.string()},{"playMode",5,u(3)},{"animPos",2,u(5)},{"m_fAnimPos",1,0.f},
            {"playBack",3,false},{"startPlay",2,u(0)},{"endPlay",2,u(35)},{"playSpeed",1,25.f},
            {"bTimeMode",3,false},{"sStartTime",7,std::string{}},{"sEndTime",7,std::string{}},{"iChangeTiming",5,u(0)},
            {"m_iFirstImage",2,u(0)},{"m_iNofImagesToLoad",2,u(36)},{"m_iGeoRef",3,true},{"m_iCropImage",3,false},
            {"m_fCropLeft",1,0.f},{"m_fCropRight",1,100.f},{"m_fCropBottom",1,0.f},{"m_fCropTop",1,100.f},
            {"m_iScaleFactorImage",3,false},{"m_iKeepUnder",5,u(0)},{"m_chBaseClipPath",7,std::string{}},
            {"m_iInternalFormat",5,u(0)},{"m_iExternalRemote",3,true},{"m_iBlendImages",3,true},{"m_iBlendImagesMode",5,u(0)},
            {"iMemoryType",5,u(unsigned(memory_type))},{"iThreadFrames",2,u(10)},{"mipMapImages",3,false},
            {"scaleImages",5,u(0)},{"m_iClipType",2,u(1)},{"bStringInit",3,false},{"sVlnCommand",7,std::string{}},
            {"TextureMap",3,false},{"bParseVln",2,u(0)}};
        if(in_container) {
            source.containers.resize(1);
            source.containers[0].texture_refs={"#8409"};
            source.containers[0].texture_state.emplace();
            plugin.container=0;
        }
        source.function_plugins={plugin};
        instance=std::make_unique<Instance>(source);
        SessionHooks hooks;
        hooks.log=[this](const std::string& message) {log.push_back(message);};
        hooks.importer=[](const fs::path& file) {
            const auto name=file.filename().string();
            const bool big=name.starts_with("big");
            const auto stem=name.substr(0,name.find('.'));
            auto begin=stem.size();while(begin>0 && std::isdigit(static_cast<unsigned char>(stem[begin-1]))) --begin;
            const auto digits=stem.substr(begin);          // the trailing number of the stem: f12, big3, seq0007
            const unsigned side=big?32:16;
            PictureData pixels;pixels.set_size(side,side);pixels.set_format(0x1908);
            pixels.write(std::vector<std::uint8_t>(std::size_t(side)*side*4,std::uint8_t(std::stoi(digits))));
            return ImportedFrame{std::move(pixels),{}};
        };
        hooks.is_importable=[this](const fs::path& file) {
            if(importable_override) return importable_override(file);
            return file.filename().string().find("missing")==std::string::npos;
        };
        hooks.list_directory=[this](const std::string& dir) {
            listed_directories.push_back(dir);
            return directory_listing?directory_listing(dir):std::vector<std::string>{};
        };
        if(!in_container) hooks.display=[this](const DisplayedFrame& frame) {
            shown.push_back({field_number,frame.index,frame.pixels.pixels().front(),frame.vgr.has_value(),frame.pixels.width(),
                             frame.blended,frame.percentage,frame.other_index});
        };
        session=std::make_unique<Session>(*instance,0,std::move(hooks));
    }
    void field(std::uint32_t number) {field_number=number;session->field(number);}
    void run(std::uint32_t first,std::uint32_t last) {for(auto f=first;f<=last;++f) field(f);}
    void animate(int value) {instance->set_function_integer(0,"animPos",value);}
    bool logged(const std::string& text) const {
        return std::any_of(log.begin(),log.end(),[&](const auto& line){return line.find(text)!=std::string::npos;});
    }
    ~Fixture() {
        std::error_code error;
        for(const auto& entry:fs::directory_iterator(directory,error)) fs::remove(entry.path(),error); // Own scratch files only.
        fs::remove(directory,error);
    }
};
}

int main() {try {
    _putenv_s("VIDELICET_IMAGECLIP_TRACE","1"); // the informational "loaded N frames" line is trace-only
    {
        // Prefix mapping: first match wins, separators and case are normalized, whole components only.
        const PathAliases aliases{{"C:\\Program Files\\TWC\\i2\\Data\\ImageCuts",fs::path("X:/cuts")},
                                  {"C:/Program Files/TWC/I2/Data",fs::path("X:/data")}};
        check(apply_path_aliases("c:\\program files\\twc\\i2\\data\\ImageCuts\\a\\b.tiff",aliases)==fs::path("X:/cuts")/"a"/"b.tiff");
        check(apply_path_aliases("C:\\Program Files\\TWC\\I2\\Data\\SampleData\\USRadar.vln",aliases)==fs::path("X:/data")/"SampleData"/"USRadar.vln");
        check(apply_path_aliases("C:\\Program Files\\TWC\\I2\\Data2\\x",aliases)==fs::path("C:\\Program Files\\TWC\\I2\\Data2\\x"));
        check(apply_path_aliases("D:\\other",aliases)==fs::path("D:\\other"));
    }
    {
        // Loading reads the list, counts importable frames and resets the play range (1000A2A0).
        Fixture f(2,6,{"f0.tif","f1.tif","missing.tif","f3.tif","f4.tif","f5.tif"});
        f.instance->set_function_integer(0,"animPos",99);
        f.session->load();
        const auto& status=f.session->status();
        check(status.loaded && status.count==5 && status.available_first==0 && status.available_last==4);
        check(f.instance->function_integer(0,"startPlay")==0 && f.instance->function_integer(0,"endPlay")==4);
        check(f.instance->function_integer(0,"animPos")==4);      // clamped to the loaded clip (1000B4A0 tail)
        check(f.logged("loaded 5 frames 16x16") && f.logged("1 of 6 listed images are missing"));
        // 10007DD0 copies the list's BASE_PATH, START_TIME and END_TIME into the parameter strings.
        check(f.instance->function_string(0,"m_chBaseClipPath")==f.directory.string());
        const auto headers=f.write_raw("headers.vln","BASE_PATH '"+f.directory.string()+"'\nSTART_TIME 2009_06_04_16:10\nEND_TIME 2009_06_04_16:30\n{\n'f1.tif'\n}\n");
        f.instance->set_function_string(0,"imageLoadFileName",headers.string());f.session->command(1);
        check(f.instance->function_string(0,"sStartTime")==std::string("2009_06_04_16:10") &&
              f.instance->function_string(0,"sEndTime")==std::string("2009_06_04_16:30") && f.session->status().count==1);
        // 1000B4A0 case 43: switching bStringInit on resets the clip.
        f.instance->set_function_bool(0,"bStringInit",true);f.session->changed("bStringInit");
        check(!f.session->status().loaded && f.session->status().count==0);
    }
    {
        // ordinary_load_options keeps rejecting m_iGeoRef; the session opts in because +72 only
        // affects image-object creation, never the pixel pipeline.
        Fixture f;
        bool rejected=false;
        try {ordinary_load_options(*f.instance,0);} catch(const std::runtime_error&) {rejected=true;}
        check(rejected);
        check(ordinary_load_options(*f.instance,0,true).memory_type==2);
    }
    {
        // Mode 2: a still selection is requested on the first field after the 2-field load hold and
        // reaches the texture iThreadFrames fields later (1000AC80), once.
        Fixture f;
        f.session->load();f.animate(5);
        f.run(1,60);
        check(f.shown.size()==1 && f.shown[0].field==13 && f.shown[0].index==5 && f.shown[0].first_byte==5);
    }
    {
        // A moving selection shows, every 10 fields, the frame requested at the previous swap.
        Fixture f;
        f.session->load();f.animate(5);
        f.run(1,19);
        for(std::uint32_t n=20;n<=70;++n) {f.animate(std::min<int>(35,int(n)-12));f.field(n);}
        check(f.shown.size()==5);
        check(f.shown[0].field==13 && f.shown[0].index==5);
        check(f.shown[1].field==30 && f.shown[1].index==8);    // requested at field 20 (animPos 8)
        check(f.shown[2].field==40 && f.shown[2].index==18);   // requested at field 30
        check(f.shown[3].field==50 && f.shown[3].index==28);   // requested at field 40
        check(f.shown[4].field==60 && f.shown[4].index==35);   // requested at field 50
    }
    {
        // A selection outside the play range (mode 3 image > last) requests nothing.
        Fixture f(2,10);
        f.session->load();f.animate(40);
        f.run(1,40);
        check(f.shown.empty());
    }
    {
        // A retrace gap above 50 fields loads and shows the selection immediately (v12).
        Fixture f;
        f.session->load();f.animate(7);
        f.run(1,2);f.field(100);
        check(f.shown.size()==1 && f.shown[0].field==100 && f.shown[0].index==7);
        f.run(101,110);
        check(f.shown.size()==2 && f.shown[1].field==110 && f.shown[1].index==7);
    }
    {
        // Continuous memory (mode 0): no worker, the selected frame is shown when it changes.
        Fixture f(0,12);
        f.session->load();f.animate(4);
        f.run(1,4);
        check(f.shown.size()==1 && f.shown[0].field==3 && f.shown[0].index==4);
        f.animate(6);f.field(5);f.field(6);
        check(f.shown.size()==2 && f.shown[1].field==5 && f.shown[1].index==6 && f.shown[1].first_byte==6);
    }
    {
        // Pushbuttons (1000B820): play sets the run flag and the position before the range; stop clears it.
        Fixture f;
        f.session->load();
        check(f.session->status().count==36);
        f.instance->set_function_integer(0,"playMode",1);
        f.session->command(2);
        check(f.session->status().running);
        f.session->command(3);
        check(!f.session->status().running);
        f.session->command(9);
        check(f.logged("pushbutton 9"));
        // init rereads the list.
        const auto second=f.write_list("second.vln",{"f0.tif","f1.tif"});
        f.instance->set_function_string(0,"imageLoadFileName",second.string());
        f.session->command(1);
        check(f.session->status().count==2 && f.instance->function_integer(0,"endPlay")==1);
    }
    {
        // Parameter changes reload only without m_iExternalRemote (1000B4A0); with it, init does.
        Fixture f;
        f.session->load();
        const auto second=f.write_list("second.vln",{"f0.tif","f1.tif","f2.tif"});
        f.instance->set_function_string(0,"imageLoadFileName",second.string());
        f.session->changed("imageLoadFileName");
        check(f.session->status().count==36);
        f.instance->set_function_bool(0,"m_iExternalRemote",false);
        f.session->changed("imageLoadFileName");
        check(f.session->status().count==3);
    }
    {
        // The controller changes parameters (m_iKeepUnder, crop, ...) and only then sends init; frames
        // requested in between still use the state the load cached (worker thread 10009BA0), so the
        // clip never sees mixed sizes.
        Fixture f;
        f.session->load();f.animate(3);
        f.instance->set_function_bool(0,"m_iCropImage",true);
        f.instance->set_function_float(0,"m_fCropRight",50.f);
        f.run(1,30);
        check(f.shown.size()==1 && f.shown[0].index==3 && f.shown[0].width==16);
        check(!f.logged("not in the same size"));
        // ...and init picks the new state up: the cropped frames are narrower.
        f.session->command(1);f.animate(4);f.run(31,60);
        check(f.shown.size()==2 && f.shown[1].index==4 && f.shown[1].width<16);
    }
    {
        // A frame whose raw size differs from the first image's is skipped and reported, not drawn.
        Fixture f(2,0,{"f0.tif","f1.tif","big2.tif","f3.tif"});
        f.session->load();f.animate(2);
        f.run(1,30);
        check(f.shown.empty() && f.logged("not in the same size"));
        f.animate(3);
        f.run(31,60);
        check(f.shown.size()==1 && f.shown[0].index==3);
    }
    {
        // A .vgr sidecar next to a frame travels with it.
        Fixture f(2,4);
        {std::ofstream out(f.directory/"f2.vgr");out<<"GEOREF_TYPE 7\nEAST -61.46\nWEST -128.70\nSOUTH 20.84\nNORTH 53.15\n";}
        f.session->load();f.animate(2);
        f.run(1,20);
        check(f.shown.size()==1 && f.shown[0].index==2 && f.shown[0].vgr);
    }
    {
        // An unreadable list leaves nothing loaded and reports why.
        Fixture f;
        f.instance->set_function_string(0,"imageLoadFileName",(f.directory/"absent.vln").string());
        f.session->load();
        check(!f.session->status().loaded && f.logged("cannot read list"));
        f.run(1,30);
        // Scene-load branch 1000BD50 (m_iGeoRef, m_iClipType, iMemoryType 2 as in this fixture): 10009E70 returned 0
        // (10007DD0: fopen failure, or a list with no entries, returns 0). The 1x1 GL_ALPHA path that follows only
        // zero-fills the buffer api__get_image_data returns, and for the container's saved empty picture that
        // pointer is null (Imagepool::reload finds no file for a created image), so the memset is skipped and
        // 100063C0 reuses the saved texture image: no pixels are written. The session must not invent a
        // transparent (or any) placeholder frame.
        check(f.shown.empty() && f.session->status().displays==0);
    }
    {
        // A controller `init` (1000B820 case 1) with a list that fails to load runs only the 10008850 reset: the
        // picture keeps whatever it showed and nothing is written over it.
        Fixture f;
        f.session->load();
        f.animate(8);
        f.run(1,40);
        check(f.session->status().loaded && !f.shown.empty());
        const auto shown_before=f.shown.size();
        f.instance->set_function_string(0,"imageLoadFileName",(f.directory/"absent.vln").string());
        f.session->command(1);
        check(!f.session->status().loaded && f.session->status().count==0);
        f.run(41,120);
        check(f.shown.size()==shown_before);
    }
    const auto key=[](int minute) {return parse_time("2009_06_04_16:"+std::string(minute<10?"0":"")+std::to_string(minute));};
    const auto timed_list=[](Fixture& f,const std::vector<std::pair<std::string,int>>& frames) {
        std::string text="BASE_PATH '"+f.directory.string()+"'\nTIME_DATA 1\n{\n";
        for(const auto& [name,minute]:frames) text+="'"+name+"' 2009_06_04_16:"+(minute<10?"0":"")+std::to_string(minute)+"\n";
        return f.write_raw("timed.vln",text+"}\n");
    };
    const auto time_mode=[&](Fixture& f,const std::vector<std::pair<std::string,int>>& frames,int first,int last,bool blend) {
        f.instance->set_function_string(0,"imageLoadFileName",timed_list(f,frames).string());
        f.instance->set_function_bool(0,"bTimeMode",true);
        f.instance->set_function_string(0,"sStartTime","2009_06_04_16:"+std::to_string(first));
        f.instance->set_function_string(0,"sEndTime","2009_06_04_16:"+std::to_string(last));
        f.instance->set_function_bool(0,"m_iBlendImages",blend);
    };
    {
        // Native key semantics (mode 2): the worker asks for the table entry whose key equals the selection, so with
        // a missing middle file animPos 4 shows f4 (the earlier compaction showed f5), and the missing key just fails.
        Fixture f(2,0,{"f0.tif","f1.tif","missing.tif","f3.tif","f4.tif","f5.tif"});
        f.session->load();f.animate(4);
        f.run(1,30);
        check(f.session->status().count==5 && f.shown.size()==1 && f.shown[0].index==4 && f.shown[0].first_byte==4);
        f.animate(2);f.run(31,70);
        check(f.shown.size()==1 && f.logged("frame 2"));
        // Memory modes keep the compact array that 100054E0 indexes by table slot: slot 4 holds the fifth importable frame.
        Fixture m(0,0,{"f0.tif","f1.tif","missing.tif","f3.tif","f4.tif","f5.tif"});
        m.session->load();m.animate(4);m.run(1,6);
        check(m.shown.size()==1 && m.shown[0].first_byte==5);
    }
    {
        // Time mode (bTimeMode): m_fAnimPos is a percentage of [sStartTime, sEndTime] (10005520: (end - start) *
        // m_fAnimPos / 100, ceil), the nearest listed time is displayed, keys are minutes and not list positions.
        Fixture f(2,0);
        time_mode(f,{{"f40.tif",10},{"f80.tif",20},{"f120.tif",30}},10,30,false);
        f.session->load();
        check(f.session->status().loaded && f.session->status().count==3);
        f.instance->set_function_float(0,"m_fAnimPos",40);               // 20 * 40 / 100 = 8 minutes in: nearer f80
        f.run(1,40);
        check(f.shown.size()==1 && f.shown[0].index==key(20) && f.shown[0].first_byte==80);
        f.instance->set_function_float(0,"m_fAnimPos",100);
        f.run(41,80);
        check(f.shown.size()==2 && f.shown[1].index==key(30) && f.shown[1].first_byte==120);
        check(f.instance->function_float(0,"m_fAnimPos")==100.f);         // not clamped to the frame range in time mode
        // iChangeTiming "On Time": the latest entry at or before the position.
        Fixture g(2,0);
        time_mode(g,{{"f40.tif",10},{"f80.tif",20},{"f120.tif",30}},10,30,false);
        g.instance->set_function_integer(0,"iChangeTiming",1);
        g.session->load();g.instance->set_function_float(0,"m_fAnimPos",40);
        g.run(1,40);
        check(g.shown.size()==1 && g.shown[0].index==key(10) && g.shown[0].first_byte==40);
        // 1000B4A0 cases 12/13: a new sStartTime re-parses the window without a reload.
        g.instance->set_function_string(0,"sStartTime","2009_06_04_16:20");g.session->changed("sStartTime");
        g.run(41,80);                                                       // 10 * 40 / 100 = 4: 16:24, f80 is at or before it
        check(g.shown.size()==2 && g.shown[1].index==key(20) && g.shown[1].first_byte==80);
        // 1000B4A0 case 13: a new sEndTime narrows the window the same way.
        Fixture w(2,0);
        time_mode(w,{{"f40.tif",10},{"f80.tif",20},{"f120.tif",30}},10,30,false);
        w.session->load();w.instance->set_function_float(0,"m_fAnimPos",100);
        w.run(1,40);
        check(w.shown.size()==1 && w.shown[0].index==key(30));
        w.instance->set_function_string(0,"sEndTime","2009_06_04_16:20");w.session->changed("sEndTime");
        w.run(41,80);
        check(w.shown.size()==2 && w.shown[1].index==key(20) && w.shown[1].first_byte==80);
        // Memory mode: slot lookup by key (100054E0).
        Fixture m(0,0);
        time_mode(m,{{"f40.tif",10},{"f80.tif",20},{"f120.tif",30}},10,30,false);
        m.session->load();m.instance->set_function_float(0,"m_fAnimPos",100);
        m.run(1,6);
        check(m.shown.size()==1 && m.shown[0].first_byte==120);
    }
    {
        // Time mode with the blend flag (every corpus clip has it): the 10006F50 bracketing pair, two texture slots
        // and the MultiTextureBlend dissolve gl_Color * mix(B, A, fBlend / 100).
        Fixture f(2,0);
        time_mode(f,{{"f40.tif",10},{"f80.tif",20},{"f120.tif",30}},10,30,true);
        f.session->load();
        check(f.session->status().blend && f.session->status().fblend==100.f);
        f.instance->set_function_float(0,"m_fAnimPos",25);                 // 5 minutes in: between f40 (10) and f80 (20)
        f.run(1,40);
        check(f.shown.size()==1 && f.shown[0].blended && f.shown[0].percentage==50.f);
        check(f.shown[0].first_byte==60 && f.shown[0].index==key(20) && f.shown[0].other==key(10));
        check(f.session->status().slot_keys[0]==key(20) && f.session->status().slot_keys[1]==key(10) && f.session->status().fblend==50.f);
        f.instance->set_function_float(0,"m_fAnimPos",75);                 // 15 minutes in: between f80 (20) and f120 (30)
        f.run(41,100);
        check(f.shown.size()>=2 && f.shown.back().blended && f.shown.back().first_byte==100 && f.shown.back().percentage==50.f);
        check(f.session->status().slot_keys[0]==key(20) && f.session->status().slot_keys[1]==key(30));
        // A position on a listed time: the dissolve is complete, slot 0 is the live frame.
        f.instance->set_function_float(0,"m_fAnimPos",50);                 // 10 minutes in: f80 exactly
        f.run(101,200);
        check(f.shown.back().first_byte==80 && f.session->status().fblend==100.f && !f.shown.back().blended);
    }
    {
        // Anim-Dissolve (playMode 4): m_fAnimPos is a frame position; with the blend flag the two neighbours dissolve
        // by the fractional part, without it the nearest frame is shown.
        Fixture f(2,0,{"f40.tif","f80.tif","f120.tif","f160.tif"});
        f.instance->set_function_integer(0,"playMode",4);
        f.instance->set_function_float(0,"m_fAnimPos",2.5f);
        f.session->load();f.instance->set_function_float(0,"m_fAnimPos",2.5f);
        f.run(1,40);
        check(f.shown.size()==1 && f.shown[0].blended && f.shown[0].percentage==50.f && f.shown[0].first_byte==140);
        check(f.shown[0].index==3 && f.shown[0].other==2);
        // 1000B4A0 case 1: leaving mode 4 resets the shader parameter to 100 %: slot 0 alone again.
        f.instance->set_function_integer(0,"playMode",3);f.instance->set_function_integer(0,"animPos",3);
        f.session->changed("playMode");
        check(f.session->status().fblend==100.f && !f.shown.back().blended && f.shown.back().first_byte==160);
        Fixture n(2,0,{"f40.tif","f80.tif","f120.tif","f160.tif"});
        n.instance->set_function_integer(0,"playMode",4);n.instance->set_function_bool(0,"m_iBlendImages",false);
        n.session->load();n.instance->set_function_float(0,"m_fAnimPos",2.5f);
        n.run(1,40);
        check(n.shown.size()==1 && !n.shown[0].blended && n.shown[0].first_byte==160 && !n.session->status().blend);  // int(2.5 + 0.5)
        // With a texture-map control (TextureMap) no blend shader is resolved: no dissolve, slot 0 only.
        Fixture t(2,0,{"f40.tif","f80.tif","f120.tif","f160.tif"});
        t.instance->set_function_integer(0,"playMode",4);t.instance->set_function_bool(0,"TextureMap",true);
        t.session->load();t.instance->set_function_float(0,"m_fAnimPos",2.5f);
        t.run(1,60);
        check(t.session->status().fblend==100.f);
        for(const auto& s:t.shown) check(!s.blended);
        // The percentage published by 10004950 uses the m_iBlendImagesMode smoothing: smoothstep once at 25 %.
        Fixture e(2,0,{"f40.tif","f80.tif","f120.tif","f160.tif"});
        e.instance->set_function_integer(0,"playMode",4);e.instance->set_function_integer(0,"m_iBlendImagesMode",1);
        e.session->load();e.instance->set_function_float(0,"m_fAnimPos",2.25f);
        e.run(1,40);
        check(e.shown.size()==1 && e.shown[0].blended && std::abs(e.shown[0].percentage-15.625f)<1e-4f);
        // mix(B, A, f): B is slot 1 (f120, key 2), A slot 0 (f160, key 3): 120 * (1 - f) + 160 * f at f = 0.15625 -> 126.
        check(e.shown[0].first_byte==126 && e.shown[0].index==3 && e.shown[0].other==2);
        // The init pushbutton (1000B820 case 1) also puts the dissolve back to 100 % outside mode 4 and time mode.
        e.instance->set_function_integer(0,"playMode",3);
        check(e.session->status().fblend!=100.f);
        e.session->command(1);
        check(e.session->status().fblend==100.f);
    }
    {
        // Mode 3 with the blend flag (all 52 corpus clips): nothing publishes a percentage, fBlend stays at the saved
        // 100 and the shader shows texture A, the frame the plugin wrote into slot 0.
        Fixture f;
        f.session->load();f.animate(5);
        f.run(1,60);
        check(f.shown.size()==1 && !f.shown[0].blended && f.shown[0].percentage==100.f);
        check(f.session->status().blend && f.session->status().fblend==100.f && f.session->status().slot_keys[0]==5 &&
              f.session->status().slot_keys[1]==-1);
    }
    {
        // Inline VLN (bStringInit + sVlnCommand, 100078B0): the text replaces the list file. The selected frame's path is
        // written over imageLoadFileName and sVlnCommand is cleared, as 10009E70 does.
        Fixture f(2,0);
        f.instance->set_function_string(0,"m_chBaseClipPath",f.directory.string());
        f.instance->set_function_bool(0,"bStringInit",true);
        f.instance->set_function_string(0,"sVlnCommand","{\n'f10.tif'\n'f20.tif'\n'f30.tif'\n}\n");
        f.session->load();
        const auto& status=f.session->status();
        check(status.loaded && status.count==3 && status.available_last==2);
        check(f.instance->function_integer(0,"startPlay")==0 && f.instance->function_integer(0,"endPlay")==2);
        check(f.instance->function_string(0,"sVlnCommand")==std::string{});
        // animPos 5 is outside 0..2: 10006F50 answers -1, the last frame (count - 1) is named.
        const auto named=*f.instance->function_string(0,"imageLoadFileName");
        check(named.find("f30.tif")!=std::string::npos && named.find(f.directory.string())==0);
        f.animate(1);f.run(1,40);
        check(f.shown.size()==1 && f.shown[0].index==1 && f.shown[0].first_byte==20);
        // A reinit with the same parameters has no command text left, so imageLoadFileName (now a plain image) takes the
        // numbered-scan route: with no directory listing it fails and clears the clip.
        f.session->command(1);
        check(!f.session->status().loaded && f.logged("no numbered images found"));
        // Entries whose file does not exist are skipped and consume no key.
        Fixture g(2,0);
        g.instance->set_function_string(0,"m_chBaseClipPath",g.directory.string());
        g.instance->set_function_bool(0,"bStringInit",true);
        g.instance->set_function_string(0,"sVlnCommand","'f1.tif'\n'missing.tif'\n'f3.tif'\n");
        g.session->load();g.animate(1);g.run(1,40);
        check(g.session->status().count==2 && g.shown.size()==1 && g.shown[0].first_byte==3);
        // Time lines in time mode: keys are the times, START_TIME/END_TIME lines rewrite sStartTime/sEndTime.
        Fixture h(2,0);
        h.instance->set_function_string(0,"m_chBaseClipPath",h.directory.string());
        h.instance->set_function_bool(0,"bStringInit",true);h.instance->set_function_bool(0,"bTimeMode",true);
        h.instance->set_function_bool(0,"m_iBlendImages",false);
        h.instance->set_function_string(0,"sVlnCommand","START_TIME 2009_06_04_16:10\nEND_TIME 2009_06_04_16:30\n'f40.tif' 2009_06_04_16:10\n'f80.tif' 2009_06_04_16:20\n'f120.tif' 2009_06_04_16:30\n");
        h.session->load();
        check(h.session->status().loaded && h.session->status().count==3);
        check(h.instance->function_string(0,"sStartTime")==std::string("2009_06_04_16:10") &&
              h.instance->function_string(0,"sEndTime")==std::string("2009_06_04_16:30"));
        // 100078B0 leaves startPlay at the earliest key, but the 1000A2A0 tail then resets it to 0 (and endPlay to count - 1).
        check(h.instance->function_integer(0,"startPlay")==0 && h.instance->function_integer(0,"endPlay")==2);
        h.instance->set_function_float(0,"m_fAnimPos",50);h.run(1,40);
        check(h.shown.size()==1 && h.shown[0].index==key(20) && h.shown[0].first_byte==80);
        // The dispatcher message 'WPRP' (1000BB10) loads the same way from a command and a base path.
        Fixture m(2,0);
        m.session->message_inline("'f7.tif'\n'f9.tif'\n",m.directory.string());
        check(m.session->status().loaded && m.session->status().count==2 &&
              m.instance->function_string(0,"m_chBaseClipPath")==m.directory.string() &&
              m.instance->function_bool(0,"bStringInit")==true);
        m.animate(1);m.run(1,40);
        check(m.shown.size()==1 && m.shown[0].first_byte==9);
        // Entries whose time does not parse have key -1 (an unused slot): they are not frames (+188 counts valid keys).
        Fixture y(2,0);
        y.instance->set_function_string(0,"m_chBaseClipPath",y.directory.string());
        y.instance->set_function_string(0,"imageLoadFileName",y.directory.string()+"/placeholder.tif");
        y.instance->set_function_bool(0,"bStringInit",true);
        y.instance->set_function_string(0,"sVlnCommand","'f40.tif' bogus\n");
        y.session->load();
        check(!y.session->status().loaded && y.session->status().count==0);
        // An empty parse result is a load that succeeded with nothing to show.
        Fixture z(2,0);
        z.instance->set_function_bool(0,"bStringInit",true);
        z.instance->set_function_string(0,"sVlnCommand","# nothing\n");
        z.session->load();
        check(!z.session->status().loaded && z.session->status().count==0);
    }
    {
        // Numbered scan (100073D0 + 1000A2A0 with +868 == 0): a single image name selects its sequence.
        Fixture f(2,0);
        f.directory_listing=[](const std::string&){return std::vector<std::string>{"seq0001.tif","seq0002.tif","SEQ0003.TIF","seq0004.tif","readme.txt"};};
        f.instance->set_function_string(0,"imageLoadFileName",f.directory.string()+"/seq0001.tif");
        f.session->load();
        check(f.session->status().loaded && f.session->status().count==4 && f.session->status().available_last==3);
        check(f.listed_directories.size()==1 && f.listed_directories[0]==f.directory.string());
        check(f.instance->function_string(0,"m_chBaseClipPath")==f.directory.string());   // thread mode: the directory becomes +108
        f.animate(2);f.run(1,40);
        check(f.shown.size()==1 && f.shown[0].index==2 && f.shown[0].first_byte==3);   // seq0003 (case-insensitive match)
        // m_iFirstImage skips by number, m_iNofImagesToLoad caps the count.
        Fixture g(2,0);
        g.directory_listing=f.directory_listing;
        g.instance->set_function_string(0,"imageLoadFileName",g.directory.string()+"/seq0001.tif");
        g.instance->set_function_integer(0,"m_iFirstImage",1);g.instance->set_function_integer(0,"m_iNofImagesToLoad",2);
        g.session->load();
        check(g.session->status().count==2);
        g.animate(1);g.run(1,40);                    // (a selection equal to the initial +884 = 0 is never requested)
        check(g.shown.size()==1 && g.shown[0].first_byte==3);   // keys 0,1 = seq0002, seq0003
        // Files that exist in the listing but do not import are left out of the table (keys stay compact).
        Fixture h(2,0);
        h.directory_listing=f.directory_listing;
        h.importable_override=[](const fs::path& file){const auto name=file.filename().string();return name!="seq0002.tif" && name.find("missing")==std::string::npos;};
        h.instance->set_function_string(0,"imageLoadFileName",h.directory.string()+"/seq0001.tif");
        h.session->load();h.animate(1);h.run(1,40);
        check(h.session->status().count==3 && h.shown.size()==1 && h.shown[0].first_byte==3);
        // A named file that does not import fails the load ("Fail to load file"); no listing or no sequence also fails.
        Fixture u(2,0);
        u.directory_listing=f.directory_listing;
        u.instance->set_function_string(0,"imageLoadFileName",u.directory.string()+"/seq0001.tif");
        u.importable_override=[](const fs::path&){return false;};
        u.session->load();
        check(!u.session->status().loaded && u.logged("Fail to load file"));
        Fixture w(2,0);
        w.instance->set_function_string(0,"imageLoadFileName",w.directory.string()+"/other.tif");
        w.session->load();
        check(!w.session->status().loaded && w.logged("no numbered images found"));
        // Names without ".vln" in any case route to the scan: ".VLN" is not a list (strstr is case sensitive).
        Fixture c(2,0);
        c.instance->set_function_string(0,"imageLoadFileName",(c.directory/"clip.VLN").string());
        c.session->load();
        check(!c.session->status().loaded && c.logged("no numbered images found"));
    }
    {
        // Scene level: the clip sits on a container with a saved created picture ("#8409", as on every corpus clip) and the
        // frames arrive through the default display path. plugins() enumerates only container-owned clips.
        Fixture scene_owned;
        check(plugins(*scene_owned.instance).empty());
        Fixture f(2,0,{"f40.tif","f80.tif","f120.tif","f160.tif"},true);
        check(plugins(*f.instance)==std::vector<std::size_t>{0});
        const auto picture=f.instance->texture_created_picture(0);
        check(picture && !picture->original().has_data());
        // Mode 3 (every corpus clip): the saved sample loop shows animPos' frame in the created picture.
        f.session->load();f.animate(2);f.run(1,40);
        check(picture->original().width()==16 && picture->original().height()==16 && picture->original().pixels()[0]==120);
        check(f.session->status().displays==1 && f.session->status().blend && f.session->status().fblend==100.f);
        // Anim-Dissolve of such a scene: both slots dissolve into the one created picture (fBlend 50 -> 140).
        Fixture g(2,0,{"f40.tif","f80.tif","f120.tif","f160.tif"},true);
        g.instance->set_function_integer(0,"playMode",4);
        const auto dissolved=g.instance->texture_created_picture(0);
        g.session->load();g.instance->set_function_float(0,"m_fAnimPos",2.5f);g.run(1,60);
        check(g.session->status().fblend==50.f && dissolved->original().pixels()[0]==140 && dissolved->original().pixels()[1]==140);
        // Back to image mode: the percentage returns to 100 and slot 0 (frame 3 = 160) is shown alone.
        g.instance->set_function_integer(0,"playMode",3);g.instance->set_function_integer(0,"animPos",3);g.session->changed("playMode");
        check(g.session->status().fblend==100.f && dissolved->original().pixels()[0]==160);
        // Time mode on a container: composite 100 between 80 (16:20) and 120 (16:30) at the 15 minute position.
        Fixture t(2,0,{},true);
        time_mode(t,{{"f40.tif",10},{"f80.tif",20},{"f120.tif",30}},10,30,true);
        t.session->load();t.instance->set_function_float(0,"m_fAnimPos",75);
        t.run(1,120);
        const auto timed=t.instance->texture_created_picture(0);
        check(timed->original().pixels()[0]==100 && t.session->status().fblend==50.f);
        // The disable switch keeps scenes on their saved empty picture.
        _putenv_s("VIDELICET_DISABLE_IMAGECLIP","1");
        check(plugins(*f.instance).empty());
        _putenv_s("VIDELICET_DISABLE_IMAGECLIP","");
    }
    std::cout<<"imageClip session tests passed\n";
    return 0;
} catch(const std::exception& error) {std::cerr<<"imageClip session test failure: "<<error.what()<<"\n";return 1;}}
