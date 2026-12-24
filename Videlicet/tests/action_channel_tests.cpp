// Director action actors (AN_ACTION / AN_CHANNEL_ACTION / AN_KEY_ACTION) on the SD unit's LOT8 UpNext scenes: the scene reader keeps the
// keys, director playback fires them (AN_DIRECTOR::set_timeline_action 437AC0 -> check_for_event 416A40) and the engine runs their commands
// (AN_KEY_ACTION::execute 448060 -> Communication::Process_Command "-1 <text>", THIS_SCENE = the scene's location).
// Arguments: <SD scene tree>; exits 77 when it is not mounted.
#include "videlicet/peak.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/viz_engine.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet;
namespace {
void require(bool ok,const std::string& what) {if(!ok) throw std::runtime_error(what);}
std::size_t director_index(const runtime::Instance& instance,const std::string& name) {
    for(std::size_t d=0;d<instance.directors().size();++d) if(instance.directors()[d].name==name) return d;
    throw std::runtime_error("director "+name+" missing");
}

void test_scene(const std::filesystem::path& file) {
    const auto peak_file=peak::load(file);
    auto scene=scene::read(peak_file,peak::parse_tags(peak_file.payload));
    runtime::Instance instance(scene);
    const auto up=director_index(instance,"UpNext");
    const auto& actions=instance.directors()[up].actions;
    require(actions.size()==1 && actions[0].name=="actions" && actions[0].keys.size()==5,"one action actor with five keys");
    const std::vector<std::string> texts{"THIS_SCENE*STAGE*DIRECTOR*Icon2 SHOW 0.0","THIS_SCENE*STAGE*DIRECTOR*Icon2 START",
        "THIS_SCENE*STAGE*DIRECTOR*Icon1 SHOW 0.0","THIS_SCENE*STAGE*DIRECTOR*Icon1 START","THIS_SCENE*STAGE*DIRECTOR*Icon2 SHOW 0.0"};
    for(std::size_t k=0;k<5;++k) require(actions[0].keys[k].text==texts[k] && actions[0].keys[k].direction==0 && actions[0].keys[k].mode==0,"key text "+std::to_string(k));
    for(std::size_t d=0;d<instance.directors().size();++d) if(d!=up) require(instance.directors()[d].actions.empty(),"only UpNext has actions");

    // START, then CONTINUE at each STOP (the controller's sequence): every key fires once, at the first field at or after its time
    const double period=1001.0/60000.0;
    instance.configure_playback(period);
    std::vector<std::pair<double,std::string>> fired;
    // the stage is shown first (scene load / the controller's SHOW), which also sets master_time_reverse = get_end()
    instance.show_director(up,0);
    instance.start_director(up,0);
    for(std::uint32_t retrace=0;retrace<400;++retrace) {
        if(!instance.playback(up).active()) instance.continue_director(up,retrace);
        instance.tick(retrace);
        for(auto& f:instance.take_fired_actions()) {
            require(f.director==up,"fired by UpNext");
            fired.emplace_back(instance.playback(up).pose_time(),f.action.text);
        }
    }
    if(fired.size()!=5) for(std::size_t i=0;i<std::min<std::size_t>(fired.size(),12);++i) std::cerr<<fired[i].first<<" "<<fired[i].second<<"\n";
    require(fired.size()==5,"five commands fired, got "+std::to_string(fired.size()));
    for(std::size_t k=0;k<5;++k) {
        require(fired[k].second==texts[k],"firing order");
        const double key=actions[0].keys[k].time;
        require(fired[k].first+0.0100001>=key && fired[k].first<key+period+0.0100001,"fired at the key's field: key "+std::to_string(key)+" pose "+std::to_string(fired[k].first));
    }
}

// The engine runs the fired commands: Icon2 is started by the action at 1.568 s, so its clock advances without any controller command for it.
void test_engine(const std::filesystem::path& file) {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_action_channel_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    std::filesystem::copy_file(file,root/"data"/"scene"/"up.peak");
    viz::EngineOptions options;options.pool=root/"data";options.config_directory=root;
    viz::Engine engine(options);
    const auto run=[&](const std::string& command) {const auto answer=engine.execute(command);return answer?*answer:std::string("(none)");};
    require(run("1 MAIN SWITCH_EXTERNAL")=="1 ","control mode");
    require(run("2 SCENE*up LOAD")=="2 1","load");
    require(run("3 REND*2 SET_OBJECT SCENE*up")=="3 ","on air");
    require(run("40 SCENE*up*STAGE SHOW 0.0")=="40 ","stage SHOW");
    require(run("4 SCENE*up*STAGE*DIRECTOR*UpNext START")=="4 ","START");
    std::uint32_t field=0;
    const auto fields=[&](int count) {for(int i=0;i<count;++i,++field) engine.field(108000u*12+field/2,0);};
    fields(200);  // the Delay pause and the stop at 1.2 s
    require(run("5 SCENE*up*STAGE*DIRECTOR*Icon2 GET_TIMELINE")=="5 0.000000","Icon2 not started before 1.568 s");
    require(run("6 SCENE*up*STAGE*DIRECTOR*UpNext CONTINUE").rfind("6 ",0)==0,"CONTINUE");
    fields(60);
    const auto icon2=run("7 SCENE*up*STAGE*DIRECTOR*Icon2 GET_TIMELINE");
    require(icon2.rfind("7 ",0)==0 && std::stod(icon2.substr(2))>0,"the action key started Icon2: "+icon2);
    std::filesystem::remove_all(root);
}

// The editors' stage playback (the timeline editor's START / CONTINUE on the render model, editor_playback) fires the keys too: the action starts Icon2 of
// the stage the editor plays, and the program model (on air or not) is not touched.
void test_editor(const std::filesystem::path& file) {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_action_channel_editor_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    std::filesystem::copy_file(file,root/"data"/"scene"/"up.peak");
    std::filesystem::copy_file(std::filesystem::path(VIDELICET_SCENE_EDIT_DATA)/"viz_cfg_sd.txt",root/"VIZ.cfg");  // the editing session reads it
    viz::EngineOptions options;options.pool=root/"data";options.config_directory=root;
    static std::uintptr_t next=900;
    options.editor_windows.open=[](std::uintptr_t,int,int) {return next++;};
    viz::Engine engine(options);
    std::uint32_t field=0;
    std::vector<std::string> out;
    const auto fields=[&](int count) {
        for(int i=0;i<count;++i,++field) {engine.field(108000u*12+field/2,0);for(auto& m:engine.take_gui_messages()) out.push_back(std::move(m));}
    };
    const auto gui=[&](const std::vector<std::string>& commands) {for(const auto& c:commands) engine.queue_gui(c);fields(int(commands.size())+1);};
    const auto answer_of=[&](int number) {
        const std::string prefix=std::to_string(number)+" ";
        for(auto it=out.rbegin();it!=out.rend();++it) if(it->rfind(prefix,0)==0) return it->substr(prefix.size());
        return std::string("(missing)");
    };
    gui({"1 EDITOR CREATE SCENE","2 EDITOR*1 WINDOW_OPEN_ON_PARENT 0x10 400 300 MAIN","3 SCENE*up LOAD","-1 EDITOR*1 SET_OBJECT SCENE*up",
         "4 SCENE*up*STAGE SHOW 0.0","5 SCENE*up*STAGE*DIRECTOR*UpNext START"});
    require(answer_of(3)=="1","load: "+answer_of(3));
    for(const auto& line:engine.take_log()) require(line.find("editing session")==std::string::npos,"the editor opened the scene: "+line);
    fields(200);
    gui({"6 SCENE*up*STAGE*DIRECTOR*Icon2 GET_TIMELINE"});
    require(answer_of(6).rfind("0.000000",0)==0,"Icon2 not started before 1.568 s: "+answer_of(6));
    gui({"7 SCENE*up*STAGE*DIRECTOR*UpNext CONTINUE"});
    fields(60);
    gui({"8 SCENE*up*STAGE*DIRECTOR*Icon2 GET_TIMELINE"});
    require(std::atof(answer_of(8).c_str())>0,"the editor's playback ran the action key that starts Icon2: "+answer_of(8));
    // the program model: nothing started there
    require(engine.execute("9 MAIN SWITCH_EXTERNAL").value_or("")=="9 ","control mode");
    const auto program=engine.execute("10 SCENE*up*STAGE*DIRECTOR*Icon2 GET_TIMELINE").value_or("(none)");
    require(program=="10 0.000000","the program model's Icon2 stays at 0: "+program);
    std::filesystem::remove_all(root);
}
}

int main(int argc,char** argv) {
    try {
        if(argc!=2) {std::cerr<<"usage: action_channel_tests <SD scene tree>\n";return 2;}
        const std::filesystem::path scenes=argv[1];
        const auto am=scenes/"domesticSD/Enhanced/LOT8/UpNextAMHQ/UpNextAMHQ.peak";
        if(!std::filesystem::exists(am)) {std::cout<<"SD scenes not mounted; skipped\n";return 77;}
        test_scene(am);
        test_scene(scenes/"domesticSD/Enhanced/LOT8/UpNext/UpNext.peak");
        test_scene(scenes/"domesticSD/Enhanced/LOT8/UpNext/UpNextBranded.peak");
        test_engine(am);
        test_editor(am);
        std::cout<<"action channels: ok\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
    return 0;
}
