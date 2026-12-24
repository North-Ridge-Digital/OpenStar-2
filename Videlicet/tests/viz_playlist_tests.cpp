#include "videlicet/viz_playlist.hpp"

#include <array>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet::viz;

namespace {
void check(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}

struct MockScene {
    std::string name;
    int references=0;
    double end=0;             // get_duration_end
    double scale=1;           // cumulative Scale_anim factor
    int shows=0,starts=0,stops=0;
    bool last_start_used_stops=true;
};

struct MockHost : PlayListHost {
    std::map<std::string,std::unique_ptr<MockScene>> database; // scene pool files
    std::map<std::string,MockScene*> loaded;
    std::array<MockScene*,13> layers{};
    bool dynamic_images=true;
    std::uint32_t now=100;
    std::vector<std::string> prints;

    MockScene& add(const std::string& name,double end=0) {
        auto& slot=database[name];
        slot=std::make_unique<MockScene>();slot->name=name;slot->end=end;
        return *slot;
    }
    PlayScene scene_for_location(const std::string& location) override {
        const auto found=database.find(location);
        if(found==database.end()) return nullptr;
        loaded[location]=found->second.get();
        return found->second.get();
    }
    bool scene_in_database(const std::string& location) override {
        return location.size()>1 && location[0]=='/' && database.count(location.substr(1));
    }
    PlayScene layer_scene(int layer) override {return layers.at(std::size_t(layer));}
    void set_layer_scene(int layer,PlayScene scene) override {layers.at(std::size_t(layer))=static_cast<MockScene*>(scene);}
    void reference(PlayScene scene,int delta) override {
        auto* s=static_cast<MockScene*>(scene);
        if(delta<0 && s->references==0) return;
        s->references+=delta;
    }
    void stage_show(PlayScene scene,double) override {++static_cast<MockScene*>(scene)->shows;}
    void stage_start(PlayScene scene,bool use_stops) override {
        auto* s=static_cast<MockScene*>(scene);++s->starts;s->last_start_used_stops=use_stops;
    }
    void stage_stop(PlayScene scene) override {++static_cast<MockScene*>(scene)->stops;}
    double stage_duration_end(PlayScene scene) override {return static_cast<MockScene*>(scene)->end;}
    void stage_time_scale(PlayScene scene,double factor) override {static_cast<MockScene*>(scene)->scale=factor;}
    bool dynamic_scene_image(const std::string& location) override {
        return dynamic_images && (location=="IMAGE*dynamic/layer1" || location=="IMAGE*dynamic/layer2");
    }
    std::uint32_t retrace_count() override {return now;}
    int refresh_rate() override {return 59;} // (int)59.94
    void print(const std::string& message) override {prints.push_back(message);}
};

using Strings=std::vector<std::string>;
PlayReply cmd(PlayList& play,const Strings& location,const std::string& verb,const Strings& args={}) {
    return play.command(location,verb,args);
}
// One engine field: the command (if any) has already run; perField follows.
void field(MockHost& host,PlayList& play) {++host.now;play.field();}

// VizConnection init + VizWindow.ScheduleScenePlayback transition branch.
void controller_init(PlayList& play) {
    cmd(play,{},"INIT");
    cmd(play,{"MODE"},"SET",{"NEXT"});
    cmd(play,{},"CLEAR");
}
void controller_take(PlayList& play,const std::string& scene,const std::string& transition,const std::string& duration) {
    cmd(play,{"MAIN_LAYER"},"SET",{"BACK"});
    cmd(play,{"SCENE","NAME"},"SET",{"SCENE*"+scene});
    cmd(play,{"SCENE","SWITCH"},"SET",{"SCENE*"+transition});
    cmd(play,{"SCENE","DURATION","ACTIVE"},"SET",{"ON"});
    cmd(play,{"SCENE","DURATION","TIME"},"SET",{duration});
    cmd(play,{},"TAKE");
}
} // namespace

