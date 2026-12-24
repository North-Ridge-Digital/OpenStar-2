#include "videlicet/viz_playlist.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace videlicet::viz {
namespace {
PlayReply none() {return {};}
PlayReply answer(std::string text) {return {PlayReply::Kind::answer,std::move(text)};}
PlayReply error(std::string text) {return {PlayReply::Kind::error,std::move(text)};}
PlayReply pending(std::string what) {return {PlayReply::Kind::pending,std::move(what)};}
bool one_of(const std::string& value,std::initializer_list<const char*> options) {
    for(const auto* option:options) if(value==option) return true;
    return false;
}
} // namespace

// removeScenePrefix 4694D0.
std::string PlayList::clean_name(std::string name) {
    if(name.rfind("SCENE*",0)==0) name.erase(0,6);
    return name;
}

PlayReply PlayList::command(const std::vector<std::string>& location,const std::string& verb,
                            const std::vector<std::string>& arguments) {
    // 470E50 prologue: before INIT only the configuration sublocations, POST,
    // INIT and FILE are processed; everything else returns without an answer.
    if(!ready_) {
        if(!location.empty()) {
            if(!one_of(location[0],{"MODE","TRANSITION_MODE","RUN_MODE","BASE_SCENE","TRANSITION_TYPE",
                                    "TRANSITION_CONTAINER","LOOP","SEPARATOR","POST"})) return none();
        } else if(verb!="INIT" && verb!="FILE") return none();
    }
    if(!location.empty()) {
        if(location.size()>1) return scene_command(location,verb,arguments);
        return sub_location(location,verb,arguments);
    }
    if(verb=="CLEAR") {clear_scene_list();return none();} // resetImageLayers is container-type only.
    if(verb=="TAKE") {
        if(current_ && (current_->switch_on&1)) start_switch_count();
        return none();
    }
    if(verb=="START") {
        if(current_ && start_scene(*current_,true)) next_=current_->next;
        return none();
    }
    if(verb=="STOP") {if(last_scene_) host_.stage_stop(last_scene_);return none();}
    if(verb=="INIT") {general_init();return none();}
    if(verb=="CLOSE") {clear_scene_list();switches_.clear();current_switch_=nullptr;return none();}
    if(verb=="PAUSE" || verb=="RESUME") return pending("PLAY "+verb+" (auto mode)");
    if(one_of(verb,{"ADD","RESET","NEXT","PRE","FILE","LOAD","LOAD_SWITCH","LOAD_DIRECTORY","RECORD","STOP_RECORDING"}))
        return pending("PLAY "+verb+" (playlist file/list mode)");
    return error("Unknown Command '"+verb+"' for location PLAY");
}

PlayReply PlayList::sub_location(const std::vector<std::string>& location,const std::string& verb,
                                 const std::vector<std::string>& arguments) {
    const auto& sub=location[0];
    if(sub=="MODE") {
        if(verb=="SET") {
            if(arguments.empty()) return error("Missing 1 argument");
            if(arguments[0]=="LIST") {mode_=Mode::list;return none();}
            if(arguments[0]=="NEXT") {mode_=Mode::next;return none();}
            return error("Location PLAY*MODE command SET  supports LIST or NEXT");
        }
        if(verb!="GET") return error("Location PLAY*MODE supports only command GET or SET");
        return answer(mode_==Mode::list?"LIST":"NEXT");
    }
    if(sub=="MAIN_LAYER") {
        // getVizLayerInt 469420 / getLayerOtc 46B0B0; image layers exist only for BASE_SCENE.
        const auto name=[](int layer) {return layer==0?"BACK":layer==6?"MIDDLE":"FRONT";};
        if(verb=="SET") {
            if(arguments.empty()) return error("Missing 1 argument");
            const auto& value=arguments[0];
            const int layer=value=="FRONT"?12:value=="MIDDLE"?6:value=="BACK"?0:-1;
            if(layer<0) return error("Unknown layer "+value);
            switch_layer_=main_layer_=layer;
            return answer(name(layer));
        }
        if(verb=="GET") return answer(name(main_layer_));
        return error("Location PLAY*MAIN_LAYER supports only command GET or SET");
    }
    return pending("PLAY*"+sub);
}

