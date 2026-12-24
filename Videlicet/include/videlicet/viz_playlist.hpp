#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Viz 2.8 CVPlayList ("PLAY*" command location, g_PlayList), NEXT-mode subset
// used by the i2 controller's window transitions. See docs/TRANSITIONS.md.
namespace videlicet::viz {

using PlayScene = void*; // Opaque engine scene handle (Scenepool element).

// Engine services CVPlayList calls into.
struct PlayListHost {
    virtual ~PlayListHost()=default;
    // Scenepool get_object_for_location: loads on demand, nullptr when absent.
    virtual PlayScene scene_for_location(const std::string& location)=0;
    // Pool::Is_in_database("/"+name).
    virtual bool scene_in_database(const std::string& location)=0;
    virtual PlayScene layer_scene(int layer)=0;
    // RENDERER_BASE::set_scene(layer,scene,false) 62C940.
    virtual void set_layer_scene(int layer,PlayScene scene)=0;
    // OBJECTBASE::create_reference / delete_reference.
    virtual void reference(PlayScene scene,int delta)=0;
    virtual void stage_show(PlayScene scene,double seconds)=0;
    virtual void stage_start(PlayScene scene,bool use_stops)=0;
    virtual void stage_stop(PlayScene scene)=0;
    // AN_STAGE::get_duration_end 45D6E0.
    virtual double stage_duration_end(PlayScene scene)=0;
    // AN_STAGE::Scale_anim(0,end,0,factor,0) 45D610, as a cumulative factor on authored key times.
    virtual void stage_time_scale(PlayScene scene,double factor)=0;
    // root_get_object_for_location(IMAGE*...) yields a PICTURE with sub-scene image data.
    virtual bool dynamic_scene_image(const std::string& location)=0;
    // System::Get_Vertical_Retrace_Counter 664B20.
    virtual std::uint32_t retrace_count()=0;
    // System::Get_Vertical_Phase 664AF0, truncated: (int)(1/VID_refresh_rate).
    virtual int refresh_rate()=0;
    virtual void print(const std::string& message)=0; // VIZ_PRINT_52
};

struct PlayReply {
    enum class Kind {none,answer,error,pending} kind=Kind::none;
    std::string text;
};

class PlayList {
public:
    explicit PlayList(PlayListHost& host):host_(host) {}
    // CVPlayList::command 470E50. location excludes the leading "PLAY" field.
    PlayReply command(const std::vector<std::string>& location,const std::string& verb,
                      const std::vector<std::string>& arguments);
    // CVPlayList::perField 473C40, from Communication::Check_Command after the
    // field's command and before the renderer update.
    void field();
    // CVPlayList::CleanUp 46DF80, run by MAIN CLEANUP before the pools are cleaned.
    void clean_up();
    // Scene closed by the pool: drop every pointer to it (no reference release).
    void forget(PlayScene scene);

    // Diagnostic state.
    bool ready() const {return ready_;}
    int main_layer() const {return main_layer_;}
    unsigned transition_valid() const {return transition_valid_;}
    int switch_count() const {return switch_count_;}
    int true_switch_time() const {return true_switch_time_;}
    PlayScene switch_scene() const {return switch_scene_;}
    PlayScene last_scene() const {return last_scene_;}
    // IMAGE*dynamic/layer1 (outgoing) and layer2 (incoming) sub-scene bindings.
    PlayScene layer_image_scene(int index) const {return layer_image_[index];}

private:
    enum class Mode {list,next};
    enum class NextSwitch {none=0,now=1,freeze_first=2,freeze_second=3};
    enum class SwitchType {cut,effect};
    struct SceneData { // sceneData::reset 469150 defaults.
        std::string name,scene_name,switch_scene_name;
        float animation_start=50;
        SwitchType switch_type=SwitchType::cut;
        bool use_duration=false;
        float switch_duration=3;
        unsigned switch_on=1;
        bool start_animation=true,reset_animation=true;
        SceneData* next=nullptr;
    };
    struct SwitchData { // switchData, eTransitionTypeScene branch of addSwitcScene 469950.
        std::string name;
        float anim_length=0,orig_anim_length=0;
    };

    PlayReply sub_location(const std::vector<std::string>& location,const std::string& verb,
                           const std::vector<std::string>& arguments);
    PlayReply scene_command(const std::vector<std::string>& location,const std::string& verb,
                            const std::vector<std::string>& arguments);
    void general_init();
    void init_layer_image_data();
    void clear_scene_list();
    void start_switch_count();
    bool start_switch();
    bool start_switch_scene();
    bool load_switch_scene(const std::string& name);
    SwitchData* switch_named(const std::string& name);
    bool set_next_scene_to_layer();
    bool start_scene(SceneData& scene,bool start);
    void end_switch();
    void set_last(PlayScene scene);
    void release_last();
    static std::string clean_name(std::string name);

    PlayListHost& host_;
    bool ready_=false;
    Mode mode_=Mode::next;             // CVPlayList constructor 46CE90.
    int main_layer_=6,switch_layer_=6;
    unsigned transition_valid_=0;
    int refresh_=0;
    SceneData fixed_;                  // buildFixedScene 46DC40 ("NEXT", self-linked).
    bool have_fixed_=false;
    SceneData* current_=nullptr;
    SceneData* next_=nullptr;
    std::vector<SwitchData> switches_;
    SwitchData* current_switch_=nullptr;
    NextSwitch next_switch_=NextSwitch::none;
    int switch_mode_=0,current_switch_mode_=0;
    float switch_time_=0;
    int true_switch_time_=0,switch_count_=0,switch_stage_start_count_=0;
    std::uint32_t retrace_start_=0;
    PlayScene switch_scene_=nullptr;
    bool have_switch_reference_=false;
    PlayScene last_scene_=nullptr;
    bool have_last_reference_=false;
    bool start_stage_=false;
    bool scene_in_view_=false;
    PlayScene layer_image_[2]{};
};

} // namespace videlicet::viz