int main() try {
    {
        // 470E50 prologue: before INIT, MAIN_LAYER and TAKE are dropped without an answer.
        MockHost host;PlayList play(host);
        check(cmd(play,{"MAIN_LAYER"},"SET",{"BACK"}).kind==PlayReply::Kind::none,"pre-INIT MAIN_LAYER is silent");
        check(play.main_layer()==6,"pre-INIT MAIN_LAYER does not change the layer");
        check(cmd(play,{"MODE"},"GET").text=="NEXT","constructor play mode is NEXT");
        check(cmd(play,{},"TAKE").kind==PlayReply::Kind::none && !play.ready(),"pre-INIT TAKE is silent");
        cmd(play,{},"INIT");
        check(play.ready() && play.transition_valid()==1,"INIT with dynamic layer images makes transitions valid");
        const auto layer=cmd(play,{"MAIN_LAYER"},"SET",{"BACK"});
        check(layer.kind==PlayReply::Kind::answer && layer.text=="BACK" && play.main_layer()==0,"MAIN_LAYER SET BACK answers BACK, layer 0");
        check(cmd(play,{"MAIN_LAYER"},"SET",{"MAIN"}).text=="Unknown layer MAIN","MAIN_LAYER only knows FRONT/MIDDLE/BACK");
        check(cmd(play,{"MODE"},"SET",{"X"}).kind==PlayReply::Kind::error,"MODE SET validates");
        check(cmd(play,{},"BOGUS").text=="Unknown Command 'BOGUS' for location PLAY","unknown PLAY command text");
    }
    {
        // Effect transition timing: startSwitch 46D8D0 / playListPerField 46E280 / endSwitch 46C1D0.
        MockHost host;PlayList play(host);
        auto& old_scene=host.add("show/Old",4);
        auto& new_scene=host.add("show/New",6);
        auto& wipe=host.add("transitions/Wipe",2);
        host.layers[0]=&old_scene;
        controller_init(play);
        controller_take(play,"show/New","transitions/Wipe","1");
        check(host.layers[0]==&old_scene,"TAKE only arms the switch (startSwitchCount)");
        field(host,play); // first perField after TAKE
        const auto start=host.now;
        check(host.layers[0]==&wipe,"the transition scene takes the switch layer");
        check(play.layer_image_scene(0)==&old_scene && play.layer_image_scene(1)==&new_scene,"layer1=outgoing, layer2=incoming");
        check(std::abs(wipe.scale-0.5)<1e-12,"transition stage scaled to the 1s duration (2s authored)");
        check(wipe.starts==1 && !wipe.last_start_used_stops,"transition stage Start_animation(false,false)");
        check(new_scene.shows==1 && new_scene.starts==0,"incoming scene shown at 0, not yet started");
        check(new_scene.references==1 && wipe.references==1,"playlist references incoming and transition scenes");
        check(play.true_switch_time()==63 && play.switch_count()==63,"(int)(1s*59+4)=63 fields");
        // m_fAnimationStartTime 50%: incoming stage starts once 31 fields have elapsed.
        while(host.now-start<30) field(host,play);
        check(new_scene.starts==0,"incoming stage not started before 50%");
        field(host,play);
        check(host.now-start==31 && new_scene.starts==1 && new_scene.last_start_used_stops,"incoming stage starts at int(0.5*63)=31");
        while(host.now-start<62) field(host,play);
        check(host.layers[0]==&wipe,"transition still on air one field before the end");
        field(host,play);
        check(host.now-start==63,"switch ends after 63 fields");
        check(host.layers[0]==&new_scene,"endSwitch puts the incoming scene on the main layer");
        check(wipe.stops==1 && wipe.references==0,"transition stage stopped and released");
        check(play.layer_image_scene(0)==nullptr && play.layer_image_scene(1)==nullptr,"layer images cleared");
        check(play.switch_scene()==nullptr && play.last_scene()==&new_scene && new_scene.references==1,"incoming stays referenced");
        // Next product reuses the loaded switch data (no re-scale when the duration is unchanged).
        auto& third=host.add("show/Third",3);
        controller_take(play,"show/Third","transitions/Wipe","1");
        field(host,play);
        check(host.layers[0]==&wipe && play.layer_image_scene(0)==&new_scene && play.layer_image_scene(1)==&third,"second transition");
        check(new_scene.references==0,"previous incoming scene released by setNextSceneToLayer");
        (void)third;
    }
    {
        // Missing transition scene: loadSwitchScene fails, startSwitch returns false,
        // and the product never reaches the layer.
        MockHost host;PlayList play(host);
        auto& old_scene=host.add("show/Old",4);
        host.add("show/New",6);
        host.layers[0]=&old_scene;
        controller_init(play);
        controller_take(play,"show/New","transitions/Missing","1");
        field(host,play);
        field(host,play);
        check(host.layers[0]==&old_scene,"missing transition scene aborts the switch");
    }
    {
        // Invalid dynamic images: setEffectType falls back to CUT (startScene 46D350).
        MockHost host;host.dynamic_images=false;PlayList play(host);
        auto& old_scene=host.add("show/Old",4);
        auto& new_scene=host.add("show/New",6);
        host.add("transitions/Wipe",2);
        host.layers[0]=&old_scene;
        controller_init(play);
        check(play.transition_valid()==0 && !host.prints.empty(),"missing dynamic images reported");
        controller_take(play,"show/New","transitions/Wipe","1");
        check(cmd(play,{"SCENE","SWITCH"},"GET").text=="CUT","SWITCH falls back to CUT");
        field(host,play);
        check(host.layers[0]==&new_scene,"cut: incoming scene placed on the next field");
        check(new_scene.shows==1 && new_scene.starts==1 && new_scene.last_start_used_stops,"cut: Show(0)+Start");
        check(new_scene.references==1,"cut: incoming scene referenced");
        // CLEAR (clearSceneList 46CAA0) releases the playlist's reference.
        cmd(play,{},"CLEAR");
        check(new_scene.references==0 && play.last_scene()==nullptr,"CLEAR releases the last scene");
        // CleanUp 46DF80 resets readiness; TAKE is then dropped.
        play.clean_up();
        check(!play.ready() && play.transition_valid()==0,"CleanUp resets ready and transition validity");
    }
    {
        // Parameter surface of sceneCommand 46F360.
        MockHost host;PlayList play(host);
        cmd(play,{},"INIT");
        check(cmd(play,{"SCENE","NAME"},"SET",{"SCENE*a/b"}).kind==PlayReply::Kind::none,"NAME SET silent");
        check(cmd(play,{"SCENE","NAME"},"GET").text=="a/b","removeScenePrefix strips SCENE*");
        check(cmd(play,{"SCENE","DURATION","TIME"},"GET").text=="3.000000","default switch duration 3");
        check(cmd(play,{"SCENE","DURATION","ACTIVE"},"GET").text=="OFF","default duration inactive");
        check(cmd(play,{"SCENE","DURATION","ACTIVE"},"SET",{"MAYBE"}).kind==PlayReply::Kind::error,"ACTIVE SET validates");
        check(cmd(play,{"SCENE","DURATION"},"SET",{"1"}).text=="Error location","DURATION needs TIME or ACTIVE");
    }
    std::cout<<"viz_playlist tests passed\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"viz_playlist test failure: "<<e.what()<<"\n";
    return 1;
}