// sceneCommand 46F360, NEXT mode: every PLAY*<x>*... addresses the fixed scene.
PlayReply PlayList::scene_command(const std::vector<std::string>& location,const std::string& verb,
                                  const std::vector<std::string>& arguments) {
    if(mode_!=Mode::next) return pending("PLAY*"+location[0]+"*"+location[1]+" (list mode)");
    if(!have_fixed_) return none();
    auto& scene=fixed_;
    const auto& part=location[1];
    if(part=="NAME") {
        if(verb=="SET") {
            if(arguments.empty()) return error("Missing 1 argument");
            scene.scene_name=clean_name(arguments[0]);
            return none();
        }
        if(verb!="GET") return error("Location PLAY*"+location[0]+"*NAME supports only command GET or SET");
        return answer(scene.scene_name);
    }
    if(part=="SWITCH") {
        if(verb=="SET") {
            if(arguments.empty()) return error("Missing 1 argument");
            // setEffectType 46A400.
            const auto effect=clean_name(arguments[0]);
            if(effect=="CUT") scene.switch_type=SwitchType::cut;
            else if(transition_valid_&3) {scene.switch_type=SwitchType::effect;scene.switch_scene_name=effect;}
            else {
                host_.print("Error : play list is not valid for transitions ( probably missing dynamic images ) using direct cut.");
                scene.switch_type=SwitchType::cut;
            }
            return none();
        }
        if(verb=="GET") return answer(scene.switch_type==SwitchType::cut?"CUT":scene.switch_scene_name);
        return pending("PLAY*"+location[0]+"*SWITCH "+verb);
    }
    if(part=="DURATION") {
        if(location.size()<3) return error("Error location");
        if(location[2]=="TIME") {
            if(verb=="SET") {
                if(arguments.empty()) return error("Missing 1 argument");
                scene.switch_duration=static_cast<float>(std::atof(arguments[0].c_str()));
                return none();
            }
            if(verb=="GET") {
                char text[64];std::snprintf(text,sizeof text,"%f",double(scene.switch_duration));
                return answer(text);
            }
            return error("Location PLAY*"+location[0]+"*DURATION*TIME supports only command GET or SET");
        }
        if(location[2]!="ACTIVE") return error("Error location");
        if(verb=="SET") {
            if(arguments.empty()) return error("Missing 1 argument");
            const auto& value=arguments[0];
            if(one_of(value,{"1","TRUE","YES","ON"})) {scene.use_duration=true;return none();}
            if(one_of(value,{"0","FALSE","NO","OFF"})) {scene.use_duration=false;return none();}
            return error("Location PLAY*"+location[0]+"*DURATION*ACTIVE Command SET needs 1/TRUE/YES/ON or 0/FALSE/NO/OFF as argument");
        }
        if(verb=="GET") return answer(scene.use_duration?"ON":"OFF");
        return error("Location PLAY*"+location[0]+"*DURATION*ACTIVE supports only command GET or SET");
    }
    return pending("PLAY*"+location[0]+"*"+part);
}

// generalInit 46E860. initBlackScene's Pool::Create black scene only feeds
// LIST-mode fades and is not created here (see docs/TRANSITIONS.md).
void PlayList::general_init() {
    if(ready_) return;
    refresh_=host_.refresh_rate();
    if(!have_fixed_) {
        // buildFixedScene 46DC40.
        fixed_=SceneData{};
        fixed_.name="NEXT";
        fixed_.next=&fixed_;
        have_fixed_=true;
        if(mode_==Mode::next) {current_=&fixed_;next_=fixed_.next;}
    }
    init_layer_image_data();
    ready_=true;
}

// initLayerImageData 46C540 / referenceDynamicImages 46C490, eTransitionTypeScene.
void PlayList::init_layer_image_data() {
    if(transition_valid_&1) return;
    layer_image_[0]=layer_image_[1]=nullptr;
    if(host_.dynamic_scene_image("IMAGE*dynamic/layer1") && host_.dynamic_scene_image("IMAGE*dynamic/layer2")) {
        transition_valid_|=1;
        return;
    }
    host_.print("Error to init dynamic images.\n       Pls check both IMAGE*dynamic/layer1  and IMAGE*dynamic/layer2 are from the correct type ( dynamic ) .");
}

// clearSceneList 46CAA0 (the LIST-mode sceneData chain is not modeled).
void PlayList::clear_scene_list() {
    if(mode_==Mode::list && next_) {current_=nullptr;next_=nullptr;}
    if(have_switch_reference_ && switch_scene_) {host_.reference(switch_scene_,-1);have_switch_reference_=false;}
    release_last();
    last_scene_=nullptr;
    switch_scene_=nullptr;
    start_stage_=false;
    scene_in_view_=false;
}

// startSwitchCount 46B360 (eTransitionTypeScene).
void PlayList::start_switch_count() {
    current_switch_mode_=switch_mode_;
    next_switch_=(current_switch_mode_&2)?NextSwitch::freeze_second
                                       :static_cast<NextSwitch>(((current_switch_mode_&1)!=0)+1);
}

void PlayList::release_last() {
    if(last_scene_ && have_last_reference_) {
        host_.reference(last_scene_,-1);
        have_last_reference_=false;
        last_scene_=nullptr;
    }
}
void PlayList::set_last(PlayScene scene) {
    last_scene_=scene;
    if(scene) {host_.reference(scene,+1);have_last_reference_=true;}
}

// startScene 46D350 + animCommand 46AB80 (eStartAnimStart when start, else the
// sceneData reset/none choice made by the caller).
bool PlayList::start_scene(SceneData& scene,bool start) {
    release_last();
    set_last(host_.scene_for_location(scene.scene_name));
    if(last_scene_) {
        host_.set_layer_scene(main_layer_,last_scene_);
        if(start) {host_.stage_show(last_scene_,0);host_.stage_start(last_scene_,true);}
        else if(scene.reset_animation) host_.stage_show(last_scene_,0);
    }
    return true;
}

PlayList::SwitchData* PlayList::switch_named(const std::string& name) {
    const auto found=std::find_if(switches_.begin(),switches_.end(),[&](const SwitchData& s){return s.name==name;});
    return found==switches_.end()?nullptr:&*found;
}

// loadSwitchScene 46B7E0 + addSwitcScene 469950.
bool PlayList::load_switch_scene(const std::string& name) {
    if(!switch_named(name) && !host_.scene_in_database("/"+name)) return false;
    auto* scene=host_.scene_for_location(name);
    if(!scene) return false;
    auto* data=switch_named(name);
    if(!data) {
        if(switches_.size()>=128) return false; // getEmptySwitchSlot 469920
        switches_.push_back({name});
        data=&switches_.back();
        current_switch_=nullptr; // vector growth may move entries
    }
    data->anim_length=data->orig_anim_length=static_cast<float>(host_.stage_duration_end(scene));
    return true;
}

// startSwitchScene 46BDA0.
bool PlayList::start_switch_scene() {
    auto* data=switch_named(next_->switch_scene_name);
    if(!data) {
        if(!load_switch_scene(next_->switch_scene_name)) return false;
        data=switch_named(next_->switch_scene_name);
        if(!data) return false;
    }
    current_switch_=data;
    switch_time_=next_->use_duration?next_->switch_duration:data->orig_anim_length;
    switch_scene_=host_.scene_for_location(data->name);
    if(!switch_scene_) return false;
    if(data->anim_length!=switch_time_) {
        // Scale_anim(0, animLength, 0, switchTime/animLength) compounds, so
        // relative to the authored keys the factor is switchTime/origLength.
        if(data->orig_anim_length>0) host_.stage_time_scale(switch_scene_,double(switch_time_)/double(data->orig_anim_length));
        else host_.print("transition scene "+data->name+" has no animation length; its stage is not scaled");
        data->anim_length=switch_time_;
    }
    return true;
}

// setNextSceneToLayer 469B30.
bool PlayList::set_next_scene_to_layer() {
    start_stage_=false;
    release_last();
    set_last(host_.scene_for_location(next_->scene_name));
    if(!last_scene_) return false;
    layer_image_[1]=last_scene_;
    if(next_->start_animation || next_->reset_animation) {
        host_.stage_show(last_scene_,0);
        if(next_->start_animation) start_stage_=true;
    }
    return true;
}

// startSwitch 46D8D0, eTransitionTypeScene and not post mode.
bool PlayList::start_switch() {
    if(switch_count_!=0) end_switch();
    retrace_start_=0;
    if(!start_switch_scene()) return false;
    auto* outgoing=host_.layer_scene(main_layer_);
    refresh_=host_.refresh_rate();
    true_switch_time_=static_cast<int>(double(switch_time_*static_cast<float>(refresh_))+4.0);
    layer_image_[0]=(current_switch_mode_&1)?nullptr:outgoing;
    if(current_switch_mode_&2) layer_image_[1]=nullptr;
    else if(!set_next_scene_to_layer()) return false;
    if(!have_switch_reference_ && switch_scene_) {host_.reference(switch_scene_,+1);have_switch_reference_=true;}
    host_.stage_start(switch_scene_,false); // startSwitchAnim 46BBF0: Start_animation(false,false)
    retrace_start_=host_.retrace_count();
    host_.set_layer_scene(switch_layer_,switch_scene_);
    switch_count_=true_switch_time_;
    switch_stage_start_count_=static_cast<int>(next_->animation_start/100.0*double(true_switch_time_));
    return true;
}

// endSwitch 46C1D0, not post mode.
void PlayList::end_switch() {
    layer_image_[0]=layer_image_[1]=nullptr;
    if(start_stage_ && last_scene_) {host_.stage_start(last_scene_,true);start_stage_=false;}
    if(host_.layer_scene(main_layer_)==switch_scene_) {
        if(last_scene_) host_.set_layer_scene(main_layer_,last_scene_);
        if(switch_scene_) host_.stage_stop(switch_scene_);
    } else {
        // The engine drops the pointer without delete_reference.
        last_scene_=nullptr;
        have_last_reference_=false;
    }
    switch_count_=0;
    if(have_switch_reference_ && switch_scene_) {host_.reference(switch_scene_,-1);have_switch_reference_=false;}
    switch_scene_=nullptr;
}

// playListPerField 46E280, NEXT-mode subset: SWITCH_ON stays COMMAND and
// TRANSITION_MODE stays 0, so the auto-end and freeze branches are unreachable.
void PlayList::field() {
    if(!ready_) return;
    current_switch_mode_=switch_mode_;
    const auto now=host_.retrace_count();
    if(next_switch_==NextSwitch::now && next_) {
        bool started=false;
        scene_in_view_=false;
        if(next_->switch_type!=SwitchType::cut && (transition_valid_&3)) {
            started=start_switch();
            scene_in_view_=false;
        } else {
            started=start_scene(*next_,next_->start_animation);
            scene_in_view_=true;
            switch_stage_start_count_=0;
            retrace_start_=now;
            switch_count_=0;
        }
        next_switch_=NextSwitch::none;
        if(started) {
            current_=next_;
            next_=current_->next;
        }
    }
    if(switch_count_!=0) {
        switch_count_=static_cast<int>(retrace_start_+static_cast<std::uint32_t>(true_switch_time_)-now);
        if(switch_count_<=true_switch_time_-switch_stage_start_count_) {
            scene_in_view_=true;
            if(last_scene_ && start_stage_ && !(current_switch_mode_&2)) {
                host_.stage_start(last_scene_,true);
                start_stage_=false;
            }
        }
        if(switch_count_<=0) end_switch();
    }
    if(current_switch_mode_==0) next_switch_=NextSwitch::none;
}

void PlayList::clean_up() {
    if(!ready_) return;
    layer_image_[0]=layer_image_[1]=nullptr;
    // Each release is guarded by reference_counter != 0 in the engine; the
    // host applies that guard.
    if(last_scene_) {host_.reference(last_scene_,-1);last_scene_=nullptr;}
    have_last_reference_=false;
    if(switch_scene_) {host_.reference(switch_scene_,-1);switch_scene_=nullptr;}
    have_switch_reference_=false;
    ready_=false;
    transition_valid_=0;
}

void PlayList::forget(PlayScene scene) {
    if(!scene) return;
    if(last_scene_==scene) {last_scene_=nullptr;have_last_reference_=false;}
    if(switch_scene_==scene) {switch_scene_=nullptr;have_switch_reference_=false;}
    for(auto& image:layer_image_) if(image==scene) image=nullptr;
}

} // namespace videlicet::viz
