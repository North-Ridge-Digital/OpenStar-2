#include <unordered_map>
#include "videlicet/viz_engine.hpp"
#include "host_desktop.hpp"
#include "editor_live_pose.hpp"  // A5b
#include "videlicet/window_clamp.hpp"
#include "videlicet/procedural_image.hpp"
#include "videlicet/image_reference.hpp"
#include "videlicet/viewport.hpp"
#include "videlicet/camera.hpp"
#include "videlicet/editor_overlay.hpp"
#include "videlicet/viz_protocol.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/system_time.hpp"
#include "videlicet/director_trigger.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/screen_size.hpp"
#include "videlicet/datapool_data.hpp"
#include "videlicet/datapool_registry.hpp"
#include "videlicet/control_dp_object.hpp"
#include "videlicet/scroller.hpp"
#include "videlicet/control_plugins.hpp"
#include "videlicet/control_object.hpp"
#include "videlicet/plugin_buttons.hpp"
#include "videlicet/scroller_data.hpp"
#include "videlicet/audio.hpp"
#include "videlicet/viz_config.hpp"
#include "videlicet/gui_config.hpp"
#include "videlicet/cfg_command.hpp"
#include "videlicet/archive.hpp"
#include "videlicet/plugin_census.hpp"
#include "videlicet/tfx_plusplus.hpp"
#include "videlicet/icon.hpp"
#include "videlicet/pool_browse.hpp"
#include "videlicet/pool_store.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/picture_icon.hpp"
#include "videlicet/picture_ops.hpp"
#include "videlicet/editor_graphics.hpp"
#include "videlicet/ifl_image.hpp"
#include "videlicet/psd_reader.hpp"
#include "videlicet/curious_image.hpp"
#include "videlicet/tga_image.hpp"
#include "videlicet/tiff_image.hpp"
#include "videlicet/cwm_basemap.hpp"
#include "videlicet/map_labels.hpp"
#include "videlicet/image_clip_session.hpp"
#include "videlicet/image_link.hpp"
#include "videlicet/magnify.hpp"
#include "videlicet/viz_playlist.hpp"
#include "videlicet/geometry_pool.hpp"
#include "videlicet/plugin_registry.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "editor_pool.hpp"

#include <algorithm>
#include <ctime>
#include <array>
#include <cctype>
#include <chrono>
#include "asset_prefetch.hpp"
#include "render_derived_cache.hpp"
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <thread>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
namespace videlicet::render {void prefetch_image_async(const std::filesystem::path& pool,const std::string& ref);void set_prewarm_geometry_only(bool on);}
#include <utility>

namespace videlicet::viz {
namespace {
constexpr std::size_t layer_count=13;
constexpr std::size_t main_layer=6;
constexpr std::size_t max_feedback_clients=30; // CommandFeedBack::addClient 546F40.
// Communication::processCommandNow 550C30 MAIN VERSION answer.
constexpr const char* engine_version="Version 2.8 pl5 Hotfix 8.3411 TWC";

std::string trim_spaces(std::string text) {
    const auto first=text.find_first_not_of(' ');
    if(first==std::string::npos) return {};
    text.erase(0,first);
    text.erase(text.find_last_not_of(' ')+1);
    return text;
}
double atof_prefix(const std::string& text) {return std::strtod(text.c_str(),nullptr);}
long atoi_prefix(const std::string& text) {return std::strtol(text.c_str(),nullptr,10);}
std::string format_double(double value) {
    char text[64];std::snprintf(text,sizeof text,"%f",value);return text;
}
std::string not_reconstructed(std::string_view what) {
    return std::string(what)+" not reconstructed in Videlicet";
}
} // namespace

struct Engine::Impl : PlayListHost {
    struct Scene {
        std::string location; // Pool location, without the "SCENE*" prefix.
        int object_id=0;
        int references=0;
        bool close_on_exit=false;
        std::unique_ptr<runtime::Instance> instance;
        std::unique_ptr<runtime::DirectorCommandContext> directors;
        std::unique_ptr<datapool::LocalDataSession> data;
        std::unique_ptr<render::TemoImageSession> temo;
        std::unique_ptr<render::CameraTextureSession> camera;
        std::unique_ptr<render::RenderSession> plain;
        int renderer_camera=-1; // RENDER_EDITOR::command SET_CAMERA: scene camera index of the on-air layer (n - 1, MULTI -> 0)
        std::unique_ptr<render::RenderSession> measure; // Scroller bounding-box queries.
        // Pool images/fonts decoded on a worker at load; taken at the first frame.
        std::unique_ptr<AssetPrefetch> prefetch;
        std::thread prewarm;             // background first-frame warmup (map overlays/derived caches)
        bool prewarm_started=false;
        ~Scene() {if(prewarm.joinable()) prewarm.join();}
        std::vector<std::unique_ptr<runtime::scroller::Session>> scrollers;
        std::map<std::size_t,runtime::control::ControlActionState> control_actions; // by plugin index
        std::map<std::size_t,runtime::control::ControlObjectState> control_objects; // by plugin index (ControlObject.evp)
        std::vector<std::unique_ptr<runtime::control::I2ScrollerSession>> i2_scrollers;
        std::vector<std::unique_ptr<runtime::image_clip::Session>> image_clips; // imageClip.evp instances
        std::vector<std::unique_ptr<runtime::image_link::Session>> image_links; // ImageLink.evp instances
        std::vector<std::unique_ptr<runtime::magnify::Session>> magnifiers; // Magnify.evp instances
        std::map<std::size_t,render::RoadLabelState> road_labels; // I2RoadLabelManager Cut/Place state by plugin index
        // Stage SOUND objects (AN_SOUND_CHANNEL) with their system numbers.
        struct Sound {
            std::size_t director=0;
            std::unique_ptr<audio::SoundTrack> track;
            int object=0,clips=0,volume=0,balance=0;
            bool reset=true; // AN_BASE::Reset before the next Animate
        };
        std::vector<Sound> sounds;
        std::map<std::size_t,int> director_objects;
        // The scene opened in an editor (EDITOR*n SET_OBJECT): its document (A2 SceneEditor) is what the Artist UI's editing commands change. `view` is the render
        // model of the edited document for the editors' windows, rebuilt when `edit_generation` moved past `view_generation`.
        std::unique_ptr<scene_edit::SceneEditor> edit;
        std::string edit_error;           // why no session could be made ("" = none attempted or fine)
        std::vector<std::uint8_t> memory_file; // a scene made by SCENE NEW (Pool::Create: `#<n>`, is_db false) has no pool file: its Peak_Scene bytes
        int edit_first=0,edit_end=0;      // the `#n` range of the session's containers [first, end)
        peak::Header edit_header;         // header of the scene file the session was made from (for the view's render model)
        // SCENETREE::found_container_iter / found_container_pointer / remember_changed (the search editor, search_editor.itk): the numbers of the containers the last TREE SEARCH found
        std::vector<std::uint32_t> found_containers;
        int found_pointer=0;
        std::uint64_t search_remembered=~std::uint64_t(0);
        std::uint64_t edit_generation=0;
        std::uint64_t saved_generation=0;   // edit_generation at the load / the last SAVE (Pool save_changed: IS_CHANGED compares the object's change counter with it)
        std::unique_ptr<runtime::Instance> view;
        std::uint64_t view_generation=~std::uint64_t(0);
        std::unique_ptr<render::RenderSession> view_session;
        std::unique_ptr<render::RenderSession> pick_session; // single-sample picking pass: its flat ids and depth are read directly
        // The edited scene's render model has its own per-field data/image/Temo sessions (the program model's run on `instance` above, not on the editors' view)
        std::unique_ptr<render::TemoImageSession> view_temo;
        std::unique_ptr<datapool::LocalDataSession> view_data;
        std::unique_ptr<runtime::DirectorCommandContext> view_directors;
        std::unique_ptr<render::RenderSession> view_measure;
        std::vector<std::unique_ptr<runtime::scroller::Session>> view_scrollers;
        // The stage playback of the editors' windows (A5): the Stage editor's timeline commands (STAGE SHOW / START / STOP / CONTINUE) move the directors of `view`, not of the
        // program model. `view_shown` is the director time of each director (restored when the view is rebuilt after an edit), `view_pose_stamp` moves whenever the pose changed
        // so that the editors' windows are drawn again, `view_playing` keeps `view` ticking every field until all its directors stopped.
        std::map<std::size_t,double> view_shown;
        std::uint64_t view_pose_stamp=0;
        bool view_playing=false;
        // One object model (docs/OBJECT_MODEL.md): the document (`edit`, opened at load) owns the containers' numbers and stored state and answers what the
        // render model does not implement; `instance` is the render model, kept in step by running the port's SETs and tree verbs on both.
        // `doc_numbers`: runtime container index -> the document's `#n`. `doc_diverged`: a step the document could not follow, its answers are off from then on.
        // `pose_order`: the runtime indices are still the document's pre order (no tree verb since the load), so the live pose can be written into the document.
        std::map<std::size_t,std::uint32_t> doc_numbers;
        bool doc_diverged=false;
        bool pose_order=true;
        std::size_t containers_at_load=0;
    };
    // OBJECTBASE system numbers ("#n"). The engine's numbers are global over
    // all object types; clients only echo numbers the engine answered with,
    // so these are allocated on first use rather than mirrored.
    enum class Kind {container,director,event_key,sound,sound_clips,sound_volume,sound_balance,sound_key,float_key};
    struct ObjectRef {
        Scene* scene=nullptr;std::size_t container=0;bool geometry=false;
        Kind kind=Kind::container;
        std::size_t index=0; // director or sound index
        double time=0;       // event key time (keys shift when others are added)
        int lane=0;          // float_key: 0 volume, 1 balance
    };
    std::map<int,ObjectRef> objects;
    std::uint32_t last_timecode=0;
    struct Delayed {std::uint64_t when=0;TimedKind kind=TimedKind::timecode;int id=0;std::string command;};
    struct Pending {std::uint64_t connection=0;std::string command;std::uint32_t address=0;};
    struct Client {std::string host;std::uint16_t port=0;bool active=true;};
    struct Report {int id=-1;std::vector<std::string> errors;};

    EngineOptions options;
    datapool::Schemas schemas;
    int datapool_extra_types=0;             // DataPool.ini Nof_Extra_Types (DataObject::i_NofExtraTypes, 0 unless the file sets it)
    std::shared_ptr<datapool::PoolRegistry> registry;
    std::vector<std::unique_ptr<Scene>> pool;          // Scenepool elements, element_close swap-removes.
    std::set<std::string> prefetched_image_refs;        // runtime data-bound image refs already queued for async decode
    std::map<std::string,std::unique_ptr<PoolStore>> pool_stores; // the file side of the five database pools (SCENE, GEOM, MATERIAL, FONT, IMAGE), see pool_store.hpp
    std::array<Scene*,layer_count> layers{};
    // RENDERER SET_OBJECT of an object that is no scene (renderbase_command 6375E0 hands root_get_object_for_location's object to set_scene 62C940 unchecked): its
    // global location, answered by GET_OBJECT; the layer has no scene to draw (the original would draw the object as a SCENE, which is undefined).
    std::array<std::string,layer_count> layer_other{};
    std::vector<Delayed> delayed;                        // Communication delayed_exection_list order.
    int command_counter=0;                               // m_iCommandCounter, (n+1)%100000.
    std::deque<Pending> incoming;
    std::deque<std::string> gui_incoming;               // the GUI's command_queue (TcpQueue on port 6999)
    std::vector<std::string> gui_outgoing;              // answers and unsolicited commands for the GUI, without the NUL
    std::vector<Reply> replies;
    std::vector<Datagram> datagrams;
    std::vector<std::string> log;
    std::vector<std::optional<Client>> clients=std::vector<std::optional<Client>>(max_feedback_clients);
    std::map<std::string,std::vector<std::size_t>> feedback_commands; // name -> client slots
    std::deque<std::string> background_todo;             // CVBackgroundLoader m_todo (locations incl. pool).
    // Loaded scenes whose pool images/fonts are still being decoded by their
    // worker; BACKGROUND END follows once that finishes (the load is complete
    // only then), checked once per field without blocking it.
    std::vector<std::string> background_finishing;
    std::map<std::string,Report> reports;                // m_reports keyed by requested location.
    bool read_ext_command=false;
    std::vector<std::uint32_t> onair_hosts;
    int send_answer=2;                                   // SEND_ANSWER ALL (inferred default; see doc).
    bool on_air=false;
    bool exit=false;
    // TRIO (Trio application hand-over); TRIO::TRIO 00697DB0 sets active 0, the button name "Trio" and hwndTrio null.
    int trio_active=0;
    std::string trio_on_air_button="Trio";
    std::vector<std::string> trio_changed_scenes;
    unsigned long trio_window=0;
    bool show_working_information=false;                 // Global::show_working_information (MAIN*GLOBAL*SHOW_INFORMATION)
    int vsdata_draw_cyctype=1, vsdata_display_rgb=0;     // Global::Global 006978D0 (MAIN*GLOBAL*VBS_DRAW_MODE / VBS_DISPLAY_MODE)
    int videoout_mode=0;                                 // Global::Global 006978D0 (MAIN*GLOBAL*VIDEOOUT_MODE: 0 INACTIVE, 1 ACTIVE, 2 FLIPPED)
    std::string on_air_message;
    std::string last_command_number;
    std::uint32_t retrace=0;
    int next_object_id=int(scene_edit::stock_startup_population())+1; // OBJECTBASE::all numbers from 1; viz.exe's startup objects come first (docs/OBJECT_MODEL.md "Numbers")
    std::unique_ptr<PlayList> playlist=std::make_unique<PlayList>(*this); // g_PlayList
    std::unique_ptr<runtime::GeometryPool> geometry_pool;                // gp_poolpool->geompool

    // Per-command response state (Communication __answer_sent, m_iRequireAnswer, command_number).
    struct Response {
        std::string number,raw;
        bool require=false,sent=false,failed=false;
        std::optional<std::string> text;
    };
    Response* current=nullptr;
    std::uint32_t current_address=0;

    audio::Mixer mixer{[this](const std::string& name){return resolve_clip(name);}};
    std::map<std::pair<std::string,int>,std::optional<int>> sound_channel_tracks;  // (scene, AUDIO channel) -> mixer track + 1 (SoundChannel::playback_track)
    audio::InputDucker ducker;
    double audio_carry=0;
    std::vector<float> audio_block;

    std::filesystem::path resolve_clip(const std::string& name) const {
        std::string normalized=name;
        for(auto& c:normalized) if(c=='/') c='\\';
        const auto lower=[](std::string s){for(auto& c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;};
        for(const auto& [from,to]:options.path_aliases) {
            std::string prefix=from;for(auto& c:prefix) if(c=='/') c='\\';
            while(!prefix.empty() && prefix.back()=='\\') prefix.pop_back();
            if(prefix.empty() || normalized.size()<prefix.size()) continue;
            if(lower(normalized.substr(0,prefix.size()))!=lower(prefix)) continue;
            if(normalized.size()>prefix.size() && normalized[prefix.size()]!='\\') continue;
            auto rest=normalized.substr(prefix.size());
            while(!rest.empty() && rest.front()=='\\') rest.erase(0,1);
            return rest.empty()?to:to/rest;
        }
        return std::filesystem::path(name);
    }
    // A path the engine reports to the UI (import / archive paths of VIZ.cfg): the same deployment mapping as for clip files, so that a unit's
    // "C:/Program Files/vizrt/viz" can be answered as a local directory and the UI never opens a directory of the machine the unit's files were copied from.
    std::string alias_text(const std::string& path) const {
        const auto lower=[](std::string s){for(auto& c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;};
        std::string normalized=path;
        for(auto& c:normalized) if(c=='\\') c='/';
        for(const auto& [from,to]:options.path_aliases) {
            std::string prefix=from;for(auto& c:prefix) if(c=='\\') c='/';
            while(!prefix.empty() && prefix.back()=='/') prefix.pop_back();
            if(prefix.empty() || normalized.size()<prefix.size()) continue;
            if(lower(normalized.substr(0,prefix.size()))!=lower(prefix)) continue;
            if(normalized.size()>prefix.size() && normalized[prefix.size()]!='/') continue;
            auto rest=normalized.substr(prefix.size());
            while(!rest.empty() && rest.front()=='/') rest.erase(0,1);
            return (rest.empty()?to:to/rest).generic_string();
        }
        return path;
    }
    bool clip_exists(const std::string& name) const {
        std::error_code error;
        return std::filesystem::is_regular_file(resolve_clip(name),error);
    }

    explicit Impl(EngineOptions o):options(std::move(o)) {
        if(options.config_directory.empty()) options.config_directory=options.pool.parent_path();
        if(!options.audio_input.empty()) {
            std::string error;
            if(auto input=audio::load_clip(options.audio_input,&error))
                mixer.set_input(std::make_shared<const audio::Clip>(audio::resample(*input,audio::output_rate)));
            else log.push_back("audio input: "+error);
        }
        std::error_code error;
        const auto& schema_directory=options.datapool_config_directory.empty()?options.config_directory:options.datapool_config_directory;
        {   // IDataHandlerImpl::init 100138C0 (DataPoolLib): "./DataPool.ini", a line starting (case-insensitively) with Nof_Extra_Types sets the number of
            // Extra_Type_<n> names DataObject / DataTable / DataArray append to their type lists (atoi of the text after the first '=')
            std::ifstream ini(schema_directory/"DataPool.ini");
            for(std::string line;std::getline(ini,line);) {
                const auto equals=line.find('=');
                if(equals==line.npos || line.size()<15) continue;
                std::string head=line.substr(0,15);
                for(auto& c:head) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                if(head=="nof_extra_types") datapool_extra_types=std::atoi(line.c_str()+equals+1);
            }
        }
        for(const auto& entry:std::filesystem::directory_iterator(schema_directory,error)) {
            if(!datapool::is_type_file(entry.path())) continue;
            std::ifstream in(entry.path(),std::ios::binary);std::ostringstream text;text<<in.rdbuf();  // readTypesTable 1000AB60: _open(_O_BINARY), CR kept
            schemas.load(text.str());
        }
        make_editors();
        if(!options.plugin_catalog.empty()) {
            try {
                std::ifstream in(options.plugin_catalog,std::ios::binary);
                if(!in) throw std::runtime_error("not readable");
                std::ostringstream text;text<<in.rdbuf();
                plugin_registry=plugins::Registry::parse(text.str());
                have_plugin_registry=true;
            } catch(const std::exception& e) {log.push_back("plugin catalog "+options.plugin_catalog.string()+": "+e.what());}
        }
        registry=std::make_shared<datapool::PoolRegistry>(false,schemas);
        if(options.wall_clock) registry->time_context()->clock=[this]{return datapool::machine_calendar(options.wall_clock());};
        if(const auto stored=runtime::viz_cfg_value(options.config_directory,"font_code"))
            if(const auto token=runtime::font_code_token(*stored)) font_code=*token;
        // ConvertCase query_font_code 10003FC0 asks MAIN*CONFIGURATION*FONT_CODE.
        case_context=std::make_shared<runtime::ConvertCaseContext>([this]{return font_code;});
    }
    // CONFIGURATION_DATA font_code as its FONT_CODE GET token; empty when VIZ.cfg
    // has no valid entry (the native GET then leaves its answer unset).
    std::string font_code;
    std::shared_ptr<runtime::ConvertCaseContext> case_context;

    // ---- answer_cb / error_cb / command_cb --------------------------------------------------
    void answer(std::string_view text) {
        if(!current) return;
        if(current->require && answer_required(current->number) && (send_answer==2 || send_answer==3) && !current->text)
            current->text=viz::answer(current->number,text);
        current->sent=true;
    }
    void fail(std::string_view message) {
        if(!current) return;
        if(current->require && answer_required(current->number) && send_answer>=1 && !current->text)
            current->text=viz::error(current->number,current->raw,message);
        log.push_back("error <"+current->raw+"> : "+std::string(message));
        current->sent=true;current->failed=true;
    }
    void pending(std::string_view what) {
        log.push_back("pending: "+std::string(what)+" <"+(current?current->raw:std::string())+">");
        // Diagnostic aid for the Artist UI bring-up (never set in tests or sweeps): VIDELICET_GUI_STUB_PENDING makes a GUI command that is not reconstructed answer
        // "0" instead of an error, so one run lists every command a UI action sends instead of stopping at the first Tcl error the error text causes.
        if(gui_origin && std::getenv("VIDELICET_GUI_STUB_PENDING")) {answer("0");return;}
        fail(not_reconstructed(what));
    }
    void feedback(std::string_view command,const std::string& message) {
        const auto found=feedback_commands.find(std::string(command));
        if(found==feedback_commands.end()) return;
        for(const auto slot:found->second) {
            if(slot>=clients.size() || !clients[slot] || !clients[slot]->active) continue;
            datagrams.push_back({clients[slot]->host,clients[slot]->port,message+std::string(1,'\0')});
        }
    }

    // ---- scene pool ---------------------------------------------------------------------------
    Scene* find_scene(std::string_view location) {
        for(auto& scene:pool) if(scene && scene->location==location) return scene.get();
        return nullptr;
    }
    // The file of a scene location: the writable save root's copy (a scene saved by SAVE / SAVE_AS / SAVE_TO_DATABASE) wins over the read only pool's.
    std::filesystem::path scene_path(const std::string& location) const {
        if(!options.save_root.empty()) {
            const auto saved=options.save_root/"scene"/(location+".peak");
            std::error_code error;
            if(std::filesystem::is_regular_file(saved,error)) return saved;
        }
        return options.pool/"scene"/(location+".peak");
    }
    Scene* load_scene(const std::string& location,std::vector<std::string>* errors=nullptr,const std::vector<std::uint8_t>* memory=nullptr) {
        if(auto* existing=find_scene(location)) return existing;
        const auto path=scene_path(location);
        const bool load_trace=std::getenv("VIDELICET_LOAD_TRACE")!=nullptr;
        std::string phases;
        auto phase_mark=std::chrono::steady_clock::now();
        const auto phase=[&](const char* name) {
            if(!load_trace) return;
            const auto now=std::chrono::steady_clock::now();
            phases+=std::string(" ")+name+"="+std::to_string(std::chrono::duration<double,std::milli>(now-phase_mark).count());
            phase_mark=std::chrono::steady_clock::now();
        };
        struct PhaseReport {
            bool on;const std::string& location;const std::string& phases;
            ~PhaseReport() {if(on) std::cerr<<"[load] "<<location<<phases<<'\n';}
        } phase_report{load_trace,location,phases};
        try {
            const auto file=memory?peak::load(std::span<const std::uint8_t>(*memory)):peak::load(path);
            phase("peak_load");
            if(file.header.kind!="Peak_Scene") throw std::runtime_error("not a scene: "+path.string());
            auto scene=std::make_unique<Scene>();
            if(memory) scene->memory_file=*memory;
            scene->location=location;
            // The scene's number, then the block its loaded objects are numbered in (stock: SCENE, its stage and cameras, then the containers in pre order)
            scene->object_id=next_object_id;
            scene->edit_first=next_object_id+1;
            next_object_id+=edit_number_range;
            scene->edit_end=next_object_id;
            auto parsed=scene::read(file,peak::parse_tags(file.payload),true); // a scene without containers (SCENE NEW) loads, as in the engine
            phase("scene_read");
            scene->instance=std::make_unique<runtime::Instance>(std::move(parsed));
            phase("instance");
            scene->instance->configure_playback(1.0/field_rate());
            scene->instance->set_field_period(1.0/field_rate());
            for(const auto& line:render::apply_cwm_basemaps(*scene->instance,options.map_directories))
                note(errors,"WARNING "+line);
            phase("cwm_basemaps");
            // CONTAINER::Load 578FF0 case 0x309: pooled geometries come from the geometry pool at load.
            if(!geometry_pool) geometry_pool=std::make_unique<runtime::GeometryPool>(options.pool);
            for(const auto& line:runtime::apply_pool_geometry_references(*scene->instance,*geometry_pool))
                note(errors,"WARNING GEOM "+line);
            phase("pool_geometry");
            scene->directors=std::make_unique<runtime::DirectorCommandContext>(*scene->instance);
            auto* directors=scene->directors.get();
            try {
                scene->data=std::make_unique<datapool::LocalDataSession>(
                    *scene->instance,datapool::Schemas{},1.0/field_rate(),true,
                    [directors](const runtime::DirectorTriggerRequest& r) {directors->dispatch(r);},
                    case_context,datapool::PoolSelection{registry,-1});
                for(const auto plugin:scene->data->unsupported_plugins())
                    note(errors,"WARNING data plugin "+scene->instance->source().function_plugins[plugin].name+" not reconstructed");
                scene->data->set_measure(tracker_measure(*scene));
                Scene* s=scene.get();
                // Data3DObject's EVEREST::send_command("-1 #<id>*GEOM SET GEOM*...").
                scene->data->set_container_command([this,s](std::size_t container,const std::string& command) {
                    execute_internal("#"+std::to_string(object_number(*s,container,false))+"*"+command);
                });
            } catch(const std::exception& e) {
                note(errors,std::string("WARNING DataPool session: ")+e.what());
            }
            phase("data_session");
            scene->temo=std::make_unique<render::TemoImageSession>(*scene->instance);
            auto* loaded=scene.get();
            pool.push_back(std::move(scene));
            phase("temo");
            // PLUGIN_INIT_FUNCTION 10007BE0 runs Scroller::init during load.
            for(const auto container:runtime::scroller::containers(*loaded->instance)) {
                try {
                    loaded->scrollers.push_back(std::make_unique<runtime::scroller::Session>(
                        *loaded->instance,container,scroller_hooks(*loaded)));
                } catch(const std::exception& e) {note(errors,std::string("WARNING Scroller init: ")+e.what());}
            }
            for(const auto plugin:runtime::control::i2_scroller_plugins(*loaded->instance))
                loaded->i2_scrollers.push_back(std::make_unique<runtime::control::I2ScrollerSession>(
                    *loaded->instance,plugin,i2_scroller_hooks(*loaded)));
            // PLUGIN_LOAD 1000BD50 runs each imageClip's load with its saved parameters.
            for(const auto plugin:runtime::image_clip::plugins(*loaded->instance)) {
                try {
                    loaded->image_clips.push_back(std::make_unique<runtime::image_clip::Session>(
                        *loaded->instance,plugin,image_clip_hooks(*loaded)));
                    loaded->image_clips.back()->load();
                } catch(const std::exception& e) {note(errors,std::string("WARNING imageClip load: ")+e.what());}
            }
            for(const auto plugin:runtime::image_link::plugins(*loaded->instance))
                loaded->image_links.push_back(std::make_unique<runtime::image_link::Session>(*loaded->instance,plugin));
            for(const auto plugin:runtime::magnify::plugins(*loaded->instance))
                loaded->magnifiers.push_back(std::make_unique<runtime::magnify::Session>(*loaded->instance,plugin));
            phase("sessions");
            if(loaded->data) loaded->data->register_new_plugins();
            phase("register_plugins");
            load_sounds(*loaded,errors);
            phase("sounds");
            register_scene_images(*loaded);
            attach_document(*loaded);
            phase("document");
            if(!std::getenv("VIDELICET_DISABLE_PREFETCH")) {
                auto refs=render::asset_refs(loaded->instance->source());
                // Runtime data/image links can override a container's texture
                // reference after the saved scene is read; prefetch those too so
                // Temo/first draw does not decode them in an on-air field.
                std::set<std::string> seen(refs.images.begin(),refs.images.end());
                for(std::size_t i=0;i<loaded->instance->source().containers.size();++i) {
                    const auto& ref=loaded->instance->texture_image(i);
                    if(ref.starts_with("IMAGE*") && seen.insert(ref).second) refs.images.push_back(ref);
                }
                loaded->prefetch=std::make_unique<AssetPrefetch>(refs,options.pool);
                phase("prefetch_start");
            }
            return loaded;
        } catch(const std::exception& e) {
            note(errors,std::string("ERROR ")+e.what());
            return nullptr;
        }
    }
    // ---- stage SOUND objects ------------------------------------------------------------------
    int register_object(ObjectRef ref) {
        const int number=next_object_id++;
        objects[number]=ref;
        return number;
    }
    void register_sound_keys(Scene& scene,std::size_t index) {
        auto& track=*scene.sounds[index].track;
        for(const auto& key:track.keys()) objects.try_emplace(key.id,ObjectRef{&scene,0,false,Kind::sound_key,index});
        for(int lane=0;lane<2;++lane)
            for(const auto& key:track.float_keys(lane?audio::SoundTrack::Lane::balance:audio::SoundTrack::Lane::volume)) {
                ObjectRef ref{&scene,0,false,Kind::float_key,index};ref.lane=lane;
                objects.try_emplace(key.id,ref);
            }
    }
    // AN_SOUND_CHANNEL actor bounds feed the owning director (45B4E0/45B5C0).
    void update_sound_bounds(Scene& scene,std::size_t index) {
        auto& sound=scene.sounds[index];
        const auto end=sound.track->animation_end();
        const auto start=sound.track->animation_start();
        scene.instance->set_extra_director_bounds(sound.director,"sound"+std::to_string(index),
            start?std::optional<std::pair<double,double>>({*start,end}):std::nullopt);
    }
    void load_sounds(Scene& scene,std::vector<std::string>* errors) {
        const auto& source=scene.instance->source();
        if(source.sound_tracks.empty()) return;
        const auto next=[this]{return next_object_id++;};
        for(const auto& s:source.sound_tracks) {
            const auto director=director_named(scene,s.director);
            if(!director) {note(errors,"WARNING SOUND track "+std::to_string(s.channel+1)+": director <"+s.director+"> not found");continue;}
            Scene::Sound sound;sound.director=*director;
            sound.track=std::make_unique<audio::SoundTrack>(s,mixer,next);
            sound.track->load(mixer);
            const auto index=scene.sounds.size();
            scene.sounds.push_back(std::move(sound));
            auto& added=scene.sounds.back();
            added.object=register_object({&scene,0,false,Kind::sound,index});
            added.clips=register_object({&scene,0,false,Kind::sound_clips,index});
            ObjectRef volume{&scene,0,false,Kind::sound_volume,index};added.volume=register_object(volume);
            ObjectRef balance{&scene,0,false,Kind::sound_balance,index};balance.lane=1;added.balance=register_object(balance);
            register_sound_keys(scene,index);
            update_sound_bounds(scene,index);
        }
        for(auto& message:mixer.take_messages()) note(errors,"WARNING "+message);
        // Director clocks were sized before the sound actors existed.
        scene.instance->configure_playback(1.0/field_rate());
    }
    // AN_FUNC_PLUGIN::Animate 440F70 case 6: a push button key that a running director meets runs the plugin's exec_action with
    // that button, which is what `FUNCTION*<plugin>*<button> INVOKE` runs (Plugin::command 607C60). The program model
    // (`instance`) and the editors' render model (`view`) each report their own; a view's events run with the view as the
    // scene's instance, silently, like the editors' playback (editor_playback).
    void run_push_buttons(Scene& scene,bool on_view) {
        auto* model=on_view?scene.view.get():scene.instance.get();
        if(!model) return;
        auto events=model->take_push_button_events();
        if(events.empty()) return;
        if(on_view) std::swap(scene.instance,scene.view);
        const bool silent=editor_stage_playback;
        if(on_view) editor_stage_playback=true;
        for(const auto& event:events) {
            const auto& plugin=scene.instance->source().function_plugins.at(event.plugin);
            if(!plugin.container) continue;  // AN_FUNC_PLUGIN of a scene-owned plugin has no director (get_director 4405F0)
            log.push_back("push button "+plugin.name+"*"+event.parameter+" at "+format_double(event.time)+": INVOKE");
            try {
                function(scene,*plugin.container,Record::split("FUNCTION*"+plugin.name+"*"+event.parameter,'*'),1,"INVOKE",Record::words(""));
            } catch(const std::exception& e) {log.push_back("push button "+plugin.name+"*"+event.parameter+": "+e.what());}
        }
        editor_stage_playback=silent;
        if(on_view) std::swap(scene.instance,scene.view);
    }
    void stop_sounds(Scene& scene) {for(auto& sound:scene.sounds) sound.track->stop_all(mixer);}
    void pause_sounds(Scene& scene,std::optional<std::size_t> director) {
        if(editor_stage_playback) return;  // the editors' playback (editor_playback) is silent
        for(auto& sound:scene.sounds) if(!director || sound.director==*director) sound.track->pause_all(mixer);
    }
    void reset_sounds(Scene& scene,std::optional<std::size_t> director) {
        if(editor_stage_playback) return;
        for(auto& sound:scene.sounds) if(!director || sound.director==*director) sound.reset=true;
    }
    int director_object(Scene& scene,std::size_t director) {
        if(const auto found=scene.director_objects.find(director);found!=scene.director_objects.end()) return found->second;
        return scene.director_objects[director]=register_object({&scene,0,false,Kind::director,director});
    }
    int event_object(Scene& scene,std::size_t director,double time) {
        for(const auto& [number,ref]:objects)
            if(ref.kind==Kind::event_key && ref.scene==&scene && ref.index==director &&
               std::fabs(float(ref.time)-float(time))<=0.0099999998) return number;
        ObjectRef ref{&scene,0,false,Kind::event_key,director};ref.time=time;
        return register_object(ref);
    }
    std::optional<std::size_t> event_index(const ObjectRef& ref) {
        const auto& events=ref.scene->instance->directors().at(ref.index).events;
        for(std::size_t k=0;k<events.size();++k)
            if(std::fabs(float(events[k].time)-float(ref.time))<=0.0099999998) return k;
        return std::nullopt;
    }
    // AN_STAGE::command 45D8F0 GET_DIRECTOR_DATA with AN_DIRECTOR 436A30/436B50,
    // AN_SOUND_CHANNEL 45B750/45B910, AN_CHANNEL_SOUND::Build_key_data 42C820,
    // AN_CHANNEL_EVENT::Build_key_data 41CFA0 and AN_CHANNEL_BASE 418AA0. Only
    // SOUND children are listed; action, device, clip and camera children
    // (and float segment/keyframe-time lists and clip wave data) are omitted.
    std::string director_data(Scene& scene) {
        auto& instance=*scene.instance;
        const auto& directors=instance.directors();
        std::string out;
        char buffer[512];
        for(std::size_t d=0;d<directors.size();++d) {
            const auto& director=directors[d];
            const auto [start,end]=instance.director_bounds(d);
            out+="{ DIRECTOR "+std::to_string(d);
            out+=end==0.0?std::string(" -1 "):" "+std::to_string(director.open?1:0)+" ";
            out+=director.name;
            if(end<=start) std::snprintf(buffer,sizeof buffer," #%d { } ",director_object(scene,d));
            else std::snprintf(buffer,sizeof buffer," #%d {%f %f } ",director_object(scene,d),start,end);
            out+=buffer;
            out+="{";
            for(const auto& key:director.events) {
                std::snprintf(buffer,sizeof buffer,"%d %f %d ",event_object(scene,d,key.time),key.time,key.value); // 41CFA0: three numbers when the parent is a director (get_object_type 41), four for an action
                out+=buffer;
            }
            out+="} ";
            std::snprintf(buffer,sizeof buffer,"{%f %f } ",double(director.start),instance.playback(d).timeline());
            out+=buffer;
            out+="} ";
            std::size_t child=0;
            for(auto& sound:scene.sounds) {
                if(sound.director!=d || !sound.track->has_animation()) continue;
                auto& track=*sound.track;
                const auto header=std::to_string(d)+"/"+std::to_string(child++);
                const auto local_start=track.animation_start();
                const auto local_end=track.animation_end();
                out+="{ SOUND "+header+" 0";
                std::snprintf(buffer,sizeof buffer," { Track %d } ",int(track.channel())+1);out+=buffer;
                if(local_end==0.0) std::snprintf(buffer,sizeof buffer,"#%d { } ",sound.object);
                else std::snprintf(buffer,sizeof buffer,"#%d {%f %f } ",sound.object,
                                   (local_start?*local_start:0.0)+director.start,local_end+director.start);
                out+=buffer;
                std::snprintf(buffer,sizeof buffer,"{} { 0.0 } #%d",director_object(scene,d));out+=buffer;
                out+=" } ";
                out+="{ SOUND_CHANNEL "+header+"/1 -1 {Clipname} ";
                const auto& keys=track.keys();
                const double clips_end=keys.empty()?0.0:keys.back().time+keys.back().duration;
                if(clips_end==0.0) std::snprintf(buffer,sizeof buffer,"#%d { } ",sound.clips);
                else std::snprintf(buffer,sizeof buffer,"#%d {%f %f } ",sound.clips,std::max(0.0,keys.front().time),clips_end);
                out+=buffer;
                out+="{";
                for(const auto& key:keys) {
                    std::snprintf(buffer,sizeof buffer,"%d %f %f %f ",key.id,key.time,double(key.start),double(key.end));out+=buffer;
                    out+=key.clipname.empty()?std::string("{} {} "):"{"+key.clipname+"} {} ";
                }
                out+="} ";
                std::snprintf(buffer,sizeof buffer,"{ 0.0 %f } #%d } ",double(director.start),sound.object);out+=buffer;
                const auto lane=[&](audio::SoundTrack::Lane which,const char* name,int number,int suffix) {
                    const auto& keys=track.float_keys(which);
                    if(keys.empty() || keys.back().time==0.0) return;
                    out+="{ FLOAT "+header+"/"+std::to_string(suffix)+" -1 {"+name+"} ";
                    std::snprintf(buffer,sizeof buffer," #%d ",number);out+=buffer;
                    out+=" {0 0 2 } ";
                    out+=" } ";
                };
                lane(audio::SoundTrack::Lane::volume,"Volume",sound.volume,2);
                lane(audio::SoundTrack::Lane::balance,"Balance",sound.balance,3);
            }
        }
        return out;
    }
    void audio_object(int number,const ObjectRef& ref,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        auto& scene=*ref.scene;
        const auto next=[this]{return next_object_id++;};
        const bool here=location.fields()<at; // no sub-location after "#n"
        const auto& field=location[at];
        switch(ref.kind) {
        case Kind::director:
            if(here) {director(scene,ref.index,verb,arguments);return;}
            pending("DIRECTOR*"+field);return;
        case Kind::event_key: {
            const auto key=event_index(ref);
            if(!key) {fail("Invalid KEY location");return;}
            auto value=scene.instance->directors()[ref.index].events[*key];
            if(field=="NAME") {
                if(verb=="SET") {value.name=arguments[0];scene.instance->set_director_event(ref.index,*key,value);return;}
                if(verb=="GET") {answer(value.name);return;}
            } else if(field=="VALUE") {
                if(verb=="SET") {
                    scene.instance->add_director_event(ref.index,value.time,std::string_view(arguments[0]));return;
                }
                if(verb=="GET") {
                    answer(value.value==0?"STOP":value.value==1?"TAG":value.value==3?"PAUSE":value.value==4?"NEXT":"NONE");return;
                }
                fail("Location VALUE need command SET or GET");return;
            } else if(field=="PAUSE_LENGTH") {
                if(verb=="SET") {value.pause_length=static_cast<float>(atof_prefix(arguments[0]));scene.instance->set_director_event(ref.index,*key,value);return;}
                if(verb=="GET") {answer(format_double(value.pause_length));return;}
                fail("Location PAUSE_LENGTH need command SET or GET");return;
            } else if(field=="DIRECTION") {
                if(verb=="SET") {
                    const auto& a=arguments[0];
                    if(a=="BOTH") value.direction=0;else if(a=="NORMAL") value.direction=1;else if(a=="REVERSE") value.direction=2;
                    else {fail("Command SET needs BOTH, NORMAL or REVERSE as arguments");return;}
                    scene.instance->set_director_event(ref.index,*key,value);return;
                }
                if(verb=="GET") {answer(value.direction==0?"BOTH":value.direction==1?"NORMAL":"REVERSE");return;}
                fail("Location MODE need command SET or GET");return;
            }
            fail("invalid command");return;
        }
        case Kind::sound:
            if(!here && field=="DATA" && verb=="GET") {answer("");return;}
            fail("Invalid command in AN_SOUND_CHANNEL");return;
        case Kind::sound_clips:
        case Kind::sound_volume:
        case Kind::sound_balance: {
            auto& track=*scene.sounds.at(ref.index).track;
            const bool clips=ref.kind==Kind::sound_clips;
            const auto lane=ref.kind==Kind::sound_balance?audio::SoundTrack::Lane::balance:audio::SoundTrack::Lane::volume;
            if(here) {
                if(verb!="ADD") {fail("invalid command");return;}
                const double time=atof_prefix(arguments[0]);
                int id=0;
                if(clips) id=track.add_key(time,mixer,next).id;
                else id=track.add_float_key(lane,time,next).id; // (I) AN_CHANNEL_FLOAT ADD answer, as AN_CHANNEL_SOUND 42C450
                register_sound_keys(scene,ref.index);
                update_sound_bounds(scene,ref.index);
                answer("#"+std::to_string(id));return;
            }
            if(field=="KEY" && location.fields()>=at+1) {
                const auto& name=location[at+1];
                const auto found=objects.find(int(atoi_prefix(name.size()>1 && name[0]=='#'?name.substr(1):name)));
                if(name.empty() || name[0]!='#' || found==objects.end() || found->second.scene!=&scene || found->second.index!=ref.index ||
                   found->second.kind!=(clips?Kind::sound_key:Kind::float_key)) {fail("Invalid KEY location");return;}
                if(location.fields()==at+1) {
                    if(verb!="DELETE") {fail("Invalid KEY incomplete");return;}
                    const bool removed=clips?track.delete_key(found->first):track.delete_float_key(lane,found->first);
                    if(removed) objects.erase(found);
                    update_sound_bounds(scene,ref.index);
                    return;
                }
                audio_object(found->first,found->second,location,at+2,verb,arguments);return;
            }
            if(clips && field=="DATA" && verb=="GET") {answer("CHANNEL DEVICE_CHANNEL 0 0 2");return;}
            pending("sound channel "+field+" "+verb);return;
        }
        case Kind::sound_key: {
            auto& track=*scene.sounds.at(ref.index).track;
            auto* key=track.key(number);
            if(!key) {fail("Invalid KEY location");return;}
            if(field=="CLIPNAME") {
                if(verb=="GET") {answer(key->clipname);return;}
                if(verb!="SET") {fail("Location CLIPNAME needs GET or SET as command");return;}
                if(!track.set_clipname(*key,arguments[0],mixer,[this](const std::string& n){return clip_exists(n);}))
                    log.push_back("ERROR : CLIP "+arguments[0]+" Not found");
                for(auto& message:mixer.take_messages()) log.push_back(message);
                update_sound_bounds(scene,ref.index);
                return;
            }
            if(field=="START" || field=="END") {
                const bool start=field=="START";
                const float current=start?key->start:key->end;
                if(verb=="GET") {answer(format_double(current));return;}
                if(verb=="SET" || verb=="ADD") {
                    const float value=static_cast<float>(atof_prefix(arguments[0]))+(verb=="ADD"?current:0.0f);
                    if(start) track.set_start(*key,value,mixer);else track.set_end(*key,value,mixer);
                    update_sound_bounds(scene,ref.index);
                    if(start && verb=="ADD") answer(format_double(key->start-current));
                    return;
                }
                fail(std::string("Location ")+(start?"START":"END")+" needs GET or SET as command");return;
            }
            if(field=="DURATION") {
                if(verb=="GET") {answer(format_double(key->duration));return;}
                fail("Location DURATION needs GET as command");return;
            }
            if(field=="DEVICE_ID" && verb=="GET") {answer("98");return;}
            if(field=="DATA" && verb=="GET") {
                char buffer[1100];
                std::snprintf(buffer,sizeof buffer,"KEYFRAME SOUND {%s} %f %d {%s} %f %f %f",key->name.c_str(),key->time,1,
                              key->clipname.c_str(),double(key->start),double(key->end),double(key->duration));
                answer(buffer);return;
            }
            if(field=="NAME") {
                if(verb=="SET") {key->name=arguments[0];return;}
                if(verb=="GET") {answer(key->name);return;}
            }
            fail("invalid command");return;
        }
        case Kind::float_key: {
            auto& track=*scene.sounds.at(ref.index).track;
            const auto lane=ref.lane?audio::SoundTrack::Lane::balance:audio::SoundTrack::Lane::volume;
            auto* key=track.float_key(lane,number);
            if(!key) {fail("Invalid KEY location");return;}
            if(field=="VALUE") {
                if(verb=="SET") {track.set_float_value(lane,*key,static_cast<float>(atof_prefix(arguments[0])));update_sound_bounds(scene,ref.index);return;}
                if(verb=="GET") {answer(format_double(key->value));return;}
                fail("Location VALUE need command SET or GET");return;
            }
            fail("invalid command");return;
        }
        case Kind::container: break;
        }
        fail("invalid Objectnumber");
    }

    void note(std::vector<std::string>* errors,std::string message) {
        log.push_back("load: "+message);
        if(errors) errors->push_back(std::move(message));
    }
    // DataObjectTracker/DataParamTracker feedback: one layout-only pass per
    // field over the scene's current state.
    datapool::MeasureFunction tracker_measure(Scene& scene) {
        Scene* s=&scene;
        // Measurement needs sizes, not pixels: the scene's measure session keeps one
        // decoded-asset set (shared with the label layout passes and scroller bounds).
        return [this,s](const std::vector<std::size_t>& containers) {
            if(!s->measure) s->measure=std::make_unique<render::RenderSession>();
            render::FrameSelection selection;selection.measure=containers;selection.readback=false;selection.measure_only=true;
            const render::FrameResources resources; // the session's own assets
            const unsigned width=options.video?options.video->width:720,height=options.video?options.video->height:480;
            auto result=s->measure->render(*s->instance,options.pool,width,height,0,selection,resources);
            return datapool::FieldMeasurements{std::move(result.measured),std::move(result.measured_parameters),std::move(result.measured_visibility)};
        };
    }
    runtime::image_clip::SessionHooks image_clip_hooks(Scene& scene) {
        runtime::image_clip::SessionHooks hooks;
        // everest_config_convert_path plus the deployment --path-alias mapping.
        hooks.convert_path=[this](std::string_view path) {return resolve_clip(std::string(path)).string();};
        Scene* s=&scene;
        hooks.log=[this,s](const std::string& message) {log.push_back("scene "+s->location+": "+message);};
        return hooks;
    }
    runtime::scroller::Hooks scroller_hooks(Scene& scene) {
        runtime::scroller::Hooks hooks;
        Scene* s=&scene;
        hooks.bounds=[this,s](std::size_t index)->std::optional<std::array<float,6>> {
            if(!s->measure) s->measure=std::make_unique<render::RenderSession>();
            render::FrameSelection selection;selection.measure={index};selection.readback=false;
            const unsigned width=options.video?options.video->width:720,height=options.video?options.video->height:480;
            const auto result=s->measure->render(*s->instance,options.pool,width,height,0,selection);
            if(const auto it=result.measured.find(index);it!=result.measured.end()) return it->second;
            return std::nullopt;
        };
        if(s->data) runtime::scroller::attach_data_session(hooks,*s->instance,*s->data,
                                                            [this](const std::string& message) {log.push_back(message);});
        hooks.execute=[this](const std::string& command) {execute_internal(command);};
        hooks.log=[this,s](const std::string& message) {log.push_back("scroller ("+s->location+"): "+message);};
        hooks.scene_location="SCENE*"+scene.location;
        return hooks;
    }
    // Every editor view also has its own Scroller geometry-plugin sessions: Scroller::init deletes the saved SrcGrp/cache children at load and inserts live element copies per field.
    runtime::scroller::Hooks view_scroller_hooks(Scene& scene) {
        runtime::scroller::Hooks hooks;
        Scene* s=&scene;
        hooks.bounds=[this,s](std::size_t index)->std::optional<std::array<float,6>> {
            if(!s->view) return std::nullopt;
            if(!s->view_measure) s->view_measure=std::make_unique<render::RenderSession>();
            render::FrameSelection selection;selection.measure={index};selection.readback=false;
            const unsigned width=options.video?options.video->width:720,height=options.video?options.video->height:480;
            const auto result=s->view_measure->render(*s->view,options.pool,width,height,0,selection);
            if(const auto it=result.measured.find(index);it!=result.measured.end()) return it->second;
            return std::nullopt;
        };
        if(s->view_data) runtime::scroller::attach_data_session(hooks,*s->view,*s->view_data,
                                                               [this,s](const std::string& message) {log.push_back("scroller ("+s->location+" editor view): "+message);});
        hooks.log=[this,s](const std::string& message) {log.push_back("scroller ("+s->location+" editor view): "+message);};
        hooks.scene_location="SCENE*"+scene.location;
        return hooks;
    }
    // EVEREST::send_command from plugins: synchronous, unnumbered, no answer.
    // Returns false when the command reported an error.
    // AN_DIRECTOR::Update 439100 -> set_timeline_action 437AC0 -> AN_KEY_ACTION::execute 448060: each command of a fired action key goes to
    // Communication::Process_Command as "-1 <command>" (on air THIS_EDITOR is RENDERER). The original runs them inside the director's Update;
    // here they run right after the scene's directors were ticked in the same field. A TASK key (mode 1) runs its raw text in a thread
    // (threadRunCommand); it runs here in turn.
    // THIS_EDITOR is "RENDERER" while gp_GLOBAL->is_on_air (MAIN ON_AIR ON, Communication 550C30), otherwise "EDITOR*1", whichever renderer fired the key.
    void run_fired_actions(Scene& scene) {
        for(const auto& fired:scene.instance->take_fired_actions())
            for(const auto& command:runtime::split_action_text(fired.action.text,fired.action.mode,"SCENE*"+scene.location,on_air?"RENDERER":"EDITOR*1"))
                run_action_command(command);
    }
    // The editors' stage playback (editor_playback) runs the render model's directors, whose Update fires their action keys the same way. The original has one
    // AN_STAGE, so the commands address the stage the editor plays: they run as the GUI's commands do here (gui_origin), which routes the scene's stage
    // commands to the document and editor_playback, i.e. to the render model (`Scene::view`); the program model is not touched.
    void run_view_fired_actions(Scene& scene) {
        if(!scene.view) return;
        for(const auto& fired:scene.view->take_fired_actions())
            for(const auto& command:runtime::split_action_text(fired.action.text,fired.action.mode,"SCENE*"+scene.location,on_air?"RENDERER":"EDITOR*1")) {
                run_action_command(command,true);
                if(!scene.view) return;  // the document changed under the command (an edit): the render model is rebuilt on demand
            }
    }
    // One command of a fired action key: a TASK key's text is an operating system command line (threadRunCommand 447CA0, EngineOptions::task_runner),
    // any other an engine command ("-1 <text>"); `gui` routes it as the GUI's commands are routed (the editors' playback).
    void run_action_command(const runtime::ActionCommand& command,bool gui=false) {
        if(command.task) {
            if(options.task_runner) {log.push_back("action key TASK <"+command.text+">: started");options.task_runner(command.text);}
            else log.push_back("action key TASK <"+command.text+">: not run (the engine has no task runner)");
            return;
        }
        auto* saved_command=current_command;const bool saved_gui=gui_origin;
        if(gui) gui_origin=true;
        const bool ok=execute_internal(command.text);
        if(gui) {current_command=saved_command;gui_origin=saved_gui;}
        if(!ok) log.push_back("action key command failed <"+command.text+">");
    }
    bool execute_internal(const std::string& command) {
        auto* saved=current;const auto saved_address=current_address;
        Response response;response.raw="-1 "+command;response.require=false;
        current=&response;
        bool ok=true;
        try {process(response.raw,response,last_timecode);ok=!response.failed;}
        catch(const std::exception& e) {log.push_back("internal command <"+command+">: "+e.what());ok=false;}
        current=saved;current_address=saved_address;
        return ok;
    }
    runtime::control::I2ScrollerHooks i2_scroller_hooks(Scene& scene) {
        runtime::control::I2ScrollerHooks hooks;
        Scene* s=&scene;
        hooks.bounds=scroller_hooks(scene).bounds;
        hooks.execute=[this](const std::string& command) {return execute_internal(command);};
        hooks.geometry_object=[this,s](std::size_t container) {return "GEOM*#"+std::to_string(object_number(*s,container,true));};
        hooks.log=[this,s](const std::string& message) {log.push_back("I2Scroller ("+s->location+"): "+message);};
        return hooks;
    }
    // ControlAction PLUGIN_CHANGED_CALLBACK 10003C50 on `input`.
    int control_action_depth=0;
    void control_action_changed(Scene& scene,std::size_t plugin) {
        const auto dispatch=runtime::control::control_action_input(scene.control_actions[plugin],*scene.instance,plugin,
                                                                  "#"+std::to_string(scene.object_id));
        if(!dispatch) return;
        if(dispatch->method!=0) {
            // do_control_action 10002510: find_parent_controlobject 10001290 starts at the
            // ControlAction's own container and walks up; the ControlObject's dispatcher
            // (0xBF509A0) defers the text until that ControlObject's next `in`.
            const auto& source=scene.instance->source();
            const auto own=source.function_plugins[plugin].container;
            std::vector<std::optional<std::size_t>> parents;
            parents.reserve(source.containers.size());
            for(const auto& c:source.containers) parents.push_back(c.parent);
            const auto owner=own?runtime::control::find_parent_control_object(parents,*own,[&](std::size_t c) {
                return container_plugin(*scene.instance,c,"ControlObject").has_value();
            }):std::nullopt;
            if(!owner) {log.push_back("ERROR: cannot find parent container with ControlObject.");return;}
            const auto object=*container_plugin(*scene.instance,*owner,"ControlObject");
            auto& state=scene.control_objects[object];
            refresh_control_object(scene,object,state);
            for(const auto& action:dispatch->actions) runtime::control::control_object_defer(state,action);
            return;
        }
        // Actions may SET other ControlAction inputs; the original recurses without a limit.
        if(control_action_depth>=64) {log.push_back("ControlAction: recursion limit reached");return;}
        ++control_action_depth;
        for(const auto& action:dispatch->actions) {
            // vizutil::execute 10004910: EVEREST::send_command("0 "+action).
            if(!execute_internal(action)) log.push_back("ControlAction action failed <"+action+">");
        }
        --control_action_depth;
    }
    int object_number(Scene& scene,std::size_t container,bool geometry) {
        for(const auto& [number,ref]:objects)
            if(ref.scene==&scene && ref.container==container && ref.geometry==geometry) return number;
        // a loaded container's geometry: the number the document gave it (stock's construction order, docs/OBJECT_MODEL.md "Numbers")
        if(geometry && scene.edit && !scene.doc_diverged) {
            const auto doc=scene.doc_numbers.find(container);
            if(doc!=scene.doc_numbers.end()) {
                const auto own=scene.edit->geometry_number(doc->second);
                if(own!=doc->second && !objects.count(int(own))) {objects[int(own)]=ObjectRef{&scene,container,true};return int(own);}
            }
        }
        const int number=next_object_id++;
        objects[number]=ObjectRef{&scene,container,geometry};
        return number;
    }
    const ObjectRef* object(const std::string& text) {
        if(text.size()<2 || text[0]!='#') return nullptr;
        const auto found=objects.find(int(atoi_prefix(text.substr(1))));
        if(found==objects.end()) return nullptr;
        if(found->second.kind==Kind::container && found->second.scene->instance->removed(found->second.container)) return nullptr;
        return &found->second;
    }
    void close_scene(Scene* scene) {
        if(editors) editors->detach_scene(scene->location);
        stop_sounds(*scene);
        for(auto& sound:scene->sounds) mixer.release_track(sound.track->parent_buffer());
        playlist->forget(scene);
        for(auto it=objects.begin();it!=objects.end();) it=it->second.scene==scene?objects.erase(it):std::next(it);
        for(auto& layer:layers) if(layer==scene) layer=nullptr;
        const auto found=std::find_if(pool.begin(),pool.end(),[&](const auto& s){return s.get()==scene;});
        if(found==pool.end()) return;
        // Pool::element_close 611DA0: swap with the last element, then shrink.
        std::iter_swap(found,pool.end()-1);
        pool.pop_back();
        ++pool_generation;
    }
    // RENDERER_BASE::set_scene 62C940.
    void set_layer(std::size_t layer,Scene* scene,bool once) {
        // renderbase_command 6375E0 SET_OBJECT / Clean_All_Layers 62D020:
        // Sound::StopAllTracks on the scene leaving an on-air layer.
        if(auto* previous=layers[layer];previous && previous!=scene) stop_sounds(*previous);
        if(auto* previous=layers[layer]) {
            --previous->references;
            if(previous->close_on_exit && previous->references==0) {
                layers[layer]=nullptr;
                close_scene(previous);
            }
        }
        if(scene) ++scene->references;
        layers[layer]=scene;
        layer_other[layer].clear();
        if(scene) scene->close_on_exit=once;
    }

    // ---- EDITORPOOL and the scene editing sessions behind the editors (docs/ARTIST_SCENE_OPEN.md) -----------------------------
    // The engine keeps one SCENE object per location; this reconstruction has two models of it: the render model (`instance`) every program layer plays
    // and the document (`edit`, the A2 SceneEditor) the Artist UI edits. A scene shown by an editor gets a document session, and the GUI's commands that
    // address it (`SCENE*<loc>*...`, `#<n>...`, `MAIN*UNDOREDO...`) run on the document. Program layers keep playing the loaded render model (a scene is
    // not edited while on air), so `videlicet serve` and the sweeps are unaffected.
    std::unique_ptr<EditorPool> editors;
    bool gui_origin=false;                  // the command being processed came from the GUI's command queue
    const Command* current_command=nullptr;
    plugins::Registry plugin_registry;      // the registrations of the plugin catalog (EngineOptions::plugin_catalog); empty without one
    bool have_plugin_registry = false;
    std::string icon_editor;                // SCENE SET_ICON_EDITOR
    std::map<int,std::uint64_t> editor_drawn; // editor id -> edit_generation of its last frame
    bool editor_stage_playback=false;  // stage()/director() are running on the render model of an edited scene (editor_playback)
    std::map<int,std::uint64_t> editor_pose_drawn; // editor id -> view_pose_stamp of its last frame
    static constexpr int edit_number_range=1000000;
#include "viz_engine_object_editors.inc"

    void make_editors() {
        EditorHooks hooks;
        hooks.find_scene=[this](const std::string& object)->std::optional<std::string> {
            if(object.rfind("SCENE*",0)!=0) return std::nullopt;
            const auto location=object.substr(6);
            if(!find_scene(location)) return std::nullopt;
            return location;
        };
        hooks.find_material=[this](const std::string& object)->std::optional<std::string> {
            // a pool material an editor holds (LOAD made it, MATERIAL NEW makes `#<n>`)
            if(object.rfind("MATERIAL*",0)==0 && find_pool_material(object.substr(9))) return object;
            // the material of a container of an open scene: `MATERIAL*#<n>` (what the container's MATERIAL GET answers) or `SCENE*<loc>*TREE*<container>*MATERIAL`
            if(object.rfind("MATERIAL*#",0)==0) {
                const auto number=geometry_number(object.substr(9));
                auto* scene=number?edit_scene_for_number(int(*number)):nullptr;
                if(!scene) return std::nullopt;
                try {if(scene->edit->execute("#"+std::to_string(owner_number(*scene,*number))+"*MATERIAL GET")==object) return object;} catch(const std::exception&) {}
                return std::nullopt;
            }
            static const std::string tree="*TREE*",tail="*MATERIAL";
            if(object.rfind("SCENE*",0)!=0 || object.size()<tail.size() || object.compare(object.size()-tail.size(),tail.size(),tail)!=0) return std::nullopt;
            const auto at=object.find(tree);
            if(at==std::string::npos) return std::nullopt;
            auto* scene=find_scene(object.substr(6,at-6));
            if(!scene || !scene->edit) return std::nullopt;
            try {
                const auto answer=scene->edit->execute(object+" GET");
                if(answer==object) return object;
            } catch(const std::exception&) {}
            return std::nullopt;
        };
        hooks.find_pool_object=[this](const std::string& object) {return find_pool_object(object);};
        hooks.pool_image_format=[this](const std::string& object) {return pool_image_format(object);};
        hooks.reference=[this](const std::string& location,int delta) {
            if(auto* scene=find_scene(location)) scene->references+=delta;
        };
        hooks.default_camera=[this](const std::string& location)->int {
            auto* scene=find_scene(location);
            if(!scene) return 1;
            if(scene->edit) return int(scene->edit->default_camera())+1;
            return int(scene->instance->source().default_camera)+1;
        };
        hooks.open_window=[this](std::uintptr_t parent,int width,int height)->std::uintptr_t {
            return options.editor_windows.open?options.editor_windows.open(parent,width,height):std::uintptr_t(0);
        };
        hooks.resize_window=[this](std::uintptr_t window,int width,int height) {
            if(options.editor_windows.resize) options.editor_windows.resize(window,width,height);
        };
        hooks.show_window=[this](std::uintptr_t window,bool show) {
            if(options.editor_windows.show) options.editor_windows.show(window,show);
        };
        hooks.close_window=[this](std::uintptr_t window) {
            if(options.editor_windows.close) options.editor_windows.close(window);
        };
        hooks.scene_attached=[this](const std::string& location,bool attached) {
            if(!attached) return;
            if(auto* scene=find_scene(location)) open_edit_session(*scene);
        };
        hooks.polygon_set_object=[this](int editor,const std::string& object)->std::optional<bool> {
            // the scene whose document holds the object (a container location `SCENE*<scene>*TREE*...`); every other edited scene lets go of the editor
            Scene* target=nullptr;
            std::string location=object;
            if(object.rfind("SCENE*",0)==0) {
                const auto at=object.find("*TREE*");
                if(at!=std::string::npos) target=find_scene(object.substr(6,at-6));
            } else if(object.rfind("GEOM*",0)==0) {
                // what the Geometry editor hands POLYGON_EDIT: `GEOM*<n>` (GEOM GET of a container), the geometry of container n of the scene open in the editor
                if(const auto number=geometry_number(object.substr(5))) if(auto* edited=edit_scene_for_number(int(*number))) {
                    target=edited;
                    location="#"+std::to_string(owner_number(*edited,*number))+"*GEOM";
                }
            } else if(object.size()>1 && object[0]=='#') {
                if(auto* edited=edit_scene_for_number(int(atoi_prefix(object.substr(1))))) target=edited;
            }
            for(auto& scene:pool) if(scene && scene->edit && scene.get()!=target) scene->edit->detach_polygon_editor(editor);
            if(object.empty()) {
                if(target && target->edit) target->edit->detach_polygon_editor(editor);
                return false;
            }
            if(!target) return std::nullopt;
            if(!target->edit) open_edit_session(*target);
            if(!target->edit) return std::nullopt;
            using A=scene_edit::SceneEditor::PolygonAttach;
            switch(target->edit->attach_polygon_editor(location,editor)) {
                case A::Unknown: return std::nullopt;
                case A::NotPolygon:
                    // CSplineEditorWnd::set_object takes the geometry's data object as an EPolygon unchecked: undefined in the original; the editor holds nothing here
                    log.push_back("EDITOR*"+std::to_string(editor)+" SET_OBJECT "+object+": not a polygon geometry (the original takes its data object as one: undefined)");
                    target->edit->detach_polygon_editor(editor);
                    return false;
                case A::Attached: ++target->edit_generation; return false;
                case A::AttachedRecompute: ++target->edit_generation; return true;
            }
            return false;
        };
        editors=std::make_unique<EditorPool>(std::move(hooks));
    }
    scene_edit::SceneConfig scene_config() const {
        std::ifstream in(options.config_directory/"VIZ.cfg",std::ios::binary);
        if(!in) throw std::runtime_error("VIZ.cfg not readable in "+options.config_directory.string());
        std::ostringstream text;text<<in.rdbuf();
        auto config=scene_edit::SceneConfig::from_viz_cfg(text.str());
        // VID_output_size_x / _y of CONFIGURATION_DATA (Set_Output 005661C0): the named systems' size, a USER_DEFINED record's own size, the desktop for FULLSCREEN
        if(const auto output=gui_output_size()) {config.output_size_x=output->first;config.output_size_y=output->second;}
        return config;
    }
    bool open_edit_session(Scene& scene) {
        if(scene.edit) return true;
        if(!scene.edit_error.empty()) return false;
        try {
            const auto file=scene.memory_file.empty()?peak::load(scene_path(scene.location)):peak::load(std::span<const std::uint8_t>(scene.memory_file));
            auto document=scene_save::parse_scene(file.payload);
            auto config=scene_config();
            config.subtree_probe=[this,at=scene.location](std::uint32_t number,bool statistics) {return subtree_probe(at,number,statistics);};
            config.screen_probe=[this,at=scene.location](std::uint32_t number,int width,int height) {return screen_probe(at,number,width,height);};
            config.picture_probe=[this](const std::string& name) {return picture_probe(name);};
            // TEXTURE IMAGE / IMAGE2 SET: root_get_object_for_location (TEXTURE::command 00669C60) makes the pool picture an element of the image pool, as the scene load does
            config.pool_object=[this](const std::string& object) {
                const bool found=find_pool_object(object).has_value();
                if(found && object.rfind("IMAGE*",0)==0) {
                    const std::string element=object.substr(6);
                    if(PoolStore::valid_location(element) && store_of("IMAGE","image").object_exists(element)) loaded_pool_objects["IMAGE"].insert(element);
                }
                return found;
            };
            config.pool_geometry=[this](const std::string& location) {return load_pool_geometry(location);};
            config.pool_image_dynamic=[this](const std::string& location) {return pool_image_dynamic(location);};
            // SoundChannel CLIP_NAME SET: the channel's track (VIZGetTrack, made once per scene channel as initialize_track does) opens the clip; its play time is an
            // int of milliseconds (VIZSoundGetPlayTime 5197F0) / 1000. Nothing is played.
            config.sound_clip_seconds=[this,at=scene.location](int channel,const std::string& clip)->std::optional<double> {
                auto& track=sound_channel_tracks[{at,channel}];
                if(!track) track=mixer.get_track()+1;
                (void)mixer.open(*track-1,clip);
                for(auto& message:mixer.take_messages()) log.push_back(message);
                const auto seconds=mixer.play_time(*track-1);
                return seconds?std::floor(*seconds*1000.0)/1000.0:0.0;
            };
            if(!scene.edit_first) {
                scene.edit_first=next_object_id;
                next_object_id+=edit_number_range;
                scene.edit_end=next_object_id;
            }
            // the first container follows what the scene load constructs before the tree (stock_scene_preamble)
            const auto first=scene.object_id && scene.edit_first==scene.object_id+1?std::uint32_t(scene.object_id)+scene_edit::stock_scene_preamble(document):std::uint32_t(scene.edit_first);
            scene.edit=std::make_unique<scene_edit::SceneEditor>(
                scene_edit::SceneEditor::from_document(std::move(document),std::move(config),scene.location,first));
            scene.edit_header=file.header;
            if(have_plugin_registry) scene.edit->set_plugin_catalog([this](std::string_view kind,std::string_view name) {return plugin_schema(kind,name);});
            scene.edit_generation=1;
            scene.saved_generation=1;
        } catch(const std::exception& e) {
            scene.edit_error=e.what();
            log.push_back("editing session of "+scene.location+": "+e.what());
        }
        return scene.edit!=nullptr;
    }
    // The plugin registration as the document layer's schema (Plugin::initialize 00603560 fills a new plugin from it): the type code of each parameter and its default.
    // A registration with the defaults it reads from the configuration when it registers (plugins::Parameter::default_config) filled in from VIZ.cfg; nullopt for a key the
    // configuration reader does not hold.
    std::optional<plugins::Registration> configured(const plugins::Registration& plugin) const {
        plugins::Registration out=plugin;
        for(auto& p:out.parameters) {
            if(p.system_max=="cpus") p.max=plugins::Registry::processor_count();  // SoftClip Register 6136B7D0: GetSystemInfo, then evRegisterParameterInt(.., dwNumberOfProcessors)
            if(p.datapool_type_items) {
                p.items.clear();
                for(const auto& [type,fields]:schemas.types()) p.items.push_back(type);  // std::map: byte order, as strcmp
                if(p.items.empty()) p.items.push_back("OBJECT TYPES NOT DEFINED");
                for(int i=0;i<datapool_extra_types;++i) p.items.push_back("Extra_Type_"+std::to_string(i));
            }
            if(p.default_config.empty()) continue;
            const auto& cfg=cfg_state();
            if(p.default_config=="MapServerDefaultImageWidth") p.number=cfg.ms_default_image_width;       // CONFIGURATION_DATA::getMapServerParameters 0055CEF0
            else if(p.default_config=="MapServerDefaultImageHeight") p.number=cfg.ms_default_image_height;
            else return std::nullopt;
        }
        return out;
    }
    std::optional<scene_edit::PluginSchema> plugin_schema(std::string_view kind,std::string_view name) const {
        const auto* found=plugin_registry.find(name);
        if(!found || found->incomplete) return std::nullopt;
        const auto resolved=configured(*found);
        if(!resolved) return std::nullopt;
        const auto* plugin=&*resolved;
        const bool function=plugin->type==2 || plugin->type==4 || plugin->type==5 || plugin->type==6;
        if(!((kind=="FUNCTION" && function) || (kind=="GEOM" && plugin->type==1) || (kind=="SHADER" && plugin->type==8))) return std::nullopt;
        scene_edit::PluginSchema schema;
        schema.name=plugin->name;
        for(const auto& p:plugin->parameters) {
            doc::PluginParameter out;
            out.name=p.name;
            out.type=std::uint32_t(p.kind);
            switch(p.kind) {
                case plugins::Kind::Float: {const float v=float(p.number);std::memcpy(&out.scalar,&v,4);break;}
                case plugins::Kind::Int: case plugins::Kind::Radio: case plugins::Kind::List: case plugins::Kind::HList: out.scalar=std::uint32_t(int(p.number));break;
                case plugins::Kind::Bool: out.scalar=p.number!=0?1u:0u;break;
                case plugins::Kind::Color: out.scalar=std::uint32_t(p.number);break;
                case plugins::Kind::File: case plugins::Kind::String: case plugins::Kind::Text: case plugins::Kind::Dir: case plugins::Kind::Image: case plugins::Kind::Font:
                case plugins::Kind::Container: out.text=p.text;break;
                default: break;
            }
            schema.parameters.push_back(std::move(out));
            schema.hidden.push_back(p.hidden);
            schema.info_text.push_back(p.kind==plugins::Kind::Info?p.text:std::string());
            schema.info_unknown.push_back(p.kind==plugins::Kind::Info && p.text_unknown);
            schema.offsets.push_back(p.offset);  // plugin-gui
        }
        schema.gui_state_dynamic=plugin->gui_state;
        schema.gui_rules=plugin->gui_rules;  // plugin-gui: the PLUGIN_GUI_STATUS rules of the catalog
        schema.gui_stop=plugin->gui_stop;
        return schema;
    }
    // The container a `GEOM*#n` / `MATERIAL*#n` addresses: the one whose geometry / material object is number n (the doc numbers them as stock, docs/OBJECT_MODEL.md "Numbers")
    static std::uint32_t owner_number(const Scene& scene,std::uint32_t number) {
        return scene.edit?scene.edit->container_of_object(number).value_or(number):number;
    }
    Scene* edit_scene_for_number(int number) {
        for(auto& scene:pool) if(scene && scene->edit && number>=scene->edit_first && number<scene->edit_end) return scene.get();
        return nullptr;
    }
    // The scene of the main scene editor (EDITOR window type MAIN) with a session; the global UNDOREDO belongs to it.
    Scene* active_edit_scene() {
        Scene* any=nullptr;
        for(auto* editor:editors->editors()) {
            if(editor->type!="SCENE" || editor->scene().empty()) continue;
            auto* scene=find_scene(editor->scene());
            if(!scene || !scene->edit) continue;
            if(editor->window_type==1) return scene;
            if(!any) any=scene;
        }
        return any;
    }
    // The Stage editor's playback commands (timeline_editor.itk: STAGE START / STOP / CONTINUE / SHOW and the same on one STAGE*DIRECTOR*<d>, GET_TIMELINE, DIRECTION GET) move
    // the directors of the render model the editors draw (`Scene::view`), not those of the program model. The commands are the engine's own (stage() / director(), run on the
    // view with the sounds muted); the time the stage was left at is kept in `view_shown` so that the view, rebuilt after the next edit, is posed again.
    bool editor_playback(Scene& scene,const std::string& line) {
        const auto& command=*current_command;
        const auto& verb=command.verb;
        if(verb!="START" && verb!="STOP" && verb!="CONTINUE" && verb!="SHOW" && verb!="SHOW_POST" && verb!="GET_TIMELINE" && verb!="GET") return false;
        if(line.rfind(command.location,0)!=0) return false;  // a rewritten line (GEOM*<n>): not a stage command
        auto location=Record::split(command.location,'*');
        // The timeline editor addresses a director by the number DIRECTOR_DATA GET gave it (`#n SHOW t`, `<scene>*STAGE*DIRECTOR*#n START`): the document lists it (DIRECTOR_DATA GET); a `#n` that is no director
        // is not a playback command.
        const auto director_name=[&](const std::string& token) -> std::optional<std::string> {
            if(token.size()<2 || token[0]!='#' || token.find_first_not_of("0123456789",1)!=std::string::npos) return std::nullopt;
            // the list the timeline editor itself reads: "{ #<n> <name> } " per director (STAGE*DIRECTOR_DATA GET, the same numbers as GET_DIRECTOR_DATA)
            try {
                const auto list=scene.edit->execute("SCENE*"+scene.location+"*STAGE*DIRECTOR_DATA GET");
                const std::string key="{ "+token+" ";
                const auto at=list.find(key);
                if(at==std::string::npos) return std::nullopt;
                const auto end=list.find(" }",at+key.size());
                if(end==std::string::npos) return std::nullopt;
                return list.substr(at+key.size(),end-at-key.size());
            } catch(const std::exception&) {return std::nullopt;}
        };
        std::string rewritten;
        if(location.fields()==1 && verb!="GET") {
            const auto name=director_name(location[1]);
            if(!name) return false;
            rewritten="SCENE*"+scene.location+"*STAGE*DIRECTOR*"+*name;
        } else if(location.fields()>=5 && location[3]=="STAGE" && location[4]=="DIRECTOR" && !location[5].empty() && location[5][0]=='#') {
            const auto name=director_name(location[5]);
            if(!name) return false;
            rewritten="SCENE*"+scene.location+"*STAGE*DIRECTOR*"+*name;
            for(std::size_t i=6;i<=location.fields();++i) rewritten+="*"+location[i];
        }
        if(!rewritten.empty()) location=Record::split(rewritten,'*');
        const bool whole=location.fields()==3 && location[3]=="STAGE" && verb!="GET_TIMELINE" && verb!="GET";
        const bool director_scope=location.fields()>=5 && location[3]=="STAGE" && location[4]=="DIRECTOR" && (location.fields()==5 || (location.fields()==6 && location[6]=="DIRECTION"));
        if(!whole && !director_scope) return false;
        if(director_scope && location.fields()==5 && verb=="GET") return false;
        if(director_scope && location.fields()==6 && verb!="GET") return false;
        editor_instance(scene);  // rebuilt when the document changed
        if(!scene.view) return false;
        const auto arguments=Record::words(command.arguments);
        std::swap(scene.instance,scene.view);
        editor_stage_playback=true;
        const auto restore=[&] {editor_stage_playback=false;std::swap(scene.instance,scene.view);};
        try {stage(scene,location,verb,arguments);} catch(...) {restore();throw;}
        restore();
        write_editor_live_pose(*scene.edit,*scene.view);  // A5b: the pose the playback wrote into the live objects is the document's now (AN_*::Animate)
        bool any=false;
        for(std::size_t d=0;d<scene.view->directors().size();++d) {
            scene.view_shown[d]=scene.view->playback(d).timeline();
            any=any||scene.view->playback(d).active();
        }
        scene.view_playing=any;
        ++scene.view_pose_stamp;
        return true;
    }
    // A command line split the way the document layer's SceneEditor::execute splits it (location, verb, arguments).
    struct EditorParsed {Record location;std::string verb;Record arguments;bool valid=false;};
    static EditorParsed parse_editor_line(const std::string& raw) {
        EditorParsed out;
        std::size_t first=raw.find_first_not_of(' ');
        if(first==std::string::npos) return out;
        const auto space=raw.find(' ',first);
        if(space==std::string::npos) return out;
        out.location=Record::split(raw.substr(first,space-first),'*');
        std::size_t rest=raw.find_first_not_of(' ',space);
        if(rest==std::string::npos) return out;
        const auto second=raw.find(' ',rest);
        out.verb=second==std::string::npos?raw.substr(rest):raw.substr(rest,second-rest);
        out.arguments=Record::words(second==std::string::npos?std::string():raw.substr(second+1));
        out.valid=true;
        return out;
    }
    // What the program model follows after an editor command: a container field (`#<n>*<part>` or `SCENE*<loc>*TREE*<path>*<part>`),
    // or an editor tree verb (docs/OBJECT_MODEL.md rule 4 "the editors' tree verbs").
    struct EditorFollow {
        enum class Kind {none,container,tree};
        Kind kind=Kind::none;
        std::uint32_t number=0;
        std::string part;
        std::string tree_verb;
        std::optional<std::size_t> source,base;
        std::optional<runtime::TreePlace> place;
        std::optional<runtime::TreeDelete> mode;
    };
    std::optional<std::size_t> program_index_for_number(const Scene& scene,std::uint32_t number) const {
        for(const auto& [index,n]:scene.doc_numbers) if(n==number) return index;
        return std::nullopt;
    }
    std::optional<std::uint32_t> document_number_for_path(Scene& scene,const std::string& text) {
        if(!scene.edit || text.empty()) return std::nullopt;
        std::string path=text;
        const std::string prefix="SCENE*"+scene.location+"*TREE*";
        if(path.rfind(prefix,0)==0) path.erase(0,prefix.size());
        try {return scene.edit->object_number(path);} catch(const std::exception&) {return std::nullopt;}
    }
    static std::optional<runtime::TreePlace> tree_place_of(const std::string& word) {
        if(word=="RIGHT") return runtime::TreePlace::first_child;
        if(word=="TOP") return runtime::TreePlace::previous_sibling;
        if(word=="BOTTOM") return runtime::TreePlace::next_sibling;
        if(word=="RIGHT_BOTTOM") return runtime::TreePlace::last_child;
        return std::nullopt;
    }
    EditorFollow capture_editor_follow(Scene& scene,const EditorParsed& parsed) {
        EditorFollow f;
        if(!scene.edit || !parsed.valid || parsed.location.fields()==0) return f;
        const auto& loc=parsed.location;
        const auto& head=loc[1];
        if(!head.empty() && head[0]=='#' && loc.fields()>=2) {
            if(head.size()<2 || head.find_first_not_of("0123456789",1)!=std::string::npos) return f;
            const auto number=std::uint32_t(atoi_prefix(head.substr(1)));
            if(!program_index_for_number(scene,number)) return f;
            f.kind=EditorFollow::Kind::container;
            f.number=number;
            f.part=loc[2];
            return f;
        }
        if(head=="SCENE" && loc.fields()>=3 && loc[2]==scene.location && loc[3]=="TREE") {
            if(loc.fields()>=5) {
                // a container command addressed by its tree path: SCENE*<loc>*TREE*<path>*<part>...
                const auto number=document_number_for_path(scene,loc[4]);
                if(number && program_index_for_number(scene,*number)) {
                    f.kind=EditorFollow::Kind::container;
                    f.number=*number;
                    f.part=loc[5];
                }
                return f;
            }
            const std::string path=loc.fields()>=4?loc[4]:std::string();
            if(parsed.verb!="ADD" && parsed.verb!="DELETE" && parsed.verb!="MOVE" && parsed.verb!="COPY" && parsed.verb!="SHOW_ALL" && parsed.verb!="HIDE_ALL") return f;
            const auto& args=parsed.arguments;
            const auto source_number=path.empty()?std::optional<std::uint32_t>{}:document_number_for_path(scene,path);
            const auto source=source_number?program_index_for_number(scene,*source_number):std::optional<std::size_t>{};
            if(parsed.verb=="ADD") {
                if(!path.empty() && !source) return f;
                const std::string word=args.fields()>=1?args[1]:std::string();
                if(!word.empty()) {
                    const auto place=tree_place_of(word);
                    if(!place) return f;
                    f.place=place;
                }
                f.kind=EditorFollow::Kind::tree;
                f.tree_verb="ADD";
                f.base=source;
                return f;
            }
            if(parsed.verb=="MOVE" || parsed.verb=="COPY") {
                if(!source || args.fields()<1) return f;
                const auto base_number=document_number_for_path(scene,args[1]);
                if(!base_number) return f;
                const auto base=program_index_for_number(scene,*base_number);
                if(!base) return f;
                const std::string word=args.fields()>=2?args[2]:std::string();
                const auto place=tree_place_of(word);
                if(!place) return f;
                f.kind=EditorFollow::Kind::tree;
                f.tree_verb=parsed.verb;
                f.source=source;
                f.base=base;
                f.place=place;
                return f;
            }
            if(parsed.verb=="DELETE") {
                if(!source) return f;
                f.kind=EditorFollow::Kind::tree;
                f.tree_verb="DELETE";
                f.source=source;
                if(args.fields()==0) f.mode=runtime::TreeDelete::node;
                else if(args[1]=="ALL") f.mode=runtime::TreeDelete::all;
                else if(args[1]=="UNDER") f.mode=runtime::TreeDelete::under;
                return f;
            }
            f.kind=EditorFollow::Kind::tree;
            f.tree_verb=parsed.verb;
            return f;
        }
        return f;
    }
    // Rule 4 (docs/OBJECT_MODEL.md): editor tree verbs follow the document onto the program model; a new document subtree
    // (ADD, COPY) is paired with the program's new containers in pre order and registered with the document's numbers.
    void follow_editor_tree(Scene& scene,const EditorFollow& f,const std::string& line) {
        auto& program=*scene.instance;
        try {
            std::optional<std::size_t> new_root;
            if(f.tree_verb=="ADD") {
                const auto place=f.base?f.place.value_or(runtime::TreePlace::first_child):runtime::TreePlace::first_child;
                new_root=program.add_container(f.base,place);
            } else if(f.tree_verb=="COPY") {
                if(!f.source || !f.base) return;
                new_root=program.copy_container(*f.source,*f.base,f.place.value_or(runtime::TreePlace::first_child));
            } else if(f.tree_verb=="MOVE") {
                if(!f.source || !f.base) return;
                program.move_container(*f.source,*f.base,f.place.value_or(runtime::TreePlace::first_child));
                return;
            } else if(f.tree_verb=="DELETE") {
                if(!f.source) return;
                if(f.mode) program.delete_container(*f.source,*f.mode);
            }
            const auto* view=editor_instance(scene);
            if(!view) {log.push_back("program model did not follow tree <"+line+">: no view");return;}
            const auto rows=scene.edit->viewport_containers();
            std::vector<std::size_t> order;
            pre_order(view->source(),view->source().roots,order);
            if(order.size()!=rows.size()) {doc_diverge(scene,line+" (program tree)","the document and its view have different container counts");return;}
            if(f.tree_verb=="ADD" || f.tree_verb=="COPY") {
                std::vector<std::uint32_t> new_numbers;
                for(const auto& row:rows) if(!program_index_for_number(scene,row.number)) new_numbers.push_back(row.number);
                std::vector<std::size_t> made;
                if(new_root) pre_order(program.source(),{*new_root},made);
                if(made.size()!=new_numbers.size()) {
                    doc_diverge(scene,line,std::to_string(new_numbers.size())+" new document containers, "+std::to_string(made.size())+" in the render model");
                    return;
                }
                for(std::size_t i=0;i<new_numbers.size();++i) {
                    objects[int(new_numbers[i])]=ObjectRef{&scene,made[i],false};
                    scene.doc_numbers[made[i]]=new_numbers[i];
                }
                sync_new_document_containers(scene,new_numbers,made,rows);
            } else if(f.tree_verb=="DELETE") {
                std::set<std::uint32_t> present;
                for(const auto& row:rows) present.insert(row.number);
                for(auto it=scene.doc_numbers.begin();it!=scene.doc_numbers.end();) {
                    if(present.contains(it->second)) {++it;continue;}
                    const auto index=it->first;
                    for(auto obj=objects.begin();obj!=objects.end();)
                        obj=(obj->second.scene==&scene && obj->second.kind==Kind::container && obj->second.container==index)?objects.erase(obj):std::next(obj);
                    it=scene.doc_numbers.erase(it);
                }
            } else if(f.tree_verb=="SHOW_ALL" || f.tree_verb=="HIDE_ALL") {
                for(std::size_t k=0;k<rows.size();++k) {
                    const auto target=program_index_for_number(scene,rows[k].number);
                    if(!target) continue;
                    const bool want=view->visible(order[k]);
                    if(want!=program.visible(*target)) program.set_visible(*target,want);
                }
            }
        } catch(const std::exception& e) {doc_diverge(scene,line,e.what());}
    }
    // Runs the command being processed on the scene's document.
    void edit_dispatch(Scene& scene,std::string line={}) {
        const auto& command=*current_command;
        if(line.empty()) {
            line=command.location+" "+command.verb;
            if(!command.arguments.empty()) line+=" "+command.arguments;
        }
        if(!command.verb.empty() && scene.edit && editor_playback(scene,line)) return;
        const auto parsed=parse_editor_line(line);
        const EditorFollow follow=capture_editor_follow(scene,parsed);
        const std::string verb=parsed.valid?parsed.verb:command.verb;
        try {
            const auto text=scene.edit->execute(line);
            if(verb!="GET" && verb.rfind("REMEMBER",0)!=0 && verb!="INITIALIZE") {
                ++scene.edit_generation;
                // rule 4b: the program model follows the editors' SETs on a container and their tree verbs
                if(follow.kind==EditorFollow::Kind::container) {
                    if(program_follows(follow.part) && !sync_from_document(scene,follow.number,follow.part))
                        log.push_back("program model did not follow <"+line+">");
                } else if(follow.kind==EditorFollow::Kind::tree) {
                    follow_editor_tree(scene,follow,line);
                }
            }
            // A5b: AN_KEY_ACTION::execute 00448060 queued its command texts for the interpreter (Communication::Process_Command, "-1 <text>"); a TASK key's thread runs here in turn
            for(const auto& queued:scene.edit->take_action_commands()) {
                if(queued.task) {  // TASK mode: an operating system command line (threadRunCommand 447CA0), not an engine command
                    if(options.task_runner) {log.push_back("action key TASK <"+queued.text+">: started");options.task_runner(queued.text);}
                    else log.push_back("action key TASK <"+queued.text+">: not run (the engine has no task runner)");
                    continue;
                }
                auto* saved_command=current_command;const bool saved_gui=gui_origin;
                if(!execute_internal(queued.text)) log.push_back("action key command failed <"+queued.text+">");
                current_command=saved_command;gui_origin=saved_gui;
            }
            if(!text.empty()) answer(text);
        } catch(const scene_edit::CommandError& e) {
            if(dynamic_cast<const scene_edit::Unreconstructed*>(&e)) {
                log.push_back(std::string("pending: ")+e.what()+" <"+(current?current->raw:std::string())+">");
                if(std::getenv("VIDELICET_GUI_STUB_PENDING")) answer("0");  // bring-up aid, see pending()
                else fail(std::string("Videlicet: ")+e.what());
            } else fail(e.what());
        }
    }
    void editor_command(const Record& location,const std::string& verb,const Record& arguments) {
        std::vector<std::string> fields,words;
        for(std::size_t i=2;i<=location.fields();++i) fields.push_back(location[i]);
        for(std::size_t i=1;i<=arguments.fields();++i) words.push_back(arguments[i]);
        if((verb=="DROP" || verb=="UNPROJECT") && fields.size()==1) {
            if(auto* editor=editors->find(std::atoi(fields[0].c_str())); editor && editor->type=="SCENE") {
                if(verb=="DROP") editor_drop(*editor,arguments);else editor_unproject(*editor,arguments);
                return;
            }
        }
        if(verb=="SET_OBJECT" || verb=="CLEANUP" || verb=="CLOSE") {
            // a scene editor's layers can change (SET_OBJECT, the UI's scene switch) or the editor can close: the viewport Interactor holds a reference to the
            // SceneEditor document it was made for, which goes away when the old scene closes (SCENE_EDIT::set_object sends SET_OBJECT then `SCENE*<old> CLOSE`).
            // Dropping it here means the next input binds to the new document instead of using the freed one.
            if(fields.size()>=1) interactors.erase(std::atoi(fields[0].c_str()));
        }
        const auto reply=editors->command(fields,verb,words);
        if(reply.error) fail(*reply.error);
        else if(reply.pending) pending(*reply.pending);
        else if(reply.answer) answer(*reply.answer);
        for(const auto& line:reply.gui) gui_command(line);
    }
    // The render model of an edited scene's document (rebuilt when the document changed), the instance an editor window draws.
    const runtime::Instance* editor_instance(Scene& scene) {
        const runtime::Instance* instance=scene.instance.get();
        if(scene.edit) {
            if(!scene.view || scene.view_generation!=scene.edit_generation) {
                peak::File file;
                file.header=scene.edit_header;
                file.payload=scene.edit->payload();
                auto parsed=scene::read(file,peak::parse_tags(file.payload));
                scene.view_scrollers.clear();scene.view_measure.reset();
                scene.view_data.reset();scene.view_directors.reset();scene.view_temo.reset();
                scene.view=std::make_unique<runtime::Instance>(std::move(parsed));
                scene.view->configure_playback(1.0/field_rate());
                if(!geometry_pool) geometry_pool=std::make_unique<runtime::GeometryPool>(options.pool);
                (void)runtime::apply_pool_geometry_references(*scene.view,*geometry_pool);  // reported when the scene loaded
                for(const auto& [director,seconds]:scene.view_shown)
                    if(director<scene.view->directors().size()) scene.view->show_director(director,seconds);  // the stage stays where the timeline put it
                scene.view_temo=std::make_unique<render::TemoImageSession>(*scene.view);
                scene.view_directors=std::make_unique<runtime::DirectorCommandContext>(*scene.view);
                try {
                    auto* view_directors=scene.view_directors.get();
                    Scene* s=&scene;
                    scene.view_data=std::make_unique<datapool::LocalDataSession>(
                        *scene.view,schemas,1.0/field_rate(),true,
                        [view_directors](const runtime::DirectorTriggerRequest& r) {view_directors->dispatch(r);},
                        case_context);
                    scene.view_data->set_container_command([this,s](std::size_t container,const std::string& command) {
                        if(!s->view) return;
                        if(command.rfind("GEOM SET ",0)==0) {
                            const auto& source=s->view->source();
                            if(container>=source.containers.size()) return;
                            const auto problem=runtime::set_container_geometry(*s->view,*geometry_pool,container,command.substr(9));
                            if(!problem.empty()) log.push_back("scene "+s->location+" editor view: "+problem);
                        }
                    });
                    for(const auto& plugin:scene.view_data->unsupported_plugins())
                        log.push_back("scene "+scene.location+" editor view: WARNING data plugin "+scene.view->source().function_plugins[plugin].name+" not reconstructed");
                } catch(const std::exception& e) {
                    log.push_back("scene "+scene.location+" editor view: WARNING DataPool session: "+e.what());
                    scene.view_data.reset();
                }
                // PLUGIN_INIT_FUNCTION 10007BE0 runs Scroller::init for the edited render model as it does on the program model.
                for(const auto container:runtime::scroller::containers(*scene.view)) {
                    try {
                        scene.view_scrollers.push_back(std::make_unique<runtime::scroller::Session>(
                            *scene.view,container,view_scroller_hooks(scene)));
                    } catch(const std::exception& e) {
                        log.push_back("scene "+scene.location+" editor view: WARNING Scroller init: "+e.what());
                    }
                }
                scene.view_generation=scene.edit_generation;
            }
            attach_pool_pictures(*scene.view);
            instance=scene.view.get();
        }
        return instance;
    }
    // TEXTURE::draw 00668B10 draws the pool element its texture holds (the PICTURE of the image pool, shared by every texture of that location, PICTURE::updateDynamicImage
    // 005B8940 before it): a picture the engine changed in memory (a procedural picture, or one an IMAGE command edited) is drawn from the engine's PICTURE, not from its file.
    // Pictures as their file has them stay with the file (the same pixels; the renderer's decoded-file cache keeps serving them).
    void attach_pool_pictures(runtime::Instance& view) {
        const auto& source=view.source();
        for(std::size_t i=0;i<source.containers.size();++i) {
            const auto& node=source.containers[i];
            if(node.texture_refs.empty() || node.embedded_image || !render::is_pool_image_reference(node.texture_refs.front())) continue;
            const auto& ref=node.texture_refs.front();
            const std::string element=ref.rfind("IMAGE*",0)==0?ref.substr(6):ref;
            const auto found=loaded_images.find(element);
            if(found==loaded_images.end() || !found->second.picture || (found->second.dynamic!=1 && found->second.changed==0)) continue;
            const auto& picture=found->second.picture;
            if(view.texture_created_picture(i)==picture) continue;
            try {
                if(!view.texture_created_picture(i)) view.set_texture_image(i,"");
                view.set_texture_picture(i,picture,false);
            } catch(const std::exception&) {   // a combined (IMAGE2) texture slot keeps its file pictures
                if(!view.texture_created_picture(i) && view.texture_image(i).empty()) try {view.set_texture_image(i,ref.rfind("IMAGE*",0)==0?ref:"IMAGE*"+ref);} catch(const std::exception&) {}
            }
        }
    }
    // The current side view's camera with the window's size (SCENE_EDITOR::do_redraw sets width, height and aspect before every frame)
    static viewport::ViewingCamera side_camera(const EditorState& editor) {
        viewport::ViewingCamera camera(editor.viewing[std::size_t(editor.viewing_camno)]);
        if(editor.width>0 && editor.height>0) camera.set_viewport_size(editor.width,editor.height);
        return camera;
    }
    render::FrameSelection editor_selection(const EditorState& editor) {
        render::FrameSelection selection;
        // The render window's render options: RENDER_OPTION*LINE_AA (line_antialiasing) and RENDER_OPTION*RENDER_WINDOW_FSAA
        // (renderwindow_fsaa 0 none, 1 4x, 2 8x, 3 16x). With the configured multisampling the engine takes the multisampled path
        // (recompute_camera enables GL_MULTISAMPLE, global contour AA off), as the original render window does; single-sampled
        // renderings fall back to the line-smooth outline text/contours (which, at a small preview size, made text look bold).
        selection.line_antialias=cfg_state().ro_line_aa!=0;
        switch(cfg_state().ro_renderwindow_fsaa) {
            case 1: selection.samples=4;break;
            case 2: selection.samples=8;break;
            case 3: selection.samples=16;break;
            default: selection.samples=1;break;
        }
        if(editor.side_view()) {  // editor_type 1: the orthographic Viewingcamera instead of one of the scene's cameras
            const auto camera=side_camera(editor);
            render::FrameSelection::ViewOverride view;
            const auto matrix=camera.view_matrix();
            for(std::size_t i=0;i<16;++i) view.view[i]=float(matrix[i]);
            view.frustum=camera.frustum();view.near_clip=camera.near_plane;view.far_clip=camera.far_plane;
            selection.view_override=view;
        } else if(editor.camera>0 && editor.view=="PERSPECTIVE") selection.camera=unsigned(editor.camera-1);
        return selection;
    }
    // The context an editor draws with: the main window uses the scene's, a side view its own (the sizes differ, and a session is rebuilt when the size changes)
    render::RenderSession& session_for(const EditorState& editor,Scene& scene) {
        if(editor.window_type!=2) {
            if(!scene.view_session) scene.view_session=std::make_unique<render::RenderSession>();
            return *scene.view_session;
        }
        auto& session=side_sessions[editor.id];
        if(!session) session=std::make_unique<render::RenderSession>();
        return *session;
    }
    std::map<int,std::unique_ptr<render::RenderSession>> side_sessions;
    // SCENE::edited_object of an edited scene as a container number (0 = none): the document keeps the location "SCENE*<scene>*TREE*#<n>[*<part>]"
    std::uint32_t edited_number(Scene& scene) {
        try {
            const auto text=scene.edit->execute("SCENE*"+scene.location+"*EDITED_OBJECT GET");
            const auto at=text.find("*TREE*#");
            return at==std::string::npos?0u:static_cast<std::uint32_t>(std::atoi(text.c_str()+at+7));
        } catch(const std::exception&) {return 0;}
    }
    // What the editor draws over the scene (SCENE_EDITOR::do_redraw 00653B80): the edited container's axes and bounding box when the BB switch (flag 4) is on, the safe and title
    // area frames. The bounding box is measured by the renderer in the same frame (FrameSelection::measure, CONTAINER::calculate_bounding_box).
    void editor_overlay(EditorState& editor,Scene& scene,const runtime::Instance& instance,render::FrameSelection& selection) {
        if(editor.side_view()) {  // the grid (GRID SHOW) and the zoom rectangle, drawn before the scene
            auto camera=side_camera(editor);
            auto underlay=std::make_shared<render::SideUnderlay>();
            if(editor.flags&0x20) {
                const auto grid=viewport::side_grid(camera);
                for(std::size_t i=0;i<16;++i) underlay->grid_model[i]=grid.model[i];
                for(const auto& line:grid.lines) underlay->grid.push_back({line.x0,line.y0,line.x1,line.y1,line.shade});
            }
            if(const auto rectangle=viewport::zoom_rectangle(camera)) {
                underlay->zoom_rectangle=true;
                for(std::size_t i=0;i<16;++i) underlay->zoom_model[i]=rectangle->model[i];
                underlay->zoom_vertices=rectangle->vertices;
                editor.viewing[std::size_t(editor.viewing_camno)].zooming=camera.zooming;
            }
            if(!underlay->grid.empty() || underlay->zoom_rectangle) selection.underlay=[underlay,draw=options.editor_graphics.draw_side_underlay]() {if(draw) draw(*underlay);};
        }
        if(!scene.edit) return;
        auto overlay=std::make_shared<render::EditorOverlay>();
        overlay->width=editor.width;overlay->height=editor.height;
        std::optional<std::size_t> measured;
        if((editor.flags&4) && !(editor.flags&8)) {
            const auto number=edited_number(scene);
            const auto rows=scene.edit->viewport_containers();
            std::size_t row=rows.size();
            for(std::size_t i=0;i<rows.size();++i) if(rows[i].number==number) row=i;
            if(number && row<rows.size() && rows[row].shown) {
                overlay->selection_overlay=true;
                render::EditorOverlay::Selection selected;
                const auto matrix=viewport::container_matrix(rows,row);
                for(std::size_t i=0;i<16;++i) selected.matrix[i]=matrix[i];
                selected.center={rows[row].center.x,rows[row].center.y,rows[row].center.z};
                selected.group=rows[row].has_children;
                overlay->selection=selected;
                const auto& source=instance.source();
                std::size_t next=0;
                for(std::size_t i=0;i<source.containers.size();++i) {
                    if(source.containers[i].in_geometry) continue;
                    if(next++==row) {measured=i;break;}
                }
                if(measured) selection.measure={*measured};
            }
        }
        const auto area=[&](const char* section,const char* key) -> std::optional<float> {
            const auto text=runtime::viz_cfg_section_value(options.config_directory,section,key);
            if(!text) return std::nullopt;
            return float(std::atof(text->c_str()));
        };
        if(editor.safe_area) overlay->safe_area=area("SAFE_AREA","safe_area");
        if(editor.title_area) overlay->title_area=area("TITLE_AREA","title_area");
        if(!overlay->selection_overlay && !overlay->safe_area && !overlay->title_area) return;
        if(!options.editor_graphics.draw_editor_overlay) return;  // no editor drawing (EngineOptions::editor_graphics)
        selection.overlay=[overlay,measured,draw_overlay=options.editor_graphics.draw_editor_overlay](const render::Result& result) {
            render::EditorOverlay draw=*overlay;
            if(draw.selection && measured) {
                const auto found=result.measured.find(*measured);
                if(found!=result.measured.end()) draw.selection->bounds=found->second;
            }
            draw_overlay(draw);
        };
    }
    std::vector<Engine::EditorFrame> redraw_editors() {
        std::vector<Engine::EditorFrame> frames;
        // the contexts and mouse state of editors that were deleted
        const auto alive=[&](int id) {for(auto* e:editors->editors()) if(e->id==id) return true;return false;};
        for(auto it=side_sessions.begin();it!=side_sessions.end();) it=alive(it->first)?std::next(it):side_sessions.erase(it);
        for(auto it=interactors.begin();it!=interactors.end();) it=alive(it->first)?std::next(it):interactors.erase(it);
        for(auto* editor:editors->editors()) {
            if(editor->type=="FONT" || editor->type=="GEOM" || editor->type=="IMAGE" || editor->type=="MATERIAL") {redraw_object_editor(*editor,frames);continue;}
            if(editor->type!="SCENE" || (editor->window_type!=1 && editor->window_type!=2) || !editor->window || !editor->visible) continue;
            if(editor->scene().empty() || editor->width<8 || editor->height<8) continue;
            if(options.editor_windows.visible && !options.editor_windows.visible(editor->window)) continue;  // stays dirty: drawn when it is shown
            auto* scene=find_scene(editor->scene());
            if(!scene) continue;
            auto drawn=editor_drawn.find(editor->id);
            const auto pose_drawn=editor_pose_drawn.find(editor->id);
            if(!editor->dirty && drawn!=editor_drawn.end() && drawn->second==scene->edit_generation && pose_drawn!=editor_pose_drawn.end() && pose_drawn->second==scene->view_pose_stamp) continue;
            try {
                const runtime::Instance* instance=editor_instance(*scene);
                auto selection=editor_selection(*editor);
                editor_overlay(*editor,*scene,*instance,selection);
                auto& render_session=session_for(*editor,*scene);
                if(instance==scene->view.get() && scene->view_temo)
                    for(const auto& line:scene->view_temo->update(options.pool,&render_session.assets())) log.push_back(line);
                auto result=render_session.render(*instance,options.pool,unsigned(editor->width),unsigned(editor->height),0,selection);
                frames.push_back({editor->window,editor->id,std::move(result.image)});
            } catch(const std::exception& e) {
                log.push_back("editor "+std::to_string(editor->id)+" window: "+e.what());
            }
            editor->dirty=false;
            editor_drawn[editor->id]=scene->edit_generation;
            editor_pose_drawn[editor->id]=scene->view_pose_stamp;
        }
        return frames;
    }
    // ---- the render window's picking and mouse editing (docs/ARTIST_VIEWPORT.md) --------------------------------------------------------------
    // The picking pass of an editor's current view (Editor::draw_scene_for_picking): the colour frame is drawn again with every container in the flat colour of its position
    // in the draw order. The result's items are mapped to the rows of the document's container list (`viewport_containers`): a container that is a member of a group geometry
    // stands for the container whose geometry it is part of. Null when the scene cannot be drawn or the render model and the document disagree about the containers.
    // RENDERER_BASE camera[6]->result_matrix: projection * view of the camera the editor shows (the OpenGL matrices of the frame: glFrustum / glOrtho times the camera's view)
    std::optional<viewport::Matrix4> editor_view_projection(EditorState& editor) {
        auto* scene=find_scene(editor.scene());
        if(!scene || !scene->edit || editor.width<8 || editor.height<8) return std::nullopt;
        if(editor.side_view()) return side_camera(editor).result_matrix();
        if(editor.view!="PERSPECTIVE" || editor.camera<1) return std::nullopt;
        try {
            const auto& source=editor_instance(*scene)->source();
            if(std::size_t(editor.camera-1)>=source.cameras.size()) return std::nullopt;
            const auto& camera=source.cameras[std::size_t(editor.camera-1)];
            const auto view=render::camera_view(camera);
            const auto f=render::camera_frustum(camera,render::camera_aspect(source,double(editor.width)/editor.height),source.camera_aspect==3);
            const double n=camera.near_clip,fa=camera.far_clip;
            viewport::Matrix4 p{};
            if(camera.projection==2) {
                p[0]=2/(f[1]-f[0]);p[5]=2/(f[3]-f[2]);p[10]=-2/(fa-n);p[12]=-(f[1]+f[0])/(f[1]-f[0]);p[13]=-(f[3]+f[2])/(f[3]-f[2]);p[14]=-(fa+n)/(fa-n);p[15]=1;
            } else {
                p[0]=2*n/(f[1]-f[0]);p[5]=2*n/(f[3]-f[2]);p[8]=(f[1]+f[0])/(f[1]-f[0]);p[9]=(f[3]+f[2])/(f[3]-f[2]);p[10]=-(fa+n)/(fa-n);p[11]=-1;p[14]=-2*fa*n/(fa-n);
            }
            viewport::Matrix4 v{};
            for(std::size_t i=0;i<16;++i) v[i]=view[i];
            return viewport::multiply(p,v);
        } catch(const std::exception&) {return std::nullopt;}
    }
    const pick::Buffer* editor_pick(EditorState& editor) {
        auto* scene=find_scene(editor.scene());
        if(!scene || !scene->edit || editor.width<8 || editor.height<8 || editor.view=="MULTI") return nullptr;
        try {
            const runtime::Instance* instance=editor_instance(*scene);
            auto selection=editor_selection(editor);
            selection.pick_pass=true;
            selection.readback=false;
            selection.samples=1; // flat pick colours and depth are read back directly (the colour frame's FSAA resolve has no depth)
            if(!scene->pick_session) scene->pick_session=std::make_unique<render::RenderSession>();
            auto result=scene->pick_session->render(*instance,options.pool,unsigned(editor.width),unsigned(editor.height),0,selection);
            if(!result.pick) return nullptr;
            const auto& source=instance->source();
            const auto rows=scene->edit->viewport_containers();
            std::vector<std::size_t> tree_index(source.containers.size(),std::size_t(-1));
            std::size_t next=0;
            for(std::size_t i=0;i<source.containers.size();++i) if(!source.containers[i].in_geometry) tree_index[i]=next++;
            if(next!=rows.size()) {log.push_back("editor picking: the render model has "+std::to_string(next)+" tree containers, the document "+std::to_string(rows.size()));return nullptr;}
            for(std::size_t i=0;i<source.containers.size();++i)
                if(tree_index[i]!=std::size_t(-1) && rows[tree_index[i]].name!=source.containers[i].name) {
                    log.push_back("editor picking: container "+std::to_string(i)+" is named differently in the render model and the document");return nullptr;
                }
            std::vector<std::size_t> owner(source.containers.size(),std::size_t(-1));
            const auto mark=[&](auto&& self,std::size_t index,std::size_t root) -> void {
                owner[index]=root;
                for(auto child:source.containers[index].children) self(self,child,root);
                for(auto child:source.containers[index].geometry_children) self(self,child,root);
            };
            for(std::size_t i=0;i<source.containers.size();++i)
                for(auto child:source.containers[i].geometry_children) mark(mark,child,i);
            for(auto& item:result.pick->items) {
                std::size_t index=item;
                for(int guard=0;index<source.containers.size() && source.containers[index].in_geometry && owner[index]!=std::size_t(-1) && guard<64;++guard) index=owner[index];
                item=index<source.containers.size()?tree_index[index]:std::size_t(-1);
            }
            last_pick=std::move(*result.pick);
            return &last_pick;
        } catch(const std::exception& e) {
            log.push_back("editor "+std::to_string(editor.id)+" picking: "+e.what());
            return nullptr;
        }
    }
    pick::Buffer last_pick;
    // The viewport interactor of each scene editor, with the document it was bound to: a document that is not the editor's current scene edit (a scene
    // switch, a reopened scene) invalidates it (the Interactor's SceneEditor reference would be dangling after the old scene closes).
    struct EditorInteractor {scene_edit::SceneEditor* document=nullptr;std::unique_ptr<viewport::Interactor> interactor;};
    std::map<int,EditorInteractor> interactors;
    void gui_push(const std::string& text) {gui_outgoing.push_back("0 "+text);}
    bool editor_input(std::uintptr_t window,const viewport::Event& event) {
        EditorState* editor=nullptr;
        for(auto* e:editors->editors()) if(e->window==window) {editor=e;break;}
        if(editor && (editor->type=="GEOM" || editor->type=="IMAGE")) return object_editor_input(*editor,event);
        if(!editor || editor->type!="SCENE" || (editor->window_type!=1 && editor->window_type!=2) || editor->scene().empty()) return false;
        auto* scene=find_scene(editor->scene());
        if(!scene || !scene->edit) return false;
        auto& slot=interactors[editor->id];
        if(!slot.interactor || slot.document!=scene->edit.get()) {
            viewport::Services services;
            const int id=editor->id;
            services.pick_pass=[this,id]()->const pick::Buffer* {auto* e=editors->find(id);return e?editor_pick(*e):nullptr;};
            services.gui=[this](const std::string& text) {gui_push(text);};
            services.view_projection=[this,id]()->std::optional<viewport::Matrix4> {auto* e=editors->find(id);return e?editor_view_projection(*e):std::nullopt;};
            slot.document=scene->edit.get();
            slot.interactor=std::make_unique<viewport::Interactor>(*scene->edit,std::move(services));
        }
        auto& interactor=*slot.interactor;
        viewport::View view;
        view.width=editor->width;view.height=editor->height;view.camera=editor->camera;
        view.editor_type=editor->side_view()?1:0;
        viewport::ViewingCamera viewing=side_camera(*editor);
        if(view.editor_type==1) view.viewing=&viewing;
        view.flags=editor->flags;view.grid_size=editor->grid_size();
        view.editor_location="EDITOR*"+std::to_string(editor->id);
        viewport::Outcome outcome;
        try {outcome=interactor.handle(event,view);}
        catch(const std::exception& e) {log.push_back(std::string("editor input: ")+e.what());return false;}
        if(view.editor_type==1) editor->viewing[std::size_t(editor->viewing_camno)]=static_cast<const viewport::ViewingState&>(viewing);
        if(outcome.changed) ++scene->edit_generation;
        if(outcome.redraw) editor->dirty=true;
        return outcome.handled;
    }
    // `<editor> DROP x y` (SCENE_EDITOR::command 006494E0): the container under the pixel, answered as its global location (" " for none or x == -1).
    void editor_drop(EditorState& editor,const Record& arguments) {
        if(arguments.fields()!=2) {fail("DROP needs screen x and y position");return;}
        const int x=std::atoi(arguments[1].c_str());
        if(x==-1) {answer(" ");return;}
        const int y=editor.height-std::atoi(arguments[2].c_str());
        const auto* buffer=editor_pick(editor);
        auto* scene=find_scene(editor.scene());
        if(buffer && scene && scene->edit) {
            const auto hit=pick::select(*buffer,x,y);
            const auto rows=scene->edit->viewport_containers();
            if(hit && hit->id>=1 && hit->id<=buffer->items.size() && buffer->items[hit->id-1]<rows.size()) {
                answer("SCENE*"+scene->location+"*TREE*#"+std::to_string(rows[buffer->items[hit->id-1]].number));return;
            }
        }
        answer(" ");
    }
    // `<editor> UNPROJECT x y` (RENDERER_BASE::renderbase_command 006375E0)
    void editor_unproject(EditorState& editor,const Record& arguments) {
        if(arguments.fields()!=2) {fail("UNPROJECT needs screen x and y position");return;}
        if(editor.scene().empty()) {fail("UNPROJECT needs a valid MAIN layer");return;}
        if(editor.side_view()) {fail("Videlicet: UNPROJECT in a side view is not reconstructed");return;}
        const int x=std::atoi(arguments[1].c_str()),y=std::atoi(arguments[2].c_str());
        if(x==-1) {answer(" ");return;}
        auto* scene=find_scene(editor.scene());
        const auto* buffer=scene && scene->edit?editor_pick(editor):nullptr;
        const auto camera=scene && scene->edit && editor.camera>0?scene->edit->viewport_camera(std::size_t(editor.camera-1)):std::nullopt;
        if(!buffer || !camera) {fail("Videlicet: UNPROJECT needs the editor's view of an edited scene (not reconstructed otherwise)");return;}
        viewport::CameraPose pose;
        pose.position=camera->position;pose.direction=camera->direction;pose.tilt=camera->tilt;pose.pan=camera->pan;pose.twist=camera->twist;pose.fovy=camera->fovy;
        viewport::Matrix4 matrix{};
        for(std::size_t i=0;i<16;++i) matrix[i]=buffer->view_projection[i];
        const auto point=viewport::unproject_to_plane(pose,matrix,editor.width,editor.height,x,y);
        if(!point) {answer(" ");return;}
        char text[128];
        std::snprintf(text,sizeof text,"%f %f %f",double(point->x),double(point->y),double(point->z));
        answer(text);
    }
    // SCENE*<location> SAVE (Pool::_command 00613EE0 / Pool::save_to_database 006128E0: the object's Save to the pool file, then the icon, then "ICON_CHANGED SCENE*<location>" to
    // the GUI). The pools of a unit are read only to this project: the file goes to <save_root>/scene/<location>.peak, and nowhere inside the pool or the configuration directory.
    // The icon (ICON::Save) is not reconstructed.
    static bool path_inside(const std::filesystem::path& child,const std::filesystem::path& parent) {
        std::error_code error;
        const auto c=std::filesystem::weakly_canonical(child,error);
        const auto p=std::filesystem::weakly_canonical(parent,error);
        const auto lower=[](std::string t){for(auto& ch:t) ch=char(std::tolower(static_cast<unsigned char>(ch)));return t;};
        auto ci=c.begin();
        for(auto pi=p.begin();pi!=p.end();++pi,++ci) {
            if(ci==c.end() || lower(ci->string())!=lower(pi->string())) return false;
        }
        return true;
    }
    // A location of a scene file under the save root: folders and a name of the characters a pool accepts (valid_pool_folder_name), so no `..`, no drive, no `#n`.
    static bool database_location(const std::string& location) {
        if(location.empty()) return false;
        std::size_t start=0;
        while(true) {
            const auto slash=location.find('/',start);
            const auto part=location.substr(start,slash==std::string::npos?std::string::npos:slash-start);
            if(part.empty() || part=="." || part==".." || !valid_pool_folder_name(part) || part.find(':')!=std::string::npos) return false;
            if(slash==std::string::npos) return true;
            start=slash+1;
        }
    }
    // Writes the scene's edited document to <save_root>/scene/<target>.peak (Pool::_command 00613EE0 SAVE / SAVE_AS / SAVE_TO_DATABASE: the object's Save to the pool file).
    bool write_scene_to(Scene& scene,const std::string& target_location) {
        if(options.save_root.empty()) {fail("Videlicet: saving a scene is refused: no writable save root (the pools of a unit are read only)");return false;}
        if(!database_location(target_location)) {fail("Videlicet: saving a scene is refused: <"+target_location+"> is not a database location of folders and a name");return false;}
        const auto target=options.save_root/"scene"/(target_location+".peak");
        // refused when the save root lies inside a pool or the configuration directory, or contains either of them (no relative path may reach a unit's files)
        if(path_inside(target,options.pool) || path_inside(target,options.config_directory) || path_inside(options.save_root,options.pool) ||
           path_inside(options.save_root,options.config_directory) || path_inside(options.pool,options.save_root) || path_inside(options.config_directory,options.save_root)) {
            fail("Videlicet: saving a scene is refused: the save root must be a directory of its own, outside and not containing a pool or the configuration directory");return false;
        }
        if(!open_edit_session(scene)) {fail("Videlicet: the scene has no editing session: "+scene.edit_error);return false;}
        try {
            std::filesystem::create_directories(target.parent_path());
            scene_save::save_scene_file(target,scene.edit->document(),scene.edit_header);
        } catch(const std::exception& e) {fail(std::string("Videlicet: saving failed: ")+e.what());return false;}
        write_object_icon(target,"SCENE");
        return true;
    }
    // Pool::save_to_database 006128E0: `create_icon` and ICON::Save next to the object's file (Scenepool::create_icon 00656070 for a scene, Geompool::create_icon 004C1C90 for a
    // geometry: artist_gl, docs/ARTIST_GL.md). The icon is made from the file just written; a failure is logged and does not fail the save. Materials have no icon here
    // (Material::draw_icon draws the Peak logo from init_peaklogo 005B2C20 data, not reconstructed).
    void write_object_icon(const std::filesystem::path& object_file,const char* pool) {
        try {
            const auto file=peak::load(object_file);
            const auto tags=peak::parse_tags(file.payload);
            runtime::Icon icon;
            const auto& graphics=options.editor_graphics;
            if(std::string(pool)=="SCENE") {
                if(!graphics.scene_icon) return;  // no editor drawing: no icon (EngineOptions::editor_graphics)
                double aspect=0;
                if(const auto output=gui_output()) aspect=double(output->first)/double(output->second);
                icon=graphics.scene_icon(scene::read(file,tags),options.pool,aspect);
            } else {
                if(!graphics.geometry_icon) return;
                icon=graphics.geometry_icon(scene::read_group_geometry(file,tags),options.pool);
            }
            const auto bytes=icon.save_bytes();
            auto path=object_file;
            path.replace_extension(".icon");
            std::ofstream out(path,std::ios::binary|std::ios::trunc);
            out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
        } catch(const std::exception& e) {log.push_back(std::string(pool)+" icon of "+object_file.string()+": "+e.what());}
    }
    void save_scene(const std::string& location) {
        auto* scene=find_scene(location);
        if(!scene) {fail("Unknown SCENE: "+location);return;}
        if(!write_scene_to(*scene,location)) return;
        scene->saved_generation=scene->edit_generation;
        gui_command("ICON_CHANGED SCENE*"+location);
    }
    // SCENE*<source> SAVE_AS SCENE*<target> (the `SAVE_AS` branch of Pool::_command: Invalid Location / need location as parameter / invalid location as parameter, then
    // the file, ICON::Save, Replace_all_copys_of_object(target), ICON_CHANGED for the target and the source, answer 1) and SCENE*<object> SAVE_TO_DATABASE SCENE*<target>
    // (the same without the prefix check and the copy replacement; `SCENE NEW` objects are saved this way). A target that is loaded and still referenced would have
    // its copies replaced in place: that is not reconstructed (the scene stays as it is and the command is an explicit error).
    void save_scene_as(const std::string& source,const Record& arguments,bool prefix_checked) {
        auto* scene=find_scene(source);
        if(!scene) {fail("Invalid Location");return;}
        const std::string argument=arguments[0];
        if(argument.empty()) {fail("need location as parameter");return;}
        if(argument.size()<7 || argument.substr(0,6)!="SCENE*") {
            if(prefix_checked) {fail("invalid location as parameter");return;}
        }
        const std::string target=argument.size()>6?argument.substr(6):std::string();
        if(auto* existing=find_scene(target)) {
            if(existing==scene) {fail("Videlicet: SAVE_AS onto the scene itself is not reconstructed (use SAVE)");return;}
            if(existing->references!=0) {pending("SCENE SAVE_AS onto a loaded, referenced scene (Pool::Replace_all_copys_of_object)");return;}
            if(prefix_checked) close_scene(existing); // the copy is replaced: the next LOAD reads the new file
        }
        if(!write_scene_to(*scene,target)) return;
        gui_command("ICON_CHANGED SCENE*"+target);
        if(prefix_checked) gui_command("ICON_CHANGED SCENE*"+source);
        answer("1");
    }
    // ---- the five database pools: the file side of Pool::_command 00613EE0 (docs/ARTIST_DATABASES.md) -----------------------------------------------
    PoolStore& store_of(const std::string& name,const char* directory) {
        auto& slot=pool_stores[name];
        if(!slot) slot=std::make_unique<PoolStore>(name,options.pool/directory,options.save_root.empty()?std::filesystem::path():options.save_root/directory,
                                                   std::vector<std::filesystem::path>{options.pool,options.config_directory});
        return *slot;
    }
    // answer_cb first, then command_cb (the GUI lines)
    void apply(const PoolReply& reply) {
        if(reply.failed) {fail(reply.error);return;}
        if(reply.answer) answer(*reply.answer);
        for(const auto& line:reply.gui) gui_command(line);
    }
    // An argument "<POOL>*<location>" (Pool::Move / Copy take `from(len(POOL)+1)` without looking at the prefix; the replica requires it).
    static std::optional<std::string> pool_argument(const std::string& pool,const std::string& text) {
        if(text.size()>pool.size()+1 && text.compare(0,pool.size()+1,pool+"*")==0) return text.substr(pool.size()+1);
        return std::nullopt;
    }
    // The folder argument of COPY_GROUP / MOVE_GROUP: the root when the text is not longer than "<POOL>*" (Pool::Copy_group 0060EED0).
    static std::optional<std::string> pool_folder_argument(const std::string& pool,const std::string& text) {
        if(text.size()<pool.size()+1 || text==pool+"*") return std::string();
        return pool_argument(pool,text);
    }
    // The common verbs of every database pool (EXIST, FOLDER_EXIST, ADD_GROUP, COPY_GROUP, MOVE_GROUP, DELETE, FORCE_DELETE, MOVE, COPY, KEY_SET, KEY_GET, SEARCH, SEARCH_DETAIL).
    // The pools of a unit are read only to this project: reads see the save root laid over the pool, every write goes below <save root>\<directory> and only for the GUI.
    // Returns false for a verb that is not one of these.
    bool pool_common(const std::string& pool,const char* directory,const Record& location,const std::string& verb,const Record& arguments) {
        const std::string element=location.fields()>=2?location[2]:std::string();
        auto& store=store_of(pool,directory);
        const auto fields=[&] {std::vector<std::string> out;for(std::size_t i=1;i<=arguments.fields();++i) out.push_back(arguments[i]);return out;};
        if(verb=="EXIST") {
            if(element.empty()) {fail("need location");return true;}
            answer(store.object_exists(element)?"1":"0");return true;
        }
        if(verb=="FOLDER_EXIST") {
            if(element.empty()) {fail("need location");return true;}
            answer(store.folder_exists(element)?"1":"0");return true;
        }
        if(verb=="KEY_GET") {apply(store.key_get(element));return true;}
        if(verb=="SEARCH" || verb=="SEARCH_DETAIL") {apply(store.search(fields(),verb=="SEARCH_DETAIL"));return true;}
        const bool writes=verb=="ADD_GROUP" || verb=="COPY_GROUP" || verb=="MOVE_GROUP" || verb=="DELETE" || verb=="FORCE_DELETE" || verb=="MOVE" || verb=="COPY" || verb=="KEY_SET";
        if(!writes) return false;
        const bool scene=pool=="SCENE";
        if(!gui_origin && scene && verb=="DELETE" && options.delete_runtime_scenes && PoolStore::runtime_location(element)) {
            // VizConnection.ClearAllScenes: CLOSE then DELETE of the controller's runtime copies.
            const auto reply=store.remove_runtime_object(element);
            apply(reply);
            if(!reply.failed) if(auto* loaded=find_scene(element); loaded && loaded->references==0) close_scene(loaded);
            return true;
        }
        if(!gui_origin) {pending(pool+" "+verb+" (database file operation)");return true;}
        if(verb=="ADD_GROUP") {apply(store.add_group(element,arguments[0]));return true;}
        if(verb=="KEY_SET") {apply(store.key_set(element,fields()));return true;}
        if(verb=="COPY_GROUP" || verb=="MOVE_GROUP") {
            if(arguments[0].empty()) {fail("need argument");return true;}
            const auto target=pool_folder_argument(pool,arguments[0]);
            if(!target) {fail("invalid location as parameter");return true;}
            apply(verb=="COPY_GROUP"?store.copy_group(element,*target):store.move_group(element,*target));
            return true;
        }
        if(verb=="DELETE" || verb=="FORCE_DELETE") {
            if(element.empty()) {fail("need location");return true;}
            const auto reply=store.remove(element,verb=="FORCE_DELETE");
            apply(reply);
            if(scene && !reply.failed) if(auto* loaded=find_scene(element); loaded && loaded->references==0) close_scene(loaded);
            return true;
        }
        // MOVE / COPY of one object
        if(element.empty()) {fail("need location");return true;}
        if(arguments[0].empty()) {fail(verb=="MOVE"?"need location":"need destination location a argument");return true;}
        const auto target=pool_argument(pool,arguments[0]);
        if(!target) {fail("invalid location as parameter");return true;}
        if(scene) {
            if(*target==element) {fail("Videlicet: "+std::string(verb=="MOVE"?"moving":"copying")+" a scene onto itself is not reconstructed");return true;}
            if(find_scene(*target)) {pending("SCENE "+verb+" onto a loaded scene (Pool::Replace_all_copys_of_object)");return true;}
            if(verb=="MOVE" && find_scene(element)) {pending("SCENE MOVE of a loaded scene (the editing session names the scene by its location)");return true;}
        }
        apply(verb=="MOVE"?store.move_object(element,*target):store.copy_object(element,*target));
        return true;
    }
    // `GEOM*<n>` / `GEOM*#<n>`: the object number of a container whose geometry is addressed
    static std::optional<std::uint32_t> geometry_number(const std::string& element) {
        const std::string digits=!element.empty() && element[0]=='#'?element.substr(1):element;
        if(digits.empty() || digits.find_first_not_of("0123456789")!=std::string::npos) return std::nullopt;
        return static_cast<std::uint32_t>(atoi_prefix(digits));
    }
    // Pool::_command COPY / SAVE_TO_DATABASE of the geometry of a container (the Object database's drop). A geometry that is a pool reference (`REFERENCE`) is a pool object and
    // is copied as a file (Pool::Copy 0060E610). An inline geometry (DEFAULT) is saved with GEOMETRY::Save(OTC_String) 004AFDA0: a Peak_Geom file (type 4, VIZ.cfg FILE_COMPRESSION
    // Geometries) holding the record GEOMETRY::Save(evFile) 004AFC10 writes, which the A1 codec reproduces byte for byte. The engine first renders the object's icon (Geompool::create_icon 004C1C90,
    // OpenGL through ICON_EDITOR) and saves it with ICON::Save: that thumbnail is not reconstructed, so no .icon is written (the UI keeps its placeholder).
    void copy_container_geometry(Scene& scene,std::uint32_t number,const std::string& verb,const Record& arguments) {
        auto& store=store_of("GEOM","geom");
        const auto held=scene.edit->container_geometry(number);
        if(!held) {fail("Geompool: unknown Geometry");return;}
        if(arguments[0].empty()) {fail(verb=="COPY"?"need destination location a argument":"need location as parameter");return;}
        const auto target=pool_argument("GEOM",arguments[0]);
        if(!target) {fail("invalid location as parameter");return;}
        if(!held->pool_location.empty()) {apply(store.copy_object(held->pool_location,*target));return;}
        std::string error;
        const auto path=store.overlay_object_path(*target,".peak",error);
        if(!path) {fail(error);return;}
        try {
            unsigned level=1;
            if(const auto value=runtime::viz_cfg_value(options.config_directory,"Geometries")) level=unsigned(atoi_prefix(*value));
            const auto bytes=peak::encode_file(scene_save::geometry_header(level),scene_save::write_geometry(*held->inline_geometry));
            std::ofstream out(*path,std::ios::binary|std::ios::trunc);
            if(!out) throw std::runtime_error("failed to open file");
            out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
            out.close();
            if(!out) throw std::runtime_error("failed to write file");
        } catch(const std::exception& e) {fail(std::string("Videlicet: saving the geometry failed: ")+e.what());return;}
        write_object_icon(*path,"GEOM");
        answer(verb=="COPY"?"0":"1");
        gui_command("ICON_CHANGED GEOM*"+*target);
    }
    // ---- the loaded objects of the Material pool (Materialpool::command 005DC9F0, Pool::_command 00613EE0, Material::command 005B1C40) ---------------------------------------
    // A pool material is edited by the same handlers as the material of a container (A2: Material::command): each loaded pool material lives in a hidden one container session
    // whose material is the object, and `MATERIAL*<location>*<part> <verb>` runs `<part> <verb>` on that container's MATERIAL. Saved with Material::Save(OTC_String) 005B0BE0: a
    // Peak_Material file (type 6, VIZ.cfg FILE_COMPRESSION Materials) holding the Material::Save(evFile) record 005B1970. There is no native Peak_Material file in the mounted pools to
    // compare with (docs/ARTIST_DATABASES.md). The icon (Materialpool::create_icon 005DC970: Material::draw_icon through ICON_EDITOR, OpenGL) is not reconstructed: no .icon is written.
    struct PoolMaterial {
        std::string location;      // "#<number>" for an object made by NEW (not in the database), else the database location
        bool is_db=false;
        int changed=0,saved=0;     // OBJECTBASE::changed against Pool::save_changed
        std::unique_ptr<scene_edit::SceneEditor> holder;
    };
    std::vector<std::unique_ptr<PoolMaterial>> pool_materials;
    static constexpr const char* holder_scene="MaterialHolder";
    PoolMaterial* find_pool_material(const std::string& location) {
        for(auto& m:pool_materials) if(m->location==location) return m.get();
        return nullptr;
    }
    std::unique_ptr<scene_edit::SceneEditor> material_holder(const doc::MaterialDoc& material) {
        auto config=scene_config();
        auto scene=scene_edit::default_scene(config);
        auto container=scene_edit::default_container(config);
        container.material=material;
        scene.tree.roots.push_back(doc::ContainerNode{std::move(container),{}});
        return std::make_unique<scene_edit::SceneEditor>(scene_edit::SceneEditor::from_document(std::move(scene),config,holder_scene,1));
    }
    static doc::MaterialDoc material_of(const PoolMaterial& m) {
        const auto document=m.holder->document();
        return std::get<doc::MaterialDoc>(document.tree.roots.at(0).container.material);
    }
    PoolMaterial* load_pool_material(const std::string& location) {
        if(auto* loaded=find_pool_material(location)) return loaded;
        const auto file=store_of("MATERIAL","material").object_file(location);
        if(!file) return nullptr;
        try {
            std::ifstream in(*file,std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            const auto loaded=peak::load(bytes);
            if(loaded.header.kind!="Peak_Material") return nullptr;
            auto object=std::make_unique<PoolMaterial>();
            object->location=location;object->is_db=true;
            object->holder=material_holder(scene_save::parse_material(loaded.payload));
            pool_materials.push_back(std::move(object));
            return pool_materials.back().get();
        } catch(const std::exception& e) {log.push_back("loading material "+location+": "+e.what());return nullptr;}
    }
    // Pool::save_to_database 006128E0 / Pool::_command SAVE: Material::Save(OTC_String) to the overlay's file of `target`
    bool write_pool_material(PoolMaterial& material,const std::string& target) {
        auto& store=store_of("MATERIAL","material");
        std::string error;
        const auto path=store.overlay_object_path(target,".peak",error);
        if(!path) {fail(error);return false;}
        try {
            unsigned level=1;
            if(const auto value=runtime::viz_cfg_value(options.config_directory,"Materials")) level=unsigned(atoi_prefix(*value));
            const auto bytes=peak::encode_file(scene_save::material_header(level),scene_save::write_material(material_of(material)));
            std::ofstream out(*path,std::ios::binary|std::ios::trunc);
            if(!out) throw std::runtime_error("failed to open file");
            out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
            out.close();
            if(!out) throw std::runtime_error("failed to write file");
        } catch(const std::exception& e) {fail(std::string("Videlicet: saving the material failed: ")+e.what());return false;}
        return true;
    }
    void material_pool(const Record& location,const std::string& verb,const Record& arguments) {
        const std::string element=location.fields()>=2?location[2]:std::string();
        if(location.fields()>=3) {
            // an object command (Material::command 005B1C40) of a loaded material
            auto* material=find_pool_material(element);
            if(!material && auto_load_objects()) material=load_pool_material(element);
            if(!material) {fail("unknown Material");return;}
            std::string line=std::string("SCENE*")+holder_scene+"*TREE*1*MATERIAL";
            for(std::size_t i=3;i<=location.fields();++i) line+="*"+location[i];
            line+=" "+verb;
            if(!arguments.whole().empty()) line+=" "+arguments.whole();
            try {
                const auto before=material_of(*material);
                const auto text=material->holder->execute(line);
                if(!(before==material_of(*material))) ++material->changed;
                if(!text.empty()) answer(text);
            } catch(const scene_edit::CommandError& e) {
                if(dynamic_cast<const scene_edit::Unreconstructed*>(&e)) pending(std::string(e.what())); else fail(e.what());
            }
            return;
        }
        if(verb=="NEW" && element.empty()) {
            // Pool::Create 00612270: the object is named `#<system number>`, is_db false, nothing is written (Materialpool::create_object: Material::Material 005B1360)
            if(!arguments[0].empty()) {pending("MATERIAL NEW <built in>");return;}
            auto object=std::make_unique<PoolMaterial>();
            object->location="#"+std::to_string(next_object_id++);
            object->holder=material_holder(scene_edit::default_material());
            const auto name=object->location;
            pool_materials.push_back(std::move(object));
            answer("MATERIAL*"+name);
            return;
        }
        if(element.empty() && verb=="INFO") {   // Pool::_command INFO: "Pool: <POOL> " and "nr:%d db=%d   loc=<%s> ref=%d" per element
            std::string text="Pool: MATERIAL ";
            int index=0;
            for(const auto& m:pool_materials) text+="nr:"+std::to_string(index++)+" db="+(m->is_db?"1":"0")+"   loc=<"+m->location+"> ref=0";
            answer(text);
            return;
        }
        if(element.empty() && verb=="CLEANUP") {pool_materials.clear();return;}   // Pool::Cleanup 006114E0
        if(element.empty()) return;  // the common verbs were handled before
        if(verb=="LOAD") {
            if(load_pool_material(element)) answer("1");else fail("Invalid Location");
            return;
        }
        if(verb=="CLOSE") {
            // Pool::element_close 00611BF0 (a loaded object an editor still references is closed only with FORCE: the editors here hold no references)
            auto it=std::find_if(pool_materials.begin(),pool_materials.end(),[&](const auto& m){return m->location==element;});
            if(it!=pool_materials.end()) pool_materials.erase(it);
            answer(" ");
            return;
        }
        if(verb=="IS_CHANGED" || verb=="SAVE" || verb=="SAVE_AS" || verb=="SAVE_TO_DATABASE" || verb=="RELOAD" || verb=="COPY") {
            auto* material=find_pool_material(element);
            if(verb=="RELOAD") {if(!material) load_pool_material(element);return;}
            if(!material) {
                if(verb=="IS_CHANGED" || verb=="SAVE") fail("Unknown MATERIAL: "+element);
                else if(verb=="COPY") {pool_common("MATERIAL","material",location,verb,arguments);}
                else fail(verb=="SAVE_AS"?"invalid location":"Invalid Location");
                return;
            }
            if(verb=="IS_CHANGED") {answer(material->saved<material->changed?"1":"0");return;}
            if(!gui_origin) {pending("MATERIAL "+verb+" (database file operation)");return;}
            if(verb=="SAVE") {
                if(!material->is_db) return;
                if(!write_pool_material(*material,element)) return;
                material->saved=material->changed;
                gui_command("ICON_CHANGED MATERIAL*"+element);
                return;
            }
            if(verb=="COPY" && material->is_db) {pool_common("MATERIAL","material",location,verb,arguments);return;}
            // SAVE_AS / SAVE_TO_DATABASE (and COPY of an object that is not in the database): the argument is `MATERIAL*<target>`
            if(arguments[0].empty()) {fail(verb=="COPY"?"need destination location a argument":"need location as parameter");return;}
            const auto target=pool_argument("MATERIAL",arguments[0]);
            if(!target) {fail("invalid location as parameter");return;}
            if(!PoolStore::valid_location(*target)) {fail("Videlicet: saving a material is refused: <"+*target+"> is not a database location of folders and a name");return;}
            if(!write_pool_material(*material,*target)) return;
            if(verb=="COPY") {answer("0");gui_command("ICON_CHANGED MATERIAL*"+*target);return;}
            answer("1");
            gui_command("ICON_CHANGED MATERIAL*"+*target);
            if(verb=="SAVE_AS") gui_command("ICON_CHANGED MATERIAL*"+element);
            return;
        }
        pending("MATERIAL "+verb);
    }
    // The words Pool::_command 00613EE0 knows (its string compares, in order). Geompool::command 004C1650 hands a pool-level command (location `GEOM` or `GEOM*<name>`) that is not
    // IMPORT or GET_BUILT_IN to it, and only when it returns 0 (none of these words) answers "Geompool needs command IMPORT or GET_BUILT_IN".
    static bool pool_command_word(const std::string& verb) {
        static const std::set<std::string> words{"CLOSE","CLEANUP","GET_GROUPS","GET_GROUPS_DETAIL","GET_GROUPS_DOWN","GET_ALL_GROUPS","ADD_GROUP","COPY_GROUP","MOVE_GROUP","GET",
            "GET_DETAIL","DELETE","FORCE_DELETE","CHANGE_DATE","MOVE","EXIST","FOLDER_EXIST","COPY_IN_MEMORY","COPY","IS_IMPORTABLE","SEARCH","SEARCH_DETAIL","KEY_SET","KEY_GET",
            "SAVE","IS_CHANGED","GET_ICON","NEW","LOAD_COPY","IMAGE","CREATE_REFERANCE","SAVE_AS","SAVE_TO_DATABASE","INFO","LOAD","LOAD_ALL","RELOAD"};
        return words.count(verb)!=0;
    }
    // Geompool::command 004C1650 after IMPORT / GET_BUILT_IN and the reconstructed Pool::_command words (pool_browse):
    // - a pool-level location (`GEOM`, `GEOM*<name>`): a Pool::_command word that is not reconstructed stays a stop; any other word is the error "Geompool needs command IMPORT or
    //   GET_BUILT_IN" (Pool::_command returned 0);
    // - `GEOM*<name>*<part>...`: Pool::activate_element 00611830 (bReload = VIZ.cfg AutoLoadObjects) finds the loaded element or, with AutoLoadObjects, loads it from the database;
    //   -1 (not loaded, or not in the database) is the error "Geompool: unknown Geometry". A found element's GEOMETRY::command 004B1810 runs on the rest of the location.
    void geompool_command(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<=2) {
            if(pool_command_word(verb)) {pending("GEOM "+verb);return;}
            fail("Geompool needs command IMPORT or GET_BUILT_IN");return;
        }
        const std::string element=location[2];
        auto& store=store_of("GEOM","geom");
        auto& loaded=loaded_pool_objects["GEOM"];
        if(!loaded.count(element) && auto_load_objects() && PoolStore::valid_location(element) && store.object_exists(element)) loaded.insert(element);
        if(!loaded.count(element)) {fail("Geompool: unknown Geometry");return;}
        (void)arguments;
        // GEOMETRY::command 004B1810 switches on S4L of the first field (TYPE, TREE, POOL_LOCATION, SHADING, NAME, LOD, FACE, ANIMATION, DETAIL; OBJECT_TYPE GET) and hands any
        // other word to its data object; a DEFAULT (type 0) group geometry has none, so the word is "unknown command <verb>". The words themselves are not reconstructed
        // for pool geometries.
        const std::string& head=location[3];
        static const char* const words[]={"TYPE","TREE","POOL","SHAD","NAME","LOD","FACE","ANIM","DETA"};
        bool known=head=="OBJECT_TYPE";
        for(const char* w:words) known=known || (std::string_view(w).size()==4?head.compare(0,4,w)==0 && head.size()>=4:head==w);
        if(!known) {
            std::optional<doc::GeometryDoc> held;
            try {
                if(const auto file=store.object_file(element)) {
                    std::ifstream in(*file,std::ios::binary);
                    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
                    const auto loaded_file=peak::load(bytes);
                    if(loaded_file.header.kind=="Peak_Geom") held=scene_save::parse_geometry(loaded_file.payload);
                }
            } catch(const std::exception&) {held.reset();}
            if(held && held->type==0 && std::holds_alternative<std::monostate>(held->data)) {fail("unknown command "+verb);return;}
        }
        pending("GEOM*<pool geometry>*"+head+" "+verb+" (GEOMETRY::command 004B1810 on a loaded pool geometry)");
    }
    // Pool::activate_element 00611830 finds a pool geometry by its element location: only an explicit `GEOM*<path> LOAD` (or AutoLoadObjects) makes the pool path one.
    // The geometries a scene's containers create (CONTAINER::Load 578FF0 / GEOM SET: Pool::Create, then GEOMETRY::operator=) are elements named "#<n>", never the pool path:
    // stock viz answers `GEOM*domestic/icons/common/Moon*TYPE GET` "Geompool: unknown Geometry" even while a container uses Moon, and GEOM INFO lists only "#<n>" db=0
    // elements (G:/OS2-stage/integ/runs/geomq-viz/transcript.tsv lines 10-20). The same from the GUI: the editor's GEOM GET names the container's copy `GEOM*#<n>`.
    bool pool_geometry_active(const std::string& element) {
        return loaded_pool_objects["GEOM"].count(element) || auto_load_objects();
    }
    // A pool geometry's GEOMETRY::Save record (the Peak_Geom file of `GEOM*<location>` or `<location>`), for the containers that reference it (SceneConfig::pool_geometry)
    std::optional<doc::GeometryDoc> load_pool_geometry(const std::string& location) {
        const std::string element=location.rfind("GEOM*",0)==0?location.substr(5):location;
        if(!PoolStore::valid_location(element)) return std::nullopt;
        try {
            const auto file=store_of("GEOM","geom").object_file(element);
            if(!file) return std::nullopt;
            std::ifstream in(*file,std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            const auto loaded=peak::load(bytes);
            if(loaded.header.kind!="Peak_Geom") return std::nullopt;
            return scene_save::parse_geometry(loaded.payload);
        } catch(const std::exception&) {return std::nullopt;}
    }
    // VIZ.cfg AutoLoadObjects (m_bgLoader.iAutoLoadObjects): with it an object command on an object that is not loaded loads it (Pool::activate_element 00611830 with bReload), without it the
    // command answers "unknown <Pool>". Both mounted units say 0.
    bool auto_load_objects() const {
        const auto value=runtime::viz_cfg_value(options.config_directory,"AutoLoadObjects");
        return value && atoi_prefix(*value)!=0;
    }
    // The picture a loaded pool image holds: what PICTURE::command 005B9E70 answers (NAME, SIZE, TYPE, VIDEO_SOURCE, ...). Read from the Peak_Image file the object came from.
    // `picture` is the in-memory PICTURE (picture_from_peak): the editing operations (src/picture_ops.cpp) act on its original data; `changed` / `saved` are OBJECTBASE::changed against
    // Pool::save_changed (IS_CHANGED, SAVE).
    struct LoadedImage {unsigned width=0,height=0,format=0;bool readable=false;std::shared_ptr<runtime::StillPicture> picture;int changed=0,saved=0;std::string name;
                        std::uint32_t dynamic=0;  // PICTURE::m_eDynamicImage: 0 none, 1 procedural, 2 subscene (the file's 0712)
                        std::uint32_t size_mode[2]{4,4};  // PICTURE::m_eDynamicImageSize (0716 / 0717): indices of dynamicImageSizeTable
                        std::optional<scene::SubsceneImage> subscene;  // m_pSubSceneImageData (0748)
                        std::optional<procedural::Image> procedural;};  // m_pProceduralImageData (071C; made by setIsDynamic or a DYNAMIC*PROCEDURAL command)
    std::map<std::string,LoadedImage> loaded_images;
    procedural::NoiseState noise_state;  // the CRT rand state and P_noise2's start flag of the process
    // `IMAGE NEW <IMAGE*location>`: Pool::_command 00613EE0 NEW -> Pool::Create(location) 00613650. The argument must start with the pool's name ("IMAGE"), else Create
    // returns null and the answer is "could not create object"; a BUILT_IN*... argument is Create_built_in_object. Create makes a new element "#<system number>" (is_db
    // false) and copies the named object into it: loaded from its file when the pool does not hold it (or holds the database copy), else PICTURE::operator= of the
    // loaded one; Set_element_name gives it the source's last path component. The answer is "IMAGE*#<n>". Without an argument Pool::Create() 00612270 makes an empty
    // PICTURE (Imagepool::create_object 005D0460), which is not reconstructed here.
    void image_new(const std::string& source) {
        if(source.empty()) {pending("IMAGE NEW without a source (Pool::Create 00612270: an empty PICTURE)");return;}
        if(source.rfind("BUILT_IN",0)==0) {pending("IMAGE NEW of a built-in image (Imagepool::Create_built_in_object 005D1EA0)");return;}
        if(source.size()<5 || source.compare(0,5,"IMAGE")!=0) {fail("could not create object");return;}
        const std::string element=source.size()>6?source.substr(6):std::string();
        LoadedImage copy;
        if(element.rfind("#",0)==0) {pending("IMAGE NEW of a new image "+source+" (PICTURE::operator= of an element that is not from the database)");return;}
        if(PoolStore::valid_location(element) && store_of("IMAGE","image").object_exists(element)) {
            copy=read_image_header(*store_of("IMAGE","image").object_file(element));
            dynamic_image_size(copy);
        }
        if(!copy.readable) {pending("IMAGE NEW of "+source+": the pool has no readable picture there (Pool::Create keeps an empty PICTURE)");return;}
        const auto slash=element.rfind('/');
        copy.name=slash==std::string::npos?element:element.substr(slash+1);
        copy.changed=copy.saved=0;
        const std::string location="#"+std::to_string(next_object_id++);
        loaded_images[location]=std::move(copy);
        loaded_pool_objects["IMAGE"].insert(location);
        answer("IMAGE*"+location);
    }
    static LoadedImage read_image_header(const std::filesystem::path& file) {
        LoadedImage out;
        try {
            std::ifstream in(file,std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            const auto file_data=peak::load(bytes);
            std::optional<scene::DynamicImage> dynamic;
            try {
                const auto tags=peak::parse_tags(file_data.payload);
                dynamic=scene::read_dynamic_image(tags);
                if(dynamic) {
                    out.dynamic=dynamic->type;out.size_mode[0]=dynamic->width_mode;out.size_mode[1]=dynamic->height_mode;
                    if(dynamic->type==2) out.subscene=scene::read_subscene_image(tags);
                }
                // LoadWithSave 005BB440 0x71C: proceduralImageData::Load 0061BEA0 into a new object (whatever the dynamic type)
                for(std::size_t i=0;i<tags.nodes.size();++i) if(tags.nodes[i].group==7 && tags.nodes[i].subtype==0x1c) {
                    out.procedural.emplace();procedural::load(*out.procedural,tags,i);break;
                }
            } catch(const std::exception&) {dynamic.reset();out.dynamic=0;out.subscene.reset();}
            try {
                out.picture=render::picture_from_peak(file_data);
                const auto& original=out.picture->original();
                out.width=original.width();out.height=original.height();out.format=original.format();out.readable=true;
            } catch(const std::exception&) {
                out.picture.reset();
                // a subscene picture has no pixel data (PICTURE::LoadWithSave 005BB440: original->m_bNoImageData unless GRAB): the PICTURE is loaded all the same, with the
                // format of 0715 and the saved size 0713 / 0714 (setDynamicImageSize then sets the size from the size modes, dynamic_image_size)
                // a procedural picture's pixels are made at its first draw (m_bRebildDynamic, PICTURE::updateDynamicImage 005B8940): dynamic_image_size makes them
                if(!dynamic || !((dynamic->type==2 && out.subscene) || (dynamic->type==1 && out.procedural))) throw;
                out.width=dynamic->width;out.height=dynamic->height;out.format=dynamic->format;out.readable=true;
            }
            if(out.dynamic==2 && out.subscene && out.subscene->scene_type==2) {
                // LoadWithSave 005BB81B..5BB863: a transition subscene (typeOtherTransition) becomes setIsDynamicVideoSize (both modes VIDEO), render mode 2 (ALWAYS) and
                // setSceneType(typeOtherScene) 00661450 (which turns a CUBEMAP viewer into camera 0)
                out.size_mode[0]=out.size_mode[1]=9;
                out.subscene->update_mode=2;
                out.subscene->scene_type=1;
                if(out.subscene->viewer==2) {out.subscene->viewer=0;out.subscene->camera=0;}
            }
        } catch(const std::exception&) {out.picture.reset();out.readable=false;}
        return out;
    }
    // PICTURE::m_eDynamicImage of a pool picture (a loaded one, else as its file loads); empty when the pool has no readable picture there
    std::optional<std::uint32_t> pool_image_dynamic(const std::string& location) {
        const std::string element=location.rfind("IMAGE*",0)==0?location.substr(6):location;
        if(const auto found=loaded_images.find(element);found!=loaded_images.end()) return found->second.readable?std::optional<std::uint32_t>(found->second.dynamic):std::nullopt;
        if(!PoolStore::valid_location(element)) return std::nullopt;
        if(const auto cached=image_dynamic_cache.find(element);cached!=image_dynamic_cache.end()) return cached->second;   // the pool files are read only
        const auto file=store_of("IMAGE","image").object_file(element);
        std::optional<std::uint32_t> type;
        if(file) {const auto image=read_image_header(*file);if(image.readable) type=image.dynamic;}
        image_dynamic_cache[element]=type;
        return type;
    }
    std::map<std::string,std::optional<std::uint32_t>> image_dynamic_cache;
    // PICTURE::setDynamicImageSize 005B8B00: both sizes from the modes (dynamicImageSizeTable 8 .. 2048; VIDEO = VID_output_size, 540 for an interlaced 1080 output unless
    // renderoption dynamic_image_type is 5); nothing when either is 0. Only a picture without pixel data is resized here (PICTURE_DATA::set_size of pixels is not modelled).
    void dynamic_image_size(LoadedImage& image) {
        if(image.picture && image.dynamic!=1) return;
        int size[2]{0,0};
        for(int i=0;i<2;++i) {
            const auto mode=image.size_mode[i];
            if(mode>=1 && mode<=8) size[i]=8<<(mode-1);
            else if(mode==10) size[i]=2048;
            else if(mode==9) {
                if(const auto output=gui_output_size()) {
                    size[i]=i==0?output->first:output->second;
                    const auto& data=cfg_state();
                    if(i==1 && size[i]==1080 && data.VID_output_interlaced && data.ro_dynamic_image_type!=5) size[i]=540;
                }
            }
        }
        if(size[0]!=0 && size[1]!=0) {image.width=unsigned(size[0]);image.height=unsigned(size[1]);}
        procedural_pixels(image,true);
    }
    // PICTURE::updateDynamicImage 005B8940 at the next draw of a procedural picture (TEXTURE::draw 00668BB2): when the picture is to be rebuilt (m_bRebildDynamic: load,
    // setIsDynamic, a size change) or the procedural image needs an update, proceduralImageData::updatePixels 00619100 writes the original data at its size and format.
    // Made at once here instead of at the draw (the pixels are the same; the draw's m_bDynmaicNeedSave / set_changed / redraw counter are not modelled).
    // The picture's PICTURE_DATA is (re)allocated at the size: set_size reallocates, the generator writes every pixel.
    void procedural_pixels(LoadedImage& image,bool rebuild) {
        if(image.dynamic!=1 || !image.procedural) return;
        if(!rebuild && !image.procedural->need_update) return;
        if(image.width==0 || image.height==0) return;
        if(!image.picture) image.picture=runtime::StillPicture::create_api_image(image.width,image.height,image.format);
        auto& data=image.picture->original();
        if(data.width()!=image.width || data.height()!=image.height) data.set_size(image.width,image.height);
        if(data.format()!=image.format) data.set_format(image.format);
        std::vector<std::uint8_t> pixels(std::size_t(image.width)*image.height*procedural::pixel_size(image.format));
        if(pixels.empty() || data.storage()!=runtime::PictureData::Storage::owned || data.recorded_size()!=pixels.size()) return;
        procedural::update_pixels(*image.procedural,noise_state,pixels,image.width,image.height,image.format);
        data.write(pixels);
        pictures_redraw();
    }
    // A changed picture redraws the windows that draw it (PICTURE::updateDynamicImage / set_changed raise the redraw counter): every scene editor is drawn again.
    void pictures_redraw() {
        if(editors) for(auto* editor:editors->editors()) editor->dirty=true;
    }
    // PICTURE::DynamicImageCommand 005B9730: `IMAGE*<location>*DYNAMIC*<word>...` of a dynamic picture. PROCEDURAL goes to proceduralImageData::command 0061B540
    // (src/procedural_image.cpp), SUBSCENE to subSceneImageData::command 00663040 (made by its constructor 00661490 when the picture has none), WIDTH / HEIGHT GET / SET the size modes
    // (dynamicImageSizeTable, getDynamicImageSize 005B4BF0: an unknown name is 0 = NONE, then setDynamicImageSize), FORMAT GET / SET the original's format
    // (PICTURE_DATA::convertFormatName 005BCBA0: an unknown name is 0, which FORMAT GET answers as "ERROR"); any other word answers nothing.
    void dynamic_image_command(LoadedImage& image,const std::string& element,const Record& location,const std::string& verb,const Record& arguments) {
        static const char* const size_table[]={"NONE","8","16","32","64","128","256","512","1024","VIDEO","2048"};
        const std::string word=location[4];
        if(word=="PROCEDURAL") {
            // made by its constructor 005B41D0 when the picture has none, whatever the dynamic type; the pixels follow at the next draw of a procedural picture only
            if(!image.procedural) image.procedural.emplace();
            procedural::command(*image.procedural,location,5,verb,arguments,{
                [&](const std::string& text){answer(text);},[&](const std::string& text){fail(text);},
                [&](const std::string& text){pending("IMAGE*"+element+"*DYNAMIC*PROCEDURAL "+verb+": "+text);}});
            procedural_pixels(image,false);
            return;
        }
        if(word=="SUBSCENE") {
            if(!image.subscene) {image.subscene=scene::SubsceneImage{};image.subscene->update_mode=1;}  // the constructor: renderModeOnChange
            subscene_command(*image.subscene,location,5,verb,arguments);
            // a CUBEMAP viewer needs square power-of-two sizes: 128 x 128 when the modes differ or are VIDEO (the texture quality it also sets is not modelled)
            if(image.subscene->viewer==2 && (image.size_mode[0]!=image.size_mode[1] || image.size_mode[0]==9)) {image.size_mode[0]=image.size_mode[1]=5;dynamic_image_size(image);}
            return;
        }
        if(word=="WIDTH" || word=="HEIGHT") {
            auto& mode=image.size_mode[word=="WIDTH"?0:1];
            if(verb=="GET") {answer(mode<11?size_table[mode]:"");return;}
            if(verb!="SET") {fail("Location DYNAMIC*"+word+"  needs  command SET or GET");return;}
            mode=0;
            for(std::uint32_t i=0;i<11;++i) if(arguments[0]==size_table[i]) {mode=i;break;}
            dynamic_image_size(image);return;
        }
        if(word=="FORMAT") {
            if(verb=="GET") {
                switch(image.format) {
                    case 0x1906:answer("ALPHA");break;
                    case 0x1907:answer("RGB");break;
                    case 0x1908:answer("RGBA");break;
                    case 0x1909:answer("LUMINANCE");break;
                    case 0x190A:answer("LUMINANCE_ALPHA");break;
                    default:answer("ERROR");break;
                }
                return;
            }
            if(verb!="SET") {fail("Location DYNAMIC*FORMAT needs command SET or GET");return;}
            const std::string& name=arguments[0];
            const unsigned format=name=="ALPHA"?0x1906u:name=="RGB"?0x1907u:name=="RGBA"?0x1908u:name=="LUMINANCE"?0x1909u:name=="LUMINANCE_ALPHA"?0x190Au:0u;
            if(image.picture && image.dynamic!=1) {pending("IMAGE*"+element+"*DYNAMIC*FORMAT SET of a picture with pixel data (PICTURE_DATA::set_format)");return;}
            image.format=format;
            procedural_pixels(image,true);return;
        }
    }
    // subSceneImageData::command 00663040 from `at` (the word after SUBSCENE); nothing without one. CAMERA / LIGHT are CP_VALUE_INT 00545490 ("%d"; SET needs exactly one
    // argument), ALWAYS_VISIBLE / DRAW_ME CP_STATE_BOOL 00544F80. RENDER only forces a redraw (COMMAND / GRAB modes): no answer. The enums: renderMode AUTO 0, CHANGE 1, ALWAYS 2,
    // COMMAND 3, GRAB 4; cameraType CAMERA 0, LIGHT 1, CUBEMAP 2, REMOTE 3; subSceneType LOCAL 0, OTHER 1 (2 transition answers nothing), SUBLOCAL 3; cropSceneType NONE 0,
    // MANUAL 1, AUTO 2. The words of the arguments are compared with the whole argument text (OTC_Record [0]).
    void subscene_command(scene::SubsceneImage& s,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        if(location.fields()<at) return;
        const std::string word=location[at];
        const auto integer=[&](const char* name,std::uint32_t& value)->bool {
            if(word!=name) return false;
            if(verb=="GET") {answer(std::to_string(std::int32_t(value)));return true;}
            if(verb!="SET") {fail(std::string("Location ")+name+" needs command SET or GET");return true;}
            if(arguments.fields()!=1) {fail("Command SET needs one int as argument");return true;}
            value=std::uint32_t(atoi_prefix(arguments[0]));return true;
        };
        const auto boolean=[&](const char* name,bool& value)->bool {
            if(word!=name) return false;
            if(verb=="GET") {answer(value?"1":"0");return true;}
            if(verb=="SET") {
                const std::string& v=arguments[0];
                if(arguments.fields()==1 && (v=="1" || v=="TRUE" || v=="YES" || v=="ON")) {value=true;return true;}
                if(arguments.fields()==1 && (v=="0" || v=="FALSE" || v=="NO" || v=="OFF")) {value=false;return true;}
                fail("Command SET needs 1/TRUE/YES/ON or 0/FALSE/NO/OFF as argument");return true;
            }
            fail(std::string("Location ")+name+" needs command SET or GET");return true;
        };
        if(integer("CAMERA",s.camera) || integer("LIGHT",s.light) || boolean("ALWAYS_VISIBLE",s.always_visible) || boolean("DRAW_ME",s.draw_me)) return;
        if(word=="RENDER") return;
        const std::string& a=arguments[0];
        if(word=="UPDATE_MODE") {
            static const char* const modes[]={"AUTO","CHANGE","ALWAYS","COMMAND","GRAB"};
            if(verb=="GET") {answer(s.update_mode<5?modes[s.update_mode]:"UNDEFINED");return;}
            if(verb!="SET") {fail("Location UPDATE_MODE needs command SET or GET");return;}
            if(a=="AUTO") s.update_mode=0;
            else if(a=="ALWAYS") s.update_mode=2;
            else if(a=="CHANGE") s.update_mode=1;
            else if(a=="COMMAND") s.update_mode=3;
            else if(a=="GRAB") s.update_mode=4;
            else fail("Location UPDATE_MODE SET needs argument AUTO, ALWAYS, CHANGE COMMAND or GRAB");
            return;
        }
        if(word=="VIEWER") {
            static const char* const viewers[]={"CAMERA","LIGHT","CUBEMAP","REMOTE"};
            if(verb=="GET") {answer(s.viewer<4?viewers[s.viewer]:"UNDEFINED");return;}
            if(verb!="SET") {fail("Location VIEWER needs command SET or GET");return;}
            if(s.scene_type!=0 && a=="CUBEMAP") {fail("VIEWER CUBEMAP can only be selcted  for type local scene");return;}
            if(a=="CAMERA") s.viewer=0;
            else if(a=="LIGHT") s.viewer=1;
            else if(a=="REMOTE") s.viewer=3;
            else if(a=="CUBEMAP") s.viewer=2;
            else fail("Location VIEWER SET needs argument CAMERA, LIGHT, CONTAINER, CUBEMAP or REMOTE");
            return;
        }
        if(word=="TYPE") {
            if(verb=="GET") {
                if(s.scene_type==0) answer("LOCAL");
                else if(s.scene_type==1) answer("OTHER");
                else if(s.scene_type==3) answer("SUBLOCAL");
                return;
            }
            if(verb!="SET") {fail("Location TYPE needs command SET or GET");return;}
            // setScene(nullptr) for LOCAL keeps m_OtcSceneName (INFERRED: the name is not cleared by TYPE SET); OTHER / SUBLOCAL turn a CUBEMAP viewer into camera 0
            if(a=="LOCAL") {s.scene_type=0;return;}
            if(a=="OTHER" || a=="SUBLOCAL") {
                s.scene_type=a=="OTHER"?1:3;
                if(s.viewer==2) {s.viewer=0;s.camera=0;}
                return;
            }
            fail("Location TYPE SET needs  argument  LOCAL OTHER TRANSITION or SUBLOCAL ");return;
        }
        if(word=="SCENE") {
            if(s.scene_type==0) {fail("Subscene is not of type other scene");return;}
            if(verb=="GET") {answer(s.scene_name);return;}
            if(verb=="SET") {s.scene_name=a;return;}   // root_get_object_for_location / setScene: which scene is drawn is not modelled
            if(verb=="CLEAR") return;                     // m_bMarkForClear, setScene(nullptr): the name stays
            fail("Location SET_SCENE  needs command SET or GET");return;
        }
        if(word=="CROP_SCENE") {
            // cropSceneData::command 00661F60 (CP_VALUE_FLOAT "%f": SIZE_X, SIZE_Y, OFFSET_X, OFFSET_Y; TYPE NONE / MANUAL / AUTO); nothing without a word after CROP_SCENE
            if(location.fields()<at+1) return;
            const std::string& c=location[at+1];
            const auto real=[&](const char* name,float& value)->bool {
                if(c!=name) return false;
                if(verb=="GET") {answer(format_double(value));return true;}
                if(verb!="SET") {fail(std::string("Location ")+name+" needs command SET or GET");return true;}
                if(arguments.fields()!=1) {fail("Command SET needs one float as argument");return true;}
                value=float(std::atof(arguments[0].c_str()));return true;
            };
            if(real("SIZE_X",s.crop_width) || real("SIZE_Y",s.crop_height) || real("OFFSET_X",s.crop_x) || real("OFFSET_Y",s.crop_y)) return;
            if(c=="TYPE") {
                if(verb=="GET") {answer(s.crop_mode==0?"NONE":s.crop_mode==1?"MANUAL":s.crop_mode==2?"AUTO":"UNDEFINED");return;}
                if(verb!="SET") {fail("Location CROP_SCENE*TYPE needs command SET or GET");return;}
                if(a=="NONE") s.crop_mode=0;
                else if(a=="MANUAL") s.crop_mode=1;
                else if(a=="AUTO") s.crop_mode=2;
                else fail("Location CROP_SCENE*TYPE command SET needs argument NONE, MANUAL or AUTO");
                return;
            }
            fail("Unknown location "+c);return;
        }
        fail("Unknown location "+word);
    }
    // `IMAGE*<location>*<part> <verb>` of a loaded pool image (Imagepool::command 005D2580 -> PICTURE::command 005B9E70). The editing operations act on the in-memory picture
    // (src/picture_ops.cpp: SIZE SET = PICTURE::Scale 005B9320, FLIP 005B9350, CROP SET 005B9380, INVERT SET 005B9450, TYPE SET = Convert_to_format); each marks the picture changed
    // (OBJECTBASE::set_changed: IS_CHANGED, SAVE). BLUR SET blurs (picture_blur = PICTURE_DATA::Blur 005BEEB0) and, like the original, then falls into the error `need command SET` (005BA3C6: no return after the call). The order of the tests is the order of PICTURE::command.
    // TEXTURE::Load -> Pool::Create(IMAGE*<location>): a scene's texture pictures are elements of the image pool under their path at scene load (stock, objnum-viz: after
    // SCENE*domestic/Nemo/LDL/Back/Back LOAD, IMAGE INFO lists `db=1 loc=<domestic/Gradients/Nemo/Gradient_Background_Regular>` and the backplate and logo, and
    // IMAGE*<path>*DYNAMIC GET / NAME GET answer; unlike geometries, which become #n copies). Registered here; the PICTURE (read_image_header, dynamic_image_size) is made
    // when a command first reaches it (scene_image_element), which answers the same.
    void register_scene_images(const Scene& scene) {
        auto& store=store_of("IMAGE","image");
        for(const auto& ref:render::asset_refs(scene.instance->source()).images) {
            const std::string element=ref.rfind("IMAGE*",0)==0?ref.substr(6):ref;
            if(PoolStore::valid_location(element) && store.object_exists(element)) loaded_pool_objects["IMAGE"].insert(element);
        }
        // SCENE::Load TEXTURE::Load for the scene background's image reference (tag 0323; active or not), e.g. IntroPageNowNight's
        // IMAGE*domestic/project_specific/Guides/METROMAPS_guide_HD: stock answers IMAGE*<path>*NAME GET after loading the scene.
        if(!scene.instance->source().background_image.empty()) {
            const auto& ref=scene.instance->source().background_image;
            const std::string element=ref.rfind("IMAGE*",0)==0?ref.substr(6):ref;
            if(PoolStore::valid_location(element) && store.object_exists(element)) loaded_pool_objects["IMAGE"].insert(element);
        }
    }
    void scene_image_element(const std::string& element) {
        if(loaded_images.count(element) || !loaded_pool_objects["IMAGE"].count(element)) return;
        if(const auto file=store_of("IMAGE","image").object_file(element)) {loaded_images[element]=read_image_header(*file);dynamic_image_size(loaded_images[element]);}
    }
    void image_object(const Record& location,const std::string& verb,const Record& arguments) {
        const std::string element=location[2];
        scene_image_element(element);
        if(!loaded_images.count(element) && auto_load_objects()) {
            if(const auto file=store_of("IMAGE","image").object_file(element)) {
                loaded_pool_objects["IMAGE"].insert(element);loaded_images[element]=read_image_header(*file);dynamic_image_size(loaded_images[element]);
            }
        }
        const auto found=loaded_images.find(element);
        if(found==loaded_images.end() || !found->second.readable) {fail("unknown Image");return;}
        auto& image=found->second;
        const std::string part=location.fields()>=3?location[3]:std::string();
        const auto base=[&] {const auto slash=element.rfind('/');return slash==std::string::npos?element:element.substr(slash+1);};
        const auto sync=[&] {const auto& original=image.picture->original();image.width=original.width();image.height=original.height();image.format=original.format();};
        const auto edited=[&] {++image.changed;sync();pictures_redraw();};
        const auto console=[&](const std::string& text) {if(!text.empty()) log.push_back(text);};
        // the pixel operations below on a picture that has no pixel data (a subscene picture: PICTURE_DATA no-image-data) are not reconstructed
        static const std::set<std::string> pixel_parts{"FLIP","BLUR","CROP","INVERT"};
        if(!image.picture && (pixel_parts.count(part) || ((part=="SIZE" || part=="TYPE") && verb=="SET"))) {
            pending("IMAGE*"+element+"*"+part+" "+verb+" of a dynamic picture without pixel data (PICTURE_DATA no-image-data)");return;
        }
        if(part=="NAME") {
            if(verb=="GET") {answer(image.name.empty()?base():image.name);return;}
            if(verb=="SET") {image.name=arguments[0];return;}
            fail("Location NAME needs command SET or GET");return;
        }
        if(part=="FLIP") {
            const auto& how=arguments[0];
            if(how!="X" && how!="Y") {fail("need argument X or Y ");return;}
            render::picture_flip(image.picture->original(),how[0]);edited();answer(" ");return;
        }
        if(part=="BLUR") {
            if(verb=="SET") {
                const float value=float(std::atof(arguments[1].c_str()));
                if(value<1.0f || value>100.0f) {fail("BLUR needs argument between 1.0 and 100.0");return;}
                render::picture_blur(image.picture->original(),value);edited();
                // no `return` in PICTURE::command after Blur: the string "need command SET" follows (kept: the UI sees an error after a blur that happened)
            }
            fail("need command SET");return;
        }
        if(part=="CROP") {
            if(verb!="SET") {fail("need command SET");return;}
            if(arguments.fields()!=4) {fail("CROP needs left, right, top and bottom offset as parameter");return;}
            const int left=atoi_prefix(arguments[1]),right=atoi_prefix(arguments[2]),up=atoi_prefix(arguments[3]),down=atoi_prefix(arguments[4]);
            if(left!=0 || right!=0 || up!=0 || down!=0) {console(render::picture_crop(image.picture->original(),left,right,up,down));edited();}
            answer(" ");return;
        }
        if(part=="SIZE") {
            if(verb=="GET") {answer(std::to_string(image.width)+" "+std::to_string(image.height));return;}
            if(verb!="SET") {fail("needs SET or GET as command");return;}
            if(arguments.fields()!=2) {fail("SIZE SET needs width and height as parameter");return;}
            const int width=atoi_prefix(arguments[1]),height=atoi_prefix(arguments[2]);
            if(int(image.width)!=width || int(image.height)!=height) {console(render::picture_scale(image.picture->original(),width,height));edited();}
            answer(" ");return;
        }
        if(part=="VIDEOSIZE") {
            if(verb!="GET") {fail("needs GET as command");return;}
            answer("0 0");return;   // video_source and device_source are 0 for a pool image
        }
        if(part=="TYPE") {
            if(verb=="GET") {
                if(image.format==0x1906) answer("ALPHA");
                else if(image.format==0x1907 || image.format==0x1909) answer("RGB");
                else if(image.format==0x1908 || image.format==0x190A) answer("RGBA");
                else fail("IMAGE is undefined");
                return;
            }
            if(verb!="SET") {fail("needs GET or SET as command");return;}
            unsigned format=0;
            if(arguments[0]=="RGB") format=0x1907;
            else if(arguments[0]=="ALPHA") format=0x1906;
            else {fail("command SET needs RGB or ALPHA as parameter");return;}
            render::picture_convert_to_format(image.picture->original(),format);edited();return;
        }
        if(part=="VIDEO_SOURCE" && verb=="GET") {answer("NONE ");return;}
        if(part=="INVERT" && verb=="SET") {
            int which=0;
            if(arguments[0]=="ALPHA") which=0x1906;
            else if(arguments[0]=="RGB") which=0x1907;
            else if(arguments[0]=="ALL") which=0x1908;
            else {fail("INVERT SET needs ALPHA, RGB or ALL as paramter");return;}
            render::picture_invert(image.picture->original(),which);edited();return;
        }
        if(part=="DYNAMIC") {
            // PICTURE::command 005B9E70: DYNAMIC GET / SET on the image itself, deeper locations go to DynamicImageCommand 005B9730 of a dynamic image only
            if(location.fields()==3) {
                if(verb=="GET") {
                    if(image.dynamic==0) answer("NONE");
                    else if(image.dynamic==1) answer("PROCEDURAL");
                    else if(image.dynamic==2) answer("SUBSCENE");
                    return;  // another value answers nothing
                }
                if(verb!="SET") {fail("Location DYNAMIC needs command SET or GET");return;}
                if(arguments[0]=="NONE") {image.dynamic=0;return;}
                if(arguments[0]=="PROCEDURAL" || arguments[0]=="SUBSCENE") {
                    const std::uint32_t kind=arguments[0]=="PROCEDURAL"?1u:2u;
                    if(kind==1) {
                        // PICTURE::setIsDynamic 005B8C40 PROCEDURAL: nothing when the picture already is procedural with its data; else the data (constructor 005B41D0 when
                        // there is none), setDynamicImageSize and a rebuild at the next draw (the texture renderer's item list, quality 2 and set_optimize(0) are render state)
                        if(image.dynamic==1 && image.procedural) return;
                        image.dynamic=1;
                        if(!image.procedural) image.procedural.emplace();
                        dynamic_image_size(image);   // which also makes the pixels
                        return;
                    }
                    if(image.dynamic!=kind) {pending("IMAGE*"+element+"*DYNAMIC SET "+arguments[0]+" (PICTURE::setIsDynamic rebuilds the picture)");return;}
                    pending("IMAGE*"+element+"*DYNAMIC SET "+arguments[0]+" (the dynamic image data object of a pool image)");return;
                }
                fail("Location DYNAMIC SET needs  argument  NONE PROCEDURAL or SUBSCENE");return;
            }
            if(image.dynamic==0) {fail("Not a dynamic image");return;}
            dynamic_image_command(image,element,location,verb,arguments);return;
        }
        // PICTURE::command 005B9E70 compares the first field whole with these words (and their argument words); for any other word it returns without an answer
        static const std::set<std::string> picture_words{"OBJECT_TYPE","DYNAMIC","NAME","FLIP","BLUR","CROP","SIZE","VIDEOSIZE","TYPE","INVERT","CHROMAKEY","CHROMAKEY_PARAMS",
            "LOAD_SCALE","LOAD_BIAS","VIDEO_SOURCE","NONE","PROCEDURAL","SUBSCENE","X","Y","RGB","ALPHA","ALL"};
        if(!part.empty() && !picture_words.count(part)) return;
        if(verb=="GET") {pending("IMAGE*"+element+"*"+part+" GET");return;}
        pending("IMAGE*"+element+"*"+part+" "+verb);
    }
    // Pool::_command SAVE 00613EE0 on an edited image: PICTURE::Save(OTC_String) 005B4F30 (Peak_Image, VIZ.cfg FILE_COMPRESSION Images), Imagepool::create_icon -> PICTURE::create_icon
    // 005B7960 (64 x 64) and ICON::Save, save_changed = changed, then the command `ICON_CHANGED IMAGE*<location>`. Written below the save root (the pool is read only). The load
    // time fields of the file that the picture does not keep (the compression level of 076C is the Images setting here) follow the Images setting, not the file.
    void save_loaded_image(const std::string& element) {
        const auto found=loaded_images.find(element);
        if(found==loaded_images.end() || !found->second.picture || found->second.saved>=found->second.changed) return;
        if(!gui_origin) {pending("IMAGE SAVE (database file operation)");return;}
        auto& store=store_of("IMAGE","image");
        if(const auto refusal=store.write_refusal("saving an image")) {fail(*refusal);return;}
        std::string refusal;
        const auto peak_path=store.overlay_object_path(element,".peak",refusal);
        if(!peak_path) {fail(refusal);return;}
        try {
            unsigned level=1;
            if(const auto value=runtime::viz_cfg_value(options.config_directory,"Images")) level=unsigned(atoi_prefix(*value));
            const auto bytes=found->second.picture->save_file_bytes(level);
            {
                std::ofstream out(*peak_path,std::ios::binary|std::ios::trunc);
                if(!out) throw std::runtime_error("failed to open file");
                out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
                out.close();
                if(!out) throw std::runtime_error("failed to write file");
            }
            const auto icon=render::picture_icon(*found->second.picture,64,64).save_bytes();
            const auto slash=element.rfind('/');
            const std::string name=slash==std::string::npos?element:element.substr(slash+1);
            std::ofstream out(peak_path->parent_path()/(name+".icon"),std::ios::binary|std::ios::trunc);
            out.write(reinterpret_cast<const char*>(icon.data()),std::streamsize(icon.size()));
        } catch(const std::exception& e) {fail(std::string("Videlicet: saving the image failed: ")+e.what());return;}
        found->second.saved=found->second.changed;
        gui_command("ICON_CHANGED IMAGE*"+element);
    }
    // The objects of the other pools (GEOM, FONT, IMAGE) that LOAD made: the loaded Pool elements. Nothing edits them in memory here, so IS_CHANGED is 0 and SAVE has nothing to write.
    std::map<std::string,std::set<std::string>> loaded_pool_objects;
    static const char* pool_directory(const std::string& pool) {
        return pool=="SCENE"?"scene":pool=="GEOM"?"geom":pool=="MATERIAL"?"material":pool=="IMAGE"?"image":"font";
    }
    bool pool_object_verbs(const std::string& pool,const Record& location,const std::string& verb,const Record& arguments) {
        const std::string element=location.fields()>=2?location[2]:std::string();
        auto& store=store_of(pool,pool_directory(pool));
        auto& loaded=loaded_pool_objects[pool];
        if(verb=="LOAD" || verb=="RELOAD") {
            if(!element.empty() && store.object_exists(element)) {
                loaded.insert(element);
                if(pool=="IMAGE") {loaded_images[element]=read_image_header(*store.object_file(element));dynamic_image_size(loaded_images[element]);}
                if(verb=="LOAD") answer("1");
            } else if(verb=="LOAD") fail("Invalid Location");
            return true;
        }
        if(verb=="CLOSE") {loaded.erase(element);loaded_images.erase(element);answer(" ");return true;}
        if(verb=="CLEANUP") {  // Pool::Cleanup 006114E0: the elements nobody references are freed (the editors here hold no references)
            loaded.clear();
            if(pool=="IMAGE") loaded_images.clear();
            return true;
        }
        if(verb=="INFO") {   // Pool::_command INFO: "Pool: <POOL> " and "nr:%d db=%d   loc=<%s> ref=%d" per element
            std::string text="Pool: "+pool+" ";
            int index=0;
            for(const auto& location:loaded) {text+="nr:"+std::to_string(index++)+" db=1   loc=<"+location+"> ref=0";}
            answer(text);
            return true;
        }
        if(verb=="CHANGE_DATE" || verb=="GET_ICON" || verb=="LOAD_ALL" || verb=="LOAD_COPY" || verb=="CREATE_REFERANCE" || verb=="COPY_IN_MEMORY") {
            if(verb=="COPY_IN_MEMORY") {fail("This command is not implemented yet");return true;}   // the engine's own text
            pending(pool+" "+verb);
            return true;
        }
        if(verb=="IS_CHANGED") {   // Pool::_command: save_changed[element] < element->changed
            if(loaded.count(element)) {
                const auto image=loaded_images.find(element);
                answer(pool=="IMAGE" && image!=loaded_images.end() && image->second.saved<image->second.changed?"1":"0");
            } else fail("Unknown "+pool+": "+element);
            return true;
        }
        if(verb=="SAVE") {
            if(!loaded.count(element)) fail("Unknown "+pool+": "+element);
            else if(pool=="IMAGE") save_loaded_image(element);
            return true;  // an unchanged pool object is saved to the file it came from: nothing to write
        }
        if(pool=="IMAGE" && (verb=="EXPORT" || verb=="EXPORT_BIG")) {
            // Imagepool::command 005D2580 -> PICTURE::Export 005B4C30 -> PICTURE_DATA::Export: SGI, TIFF or JPG through the IFL writers (iflFile::create) of ifl0.dll, which no unit holds
            pending("IMAGE EXPORT (PICTURE::Export 005B4C30 writes SGI, TIFF or JPG through the IFL writers of ifl0.dll, which no unit holds)");
            return true;
        }
        if(pool=="FONT" && verb=="IMPORT") {
            pending("FONT IMPORT (Fontpool::import 0047FF80 reads a TrueType file with Truetype::Is_TT_File and renders the glyphs into OpenGL texture fonts: not reconstructed)");
            return true;
        }
        if(pool=="FONT" && verb=="GET_BITMAPS") {
            // Fontpool::command 00480D10: the character bitmaps of the Font viewer. Fontpool::bitmap_all_characters 00480560 draws every used character (EditorGraphics::font_glyph_bitmaps),
            // writes `<DB_DIR>/<code>.pgm` (P5, here below the save root: the pool of a unit is read only) and sends `FONT_CHARACTER_ICON <code> "<name>" "<file>"` for each; the
            // answer is END. The 3 arguments are the background (0..255), width and height.
            if(!loaded.count(element)) {fail("Fontpool: unknown Font");return true;}
            if(!gui_origin) {pending("FONT GET_BITMAPS (database file operation)");return true;}
            if(arguments.fields()!=3) {fail("need background color,  X and Y size");return true;}
            if(const auto refusal=store.write_refusal("writing the glyph bitmaps")) {fail(*refusal);return true;}
            try {
                const auto font=editor_font(element);
                const auto found=font_resolution.find(element);
                if(!options.editor_graphics.font_glyph_bitmaps) {fail("ERROR creating bitmaps");return true;}  // no editor drawing (EngineOptions::editor_graphics)
                const auto bitmaps=options.editor_graphics.font_glyph_bitmaps(*font,found==font_resolution.end()?0:found->second,float(std::atof(arguments[1].c_str())),atoi_prefix(arguments[2]),atoi_prefix(arguments[3]));
                if(!bitmaps) {fail("ERROR creating bitmaps");return true;}
                const auto directory=options.save_root/"font";
                std::filesystem::create_directories(directory);
                for(const auto& glyph:*bitmaps) {
                    const auto file=directory/(std::to_string(glyph.code)+".pgm");
                    const auto bytes=editor_graphics::glyph_pgm(glyph);
                    std::ofstream out(file,std::ios::binary|std::ios::trunc);
                    out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
                    out.close();
                    if(!out) {fail("ERROR creating bitmaps");return true;}
                    gui_command("FONT_CHARACTER_ICON "+std::to_string(glyph.code)+" \""+glyph.name+"\" \""+file.generic_string()+"\"");
                }
            } catch(const std::exception& e) {fail(std::string("ERROR creating bitmaps (")+e.what()+")");return true;}
            answer("END");
            return true;
        }
        if(verb=="SAVE_AS" || verb=="SAVE_TO_DATABASE") {
            if(!gui_origin) {pending(pool+" "+verb+" (database file operation)");return true;}
            if(!loaded.count(element)) {fail(verb=="SAVE_AS"?"invalid location":"Invalid Location");return true;}
            if(arguments[0].empty()) {fail("need location as parameter");return true;}
            const auto target=pool_argument(pool,arguments[0]);
            if(!target) {fail("invalid location as parameter");return true;}
            // the loaded object equals its file: Save writes the same bytes to the new name
            auto reply=store.copy_object(element,*target);
            if(reply.failed) {fail(reply.error);return true;}
            answer("1");
            gui_command("ICON_CHANGED "+pool+"*"+*target);
            if(verb=="SAVE_AS") gui_command("ICON_CHANGED "+pool+"*"+element);
            return true;
        }
        return false;
    }
    // ---- ARCHIVE (ARCHIVE::command 00539170: the Archive view and the archive part of the Import view; src/archive.cpp has the file format) -----------------------------------
    // The lists are the engine's gp_archive. Files: an archive is written to <save root>\archive (the data root's archive directory), or anywhere below the save root; it is read from
    // there. Objects come from the pools through PoolStore (the save root first, then the read only pool); an imported object lands in the save root, never in the pool. A file that
    // exists in either counts as existing (Import_object tests with stat on the pool file), so an import of objects the pool has needs IMPORT_FORCE.
    archive::Lists archive_lists;
    std::filesystem::path archive_root() const {return options.save_root.empty()?std::filesystem::path():options.save_root/"archive";}
    // the path of an archive file named in a command: the data root's archive directory is mapped into the save root; other paths must already lie below it
    std::optional<std::filesystem::path> archive_file_path(const std::string& text,std::string& refusal) const {
        std::string path=alias_text(text);
        for(auto& c:path) if(c=='\\') c='/';
        if(options.save_root.empty()) {refusal="no writable save root (the pools and the configuration of a unit are read only)";return std::nullopt;}
        std::string data_root=cfg_state().data_root_directory;
        for(auto& c:data_root) if(c=='\\') c='/';
        while(!data_root.empty() && data_root.back()=='/') data_root.pop_back();
        const std::string archive_dir=data_root+"/archive/";
        if(path.size()>archive_dir.size() && lower_text(path.substr(0,archive_dir.size()))==lower_text(archive_dir)) path=(archive_root()/path.substr(archive_dir.size())).generic_string();
        const std::filesystem::path target=path;
        if(!path_inside(target,options.save_root) || path_inside(target,options.pool) || path_inside(target,options.config_directory)) {
            refusal="the archive <"+text+"> is outside the save root ("+options.save_root.string()+"): archives are kept in "+archive_root().string();
            return std::nullopt;
        }
        return target;
    }
    // The local file an import reads (ARCHIVE::getLocalArchiveFileName 00536CA0 passes a name that is not a URL through unchanged; viz.exe reads any local path). Reading is
    // all the host does with it: a file of the data root's archive directory that the session stored in its save root is read from there, a relative name is taken against the
    // unit's viz directory (viz.exe's working directory, INFERRED), any other path as it stands. Only the URL branch (downloadFileToTempLocation) is refused: the host makes no
    // network connection.
    std::filesystem::path local_read_path(const std::string& text) const {
        std::string path=alias_text(text);
        for(auto& c:path) if(c=='\\') c='/';
        if(!options.save_root.empty()) {
            std::string data_root=cfg_state().data_root_directory;
            for(auto& c:data_root) if(c=='\\') c='/';
            while(!data_root.empty() && data_root.back()=='/') data_root.pop_back();
            const std::string archive_dir=data_root+"/archive/";
            if(path.size()>archive_dir.size() && lower_text(path.substr(0,archive_dir.size()))==lower_text(archive_dir)) {
                const auto stored=archive_root()/path.substr(archive_dir.size());
                std::error_code error;
                if(std::filesystem::exists(stored,error)) return stored;
            }
        }
        std::filesystem::path file=path;
        if(file.is_relative() && !options.config_directory.empty()) file=options.config_directory/file;
        return file;
    }
    static bool url_text(const std::string& name) {return name.rfind("http://",0)==0 || name.rfind("https://",0)==0 || name.rfind("ftp://",0)==0;}
    // a location with a doubled slash (a scene of the SD unit refers to image `backgrounds/Enhanced//generic_generic_229`) names the same file on Windows: the file system path is
    // built from the text as it stands, so only the validity test and the lookups see it with the doubled slashes collapsed
    static std::string collapse_slashes(std::string text) {
        for(std::size_t at=text.find("//");at!=std::string::npos;at=text.find("//",at)) text.erase(at,1);
        return text;
    }
    archive::PoolAccess archive_access(const char* pool,const char* directory) {
        archive::PoolAccess access;
        access.existing=[this,pool,directory](const std::string& group_text,const char* extension) -> std::optional<std::filesystem::path> {
            const std::string group=collapse_slashes(group_text);
            auto& store=store_of(pool,directory);
            if(!PoolStore::valid_location(group)) return std::nullopt;
            if(std::string(extension)==".peak") return store.object_file(group);
            return store.sidecar_file(group,extension);
        };
        access.target=[this,pool,directory](const std::string& group_text,const char* extension,std::string& error) -> std::optional<std::filesystem::path> {
            const std::string group=collapse_slashes(group_text);
            if(!gui_origin) {error="database file operation from a TCP command";return std::nullopt;}
            if(!PoolStore::valid_location(group)) {error="<"+group+"> is not a database location";return std::nullopt;}
            // ARCHIVE::create_directory_for_file makes the folders of the file (create_directory 005CB720 is recursive), unlike COPY / MOVE which need the target folder
            auto& store=store_of(pool,directory);
            if(const auto refusal=store.write_refusal(std::string("importing ")+pool+" "+group)) {error=*refusal;return std::nullopt;}
            const auto file=store.overlay()/(group+extension);
            std::error_code ec;
            std::filesystem::create_directories(file.parent_path(),ec);
            if(ec) {error="could not create the folder of "+file.string()+": "+ec.message();return std::nullopt;}
            return file;
        };
        return access;
    }
    archive::Context archive_context() {
        archive::Context context;
        context.scene=archive_access("SCENE","scene");
        context.geom=archive_access("GEOM","geom");
        context.font=archive_access("FONT","font");
        context.image=archive_access("IMAGE","image");
        context.material=archive_access("MATERIAL","material");
        context.data_root=cfg_state().data_root_directory;
        context.compression=unsigned(std::max(0,cfg_state().archive_compress));
        // a resource: read from the unit's directory (relative to it) or from the save root; written below <save root>\resources, with the drive letter dropped
        context.resource_read=[this](const std::string& name) -> std::optional<std::filesystem::path> {
            std::string path=alias_text(name);
            for(auto& c:path) if(c=='\\') c='/';
            std::filesystem::path file=path;
            if(file.is_relative()) file=options.config_directory/file;
            if(!path_inside(file,options.config_directory) && !path_inside(file,options.save_root)) return std::nullopt;
            std::error_code error;
            if(!std::filesystem::is_regular_file(file,error)) return std::nullopt;
            return file;
        };
        context.resource_write=[this](const std::string& name,std::string& error) -> std::optional<std::filesystem::path> {
            if(!gui_origin || options.save_root.empty()) {error="no writable save root";return std::nullopt;}
            std::string path=name;
            for(auto& c:path) if(c=='\\') c='/';
            std::string safe;
            for(const char c:path) safe+=(c==':')?'_':c;
            while(safe.rfind("./",0)==0 || safe.rfind('/',0)==0) safe.erase(0,safe.rfind("./",0)==0?2:1);
            if(safe.empty() || safe.find("..")!=std::string::npos) {error="<"+name+"> is not a path the host writes";return std::nullopt;}
            const auto file=options.save_root/"resources"/safe;
            if(!path_inside(file,options.save_root)) {error="<"+name+"> is outside the save root";return std::nullopt;}
            std::error_code ec;
            std::filesystem::create_directories(file.parent_path(),ec);
            return file;
        };
        return context;
    }
    // ---- CLOCK pool: CLOCKPOOL 00617190 holds ten CLOCK objects named CLOCK0..CLOCK9 -----------------------------------------------------------------------
    // CLOCK 00542880: direction UP (0), time, remembered start time, limit, check_limit, running, paused, the wall time the running time counts from (_ftime64,
    // milliseconds). get_time 00542B70 advances a running clock by the wall time since then, stopping it at the limit; stop 00542A60 does the same once more.
    struct VizClock {
        int direction=0; double time=0,remembered=0,limit=0,started=0; bool running=false,paused=false,check_limit=false;
        static double now() {return static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count())/1000.0;}
        void advance(double t) {
            time+=direction==0?t-started:-(t-started);
            if(check_limit && ((direction==0 && time>limit) || (direction!=0 && limit>time))) {running=false;time=limit;}
            started=t;
        }
        double get_time() {if(running) advance(now());return time;}
        void start() {time=remembered;paused=false;running=true;started=now();}                          // 00542A10
        void stop() {if(running||paused) {running=false;advance(now());paused=false;}}                     // 00542A60
        void cont() {const bool was_paused=paused;running=true;if(!was_paused) started=now();paused=false;} // 00542B20
        void set(double t) {time=t;remembered=t;}
        std::string data() {                                                                               // get_data 00542C20
            const bool run=running,check=check_limit;const double lim=limit;const double t=get_time();
            char buffer[160];std::snprintf(buffer,sizeof buffer,"{ %d %f %f %d %d } ",direction,t,lim,check?1:0,run?1:0);return buffer;
        }
        void set_data(const std::string& text) {                                                           // set_data 00543330: exactly six blank separated fields
            const Record r=Record::words(text);
            if(r.fields()!=6) return;
            direction=std::atoi(r[2].c_str())!=0;set(atof_prefix(r[3]));limit=atof_prefix(r[4]);check_limit=std::atoi(r[5].c_str())!=0;
            running=std::atoi(r[6].c_str())!=0;
            if(running) start(); else stop();
        }
    };
    std::array<VizClock,10> clocks{};
    // CLOCK::command 00542D00 with the clock's location field at `at`
    void clock_command(VizClock& clock,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        if(location.fields()>at) {
            const std::string& part=location[at+1];
            if(part=="OBJECT_TYPE" && verb=="GET") {answer("CLOCK");return;}            // ON[CLOCK::get_object_type = 61]
            if(part=="TIME") {
                if(verb=="SET") {clock.set(atof_prefix(arguments[0]));if(clock.running) clock.start();return;}
                if(verb=="GET") {char b[64];std::snprintf(b,sizeof b,"%f",clock.get_time());answer(b);return;}
                fail("Location TIME need command SET or GET");return;
            }
            if(part=="LIMIT") {
                if(verb=="SET") {if(arguments[0]=="NONE") {clock.limit=0;clock.check_limit=false;} else {clock.limit=atof_prefix(arguments[0]);clock.check_limit=true;}return;}
                if(verb=="GET") {if(!clock.check_limit) {answer("NONE");return;} char b[64];std::snprintf(b,sizeof b,"%f",clock.limit);answer(b);return;}
                fail("Location LIMIT need command SET or GET");return;
            }
            if(part=="DIRECTION") {
                if(verb=="SET") {
                    if(arguments[0]=="UP") {clock.direction=0;return;}
                    if(arguments[0]=="DOWN") {clock.direction=1;return;}
                    fail("Command SET need UP or DOWN as parameter");return;
                }
                if(verb=="GET") {answer(clock.direction==0?"UP":"DOWN");return;}
                fail("Location DIRECTION need command SET or GET");return;
            }
            fail("invalid command");return;
        }
        if(verb=="START") {if(arguments.fields()>=1) clock.set(atof_prefix(arguments[1]));clock.start();return;}
        if(verb=="PAUSE") {if(clock.running) {clock.running=false;clock.paused=true;} if(arguments.fields()>=1) clock.set(atof_prefix(arguments[1]));return;}
        if(verb=="STOP") {clock.stop();if(arguments.fields()>=1) clock.set(atof_prefix(arguments[1]));return;}
        if(verb=="CONT") {if(arguments.fields()!=0) clock.set(atof_prefix(arguments[1]));clock.cont();return;}
        fail("invalid command");
    }
    // CLOCKPOOL::command 005435C0
    void clock_pool(const Record& location,const std::string& verb,const Record& arguments) {
        const std::string& head=location[1];
        if(head=="CLOCK") {
            if(location.fields()<=1) {if(verb=="GET") {answer("10");return;} fail("invalid command");return;}
            if(location[2]!="DATA") {fail("invalid location");return;}
            if(verb=="GET") {std::string text;for(auto& c:clocks) text+=c.data();answer(text);return;}
            if(verb!="SET") {fail("CLOCK*DATA needs command SET or GET");return;}
            // OTC_Record(argument, "}"): field n goes to clock n-1, fields 1..9 only
            const Record r=Record::split(arguments[0],'}');
            for(std::size_t i=1;i<=r.fields() && i<10;++i) clocks[i-1].set_data(r[i]);
            return;
        }
        if(head.size()>5 && head.compare(0,5,"CLOCK")==0) {
            const long n=std::atol(head.c_str()+5);
            if(n<0 || n>9) {fail("CLOCK needs number 0 to 9");return;}
            clock_command(clocks[static_cast<std::size_t>(n)],location,1,verb,arguments);return;
        }
        fail("invalid command");
    }

    void archive_command(const Record& location,const std::string& verb,const Record& arguments) {
        namespace fs=std::filesystem;
        if(verb=="STORE") {
            // the file name is the quoted first argument (anything after the closing quote is the option), else the first two words
            std::string name,option;
            const std::string text=arguments.fields()>=1?arguments[0]:std::string();
            if(!text.empty() && text[0]=='"') {
                const auto close=text.find('"',1);
                name=text.substr(1,(close==std::string::npos?text.size():close)-1);
                if(close!=std::string::npos) option=text.substr(close+1);
                const auto first=option.find_first_not_of(" \t\r\n");
                option=first==std::string::npos?std::string():option.substr(first,option.find_last_not_of(" \t\r\n")-first+1);
            } else {
                if(arguments.fields()>=1) name=arguments[1];
                if(arguments.fields()>=2) option=arguments[2];
            }
            if(name.empty()) {fail("STORE needs archive name as argument");return;}
            name+=".eva";
            if(archive_lists.empty()) {fail("no Objects selected");return;}
            if(!gui_origin) {pending("ARCHIVE STORE (file operation from a TCP command)");return;}
            std::string refusal;
            const auto target=archive_file_path(name,refusal);
            if(!target) {fail("Videlicet: ARCHIVE STORE is refused: "+refusal);return;}
            std::error_code error;
            if(fs::exists(*target,error) && option!="FORCE") {fail("File <"+name+"> exists, can not create Archive");return;}
            const auto result=archive::store(archive_lists,archive_context());
            if(!result.error.empty()) {fail("can not create file <"+name+">: "+result.error);return;}
            fs::create_directories(target->parent_path(),error);
            std::ofstream out(*target,std::ios::binary|std::ios::trunc);
            if(!out) {fail("can not create file <"+name+">");return;}
            out.write(reinterpret_cast<const char*>(result.file.data()),std::streamsize(result.file.size()));
            out.close();
            if(!out) {fail("can not create file <"+name+">");return;}
            answer(name);
            return;
        }
        if(verb=="IMPORT" || verb=="IMPORT_FORCE" || verb=="IMPORT_ALL") {
            std::string name,list;
            const std::string text=arguments.fields()>=1?arguments[0]:std::string();
            if(!text.empty() && text[0]=='"') {
                const auto close=text.find('"',1);
                name=text.substr(1,(close==std::string::npos?text.size():close)-1);
                if(verb!="IMPORT_ALL" && close!=std::string::npos) list=text.substr(close+1);
            } else if(verb=="IMPORT_ALL") {
                if(arguments.fields()<2) {fail(verb+" needs archive location");return;}
                name=arguments[1];
            } else {
                if(arguments.fields()<3) {fail(verb+" needs archive file and object files as parameter");return;}
                name=arguments[1];
                for(std::size_t i=2;i<=arguments.fields();++i) list+=arguments[i]+" ";
            }
            // getLocalArchiveFileName 00536CA0: a URL is downloaded to a temporary file (downloadFileToTempLocation; "bad file" when that fails). The host makes no network
            // connection: this branch is the one divergence, an explicit stop.
            if(url_text(name)) {pending("ARCHIVE "+verb+" of a URL (getLocalArchiveFileName 00536CA0 -> downloadFileToTempLocation: the host makes no network connection)");return;}
            if(!gui_origin) {pending("ARCHIVE "+verb+" (database file operation from a TCP command)");return;}
            if(const auto refusal=store_of("SCENE","scene").write_refusal("ARCHIVE "+verb)) {fail(*refusal);return;}
            const auto local=local_read_path(name);
            const auto* file=&local;
            // IMPORT_ALL lists the archive first (getArchiveContents: "bad archive" when the file cannot be read as one); IMPORT / IMPORT_FORCE go straight to
            // Import_object 00537A20, whose evFile::open failure is -1 ("failed to import 0 files (error -1)")
            if(verb=="IMPORT_ALL") {
                std::error_code error;
                if(!fs::is_regular_file(*file,error) || archive::is_importable(*file).empty()) {fail("bad archive");return;}
                list=archive::contents(*file);
            }
            std::vector<std::string> objects;
            {
                std::istringstream words(list);
                std::string word;
                while(words>>word) objects.push_back(word);
            }
            const bool force=verb!="IMPORT";
            const auto result=archive::import_objects(*file,archive_context(),objects,force);
            for(const auto& line:result.gui) gui_command(line);
            for(const auto& line:result.errors) log.push_back(line);
            if(result.code==0) return;                         // nothing is answered on success
            if(result.code==39321 && !force) {                  // the objects that exist: the UI asks whether to replace them
                std::string out;
                for(const auto& o:result.remaining) if(!o.empty()) out+=o+" ";
                answer(out);
                return;
            }
            if(result.code==39321) return;
            fail("failed to import "+std::to_string(result.error_count)+(result.error_count==1?" file":" files")+" (error "+std::to_string(result.code)+")");
            return;
        }
        if(location.fields()<2) {fail("Invalid Location");return;}
        const auto& pool=location[2];
        archive::Kind kind;
        if(pool=="SCENE") kind=archive::Kind::Scene;
        else if(pool=="GEOM") kind=archive::Kind::Geom;
        else if(pool=="IMAGE") kind=archive::Kind::Image;
        else if(pool=="FONT") kind=archive::Kind::Font;
        else if(pool=="MATERIAL") kind=archive::Kind::Material;
        else if(pool=="RESOURCES") kind=archive::Kind::Resources;
        else {fail("invalid POOL");return;}
        std::vector<std::string> names;
        for(std::size_t i=1;i<=arguments.fields();++i) names.push_back(arguments[i]);
        if(verb=="GET") {answer(archive::get(archive_lists,kind));return;}
        if(verb=="ADD" || verb=="SIMPLE_ADD") {archive::add(archive_lists,archive_context(),kind,names,verb=="ADD");return;}
        if(verb=="REMOVE") {archive::remove(archive_lists,kind,names);return;}
        if(verb=="REMOVE_ALL") {archive_lists.of(kind).clear();return;}
        fail("invalid command");
    }
    // ---- image import (Imagepool::command IMPORT 005D2580, PICTURE::import 005BC510, import_picture 004E2060, Imagepool::SaveImportedPicture 005D0D60) ------------------------------
    // The host reads import sources only below <save root>\import (a host access control: the UI's Import editor and file views enumerate the file system, a session must not
    // reach the units). Reconstructed: the IFL readers (src/ifl_image.cpp), TIFF files (the libtiff path GeoRef::libtiffLoadImage 004C7D10, the fallback import_picture takes when the IFL reader
    // fails; the IFL TIFF plug-in is not reconstructed, so plain TIFF files take this path here too), TGA (tga_load), the RGB + alpha file pair, the alpha test of PICTURE::import (doesImageHaveAlpha 004E1210: an image
    // whose alpha is the same in every pixel is saved as RGB), the object name (replaceAllSpecialCharactersByUnderscore 005CB4B0), PICTURE::Save(OTC_String) 005B4F30 (Peak_Image, type 5,
    // VIZ.cfg FILE_COMPRESSION Images) and the thumbnail (PICTURE::create_icon 005B7960, 64x64, saved with ICON::Save after the picture, as SaveImportedPicture orders it).
    // .psd files (psd_import), .cti files (curious_image) and GeoTIFF names take their readers too; not reconstructed (explicit): a georeference the import would attach
    // (PICTURE::import_geo_data: ImportNotReconstructed), URLs.
    std::filesystem::path import_root() const {return options.save_root.empty()?std::filesystem::path():options.save_root/"import";}
    std::optional<std::string> import_refusal(const std::filesystem::path& path,const char* what) {
        if(const auto refusal=store_of("IMAGE","image").write_refusal(what)) return refusal;
        (void)path;  // viz.exe reads any local file (the source is only read; what the import writes goes to the save root through the pool stores)
        return std::nullopt;
    }
    static std::string lower_text(std::string text) {for(auto& c:text) c=char(std::tolower(static_cast<unsigned char>(c)));return text;}
    static bool tiff_name(const std::string& lowered) {
        const auto ends=[&](const char* tail) {const std::string t(tail);return lowered.size()>=t.size() && lowered.compare(lowered.size()-t.size(),t.size(),t)==0;};
        return ends(".tif") || ends(".tiff");
    }
    static std::string replace_special_characters(std::string name) {  // replaceAllSpecialCharactersByUnderscore 005CB4B0
        for(auto& c:name) if(c==' ' || c=='*' || c=='~' || c=='$' || c=='|' || c=='?' || c=='@' || c=='&') c='_';
        return name;
    }
    // is_importable_picture 004E13D0: the trimmed, lower-cased name ends with .psd, .jpg, .tif, .tga or .cti, or is a GeoTIFF name (isGeotiffImage 004E1250: .gtif, or a .tif with ".geotiff"
    // in it) -> importable; else the file is opened by the IFL (a plug-in accepts its header and the first bytes match an entry of the format database) or, for a name that contains ".tga",
    // tga_load succeeds. A file the IFL opens by its suffix only (XBM, Raw) is not importable: findByMagic must find its format too
    bool image_importable(const std::filesystem::path& path) const {
        std::error_code error;
        if(!std::filesystem::is_regular_file(path,error)) return false;
        auto name=lower_text(path.string());
        const auto ends=[&](const char* tail) {const std::string t(tail);return name.size()>=t.size() && name.compare(name.size()-t.size(),t.size(),t)==0;};
        if(ends(".gtif") || ((ends(".tif") || ends(".tiff")) && name.find(".geotiff")!=std::string::npos)) return true;
        if(ends(".psd") || ends(".jpg") || ends(".tif") || ends(".tga") || ends(".cti")) return true;
        std::ifstream in(path,std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        const auto ifl=runtime::ifl::read(bytes,false,path.string());
        if((ifl.opened && ifl.by_magic) || ifl.format==runtime::ifl::Format::TIFF) return true;
        const auto original=path.string();
        if(original.find(".tga")!=std::string::npos || original.find(".TGA")!=std::string::npos) return runtime::tga_load(bytes,4).error==0;
        return false;
    }
    // what import_picture / Imagepool IMPORT do that is not reconstructed: "" when the file takes a reconstructed path
    static std::string image_not_reconstructed(const std::string& source) {
        const auto lowered=lower_text(source);
        const auto ends=[&](const char* tail) {const std::string t(tail);return lowered.size()>=t.size() && lowered.compare(lowered.size()-t.size(),t.size(),t)==0;};
        // a .psd file is read only by IMAGE IMPORT (psd_import: CVPhotoshopFileReader); import_picture 004E2060 has no reader for it (no IFL format, not .tif / .tga), so
        // PICTURE::import of one fails, as PREVIEW and the alpha file of a pair do here
        if(ends(".psd")) return "import_picture 004E2060 has no reader for a .psd file";
        return {};
    }
    // `MAIN IS_IMPORTABLE <file or directory>` (processCommandNow 00550C30): the pools are asked in the engine's order (geometry, image, font, archive, scene) and the first that
    // knows the file answers "<POOL> <name>" (Imagepool::is_importable 005D2270: the name is the last part of the path with the special characters replaced; an archive answers
    // "ARCHIVE { ... }" of its contents). A directory answers ` {<answer> "<file>" <mtime>}` for every importable regular file in alphasort order, a file its answer or "0".
    // Geompool::is_importable 004C12A0 over is_importable_geometry 004E0CC0: the name contains ".obj", ".dxf", ".3ds" or ".owrl" (any case of the upper / lower spelling the engine tests, found
    // anywhere after the first character); the answer is `GEOM <name>` with the name the part between the last '/' and the last '.' (OTC_String::before / from / between)
    static std::string geometry_importable_text(const std::string& name) {
        const auto has=[&](const char* part) {const auto at=name.find(part);return at!=std::string::npos && at>0;};
        if(!(has(".obj")||has(".OBJ")||has(".dxf")||has(".DXF")||has(".3ds")||has(".3DS")||has(".owrl")||has(".OWRL"))) return {};
        const auto dot=name.rfind('.'),slash=name.rfind('/');
        std::string shown;
        if(slash==std::string::npos) shown=dot==std::string::npos?name:(dot<name.size()?name.substr(0,dot):name);
        else if(dot==std::string::npos) shown=name.substr(slash);
        else {const auto first=std::min(slash+1,name.size());const auto last=std::max(std::min(dot,name.size()),first);shown=name.substr(first,last-first);}
        return "GEOM "+shown;
    }
    // Scenepool::is_importable 00655CE0: the extension is what follows the last '.' of the last path part; ".xsi" / ".XSI" files that open answer `SCENE <name>`, ".wrl" / ".WRL" files that start
    // with "#VRML V2.0" (fread of 15 bytes as one element: shorter files fail) answer the same, the name being the part between the last '/' and that '.'
    std::string scene_importable_text(const std::filesystem::path& file) const {
        const auto name=file.generic_string();
        std::size_t dot=std::string::npos,slash=std::string::npos;
        for(std::size_t i=name.size()+1;i-->0;) {
            const char c=i<name.size()?name[i]:'\0';
            if(dot==std::string::npos && c=='.') dot=i;
            if(c=='/') {slash=i;break;}
        }
        if(dot==std::string::npos) return {};
        const std::string extension=name.substr(dot+1);
        const std::string object=name.substr(slash==std::string::npos?0:slash+1,dot-(slash==std::string::npos?0:slash+1));
        std::ifstream in(file,std::ios::binary);
        if(!in) return {};
        if(extension=="xsi" || extension=="XSI") return "SCENE "+object;
        if(extension=="wrl" || extension=="WRL") {
            char head[15]={};
            in.read(head,15);
            if(in.gcount()==15 && std::strncmp(head,"#VRML V2.0",10)==0) return "SCENE "+object;
        }
        return {};
    }
    std::string importable_text(const std::filesystem::path& file) const {
        if(const auto geometry=geometry_importable_text(file.generic_string()); !geometry.empty()) return geometry;
        if(image_importable(file)) return "IMAGE "+replace_special_characters(file.filename().string());
        // Fontpool::is_importable 0047EB00 asks Truetype::Is_TT_File: TrueType files are not recognised here (the font import is not reconstructed)
        const auto archived=archive::is_importable(file);
        if(!archived.empty()) return archived;
        return scene_importable_text(file);
    }
    void main_is_importable(const std::string& text) {
        namespace fs=std::filesystem;
        const fs::path path=local_read_path(text);
        if(const auto refusal=import_refusal(path,"IS_IMPORTABLE")) {fail(*refusal);return;}
        std::error_code error;
        if(fs::is_directory(path,error)) {
            std::vector<fs::path> files;
            for(fs::directory_iterator it(path,error),end;!error && it!=end;it.increment(error)) files.push_back(it->path());
            std::sort(files.begin(),files.end(),[](const fs::path& a,const fs::path& b) {return std::strcmp(a.filename().string().c_str(),b.filename().string().c_str())<0;});
            std::string out;
            for(const auto& file:files) {
                if(!fs::is_regular_file(file,error)) continue;
                const auto kind=importable_text(file);
                if(kind.empty()) continue;
                out+=" {"+kind+" \""+file.filename().string()+"\" "+std::to_string(pool_file_seconds(file))+"}";
            }
            answer(out);
        } else if(fs::is_regular_file(path,error)) {
            const auto kind=importable_text(path);
            answer(kind.empty()?std::string("0"):kind);
        } else answer("0");
    }
    // import_picture 004E2060 (through PICTURE::import 005BC510) for the formats that are reconstructed: the IFL readers first (iflFile::open picks a plug-in by the first bytes: BMP, GIF,
    // JPEG, PNG, PPM, SGI, XPM; XBM and Raw by the suffix; convert_from_image / import_rgb_palette_image fill the picture), then, when the IFL reader fails, a plain TIFF through libtiff (the IFL TIFF plug-in's
    // stand-in) and a ".tga" through tga_load (format 4; an alpha that is the same everywhere -> loaded again as format 3, RGB). Throws with the text of the failure.
    struct ImportedImage {unsigned width=0,height=0,format=0;std::vector<std::uint8_t> data;runtime::PictureAttribution attribution;};
    // a step of import_picture that is not reconstructed (the callers answer the explicit stop, not a failure)
    struct ImportNotReconstructed : std::runtime_error {using std::runtime_error::runtime_error;};
    // PICTURE::import_geo_data 005B5420 after an import from a file (and import_geo_data_from_memory 005B5790 for the TIFF of a .cti): the name with ".hdr" in place of
    // the text from its last '.' -> GeoRef::Import GEOREF_TYPE_VIZMAPS; else ".vgr" -> GeoRef::ImportVGR; else a lower-cased suffix that starts ".ti" or ".gti" (strncmp
    // of 3 / 4 characters) -> GeoRefGeotiff::Import, which keeps a georeference when readGTiff finds pixel scale, transformation or tie point values. None of the three
    // georeference imports is reconstructed: a picture that would get one stops with ImportNotReconstructed; one that would not keeps no georeference, as there
    static void stop_for_geo_data(const std::string& name,std::span<const std::uint8_t> bytes) {
        const auto dot=name.rfind('.');
        const std::string stem=dot==std::string::npos?name:name.substr(0,dot);
        std::error_code error;
        if(std::filesystem::exists(std::filesystem::path(stem+".hdr"),error)) throw ImportNotReconstructed("PICTURE::import_geo_data 005B5420: "+stem+".hdr -> GeoRef::Import GEOREF_TYPE_VIZMAPS");
        if(std::filesystem::exists(std::filesystem::path(stem+".vgr"),error)) throw ImportNotReconstructed("PICTURE::import_geo_data 005B5420: "+stem+".vgr -> GeoRef::ImportVGR");
        if(dot==std::string::npos) return;
        const auto suffix=lower_text(name.substr(dot));
        if((suffix.starts_with(".ti") || suffix.starts_with(".gti")) && runtime::tiff_has_georeference_tags(bytes))
            throw ImportNotReconstructed("PICTURE::import_geo_data 005B5420 -> GeoRefGeotiff::Import: the GeoTIFF georeference (GTIFGetDefn) is not reconstructed");
    }
    static void drop_constant_alpha(ImportedImage& image) {  // doesImageHaveAlpha 004E1210 false -> RGB
        if(image.format!=0x1908 || runtime::does_image_have_alpha(image.data.data(),image.width,image.height)) return;
        std::vector<std::uint8_t> rgb;
        rgb.reserve(std::size_t(image.width)*image.height*3);
        for(std::size_t i=0;i<std::size_t(image.width)*image.height;++i) rgb.insert(rgb.end(),image.data.begin()+std::ptrdiff_t(i*4),image.data.begin()+std::ptrdiff_t(i*4+3));
        image.data=std::move(rgb);
        image.format=0x1907;
    }
    ImportedImage import_picture_file(const std::filesystem::path& path) {
        std::ifstream file(path,std::ios::binary);
        if(!file) throw std::runtime_error("cannot open "+path.string());
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        const std::string name=path.generic_string();
        ImportedImage image;
        const auto take_tiff=[&](const runtime::TiffImage& tiff) {
            image.width=tiff.pixels.width();image.height=tiff.pixels.height();image.format=0x1908;
            const auto all=tiff.pixels.pixels();
            image.data.assign(all.begin(),all.end());
        };
        // isCuriousImage 004E1830 (a .cti / .CTI name, a file of at least 64 bytes, isCuriousImageFromMemory) -> import_curious_picture 004E1A30: the embedded image
        // only through GeoRef::libtiffLoadImageFromMemory (import_picture_from_memory_and_check_for_curious_image 004E1AD0 with bCheckForCurious false), its
        // georeference from memory, the original size, then the attributions (import_curious_data_from_memory 004E1930). A failure is the import's failure.
        if(runtime::curious::curious_name(name) && runtime::curious::curious_header(bytes)) {
            const auto curious=runtime::curious::read(bytes);
            take_tiff(runtime::import_tiff_rgba(curious.image));
            if(runtime::tiff_has_georeference_tags(curious.image))
                throw ImportNotReconstructed("import_geo_data_from_memory 005B5790 -> GeoRefGeotiff::ImportFromMemory: the GeoTIFF georeference of the .cti image (GTIFGetDefn) is not reconstructed");
            image.attribution=curious.attribution;
            return image;
        }
        const bool named_tif=name.find(".tif")!=std::string::npos || name.find(".TIF")!=std::string::npos;
        const bool named_tga=name.find(".tga")!=std::string::npos || name.find(".TGA")!=std::string::npos;
        bool have=false;
        // isGeotiffImage 004E1250 -> GeoRef::libtiffLoadImage 004C7D10 first; when it fails the IFL readers follow
        if(geotiff_name(name)) {
            try {take_tiff(runtime::import_tiff_rgba(path));have=true;} catch(const std::exception&) {}
        }
        std::string message;
        if(!have) {
            const auto ifl=runtime::ifl::read(bytes,true,path.string());
            message=ifl.message;
            if(ifl.converted) {
                image.width=ifl.width;image.height=ifl.height;image.format=ifl.gl_format;image.data=ifl.pixels;have=true;
            } else if(ifl.format==runtime::ifl::Format::TIFF || named_tif) {
                take_tiff(runtime::import_tiff_rgba(path));have=true;
            }
        }
        if(!have && named_tga) {
            auto loaded=runtime::tga_load(bytes,4);   // the tga_load branch takes format 4 first
            if(loaded.error==0) {image.width=loaded.width;image.height=loaded.height;image.format=0x1908;image.data=std::move(loaded.data);have=true;drop_constant_alpha(image);}
        }
        if(!have) throw std::runtime_error(message.empty()?std::string("no reader for the file"):message);
        stop_for_geo_data(path.string(),bytes);
        return image;
    }
    // isGeotiffImage 004E1250: the text from the last '.' is ".gtif" / ".GTIF", or ".tif" / ".TIF" / ".tiff" (its "TIFF" has no dot and never matches) with ".geotiff" in the name
    static bool geotiff_name(const std::string& name) {
        const auto dot=name.rfind('.');
        if(dot==std::string::npos) return false;
        const auto tail=name.substr(dot);
        if(tail==".gtif" || tail==".GTIF") return true;
        return (tail==".tif" || tail==".TIF" || tail==".tiff") && name.find(".geotiff")!=std::string::npos;
    }
    static std::shared_ptr<runtime::StillPicture> picture_of(const ImportedImage& image) {
        auto picture=runtime::StillPicture::create_api_image(image.width,image.height,image.format);
        picture->original().write(image.data);
        picture->original().set_original_size(image.width,image.height);  // import_picture 004E2060 ends with m_iOriginalWidth / Height = width / height (the 0711 record)
        picture->attribution()=image.attribution;  // a .cti file's attributions (PICTURE 0758 / 0761 / 0759 / 0760 when saved)
        return picture;
    }
    // PICTURE::import with one file: an RGBA picture whose alpha is the same everywhere becomes RGB (doesImageHaveAlpha 004E1210)
    std::shared_ptr<runtime::StillPicture> picture_from_file(const std::filesystem::path& path) {
        auto image=import_picture_file(path);
        drop_constant_alpha(image);
        return picture_of(image);
    }
    // PICTURE::import with two files (an RGB file and an alpha file): both through import_picture (no constant alpha test), the alpha picture scaled to the size of the first
    // (PICTURE::Scale 005B9320 -> PICTURE_DATA::Scale), then PICTURE::Combine 005B95C0: the first becomes LUMINANCE_ALPHA (from LUMINANCE or ALPHA) or RGBA (from RGB), the second ALPHA
    // (Convert_to_format 005BD7F0: from RGB that is the red byte, from RGBA its alpha), and PICTURE::Copy_alpha 005B8130 writes it into the alpha bytes when the formats and sizes allow.
    std::shared_ptr<runtime::StillPicture> picture_pair_from_files(const std::filesystem::path& colour_path,const std::filesystem::path& alpha_path) {
        auto picture=picture_of(import_picture_file(colour_path));
        auto mask=picture_of(import_picture_file(alpha_path));
        auto& colour=picture->original();
        auto& alpha=mask->original();
        if(alpha.width()!=colour.width() || alpha.height()!=colour.height()) if(const auto text=render::picture_scale(alpha,int(colour.width()),int(colour.height())); !text.empty()) log.push_back(text);  // PICTURE::import
        combine_pictures(colour,alpha);
        return picture;
    }
    // PICTURE::Combine 005B95C0: the second picture scaled to the first's size when they differ (PICTURE_DATA::Scale; a refused scale prints its console line), the first converted to
    // LUMINANCE_ALPHA (from LUMINANCE or ALPHA) or RGBA (from RGB), the second to ALPHA (Convert_to_format 005BD7F0: from RGB the red byte, from RGBA its alpha), then
    // PICTURE::Copy_alpha 005B8130 writes the alpha bytes when the formats and sizes allow. A pool image has no video or device source, so the height is the picture's own.
    void combine_pictures(runtime::PictureData& colour,runtime::PictureData& alpha) {
        if(alpha.width()!=colour.width() || alpha.height()!=colour.height()) if(const auto text=render::picture_scale(alpha,int(colour.width()),int(colour.height())); !text.empty()) log.push_back(text);
        if(colour.format()==0x1909 || colour.format()==0x1906) render::picture_convert_to_format(colour,0x190A);
        else if(colour.format()==0x1907) render::picture_convert_to_format(colour,0x1908);
        render::picture_convert_to_format(alpha,0x1906);
        if(alpha.format()==0x1906 && (colour.format()==0x1908 || colour.format()==0x190A) && alpha.width()==colour.width() && alpha.height()==colour.height()) {
            const auto source=alpha.pixels();
            const auto target=colour.pixels();
            std::vector<std::uint8_t> bytes(target.begin(),target.end());
            const std::size_t step=colour.format()==0x1908?4:2;
            for(std::size_t i=step-1,k=0;i<bytes.size() && k<source.size();i+=step,++k) bytes[i]=source[k];
            colour.write(bytes);
        }
    }
    // a copy of a picture's original data (PICTURE::operator=: the combine works on copies, the sources stay as they are)
    static std::shared_ptr<runtime::StillPicture> picture_copy(const runtime::StillPicture& source) {
        const auto& from=source.original();
        auto copy=runtime::StillPicture::create_api_image(from.width(),from.height(),from.format());
        copy->original().write(from.pixels());
        copy->original().set_original_size(from.original_width(),from.original_height());
        return copy;
    }
    // `IMAGE*<location> COMBINE <image1> <image2>` (Imagepool::command 005D2580, the Image pool manager's combine: pool_manager.itk): copies of the two pictures
    // (root_get_object_for_location: a loaded image as it is in memory, else the pool's file), PICTURE::Combine of the second into the first, PICTURE::Save to
    // <DB_DIR>/<location>.peak, Imagepool::create_icon and ICON::Save of <location>.icon (below the save root: the pool is read only), the answer IMAGE*<location> and
    // the command ICON_CHANGED IMAGE*<location>. A loaded image of that location is loaded again from the new file and marked changed (the vtable call at 005D2A5D and
    // OBJECTBASE::set_changed; INFERRED that the call reloads: the file name is its argument); Pool::element_close of the target and the sources when no reference holds them
    // has no counterpart here (the sources are not loaded by the combine, the target stays loaded).
    void image_combine(const Record& location,const Record& arguments) {
        const std::string element=location.fields()>=2?location[2]:std::string();
        if(element.empty()) {fail("combine failed: no location or name was given");return;}
        if(arguments.fields()!=2) {fail("COMBINE needs 2 parameter: image1 combine with image2");return;}
        if(!gui_origin) {pending("IMAGE COMBINE (database file operation)");return;}
        std::shared_ptr<runtime::StillPicture> sources[2];
        for(int i=0;i<2;++i) {
            const std::string& text=arguments[unsigned(i+1)];
            if(!text.starts_with("IMAGE*")) {pending("IMAGE COMBINE of "+text+" (root_get_object_for_location of a location that is not a pool image)");return;}
            const std::string name=text.substr(6);
            if(const auto found=loaded_images.find(name); found!=loaded_images.end() && found->second.readable && found->second.picture) sources[i]=found->second.picture;
            else if(const auto file=store_of("IMAGE","image").object_file(name)) {if(auto image=read_image_header(*file); image.readable && image.picture) sources[i]=image.picture;}
        }
        if(!sources[0] || !sources[1]) {fail("COMBINE failed: image1 or image2 doesn't exist ! ");return;}
        auto& store=store_of("IMAGE","image");
        if(const auto refusal=store.write_refusal("combining images")) {fail(*refusal);return;}
        std::string refusal;
        const auto peak_path=store.overlay_object_path(element,".peak",refusal);
        if(!peak_path) {fail(refusal);return;}
        auto snap=picture_copy(*sources[0]);
        auto alpha=picture_copy(*sources[1]);
        try {
            combine_pictures(snap->original(),alpha->original());
            unsigned level=1;
            if(const auto value=runtime::viz_cfg_value(options.config_directory,"Images")) level=unsigned(atoi_prefix(*value));
            const auto bytes=snap->save_file_bytes(level);
            {
                std::ofstream out(*peak_path,std::ios::binary|std::ios::trunc);
                if(!out) throw std::runtime_error("failed to open file");
                out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
                out.close();
                if(!out) throw std::runtime_error("failed to write file");
            }
            const auto icon=render::picture_icon(*snap,64,64).save_bytes();
            const auto slash=element.rfind('/');
            const std::string name=slash==std::string::npos?element:element.substr(slash+1);
            std::ofstream out(peak_path->parent_path()/(name+".icon"),std::ios::binary|std::ios::trunc);
            out.write(reinterpret_cast<const char*>(icon.data()),std::streamsize(icon.size()));
        } catch(const std::exception& e) {fail(std::string("Videlicet: COMBINE failed: ")+e.what());return;}
        answer("IMAGE*"+element);
        gui_command("ICON_CHANGED IMAGE*"+element);
        if(const auto found=loaded_images.find(element); found!=loaded_images.end()) {
            const int changed=found->second.changed,saved=found->second.saved;
            found->second=read_image_header(*peak_path);
            found->second.changed=changed+1;found->second.saved=saved;
        }
    }
    // `IMAGE PREVIEW "<file>"` (Imagepool::command 005D2580): the file is imported into the pool's scratch picture, its icon is saved to ./data/tmp/preview.icon and that name is
    // answered (the Import editor shows the file). The data root's tmp directory is mapped into the save root like the archive directory is.
    // the file names of PICTURE::import 005BC510: with quotes the first and second quoted names (get_quoted_argument), else the first and second words
    static std::pair<std::string,std::string> import_file_names(const Record& arguments) {
        std::vector<std::string> quoted;
        const auto& text=arguments[0];
        for(std::size_t at=text.find('"');at!=std::string::npos;) {
            const auto close=text.find('"',at+1);
            if(close==std::string::npos) break;
            quoted.push_back(text.substr(at+1,close-at-1));
            at=text.find('"',close+1);
        }
        if(!quoted.empty()) return {quoted[0],quoted.size()>1?quoted[1]:std::string()};
        return {arguments[1],arguments.fields()>=2?arguments[2]:std::string()};
    }
    void image_preview(const Record& arguments) {
        namespace fs=std::filesystem;
        if(!gui_origin) {pending("IMAGE PREVIEW (database file operation)");return;}
        if(arguments.fields()==0) {fail("need file to preview as parameter");return;}
        // PICTURE::import 005BC510 of the whole argument text: the first quoted name (else the first word) and, second, an alpha file
        const auto [source,alpha_source]=import_file_names(arguments);
        const fs::path path=local_read_path(source);
        const fs::path alpha_path=alpha_source.empty()?fs::path():local_read_path(alpha_source);
        if(const auto refusal=import_refusal(path,"previewing an image")) {fail(*refusal);return;}
        if(!alpha_source.empty()) if(const auto refusal=import_refusal(alpha_path,"previewing an image")) {fail(*refusal);return;}
        std::error_code error;
        if(!fs::is_regular_file(path,error) || !image_not_reconstructed(source).empty()) {fail("preview failed");return;}
        if(!alpha_source.empty() && (!fs::is_regular_file(alpha_path,error) || !image_not_reconstructed(alpha_source).empty())) {fail("preview failed");return;}
        try {
            auto picture=alpha_source.empty()?picture_from_file(path):picture_pair_from_files(path,alpha_path);
            remember_import(*picture);
            const auto icon=render::picture_icon(*picture,64,64).save_bytes();
            const auto file=options.save_root/"tmp"/"preview.icon";
            fs::create_directories(file.parent_path(),error);
            std::ofstream out(file,std::ios::binary|std::ios::trunc);
            if(!out) {fail("preview failed");return;}
            out.write(reinterpret_cast<const char*>(icon.data()),std::streamsize(icon.size()));
            out.close();
            answer(file.generic_string());
        } catch(const ImportNotReconstructed& e) {pending("IMAGE PREVIEW of "+source+" ("+e.what()+")");}
        catch(const std::exception&) {fail("preview failed");}
    }
    // The original size of the pool's import picture (Imagepool::import, PICTURE_DATA m_iOriginalWidth / Height): import_picture 004E2060 sets it to the picture's
    // size; PICTURE::Clear 005B53D0 (set_size 0 0, set_format 0) leaves it, so a .psd import, which only clears and sizes the picture, keeps the previous import's.
    std::pair<unsigned,unsigned> import_original_size{0,0};
    void remember_import(const runtime::StillPicture& picture) {import_original_size={picture.original().original_width(),picture.original().original_height()};}
    // Imagepool::SaveImportedPicture 005D0D60: PICTURE::Save to <DB_DIR>/<folder>/<name>.peak, create_icon + ICON::Save, answer_cb and command_cb
    // `ICON_CHANGED IMAGE*<folder>/<name>`. Written below the save root. Every picture of one command answers (answer_cb sends a line each time: Communication::answer_cb
    // 0054C410); this engine's command keeps the first answer only, later ones are not sent (the Import editor waits for one answer).
    bool save_imported_picture(runtime::StillPicture& picture,const std::string& folder,const std::string& name) {
        auto& store=store_of("IMAGE","image");
        const std::string target=folder.empty()?name:folder+"/"+name;
        std::string refusal;
        const auto peak_path=store.overlay_object_path(target,".peak",refusal);
        if(!peak_path) {fail(refusal);return false;}
        try {
            unsigned level=1;
            if(const auto value=runtime::viz_cfg_value(options.config_directory,"Images")) level=unsigned(atoi_prefix(*value));
            const auto bytes=picture.save_file_bytes(level);
            {
                std::ofstream out(*peak_path,std::ios::binary|std::ios::trunc);
                if(!out) throw std::runtime_error("failed to open file");
                out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
                out.close();
                if(!out) throw std::runtime_error("failed to write file");
            }
            const auto icon=render::picture_icon(picture,64,64).save_bytes();
            std::ofstream out(peak_path->parent_path()/(name+".icon"),std::ios::binary|std::ios::trunc);
            out.write(reinterpret_cast<const char*>(icon.data()),std::streamsize(icon.size()));
        } catch(const std::exception& e) {fail(std::string("import failed: ")+e.what());return false;}
        answer("IMAGE*"+target);
        gui_command("ICON_CHANGED IMAGE*"+target);
        return true;
    }
    // IMPORT of a name ending in ".psd" (Imagepool::command 005D2580, the branch before PICTURE::import): CVPhotoshopFileReader::ReadAll, then for every layer and, last, the
    // combined image: a picture of format LUMINANCE / LUMINANCE_ALPHA / RGB / RGBA for 1..4 bytes per pixel (other counts are skipped), the reader's pixels copied as
    // they are (rows bottom first), saved as <file name>_<layer name> (the combined image, without a name, as <file name>), special characters replaced. A picture
    // without pixels is not saved. The reader's exceptions (CVException) answer "import failed" here (INFERRED: the handler that catches them is not traced).
    void psd_import(const std::string& folder,const std::filesystem::path& path,const std::string& source) {
        std::string base;
        {
            const auto slash=source.rfind('/');
            const std::size_t start=slash==std::string::npos?0:slash+1;
            auto dot=source.rfind('.');
            if(dot==std::string::npos || dot<start) dot=source.size();
            base=replace_special_characters(source.substr(start,dot-start));
        }
        std::vector<runtime::psd::Layer> layers;
        try {
            std::ifstream in(path,std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            layers=runtime::psd::read_all(bytes);
        } catch(const std::exception& e) {fail(std::string("import failed: ")+e.what());return;}
        for(const auto& layer:layers) {
            static constexpr unsigned formats[4]={0x1909,0x190A,0x1907,0x1908};
            if(layer.bytes_per_pixel<1 || layer.bytes_per_pixel>4) continue;
            if(layer.pixels.empty() || layer.width()<=0 || layer.height()<=0) continue;
            auto picture=runtime::StillPicture::create_api_image(unsigned(layer.width()),unsigned(layer.height()),formats[layer.bytes_per_pixel-1]);
            picture->original().write(layer.pixels);
            picture->original().set_original_size(import_original_size.first,import_original_size.second);
            const std::string name=replace_special_characters(layer.name.empty()?base:base+"_"+layer.name);
            if(!save_imported_picture(*picture,folder,name)) return;
        }
    }
    // `IMAGE*<folder> IMPORT "<file>"`
    void image_import(const Record& location,const Record& arguments) {
        namespace fs=std::filesystem;
        if(!gui_origin) {pending("IMAGE IMPORT (database file operation)");return;}
        if(arguments.fields()==0) {fail("need file to import as parameter");return;}
        const std::string folder=location.fields()>=2?location[2]:std::string();
        // PICTURE::import 005BC510 splits the argument text again: the second quoted name, or the second word, is an alpha file
        const auto [source,alpha_source]=import_file_names(arguments);
        const fs::path path=local_read_path(source);
        const fs::path alpha_path=alpha_source.empty()?fs::path():local_read_path(alpha_source);
        if(const auto refusal=import_refusal(path,"importing an image")) {fail(*refusal);return;}
        if(!alpha_source.empty()) if(const auto refusal=import_refusal(alpha_path,"importing an image")) {fail(*refusal);return;}
        std::error_code error;
        if(!fs::is_regular_file(path,error)) {fail("import failed");return;}
        if(!alpha_source.empty() && !fs::is_regular_file(alpha_path,error)) {fail("import failed");return;}
        if(lower_text(source).ends_with(".psd")) {psd_import(folder,path,source);return;}
        if(const auto reason=image_not_reconstructed(source); !reason.empty()) {pending("IMAGE IMPORT of "+source+" ("+reason+")");return;}
        if(!alpha_source.empty()) if(const auto reason=image_not_reconstructed(alpha_source); !reason.empty() && !lower_text(alpha_source).ends_with(".psd")) {pending("IMAGE IMPORT of "+alpha_source+" ("+reason+")");return;}
        auto& store=store_of("IMAGE","image");
        std::string name;
        {
            const auto slash=source.rfind('/');
            const std::size_t start=slash==std::string::npos?0:slash+1;
            auto dot=source.rfind('.');
            if(dot==std::string::npos || dot<start) dot=source.size();
            name=replace_special_characters(source.substr(start,dot-start));
        }
        if(name.empty()) {fail("import failed");return;}
        const std::string target=folder.empty()?name:folder+"/"+name;
        std::string refusal;
        const auto peak_path=store.overlay_object_path(target,".peak",refusal);
        if(!peak_path) {fail(refusal);return;}
        try {
            auto picture=alpha_source.empty()?picture_from_file(path):picture_pair_from_files(path,alpha_path);
            remember_import(*picture);
            unsigned level=1;
            if(const auto value=runtime::viz_cfg_value(options.config_directory,"Images")) level=unsigned(atoi_prefix(*value));
            const auto bytes=picture->save_file_bytes(level);
            {
                std::ofstream out(*peak_path,std::ios::binary|std::ios::trunc);
                if(!out) throw std::runtime_error("failed to open file");
                out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
                out.close();
                if(!out) throw std::runtime_error("failed to write file");
            }
            const auto icon=render::picture_icon(*picture,64,64).save_bytes();
            std::ofstream out(peak_path->parent_path()/(name+".icon"),std::ios::binary|std::ios::trunc);
            out.write(reinterpret_cast<const char*>(icon.data()),std::streamsize(icon.size()));
        } catch(const ImportNotReconstructed& e) {pending("IMAGE IMPORT of "+source+" ("+e.what()+")");return;}
        catch(const std::exception& e) {fail(std::string("import failed: ")+e.what());return;}
        answer("IMAGE*"+target);
        gui_command("ICON_CHANGED IMAGE*"+target);
    }
    // ---- object and scene import (Geompool::command IMPORT 004C1650 -> GEOMETRY::import 004B2970 -> import_geometry 004E0DF0; Scenepool::command IMPORT 006564E0) ---------------------------
    // The file name selects the importer: ".obj" import_wavefront 004E5650, ".dxf" import_autocad 004E07F0, ".3ds" import_3Dstudio::import_3DS 004DF7E0, ".owrl" vrml_object_load; scenes: ".xsi"
    // xsi_load 004EA940 (XSIFtk.dll, a third party library that no unit holds) and ".wrl" vrml_load 00504C20 (CVrmlParser). Their results are scene trees and meshes that
    // Geompool::create_icon / GEOMETRY::Save write; none is reconstructed yet: the answer is the explicit stop naming the importer, after the checks the engine makes first.
    void geometry_import(const Record& location,const Record& arguments) {
        (void)location;
        if(!gui_origin) {pending("GEOM IMPORT (database file operation)");return;}
        const std::string source=arguments[0];
        if(source.empty()) {fail("Geompool needs command IMPORT or GET_BUILT_IN");return;}
        const std::filesystem::path path=local_read_path(source);
        if(const auto refusal=import_refusal(path,"importing a geometry")) {fail(*refusal);return;}
        if(geometry_importable_text(source).empty()) {fail("import of geometry not successfull");return;}
        pending("GEOM IMPORT of "+source+" (the importer import_geometry 004E0DF0 is not reconstructed)");
    }
    void scene_import(const Record& arguments) {
        if(!gui_origin) {pending("SCENE IMPORT (database file operation)");return;}
        const std::string source=arguments[0];
        const std::filesystem::path path=local_read_path(source);
        if(const auto refusal=import_refusal(path,"importing a scene")) {fail(*refusal);return;}
        if(scene_importable_text(path).empty()) {fail("file is not importable");return;}  // Scenepool::command: is_importable answers "" -> error_cb
        const auto lowered=lower_text(source);
        if(lowered.size()>4 && lowered.compare(lowered.size()-4,4,".xsi")==0) pending("SCENE IMPORT of "+source+" (xsi_load 004EA940 reads the file through XSIFtk.dll, a third party library, and builds the scene in about 30 _viz_xsi_* callbacks: not reconstructed)");
        else pending("SCENE IMPORT of "+source+" (vrml_load 00504C20 and its CVrmlParser callbacks are not reconstructed)");
    }
    // ---- SCENETREE search (SCENETREE::command 0065BE50: SEARCH, SEARCH_RESET, GET_SEARCH_RESULT, SEARCH_SELECT_ALL; search_for_container 0065B190, search_for_container_loop 0065A5B0,
    // select_found_container 00659AF0, select_all_found_container 00659DC0, MatchString 005CB820) -----------------------------------------------------------------------------------------
    // SEARCH_PROPERTY (search_for_container_property_loop 0065A620, the property icon dropped into the search editor) is not reconstructed.
    bool tree_search(Scene& scene,const std::string& verb,const Record& arguments) {
        if(verb=="SEARCH_FOR_CONTAINER_WITH_PROPERTY") {
            // search_for_container_property_all 0065B1E0: clears the found list and fills it with the containers the document layer answers ("#n " each); `changed` and
            // remember_changed stay, so a following SEARCH with an unchanged tree selects from this list
            const auto& command=*current_command;
            std::string text;
            try {text=scene.edit->execute(command.location+" "+command.verb+(command.arguments.empty()?std::string():" "+command.arguments));}
            catch(const std::exception&) {return false;}  // the document layer's error, through edit_dispatch
            scene.found_containers.clear();
            std::istringstream words(text);
            for(std::string w;words>>w;) if(w.size()>1 && w[0]=='#') scene.found_containers.push_back(std::uint32_t(atoi_prefix(w.substr(1))));
            if(!text.empty()) answer(text);
            return true;
        }
        if(verb!="SEARCH" && verb!="SEARCH_RESET" && verb!="GET_SEARCH_RESULT" && verb!="SEARCH_SELECT_ALL" && verb!="SEARCH_PROPERTY") return false;
        const std::string tree_location="SCENE*"+scene.location+"*TREE";
        if(verb=="SEARCH_RESET") {scene.search_remembered=~std::uint64_t(0);return true;}
        if(verb=="GET_SEARCH_RESULT") {answer(std::to_string(scene.found_containers.size()));return true;}
        if(verb=="SEARCH_PROPERTY") {pending("TREE SEARCH_PROPERTY");return true;}
        if(verb=="SEARCH_SELECT_ALL") {
            if(scene.found_containers.empty()) return true;
            std::string text="EDITOR*1 EDIT_CONTAINER { ";
            for(const auto number:scene.found_containers) text+=tree_location+"*#"+std::to_string(number)+" ";  // "%s#%d" of the tree's global location, which ends in "*TREE*" (SCENETREE::SCENETREE)
            gui_command(text+"} DONT_CLEAR");
            return true;
        }
        if(arguments.fields()<=1) {
            fail("Command SEARCH: Wrong number of arguments \n1 should be: 'FIRST', 'NEXT', 'PREVIOUS' or 'LAST'\n2 should be the name of the container you are searching for");
            return true;
        }
        const auto& word=arguments[1];
        const int where=word=="FIRST"?0:word=="NEXT"?1:word=="PREVIOUS"?2:word=="LAST"?3:-1;
        if(where<0) {fail("Command SEARCH: Argument 1 should be 'FIRST', 'NEXT', 'PREVIOUS' or 'LAST'");return true;}
        if(scene.search_remembered!=scene.edit_generation) {  // list_iter::clear, search_for_container_loop: every container whose name matches, pre order
            scene.found_containers.clear();
            for(const auto& row:scene.edit->viewport_containers()) if(match_string(row.name.c_str(),arguments[2].c_str())) scene.found_containers.push_back(row.number);
        }
        scene.search_remembered=scene.edit_generation;
        const int count=int(scene.found_containers.size());
        if(count==0) return true;
        // the container the scene edits now (SCENE::edited_object, valid when it is a container): `where` counts only then, else it is FIRST (select_found_container 00659AF0)
        bool valid_edited=false;
        int edited=-1;
        try {
            const auto text=scene.edit->execute("SCENE*"+scene.location+"*EDITED_OBJECT GET");
            const auto hash=text.rfind('#');
            if(hash!=std::string::npos) {
                const auto number=std::uint32_t(atoi_prefix(text.substr(hash+1)));
                for(const auto& row:scene.edit->viewport_containers()) if(row.number==number) valid_edited=true;
                for(int i=0;i<count;++i) if(scene.found_containers[std::size_t(i)]==number) edited=i;
            }
        } catch(const std::exception&) {}
        int pointer=scene.found_pointer;
        switch(valid_edited?where:0) {
            case 0: pointer=0;break;
            case 1: if(edited>=0) pointer=edited+1;break;  // the pointer stays when the edited container is not in the list
            case 2: if(edited>=0) pointer=edited-1;break;
            case 3: pointer=count-1;break;
        }
        if(pointer>=count) pointer=count-1;
        if(pointer<0) pointer=0;
        scene.found_pointer=pointer;
        const auto number=scene.found_containers[std::size_t(pointer)];
        gui_command("EDITOR*1 EDIT_CONTAINER "+tree_location+"*#"+std::to_string(number));  // select_found_container 00659AF0: "EDITOR*1 EDIT_CONTAINER %s#%d", %s ending in "*TREE*"
        try {scene.edit->execute("SCENE*"+scene.location+"*EDITED_OBJECT SET "+tree_location+"*#"+std::to_string(number));} catch(const std::exception& e) {log.push_back(std::string("EDITED_OBJECT: ")+e.what());}
        return true;
    }
    // SCENE NEW (Pool::Create 00612270: a scene from the native constructor named `#<system number>`, not in the database, nothing written). The scene is the A2 native new scene.
    void new_scene_object() {
        const std::string location="#"+std::to_string(next_object_id);
        try {
            auto editor=scene_edit::SceneEditor::new_scene(scene_config(),location);
            const auto bytes=scene_save::write_scene_file(editor.document(),scene_save::scene_header(1));
            std::vector<std::string> errors;
            if(!load_scene(location,&errors,&bytes)) {fail("could not create object"+(errors.empty()?std::string():": "+errors.back()));return;}
        } catch(const std::exception& e) {fail(std::string("could not create object: ")+e.what());return;}
        answer("SCENE*"+location);
    }
    // see Engine::icon_for_request
    std::optional<Engine::IconImage> icon_for_request(const std::string& request) const {
        namespace fs=std::filesystem;
        const auto name=request.substr(0,request.find(' '));
        const auto star=name.find('*');
        if(star==std::string::npos) return std::nullopt;
        const auto type=name.substr(0,star);
        const auto location=name.substr(star+1);
        const char* directory=type=="SCENE"?"scene":type=="GEOM"?"geom":type=="MATERIAL"?"material":type=="IMAGE"?"image":type=="FONT"?"font":nullptr;
        if(!directory || location.empty() || location.front()=='/' || location.find("..")!=std::string::npos || location.find(':')!=std::string::npos ||
           location.find(char(92))!=std::string::npos || location.find("//")!=std::string::npos || location.back()=='/') return std::nullopt;
        std::vector<fs::path> files;
        if(!options.save_root.empty()) files.push_back(options.save_root/directory/(location+".icon"));
        files.push_back(options.pool/directory/(location+".icon"));
        for(const auto& file:files) {
            std::error_code error;
            if(!fs::is_regular_file(file,error)) continue;
            std::ifstream in(file,std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            const auto icon=runtime::Icon::load_bytes(bytes);
            if(!icon) return std::nullopt;
            Engine::IconImage image;
            image.width=int(icon->width());image.height=int(icon->height());
            image.rgb.assign(icon->rgb().begin(),icon->rgb().end());
            return image;
        }
        return std::nullopt;
    }
    std::vector<std::uint8_t> edited_payload(const std::string& location) const {
        for(const auto& scene:pool) if(scene && scene->location==location && scene->edit) return scene->edit->payload();
        return {};
    }

    // ---- timed commands (add_command_to_execution_list 54EAE0 / check_execution_list 54F190) ---
    int schedule(TimedRequest request) {
        command_counter=(command_counter+1)%100000;
        Delayed entry{request.when,request.kind,command_counter,std::move(request.stored)};
        // Scan back from the tail for the last entry with when <= new, insert after it.
        auto position=delayed.end();
        while(position!=delayed.begin() && std::prev(position)->when>entry.when) --position;
        delayed.insert(position,std::move(entry));
        return command_counter;
    }
    std::optional<std::string> due(std::uint32_t timecode,std::uint64_t accurate) {
        for(auto it=delayed.begin();it!=delayed.end();++it) {
            const bool fire=
                (it->kind==TimedKind::timecode && it->when<=timecode && timecode-it->when<timecode_window) ||
                (it->kind==TimedKind::accurate && it->when<=accurate) ||
                (it->kind==TimedKind::video_frame && it->when<=retrace);
            if(!fire) continue;
            auto command=std::move(it->command);
            feedback("EXECUTION","UID is "+std::to_string(it->id)+" \n"); // sendExecutionUpdate 5484E0.
            delayed.erase(it);
            return command;
        }
        return std::nullopt;
    }

    // ---- Check_Command gate and processCommandNow -------------------------------------------
    enum class Origin {tcp,timed,gui};
    std::optional<std::string> check(const std::string& raw,Origin origin,std::uint32_t address,std::uint32_t timecode) {
        Response response;response.raw=raw;response.require=origin==Origin::tcp || origin==Origin::gui;
        current=&response;current_address=address;last_timecode=timecode;
        const auto number_of=[&] {const auto space=raw.find(' ');return space==std::string::npos?std::string("0"):raw.substr(0,space);};
        gui_origin=origin==Origin::gui;
        if(origin==Origin::gui) {
            // Check_Command 554F30 LABEL_49: the GUI's own command_queue is read after the control-mode gate and goes straight to
            // Process_Command (command_source 2); the gate, the on-air host list and the ext_queue answer routing do not apply.
            process(raw,response,timecode);
        } else if(read_ext_command) {
            if(!onair_hosts.empty() && std::find(onair_hosts.begin(),onair_hosts.end(),address)==onair_hosts.end() &&
               raw.find("MAIN*ONAIR")==std::string::npos) {
                response.number="-1";fail("ACCESS DENIED - ON AIR");
            } else process(raw,response,timecode);
        } else if(raw.find("MAIN*ONAIR REGISTER")!=std::string::npos) {
            onair_hosts.push_back(address);read_ext_command=true;
            response.number=number_of();answer("");on_air=true;
        } else if(raw.find("MAIN*ONAIR")!=std::string::npos && raw.find(" GET_ONAIR")!=std::string::npos) {
            response.number=number_of();answer("OFFAIR");
        } else if(raw.find("MAIN SWITCH_EXTERNAL")!=std::string::npos || raw.find("MAIN SWITCH_POST")!=std::string::npos) {
            read_ext_command=true;response.number=number_of();answer("");
        } else if(raw.find("MAIN*GLOBAL")!=std::string::npos) {
            read_ext_command=true;process(raw,response,timecode);read_ext_command=false;
        } else {
            response.number="-1";fail("ACCESS DENIED - NOT IN CONTROL MODE");
        }
        // the origin and the command pointer belong to this command only: an internal command that runs later (ControlAction / data plugin `execute_internal`, while a
        // scene is on air) must not be routed to a document session
        gui_origin=false;current_command=nullptr;
        current=nullptr;
        return response.text;
    }
    void process(const std::string& raw,Response& response,std::uint32_t timecode) {
        auto command=parse_command(raw);
        if(!command) {response.number=last_command_number;fail("need Command number");return;}
        response.number=command->number;last_command_number=command->number;
        if(auto timed=parse_timed(raw)) {
            const bool with_timecodes=timed->timecode_answer;
            const auto target=static_cast<std::uint32_t>(timed->when);
            const auto id=schedule(std::move(*timed));
            std::string text=std::to_string(id);
            if(with_timecodes) {
                // 54EAE0: " current target delta"; a target behind the clock adds 24 hours.
                const std::uint32_t wrap=target<timecode?timecode_to_frames("24:00:00:00"):0;
                text+="  "+frames_to_timecode(timecode)+" "+frames_to_timecode(target)+" "+frames_to_timecode(wrap+target-timecode);
            }
            answer(text);return;
        }
        if(!split_body(*command)) {fail("need Location");return;}
        const auto arguments=Record::words(command->arguments);
        current_command=&*command;
        try {
            if(gui_origin && command->location.size()>1 && command->location[0]=='#') {
                // the GUI addresses a container of the scene it has open (`#<n>` inside the session's range): the document, not the render model
                if(auto* edited=edit_scene_for_number(int(atoi_prefix(command->location.substr(1))))) {
                    edit_dispatch(*edited);
                    if(!response.sent) answer("");
                    return;
                }
            }
            if(!command->location.empty() && command->location[0]=='#') {
                const auto location=Record::split(command->location,'*');
                const auto* ref=object(location[1]);
                // A scene's own object number (e.g. ControlAction THIS_SCENE) addresses the scene.
                Scene* numbered=nullptr;
                if(!ref) for(auto& s:pool) if(s && "#"+std::to_string(s->object_id)==location[1]) numbered=s.get();
                if(numbered) {
                    const auto star=command->location.find('*');
                    const auto rewritten="SCENE*"+numbered->location+(star==std::string::npos?std::string():command->location.substr(star));
                    dispatch(Record::split(rewritten,'*'),command->verb,arguments,*command);
                } else if(!ref) fail("invalid Objectnumber");
                else if(ref->kind!=Kind::container) audio_object(int(atoi_prefix(location[1].substr(1))),*ref,location,2,command->verb,arguments);
                else if(ref->geometry) geometry(*ref,location,2,command->verb,arguments);
                else container(*ref->scene,ref->container,location,2,command->verb,arguments);
            } else dispatch(Record::split(command->location,'*'),command->verb,arguments,*command);
        } catch(const std::exception& e) {
            fail(std::string("Videlicet: ")+e.what());
        }
        if(!response.sent) answer("");
    }
    void dispatch(const Record& location,const std::string& verb,const Record& arguments,const Command& command) {
        switch(static_cast<std::uint32_t>(s4l(location[1]))) {
            case 0x4D41494Eu: main(location,verb,arguments);return;              // MAIN
            case 0x5343454Eu: scene_pool(location,verb,arguments);return;        // SCEN
            case 0x52454E44u: renderer(location,verb,arguments);return;          // REND
            case 0x46454544u: feedback_command(location,verb,arguments);return;  // FEED
            case 0x4241434Bu: background(location,verb,arguments);return;        // BACK
            case 0x44455649u: device(location,verb,arguments,command);return;    // DEVI
            case 0x504C4159u: play(location,verb,arguments);return;              // PLAY
            case 0x504F5354u: post_renderer(location,verb,arguments);return;  // POST: gp_post_renderer, a second RENDER_EDITOR (processCommandNow 00550C30)
            case 0x47454F4Du:                                                     // GEOM
                if(gui_origin && location.fields()==2 && (verb=="COPY" || verb=="SAVE_TO_DATABASE")) {
                    // the drop of a container's geometry on the Object database (pool_manager.itk add_entry: `$root COPY $target`, root = the property location `GEOM*<n>`)
                    if(const auto number=geometry_number(location[2])) if(auto* edited=edit_scene_for_number(int(*number))) {copy_container_geometry(*edited,owner_number(*edited,*number),verb,arguments);return;}
                }
                if(const auto number=gui_origin && location.fields()>=2?geometry_number(location[2]):std::nullopt) {
                    // GEOM*#<n>*... (or GEOM*<n>*...): the geometry of the container with object number n (GEOM GET answers "GEOM*#<n>", GEOMETRY::location being "#<n>"); n is
                    // a container of the scene open in the editor: the same command on that container's GEOM
                    if(auto* edited=edit_scene_for_number(int(*number))) {
                        std::string line="#"+std::to_string(owner_number(*edited,*number))+"*GEOM";
                        for(std::size_t i=3;i<=location.fields();++i) line+="*"+location[i];
                        line+=" "+verb;
                        if(!arguments.whole().empty()) line+=" "+arguments.whole();
                        edit_dispatch(*edited,line);
                        return;
                    }
                }
                if(const auto* ref=object(location[2]);ref && ref->geometry) {geometry(*ref,location,3,verb,arguments);return;}
                if(location.fields()==3 && location[3]=="TYPE" && verb=="GET" && location[2].find_first_not_of("0123456789")!=std::string::npos &&
                   PoolStore::valid_location(location[2]) && store_of("GEOM","geom").object_exists(location[2]) && pool_geometry_active(location[2])) {
                    // a geometry of the Object database (`GEOM*<folder>/<name>`, what GEOM GET of a container that references it answers): GEOMETRY::get_type_name 004B0B10 names a pool
                    // geometry REFERENCE (the type the pool manager's drop test accepts together with DEFAULT and IMPORT). Only an element of the pool is addressed
                    // (Pool::activate_element 00611830; see pool_geometry_active). Otherwise geompool_command: "Geompool: unknown Geometry", as stock viz answers.
                    answer("REFERENCE");return;
                }
                if(location.fields()==1 && verb=="GET_BUILT_IN") {
                    // Geompool::command 004C1650: the three built-in objects, then every geometry plugin (plugin type 1) as " BUILT_IN*GEOM*<name>". The geometry
                    // plugin registrations are not modelled (A4/A6): only the built-ins are listed.
                    std::string text="BUILT_IN*GEOM*TEXT BUILT_IN*GEOM*CLOCK BUILT_IN*GEOM*POLYGON";
                    if(have_plugin_registry) for(const auto& plugin:plugin_registry.all()) if(plugin.type==1) text+=" BUILT_IN*GEOM*"+plugin.name;
                    answer(text);return;
                }
                if(location.fields()<=2 && verb=="IMPORT") {geometry_import(location,arguments);return;}
                if(location.fields()<=2 && pool_browse("GEOM","geom",location,verb,arguments)) return;
                geompool_command(location,verb,arguments);return;
            case 0x404B4559u: license(location,verb,arguments);return; // @KEY
            case 0x5452494Fu: trio(location,verb,arguments);return;      // TRIO
            case 0x46554E43u: function_manager(location,verb,arguments);return; // FUNC
            case 0x494D4147u:                                                     // IMAG(E)
                if(location.fields()==1 && verb=="GET_BUILT_IN") {
                    // Imagepool::command 005D2580: "BUILT_IN*IMAGE*VIDEO<n> " for n = 1 .. Videomanager::Get_No_Channels 0071FAC0 (which is the constant 4: the
                    // scene setup editor builds one video input row per entry and the Targa loop reads four channels), "BUILT_IN*IMAGE*DEVICE*<n>*0 " per capable
                    // device (none hosted here), then "BUILT_IN*IMAGE*Dynamic " when the cfg dynamic_image is not 0.
                    const auto dynamic=runtime::viz_cfg_value(options.config_directory,"dynamic_image");
                    std::string names;
                    for(int channel=1;channel<=4;++channel) names+="BUILT_IN*IMAGE*VIDEO"+std::to_string(channel)+" ";
                    if(dynamic && atoi_prefix(*dynamic)!=0) names+="BUILT_IN*IMAGE*Dynamic ";
                    answer(names);return;
                }
                if(location.fields()>=3) {image_object(location,verb,arguments);return;}
                if(location.fields()<=2 && verb=="IMPORT") {image_import(location,arguments);return;}
                if(location.fields()==1 && verb=="PREVIEW") {image_preview(arguments);return;}
                if(location.fields()<=2 && verb=="COMBINE") {image_combine(location,arguments);return;}
                if(location.fields()==1 && verb=="NEW") {image_new(arguments[0]);return;}
                if(location.fields()<=2 && pool_browse("IMAGE","image",location,verb,arguments)) return;
                pending("IMAGE location");return;
            case 0x53484144u:                                                     // SHAD(ER)
                if(location.fields()==1 && verb=="GET_BUILT_IN") {
                    // SHADERMANAGER::command 00479BB0: " BUILT_IN*SHADER*<name>" for every shader plugin (plugin type 8); shader plugins are not modelled, so none are listed.
                    std::string text;
                    if(have_plugin_registry) for(const auto& plugin:plugin_registry.all()) if(plugin.type==8) text+=" BUILT_IN*SHADER*"+plugin.name;
                    answer(text);return;
                }
                if(location.fields()==1 && verb=="GET_BUILT_IN_GROUPS") {
                    // SHADERMANAGER::command 00479BB0: " { BUILT_IN*SHADER*<name> <folder> } " for every shader plugin (type 8), the folder being the registration's folder
                    std::string text;
                    if(have_plugin_registry) for(const auto& plugin:plugin_registry.all()) if(plugin.type==8) text+=" { BUILT_IN*SHADER*"+plugin.name+" "+plugin.folder+" } ";
                    answer(text);return;
                }
                if(location.fields()==1) {fail("SHADER needs command GET_BUILT_IN or GET_BUILT_IN_GROUPS");return;}
                pending("SHADER location");return;
            case 0x464F4E54u:                                                     // FONT
                if(location.fields()<=2 && pool_browse("FONT","font",location,verb,arguments)) return;
                if(location.fields()>=3) {
                    // Fontpool::command 00480D10: `FONT*<name>*<part>...` is Pool::activate_element 00611830 (bReload = AutoLoadObjects); -1 is "Fontpool: unknown Font",
                    // a found font runs Fonts::command 00483F30: OBJECT_TYPE GET and USE_TEXTURE (not reconstructed here); anything else is its error text, blanks included
                    const std::string element=location[2];
                    auto& loaded=loaded_pool_objects["FONT"];
                    if(!loaded.count(element) && auto_load_objects() && PoolStore::valid_location(element) && store_of("FONT","font").object_exists(element)) loaded.insert(element);
                    if(!loaded.count(element)) {fail("Fontpool: unknown Font");return;}
                    if(location[3]!="USE_TEXTURE" && !(location[3]=="OBJECT_TYPE" && verb=="GET")) {fail(" Font needs location OBJECT_TYPE or USE_TEXTURE ");return;}
                    pending("FONT*<pool font>*"+location[3]+" "+verb+" (the command of a loaded font)");return;
                }
                pending("FONT location");return;
            case 0x4D415445u:                                                     // MATE(RIAL)
                if(location.fields()>=3 && location[2].size()>1 && location[2][0]=='#') {
                    // MATERIAL*#<n>*...: the material of the container with object number n (MATERIAL GET answers "MATERIAL*#<n>", the container's pool element).
                    // The document holds it (docs/OBJECT_MODEL.md); a SET reaches the program model (edit_dispatch, rule 4b).
                    if(const auto number=geometry_number(location[2])) if(auto* scene=edit_scene_for_number(int(*number)); scene && !scene->doc_diverged) {
                        std::string line="#"+std::to_string(owner_number(*scene,*number))+"*MATERIAL";
                        for(std::size_t i=3;i<=location.fields();++i) line+="*"+location[i];
                        line+=" "+verb;
                        if(!arguments.whole().empty()) line+=" "+arguments.whole();
                        edit_dispatch(*scene,line);
                        return;
                    }
                }
                if(location.fields()>=3) {material_pool(location,verb,arguments);return;}
                if(verb=="NEW" || verb=="INFO" || verb=="CLEANUP" || verb=="LOAD" || verb=="CLOSE" || verb=="IS_CHANGED" || verb=="SAVE" || verb=="SAVE_AS" || verb=="SAVE_TO_DATABASE" || verb=="RELOAD" ||
                   (verb=="COPY" && location.fields()==2 && find_pool_material(location[2]) && !find_pool_material(location[2])->is_db)) {material_pool(location,verb,arguments);return;}
                if(location.fields()<=2 && pool_browse("MATERIAL","material",location,verb,arguments)) return;
                pending("MATERIAL location");return;
            case 0x45444954u: editor_command(location,verb,arguments);return;   // EDIT(OR)
            case 0x4255494Cu: built_in(location,verb,arguments);return;          // BUIL(T_IN)
            case 0x434C4F43u:                                                     // CLOC(K)
                // CLOCKPOOL::command 005435C0: `CLOCK GET` answers the number of clocks (10), CLOCK*DATA GET / SET all of them, CLOCK<n>... one (CLOCK::command 00542D00)
                clock_pool(location,verb,arguments);return;
            case 0x41524348u: archive_command(location,verb,arguments);return;   // ARCH(IVE)
            case 0x4D414749u: magic_command(location,verb,arguments);return;      // MAGI(C)
            case 0x53554747u: suggestion_command(location,verb,arguments);return; // SUGG(ESTION)
            case 0x494D4500u: ime(location,verb,arguments);return;           // IME (IME_EDITOR::command 006E4670)
            case 0x534F554Eu:
            case 0x4D454D4Fu: case 0x4D415053u:
            case 0x52414D50u:
                pending(location[1]+" location");return;
            default: fail("unknown pool");
        }
    }

    // ---- MAIN*DEBUG_CONTROL: DEBUG_CONTROL::command 00475380 on gp_debug_control (processCommandNow 551EBD, my_location 3) --------------
    // RENDERINFO STAT_START / STAT_STOP switch renderinfo_active (the per-frame timing ring that set_rendertime 0062C2C0 fills);
    // RENDERINFO*PERFORMANCE SET stores atoi of the argument in m_iPerformanceActive and GET answers "1" or "0". STAT_STOP then falls
    // through to store_commands, as STORE_COMMANDS does. store_commands 004746F0 writes ./Logs/VizRender_<date>.log only when
    // CONFIGURATION_DATA::m_bValid is false, and CONFIGURATION_DATA::Load 0055C46E sets it to 1 after reading VIZ.cfg: with the unit's
    // configuration loaded it writes nothing. Without a VIZ.cfg the log (the 5000 entry timing ring, the instance counts, the CVHeap
    // figures of the process) is not reconstructed: that case is an explicit stop. The timing ring itself is not kept here.
    bool renderinfo_active_=false;
    int performance_active_=0;
    void debug_control_command(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<3) {fail("invalid location");return;}
        if(location[3]!="RENDERINFO") {fail("Location DEBUG_CONTROL needs sublocation RENDERINFO");return;}
        if(location.fields()>=4) {
            if(location[4]!="PERFORMANCE") {fail("Location RENDERINFO needs sublocation PERFORMANCE");return;}
            if(verb=="SET") {performance_active_=int(atoi_prefix(arguments[0]));return;}
            if(verb=="GET") {answer(performance_active_?"1":"0");return;}
            fail("Location PERFORMANCE needs GET or SET as commands");return;
        }
        if(verb=="STAT_START") {renderinfo_active_=true;return;}
        if(verb=="STAT_STOP") renderinfo_active_=false;
        else if(verb!="STORE_COMMANDS") {fail("Location RENDERINFO needs STAT_START, STAT_STOP or STORE_COMMANDS as commands");return;}
        cfg_state();
        if(cfg_file_found_) return;  // m_bValid: store_commands writes nothing
        pending("MAIN*DEBUG_CONTROL*RENDERINFO "+verb+" without a loaded VIZ.cfg (store_commands 004746F0 writes the render statistics log ./Logs/VizRender_<date>.log)");
    }

    // ---- MAGIC: MAGIC_STUFF::command 005DB6F0 on the global ?MAGIC@@3VMAGIC_STUFF@@A (processCommandNow 5518A0, my_location 2) ----------
    // Sixteen scratch values a script can keep in the engine: IA..ID int (atoi), FA..FD float (atof), BA..BH bool (atoi != 0), SA..SD
    // text; MAGIC_STUFF::MAGIC_STUFF 005DB620 starts them at 0 / 0.0 / false / "". GET answers "%d" / "%f" / "%d" / the text. SET of
    // an unknown name and GET of an unknown name do nothing (no answer); a verb other than SET or GET only prints "INVALID COMMAND IN
    // EVEREST MAGIC ENVIRONMENT" to the console. With no sub-location (or a SET without an argument) the original indexes past the end
    // of the record (_invalid_parameter_noinfo): that is an explicit error here.
    struct MagicStuff {
        std::array<int,4> i{};std::array<float,4> f{};std::array<bool,8> b{};std::array<std::string,4> s{};
    } magic_;
    void magic_command(const Record& location,const std::string& verb,const Record& arguments) {
        if(verb!="SET" && verb!="GET") {log.push_back("INVALID COMMAND IN EVEREST MAGIC ENVIRONMENT");return;}
        if(location.fields()<2) {fail("Videlicet: MAGIC without a value name (the original reads past the end of the location record: _invalid_parameter_noinfo)");return;}
        const auto& name=location[2];
        const bool known=name.size()==2 && ((std::string_view("IF").find(name[0])!=std::string_view::npos && name[1]>='A' && name[1]<='D') ||
                                            (name[0]=='S' && name[1]>='A' && name[1]<='D') || (name[0]=='B' && name[1]>='A' && name[1]<='H'));
        if(!known) return;
        const std::size_t slot=std::size_t(name[1]-'A');
        if(verb=="SET") {
            if(arguments.fields()<1) {fail("Videlicet: MAGIC SET without a value (the original reads past the end of the argument record: _invalid_parameter_noinfo)");return;}
            const auto& value=arguments[0];  // the whole argument text (OTC_Record [0]), as every text SET of this dispatcher
            switch(name[0]) {
                case 'I': magic_.i[slot]=int(atoi_prefix(value));break;
                case 'F': magic_.f[slot]=float(atof_prefix(value));break;
                case 'B': magic_.b[slot]=atoi_prefix(value)!=0;break;
                default: magic_.s[slot]=value;
            }
            return;
        }
        char text[64];
        switch(name[0]) {
            case 'I': std::snprintf(text,sizeof text,"%d",magic_.i[slot]);answer(text);return;
            case 'F': std::snprintf(text,sizeof text,"%f",double(magic_.f[slot]));answer(text);return;
            case 'B': answer(magic_.b[slot]?"1":"0");return;
            default: answer(magic_.s[slot]);
        }
    }

    // ---- SUGGESTION: Suggestion::command 006643C0 (processCommandNow 554978, my_location 2) -------------------------------------------
    // The Artist's "send a suggestion" form. Suggestion::Init 00663F80 (WinMain, after the configuration is read) copies NAME, COMPANY and
    // EMAIL from VIZ.cfg's SUGGESTION section (CONFIGURATION_DATA SUGG_name / SUGG_company / SUGG_email); a later MAIN*CONFIGURATION*SUGGESTION
    // SET does not reach it. SET stores one of the eleven texts; GET answers NAME, COMPANY or EMAIL only; SEND writes the report with
    // Suggestion::send 00663FD0.
    struct SuggestionForm {
        std::string name,company,email,category,module,priority,short_text,full_text,repeat_text,workarround_text,to;
    };
    std::optional<SuggestionForm> suggestion_;
    SuggestionForm& suggestion_form() {
        if(!suggestion_) {
            const auto& data=cfg_state();
            suggestion_.emplace();
            suggestion_->name=data.SUGG_name;suggestion_->company=data.SUGG_company;suggestion_->email=data.SUGG_email;
        }
        return *suggestion_;
    }
    // Suggestion::send 00663FD0: fopen(".suggestion_mail","w") in the working directory and the fixed report layout; nothing is mailed.
    // Here the file is <save_root>/.suggestion_mail (never the unit's directories); with no save root the fopen failure path runs.
    // EVEREST_VERSION is the static "0" (?EVEREST_VERSION@@3PADA -> 008721CC, never written), so after(1) leaves the version line empty.
    // The original's Sleep(2000) after a failure is not reproduced.
    static std::string suggestion_report(const SuggestionForm& f) {
        auto known=[](std::string text) {
            // OTC_String::trim then rtrim('\n'): "" prints "Not known\n"
            const auto first=text.find_first_not_of(" \t\r\n");
            if(first==std::string::npos) return std::string("Not known\n");
            auto trimmed=text.substr(first,text.find_last_not_of(" \t\r\n")-first+1);
            while(!trimmed.empty() && trimmed.back()=='\n') trimmed.pop_back();
            return trimmed.empty()?std::string("Not known\n"):text;
        };
        std::string r;
        r+="Subject: "+f.short_text+"\n";
        r+="From: \""+f.name+"\" <"+f.email+">\n";
        r+="Reply-To: "+f.email+"\n\n";
        r+="============================================================\n";
        r+=" "+f.short_text+"\n";
        r+="============================================================\n\n";
        r+="NAME    : "+f.name+"\n";
        r+="COMPANY : "+f.company+"\n";
        r+="EMAIL   : "+f.email+"\n\n";
        r+="CATEGORY: "+f.category+"\n";
        r+="PRIORITY: "+f.priority+"\n\n";
        r+="MODULE  : "+f.module+"\n";
        r+="DESCRIPTION:\n------------\n";
        r+=f.full_text;
        r+="\n\nHOW TO REPEAT:\n--------------\n";
        r+=known(f.repeat_text);
        r+="\n\nWORKARROUND:\n------------\n";
        r+=known(f.workarround_text);
        r+="\n\nSYSTEM INFORMATION\n------------------\n";
        r+="internal version number: \n";
        return r;
    }
    void suggestion_command(const Record& location,const std::string& verb,const Record& arguments) {
        auto& form=suggestion_form();
        if(verb=="SEND") {
            log.push_back("Sending mail - please wait ...");
            bool written=false;
            if(!options.save_root.empty()) {
                std::error_code error;
                std::filesystem::create_directories(options.save_root,error);
                std::ofstream file(options.save_root/".suggestion_mail",std::ios::binary);
                if(file) {file<<suggestion_report(form);written=bool(file);}
            }
            if(written) return;
            log.push_back("ERROR: unable to send mail");
            fail("Mail not deliverable - \n mail has been saved in file '.suggestion_mail'");
            return;
        }
        if(location.fields()<2) {fail("Suggestion: need location");return;}
        const auto& sub=location[2];
        if(sub=="OBJECT_TYPE" && verb=="GET") {answer("SUGGESTION");return;}  // ON[Suggestion::get_object_type 006967D0 = 76]
        if(verb=="SET") {
            std::string* field=sub=="NAME"?&form.name:sub=="COMPANY"?&form.company:sub=="EMAIL"?&form.email:sub=="CATEGORY"?&form.category:
                               sub=="MODULE"?&form.module:sub=="PRIORITY"?&form.priority:sub=="SHORT_TEXT"?&form.short_text:sub=="FULL_TEXT"?&form.full_text:
                               sub=="REPEAT_TEXT"?&form.repeat_text:sub=="WORKARROUND_TEXT"?&form.workarround_text:sub=="TO"?&form.to:nullptr;
            if(!field) {fail("Location SUGGESTION: didn't get correct sublocation !");return;}
            *field=arguments[0];
            return;
        }
        if(verb=="GET") {
            if(sub=="NAME") {answer(form.name);return;}
            if(sub=="COMPANY") {answer(form.company);return;}
            if(sub=="EMAIL") {answer(form.email);return;}
        }
        fail("Location SUGGESTION needs command SET, GET or SEND");
    }

    // ---- MAIN --------------------------------------------------------------------------------
    void main(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()>1) {
            const auto& sub=location[2];
            if(sub=="GLOBAL") {global(location,verb,arguments);return;}
            if(sub=="ONAIR") {onair(verb,arguments);return;}
            if(sub=="SYSTEM_GLOBALS") {
                // processCommandNow 00550C30: OUTPUT_SIZE GET answers "%d %d" of VID_output_size, EDITOR_SIZE GET of EDITOR_output_size, OUTPUT_POS GET of
                // VID_output_pos (CONFIGURATION_DATA::Set_Output 005661C0 sets them: the named systems give the editor the output size; USER_DEFINED
                // "x y rate pos_x pos_y style locked" gives it the output size when locked, else 720 x 576; FULLSCREEN 720 x 576). OUTPUT_SIZE of
                // FULLSCREEN and the OUTPUT_POS of a USER_DEFINED position style read the desktop (gp_SYSTEM->lpOrigDevMode, desktop_size()) and stay
                // pending only when it is unknown; OUTPUT_SIZE
                // with renderoption_onair_full_screen_mode would answer the desktop size (not modelled: VIZ.cfg full_screen_mode is 0 on the units).
                if(verb=="GET" && location.fields()>=3 && location[3]=="EDITOR_SIZE") {
                    const auto size=gui_editor_size();
                    if(!size) {pending("MAIN*SYSTEM_GLOBALS*EDITOR_SIZE without --video or a VIZ.cfg output_system");return;}
                    auto shown=*size;
                    if(options.editor_size_limit) {  // a preview of the same aspect that fits the monitor (host option, see EngineOptions)
                        const auto fit=artist::fit_preview(shown.first,shown.second,options.editor_size_limit->first,options.editor_size_limit->second);
                        shown={fit.w,fit.h};
                    }
                    answer(std::to_string(shown.first)+" "+std::to_string(shown.second));
                    return;
                }
                const auto size=gui_output_size();
                if(verb=="GET" && location.fields()>=3 && location[3]=="OUTPUT_SIZE") {
                    if(!size) {pending("MAIN*SYSTEM_GLOBALS*OUTPUT_SIZE without --video or a VIZ.cfg output_system of known size");return;}
                    auto shown=*size;
                    answer(std::to_string(shown.first)+" "+std::to_string(shown.second));
                } else if(verb=="GET" && location.fields()>=3 && location[3]=="OUTPUT_POS") {
                    const auto pos=gui_output_pos();
                    if(!pos) {pending("MAIN*SYSTEM_GLOBALS*OUTPUT_POS of a USER_DEFINED position style (desktop size)");return;}
                    answer(std::to_string(pos->first)+" "+std::to_string(pos->second));
                } else pending("MAIN*SYSTEM_GLOBALS*"+(location.fields()>=3?location[3]:std::string()));
                return;
            }
            if(sub=="HARDWARE") {
                if(location.fields()<3) return; // processCommandNow: numFields(location) >= 3 else no answer
                // processCommandNow 00552AB2..552C5C. WinMain 00698B00..698DCB picks videoout: Quadro FX 4000 SDI, NEC (system type 13), Targa, Matrox (VideoOutStar), a Bluefish
                // board (BlueVelvetFactory with a device), else VideoOut_INCA. The i2xD has none of those drivers (I:\Windows: TSII_BUS.sys only), so videoout is
                // VideoOut_INCA; its Initialize 00722EE0 sets clipstation = sv_open(...) != 0 through the unit's DVS cblib.dll, without a DVS driver on the unit as on
                // any machine without one, and GetActive && GetFlippedOutputSupported(0) answer CLIPSTATION. Stock viz on the unit's files (cblib.dll byte-identical to
                // I:\Windows\SysWOW64\cblib.dll, no DVS driver): VIDEO_HARDWARE_CLIPSTATION (integ/runs/hwcfg-viz/transcript.tsv)
                if(location[3]=="VIDEO_OUTPUT" && verb=="GET") answer("VIDEO_HARDWARE_CLIPSTATION");
                else if(location[3]=="SYSTEM" && verb=="GET") answer(hardware_name); // System::hardware_name: "INCA" once the dummy window is open
                else if(location[3]=="GRAPHICS" && verb=="GET") answer(options.graphics_name); // System::graphics_name = glGetString(GL_RENDERER)
                else pending("MAIN*HARDWARE*"+location[3]);
                return;
            }
            if(sub=="POOL") {if(verb=="CLEANUP") cleanup_unreferenced();return;}
            if(sub=="CONFIGURATION") {configuration_command(location,verb,arguments);return;}
            if(sub=="SYSTEM" && location.fields()>=3 && location[3]=="FLICKER_FILTER_SUPPORTED" && verb=="GET") {
                // System::command 00666CD0: "0" with a Quadro FX 4000 SDI, else "1".
                answer("1");return;
            }
            if(sub=="UNDOREDO" && gui_origin) {
                // UNDOREDO is one global object in the engine; here it is the undo ring of the scene the main scene editor shows.
                if(auto* scene=active_edit_scene()) {edit_dispatch(*scene);return;}
                if(location.fields()>=3 && location[3]=="STATE" && verb=="GET") {answer("0 0 {} {}");return;}
                return; // INITIALIZE / REMEMBER_* / UNDO / REDO without an edited scene: nothing to do
            }
            if(sub=="DEBUG_CONTROL") {debug_control_command(location,verb,arguments);return;}
            if(sub=="SYSTEM") {system_command(location,verb,arguments);return;}
            if(sub=="LOCATION" || sub=="CMD_RECORD" || sub=="UNDOREDO") {pending("MAIN*"+sub);return;}
            fail("MAIN invalid sublocation");return;
        }
        if(verb=="CLEANUP") {
            // processCommandNow 552E2F: Clean_All_Layers, CVPlayList::CleanUp, then the pools.
            for(std::size_t layer=0;layer<layer_count;++layer) set_layer(layer,nullptr,false);
            playlist->clean_up();
            cleanup_unreferenced();
            delayed.clear();
            background_todo.clear();
            answer("OK");
            return;
        }
        if(verb=="VERSION") {answer(engine_version);return;}
        if(verb=="SWITCH_EDIT" || verb=="SWITCH_ICONIFY" || verb=="ICONIFY") return;
        if(verb=="TCP_CONNECT") {answer("1");return;}
        if(verb=="SEND_ANSWER") {
            const auto& mode=arguments[0];
            if(mode=="ALL") send_answer=2;
            else if(mode=="ERROR") send_answer=1;
            else if(mode=="NONE") send_answer=0;
            else if(mode=="INFORMATION") send_answer=3;
            else fail("SEND_ANSWER needs ALL, ERROR, INFORMATION or NONE as parameter");
            return;
        }
        if(verb=="SHOW_COMMANDS") return;
        if(verb=="SHOW_CONSOLE") {answer("0");return;}
        if(verb=="ON_AIR") {
            if(arguments[0]=="ON") on_air=true;
            else {onair_hosts.clear();read_ext_command=false;on_air=false;}
            return;
        }
        if(verb=="EXIT") {exit=true;return;}
        if(verb=="RESTART") {answer("restarting viz");pending_restart();return;}
        if(verb=="CFG_LOAD" || verb=="OBJECT_STATUS" || verb=="EVENT_SAMPLE" || verb=="EVENT_WRITE" || verb=="EVENT_RESET") return;
        if(verb=="IS_IMPORTABLE" && gui_origin) {main_is_importable(arguments[0]);return;}
        if(verb=="FTP") {pending("MAIN FTP (getFtpByUrl 0067AC80 lists or downloads an ftp:// URL through libcurl: the host makes no network connection)");return;}
        // FTP_CANCEL (Communication::processCommandNow 00550C30): cancelFtpTransfer 00679A60 only sets the cancel flag the transfer loop polls, then message_cb 0054CA20 of ""
        // (the GUI's answer: empty). No transfer ever runs here, so the flag has nothing to stop.
        if(verb=="FTP_CANCEL") {log.push_back("MAIN FTP_CANCEL: cancel flag set (no FTP transfer runs in the host)");return;}
        if(verb=="IS_IMPORTABLE" || verb=="FTP_BROWSE" || verb=="EXECUTE_TASK_NOWAIT" || verb=="CRASH") {
            pending("MAIN "+verb);return;
        }
        fail("unknown command");
    }
    // The configured output: the explicit --video size, else the named VIZ.cfg output_system (Set_Output 005661C0).
    // The configured output: the explicit --video size, else the VIZ.cfg model's named output_system (Set_Output 005661C0; FULLSCREEN, USER_DEFINED and INACTIVE name no size).
    // OUTPUT_SIZE: the named systems and USER_DEFINED (the record's size); FULLSCREEN reads the desktop.
    std::optional<std::pair<int,int>> gui_output_size() const {
        if(options.video) return std::make_pair(static_cast<int>(options.video->width),static_cast<int>(options.video->height));
        const auto& data=cfg_state();
        if(!cfg_file_found_ || (data.VID_output_system==cfg::VideoSystem::FullScreen && !desktop_size())) return std::nullopt;
        return std::make_pair(data.VID_output_size_x,data.VID_output_size_y);
    }
    // EDITOR_SIZE: EDITOR_output_size of Set_Output for every system (an explicit --video size is both output and editor).
    std::optional<std::pair<int,int>> gui_editor_size() const {
        if(options.video) return std::make_pair(static_cast<int>(options.video->width),static_cast<int>(options.video->height));
        const auto& data=cfg_state();
        if(!cfg_file_found_) return std::nullopt;
        return std::make_pair(data.EDITOR_output_size_x,data.EDITOR_output_size_y);
    }
    // OUTPUT_POS: VID_output_pos; a USER_DEFINED position style (1..5) places the output against the desktop.
    std::optional<std::pair<int,int>> gui_output_pos() const {
        if(options.video) return std::make_pair(0,0);
        const auto& data=cfg_state();
        if(!cfg_file_found_) return std::make_pair(0,0);
        if(data.VID_output_system==cfg::VideoSystem::UserDefined && data.VID_output_pos_style!=0 && !desktop_size()) return std::nullopt;
        return std::make_pair(data.VID_output_pos_x,data.VID_output_pos_y);
    }
    std::optional<std::pair<int,int>> gui_output() const {
        if(options.video) return std::make_pair(static_cast<int>(options.video->width),static_cast<int>(options.video->height));
        const auto& data=cfg_state();
        if(!cfg_file_found_) return std::nullopt;
        switch(data.VID_output_system) {
            case cfg::VideoSystem::Inactive: case cfg::VideoSystem::FullScreen: case cfg::VideoSystem::UserDefined: return std::nullopt;
            default: return std::make_pair(data.VID_output_size_x,data.VID_output_size_y);
        }
    }
    static constexpr const char* hardware_name="INCA";
    // Communication::command_cb 0054C6F0: a command the engine sends to the GUI ("0 <text>" on the command_queue, only in SEND_ANSWER ALL).
    void gui_command(const std::string& text) {if(send_answer==2) gui_outgoing.push_back("0 "+text);}
    // Pool::_command 00613EE0, the listing verbs of a database pool (Pool::Get_Groups ...). `element` is the folder path after POOL*.
    bool pool_browse(const std::string& pool,const std::string& directory,const Record& location,const std::string& verb,const Record& arguments) {
        if(pool_common(pool,directory.c_str(),location,verb,arguments)) return true;
        if(pool!="SCENE" && pool!="MATERIAL" && pool_object_verbs(pool,location,verb,arguments)) return true;
        const std::string element=location.fields()>=2?location[2]:std::string();
        // the folders and scenes the Artist UI saved (SAVE / SAVE_AS under the save root) are listed with the read only pool's
        const PoolBrowser browser(options.pool/directory,pool,options.save_root.empty()?std::filesystem::path():options.save_root/directory);
        if(verb=="GET") answer(browser.get(element));
        else if(verb=="GET_DETAIL") answer(browser.get_detail(element));
        else if(verb=="GET_GROUPS") answer(browser.get_groups(element));
        else if(verb=="GET_GROUPS_DETAIL") answer(browser.get_groups_detail(element));
        else if(verb=="GET_GROUPS_DOWN") answer(browser.get_groups_down(element));
        else if(verb=="GET_ALL_GROUPS") answer(browser.get_all_groups());
        else return false;
        return true;
    }
    // FUNCTIONMANAGER::command 005C6410. `FUNCTION GET_BUILT_IN [PLUGINTYPE_CONTAINER]` lists " BUILT_IN*FUNCTION*<name>" for every loaded function plugin of
    // the type (PLUGINTYPE_CONTAINER is type 2, also the default). The engine's list is the plugin directory in load order; this engine has no plugin
    // registrations yet (docs/VIZ_ARTIST_REPLICA_PLAN.md A6) and answers the function plugins of the corpus census, in the census order.
    void function_manager(const Record& location,const std::string& verb,const Record& arguments) {
        (void)location;
        const std::string type=arguments.fields()>=1?arguments[1]:std::string();
        if(verb=="GET_BUILT_IN") {
            const bool known=type.empty() || type=="PLUGINTYPE_CONTAINER" || type=="PLUGINTYPE_SCENE" || type=="PLUGINTYPE_CAMERA" || type=="PLUGINTYPE_LIGHT";
            if(!known) {fail("FUNCTION got wrong argument");return;}
            if(have_plugin_registry) {
                // the registered plugins of that type (EV_FUNCTION_CONTAINER 2, EV_FUNCTION_SCENE 4, EV_FUNCTION_CAMERA 5, EV_FUNCTION_LIGHT 6), in the catalog's order
                const int wanted=type=="PLUGINTYPE_SCENE"?4:type=="PLUGINTYPE_CAMERA"?5:type=="PLUGINTYPE_LIGHT"?6:2;
                std::string text;
                for(const auto& plugin:plugin_registry.all()) if(plugin.type==wanted) text+=" BUILT_IN*FUNCTION*"+plugin.name;
                // the census names without a registration in the catalog (the plugins that name themselves at run time, `Data*` / `Control*`, and files that register no
                // plugin) stay in the container list as they are without a catalog, after the registered ones; their parameters are not answered
                if(wanted==2) for(const auto& plugin:census::plugin_statuses()) if(!plugin_registry.find(plugin.name)) text+=" BUILT_IN*FUNCTION*"+std::string(plugin.name);
                answer(text);return;
            }
            if(type.empty() || type=="PLUGINTYPE_CONTAINER") {
                std::string text;
                for(const auto& plugin:census::plugin_statuses()) text+=" BUILT_IN*FUNCTION*"+std::string(plugin.name);
                answer(text);return;
            }
            pending("FUNCTION GET_BUILT_IN "+type);return;
        }
        if(verb=="GET_BUILT_IN_GROUPS") {
            // FUNCTIONMANAGER::command 005C6410: the plugins of GET_BUILT_IN, each as " { BUILT_IN*FUNCTION*<name> <folder> } " with the folder of its registration. The census names
            // without a registration (see GET_BUILT_IN) have no known folder here: an empty one, which the pool editor files under "Default".
            const bool known=type.empty() || type=="PLUGINTYPE_CONTAINER" || type=="PLUGINTYPE_SCENE" || type=="PLUGINTYPE_CAMERA" || type=="PLUGINTYPE_LIGHT";
            if(!known) {fail("FUNCTION got wrong argument");return;}
            if(!have_plugin_registry) {pending("FUNCTION GET_BUILT_IN_GROUPS (no plugin catalog)");return;}
            const int wanted=type=="PLUGINTYPE_SCENE"?4:type=="PLUGINTYPE_CAMERA"?5:type=="PLUGINTYPE_LIGHT"?6:2;
            std::string text;
            for(const auto& plugin:plugin_registry.all()) if(plugin.type==wanted) text+=" { BUILT_IN*FUNCTION*"+plugin.name+" "+plugin.folder+" } ";
            if(wanted==2) for(const auto& plugin:census::plugin_statuses()) if(!plugin_registry.find(plugin.name)) text+=" { BUILT_IN*FUNCTION*"+std::string(plugin.name)+"  } ";
            answer(text);return;
        }
        fail("FUNCTION needs command GET_BUILT_IN");
    }
    // `BUILT_IN*<FUNCTION|GEOM|SHADER|DEVICE>*<plugin>*PARAMETER GET`: PluginHandler::built_in_command 00604D80 answers the plugin's parameter list as the registration
    // declared it ("unknown plugin" for a name that is not registered).
    void built_in(const Record& location,const std::string& verb,const Record& arguments) {
        (void)arguments;
        if(location.fields()>=4 && location[4]=="PARAMETER" && verb=="GET") {
            if(!have_plugin_registry) {pending("BUILT_IN*"+location[2]+"*"+location[3]+"*PARAMETER GET (no plugin catalog)");return;}
            const auto* plugin=plugin_registry.find(location[3]);
            if(!plugin) {
                if(location[2]=="FUNCTION") for(const auto& known:census::plugin_statuses())
                    if(known.name==location[3]) {pending("BUILT_IN*FUNCTION*"+location[3]+"*PARAMETER GET (no registration was extracted for the plugin)");return;}
                fail("unknown plugin");return;
            }
            if(plugin->incomplete) {pending("BUILT_IN*"+location[2]+"*"+location[3]+"*PARAMETER GET (the registration of the plugin could not be extracted)");return;}
            if(plugins::Registry::parameter_get_unknown(*plugin)) {pending("BUILT_IN*"+location[2]+"*"+location[3]+"*PARAMETER GET (an info text or a list of the plugin is built at run time)");return;}
            const auto resolved=configured(*plugin);
            if(!resolved) {pending("BUILT_IN*"+location[2]+"*"+location[3]+"*PARAMETER GET (a default comes from a configuration value that is not read)");return;}
            answer(plugins::Registry::parameter_get(*resolved));return;
        }
        pending("BUILT_IN location");
    }
    // TRIO::command 00677C50.
    void trio(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<2) {
            if(verb=="WAKE_UP_TRIO") {if(trio_window==0) fail("Could not activate Trio, because WAKE_UP_HANDLER is not set");return;}
            if(verb=="WAKE_UP_VIZ") {gui_command("SWITCH_EDIT");return;}
            fail("invalid location");return;
        }
        const auto& part=location[2];
        if(part=="ACTIVE") {
            if(verb=="SET") {trio_active=int(atoi_prefix(arguments[0]));gui_command("TRIO_COMMAND UPDATE_TRIO_STATE");return;}
            if(verb=="GET") {answer(trio_active?"1":"0");return;}
            fail("Location ACTIVE needs command SET or GET");return;
        }
        if(part=="WAKE_UP_HANDLER") {
            if(verb=="SET") {trio_window=std::strtoul(arguments[1].c_str(),nullptr,16);return;}
            if(verb=="GET") {char text[32];std::snprintf(text,sizeof text,"0x%lx",trio_window);answer(text);return;}
            fail("Location WAKE_UP_HANDLER needs command SET or GET");return;
        }
        if(part=="CHANGED_SCENES") {
            if(verb=="CLEAR") {trio_changed_scenes.clear();return;}
            if(verb=="ADD") {
                if(std::find(trio_changed_scenes.begin(),trio_changed_scenes.end(),arguments[0])==trio_changed_scenes.end()) trio_changed_scenes.push_back(arguments[0]);
                return;
            }
            if(verb=="GET") {std::string text;for(const auto& scene:trio_changed_scenes) text+=scene+" ";answer(text);return;}
            fail("Location CHANGED_SCENES needs command CLEARm ADD or GET");return;
        }
        if(part=="ON_AIR_BUTTON_NAME") {
            if(verb=="SET") {trio_on_air_button=arguments[0];return;}
            if(verb=="GET") {answer(trio_on_air_button);return;}
            fail("Location ON_AIR_BUTTON_NAME needs command SET or GET");return;
        }
        fail("Location TRIO needs sublocation CHANGED_SCENES, ACTIVE or WAKE_UP_HANDLER");
    }
    // ---- MAIN*CONFIGURATION: CONFIGURATION_DATA::command 00566C00 over the VIZ.cfg model (include/videlicet/cfg_command.hpp, src/cfg_command.cpp) ----------------
    // The model starts as the unit's VIZ.cfg (read only; a missing file is the constructor's defaults). SET changes it in memory, `MAIN*CONFIGURATION SAVE` writes the whole file the way
    // CONFIGURATION_DATA::Save does, to the scratch configuration of the host (EngineOptions::config_save_path, else <save root>\config\VIZ.cfg), never into the unit's directory.
    mutable cfg::Data cfg_data_;
    mutable bool cfg_loaded_=false,cfg_file_found_=false;
    mutable bool desktop_queried_=false;
    mutable std::optional<std::pair<int,int>> desktop_;
    // gp_SYSTEM->lpOrigDevMode (EngineOptions::desktop_size, else the host's display mode).
    std::optional<std::pair<int,int>> desktop_size() const {
        if(!desktop_queried_) {desktop_queried_=true;desktop_=options.desktop_size?options.desktop_size:host_desktop_size();}
        return desktop_;
    }
    // EngineOptions::field_rate, else 1 / VID_refresh_rate of the unit's VIZ.cfg (read once, before any SET changes the model).
    mutable std::optional<double> field_rate_;
    double field_rate() const {
        if(!field_rate_) {
            if(options.field_rate) field_rate_=*options.field_rate;
            else field_rate_=options.config_directory.empty()?60000.0/1001.0
                :cfg::output_field_rate(options.config_directory/"VIZ.cfg").value_or(60000.0/1001.0);
        }
        return *field_rate_;
    }
    cfg::Data& cfg_state() const {
        if(!cfg_loaded_) {
            cfg_loaded_=true;
            if(const auto desktop=desktop_size()) {cfg_data_.desktop_width=desktop->first;cfg_data_.desktop_height=desktop->second;}
            cfg_file_found_=cfg::load(cfg_data_,options.config_directory/"VIZ.cfg");
        }
        return cfg_data_;
    }
    std::filesystem::path config_save_target() const {
        if(!options.config_save_path.empty()) return options.config_save_path;
        if(!options.save_root.empty()) return options.save_root/"config"/"VIZ.cfg";
        return {};
    }
    // MAIN*CONFIGURATION SAVE (the DEVICEMANAGER::Save of the engine writes the device plugins' parameter files: no device plugin is hosted, so only the configuration is written)
    void configuration_save() {
        if(!gui_origin) {fail("Videlicet: MAIN*CONFIGURATION SAVE is refused: only the GUI may write the configuration");return;}
        const auto target=config_save_target();
        if(target.empty()) {fail("Videlicet: MAIN*CONFIGURATION SAVE is refused: no scratch configuration path (the unit's VIZ.cfg is read only)");return;}
        if(path_inside(target,options.config_directory) || path_inside(target,options.pool) || path_inside(options.config_directory,target.parent_path())) {
            fail("Videlicet: MAIN*CONFIGURATION SAVE is refused: <"+target.string()+"> lies in the unit's configuration directory or pool (read only)");return;
        }
        try {
            std::filesystem::create_directories(target.parent_path());
            if(!cfg::save(cfg_state(),target)) fail("Videlicet: the configuration file <"+target.string()+"> could not be created");
        } catch(const std::exception& e) {fail(std::string("Videlicet: saving the configuration failed: ")+e.what());}
    }
    // DATA_ROOT_DIRECTORY SET creates the directory and tmp / archive / audio / device below it (create_directory 005CB720). Only below the save root.
    bool configuration_create_directory(const std::string& directory) {
        if(!gui_origin || options.save_root.empty()) return true;  // stored, nothing created
        std::error_code error;
        const std::filesystem::path path=directory;
        if(!path_inside(path,options.save_root) || path_inside(path,options.pool) || path_inside(path,options.config_directory)) return true;  // stored, nothing created
        std::filesystem::create_directories(path,error);
        return !error;
    }
    void configuration_command(const Record& location,const std::string& verb,const Record& arguments) {
        std::vector<std::string> loc,args;
        for(std::size_t i=0;i<=location.fields();++i) loc.push_back(location[i]);
        for(std::size_t i=0;i<=arguments.fields();++i) args.push_back(arguments[i]);
        cfg::Environment env;
        if(const auto desktop=desktop_size()) {env.desktop_width=desktop->first;env.desktop_height=desktop->second;}
        env.create_directory=[this](const std::string& directory){return configuration_create_directory(directory);};
        {
            // gp_GLOBAL->m_MapServerManager.m_bDllFound: the map server DLL loaded from the viz directory (the unit ships VizMapsManager.dll; stock depthstock2-viz DLL_FOUND GET = 1)
            const auto directory=options.config_directory.empty()?options.pool.parent_path():options.config_directory;
            std::error_code error;
            env.map_server_dll_found=std::filesystem::exists(directory/"VizMapsManager.dll",error);
        }
        const auto reply=cfg::command(cfg_state(),loc,3,verb,args,env);
        // the tokens ConvertCase asks MAIN*CONFIGURATION*FONT_CODE for
        static const char* const font_names[]={"DEFAULT","JIS","SJIS","EUC","UNICODE","UTF_8"};
        const int code=cfg_state().font_code;
        font_code=(code>=0 && code<=5)?font_names[code]:"";
        const std::string last=location.fields()>=1?location[location.fields()]:std::string();
        const bool path_answer=last=="PATH" || last=="PATH_DEFAULT" || last=="CLIP_DATA_DIRECTORY" || last=="DISK_CACHE_FOLDER";
        for(const auto& item:reply.items) {
            if(item.kind==cfg::Reply::Item::Kind::Error) fail(item.text);
            else answer(path_answer?alias_text(item.text):item.text);
        }
        if(!reply.pending.empty()) pending(reply.pending);
        if(reply.save_requested) configuration_save();
    }
    // DEVICEMANAGER::get_device_data 005959E0: "{ {<DEVICE_PLUGIN::get_name>} " then, for capabilities >= 0 (DEVICE_PLUGIN::get_device_capabilities), "YES <channels %d> "
    // and YES / NO for the bits 8, 0x10, 1, 2, 4, 0x80; for negative capabilities "NO -1 NO NO NO NO NO "; then "} ". A device without a plugin: "{ Inactive NO -1 NO NO NO NO NO } ".
    // The two device plugins this engine hosts, as stock viz on the unit's files answers them (integ/runs/hwcfg-viz/transcript.tsv): I2AudioControl.evp's name
    // "I2 Audio Control" (the plugin's string), capabilities 0 and get_number_of_channels -1 (INFERRED from that answer); DataDevice.evp's "DataPool Device", negative capabilities.
    std::string device_data(long index) const {
        if(index==long(options.audio_device)) return "{ {I2 Audio Control } YES -1 NO NO NO NO NO NO } ";
        if(index==long(options.datapool_device)) return "{ {DataPool Device } NO -1 NO NO NO NO NO } ";
        return "{ Inactive NO -1 NO NO NO NO NO } ";
    }
    // CLicense::GetInfo 006AE070 on the key this engine models (every feature licensed, no expiration dates: m_chKey dates 0, every feature's licence bit
    // set, key number 0, m_iStatus 0) and CLicense::GetPlatform 006AB870 with the platform byte (m_chKey[25]) of a Targa unit, 0x0C (INFERRED: the unit's video board
    // is a Targa 3200; IsHardwareSupported needs the platform to cover it). Feature names: pszFeatureName_12 (00B2CE50); 4 .. 7 add up to "Multipipe (16 pipes)",
    // 22 and 29 .. 50 print as "feature <n>"; every licensed line ends " permanent" (ret -1). No GUI dongle (CheckForGuiDongle: REFRESH answers 0).
    static std::string license_info() {
        static const char* const names[]={"GUI","Virtual Set","Device Control","Render to Disk","","","","","Clipstation","Text FX","Real FX","Preview","Image FX",
                                          "Spline FX","Terrain","Targa 3200 FX","Targa 3200 Codec1","Targa 3200 Codec2","Weather","Demo","Audio","Clip Playback CGP","",
                                          "Weather Plugins","Shader","Graffiti","Gizmoz","Weather Playout","Geo FX"};
        const std::string dots="..............................";
        const auto line=[&](const std::string& name) {
            const int pad=std::max(0,30-int(name.size()));
            return "\n"+name+" "+dots.substr(0,std::size_t(pad))+" licensed permanent";
        };
        std::string text="key # 0\nExpiration Date 1: <permanent>\nExpiration Date 2: <not set>\nPlatform: Targa, Quadro Fx 4x00 SDI, Matrox"
                         "\n\nlicensed features:\n--------------------------------------------------------------------------------";
        for(int i=0;i<51;++i) {
            if(i>=4 && i<=6) continue;
            if(i==7) {text+=line("Multipipe (16 pipes)");continue;}
            if(i<=28 && i!=22) text+=line(names[i]);
            else text+=line("feature "+std::to_string(i+1));
        }
        return text+"\n--------------------------------------------------------------------------------\n";
    }
    // CLicense::command 006B0620 (`@KEY`). The engine reads a hardware key (dongle); this one has none and answers as a unit whose key
    // licenses every feature without an end date: NRn and DATEn answer -1 ("no end date", ret / m_aiDay = -1 in the decompile).
    void license(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()>=2) {
            if(location[2]=="GUI_DONGLE") {if(verb=="REFRESH") answer("0");else fail("Location GUI_DONGLE needs command REFRESH");}
            else fail("invalid location");
            return;
        }
        if(verb.size()<3) {fail("Location @KEY needs command.");return;}
        if(verb=="SET") {
            // CLicense::command 006B0620 SET: the argument words are joined (while they fit 255 bytes) into hex text of 2 .. 64 even digits, decoded byte by byte;
            // then the dongle's serial number is read (HL_AVAIL / DONGL_LOGIN_EX / HL_READ 0..3). This unit has no dongle (SYSID 00 .. 00), so the read fails.
            if(arguments.fields()==0) {fail("Invalid key input");return;}
            std::string hex;
            for(std::size_t i=1;i<=arguments.fields();++i) {
                if(255-hex.size()<=arguments[i].size()) break;
                hex+=arguments[i];
            }
            if(hex.empty() || hex.size()%2!=0 || hex.size()>64) {fail("Error while decrypting License");return;}
            fail("Error while Reading Serial Number");return;
        }
        if(verb!="GET" && verb!="SET") {fail("Location @KEY unknown command");return;}
        if(arguments.fields()==0) {fail("invalid request");return;}
        const auto& what=arguments[1];
        if(what.rfind("HARDWARE_TYPE",0)==0) {answer(runtime::key_hardware_type(hardware_name,options.graphics_name,"no video"));return;}
        if(what=="SYSID") {answer("00 00 00 00 00 00 00 00");return;} // m_chSysID is zero without a dongle
        if(what.rfind("NR",0)==0) {
            const auto number=atoi_prefix(what.substr(2));
            if(number<1 || number>68) {fail("Access to Invalid Feature Number"+what);return;}
            answer("-1");return;
        }
        if(what.rfind("DATE",0)==0) {answer("-1");return;}
        if(what=="INFO") {answer(license_info());return;}
        pending("@KEY GET "+what);
    }
    void pending_restart() {
        log.push_back("MAIN RESTART: engine state reset (process is not restarted)");
        for(std::size_t layer=0;layer<layer_count;++layer) layers[layer]=nullptr;
        playlist=std::make_unique<PlayList>(*this); // a restarted process starts a fresh g_PlayList
        for(auto& scene:pool) for(auto& sound:scene->sounds) mixer.release_track(sound.track->parent_buffer());
        pool.clear();delayed.clear();background_todo.clear();reports.clear();
        ++pool_generation;
        read_ext_command=false;onair_hosts.clear();on_air=false;
    }
    void onair(const std::string& verb,const Record& arguments) {
        if(verb=="GET_ONAIR") {answer("ONAIR");return;}
        if(verb=="SET_MESSAGE") {on_air_message=arguments[0];return;}
        if(verb=="GET_MESSAGE") {answer(on_air_message);return;}
        if(verb=="UNREGISTER_ALL") {onair_hosts.assign(1,current_address);return;} // Requester stays registered.
        // Communication::processCommandNow 00550C30, MAIN*ONAIR. The CommandFeedBack messages (REGISTER ADD / REMOVE / GRAB to its feedback clients) go nowhere: the engine
        // has no feedback clients.
        if(verb=="REGISTER") {
            if(std::find(onair_hosts.begin(),onair_hosts.end(),current_address)==onair_hosts.end()) onair_hosts.push_back(current_address);
            return;
        }
        if(verb=="UNREGISTER") {std::erase(onair_hosts,current_address);return;}
        if(verb=="GET_CLIENTS") {
            // each host as gethostbyaddr names it, else its dotted address, each followed by a blank. No name lookup here (no network): the dotted form
            std::string text;
            for(const auto a:onair_hosts) {
                char b[32];std::snprintf(b,sizeof b,"%u.%u.%u.%u",a&255u,(a>>8)&255u,(a>>16)&255u,(a>>24)&255u);
                text+=std::string(b)+" ";
            }
            answer(text);return;
        }
        if(verb=="UPDATE_INFO") {gui_command("UPDATE_ON_AIR_INFO FORCE");return;}
        if(verb=="GET_INFO") {
            // gethostname / gethostbyname give the host name and address; the engine opens no socket API, so both keep the original's fallback "Unknown". The layers are
            // the on-air renderer's back (0), middle (6) and front (12) scenes; the port is VIZ.cfg's service; the uptime counts from the engine's start.
            const auto layer_text=[&](std::size_t l) {return layers[l]?"SCENE*"+layers[l]->location:std::string("Empty");};
            const double minutes=std::chrono::duration<double>(std::chrono::steady_clock::now()-started_).count()/60.0;
            char uptime[64];
            std::snprintf(uptime,sizeof uptime,"%02d days %02d hours %02d minutes",int(minutes)/60/24,int(minutes)/60%24,int(minutes)%60);
            const auto& cfg=cfg_state();
            answer("Hostname:     Unknown\nIP Address:   Unknown\nPort:         "+cfg.servicename+"\nDataRoot:     "+cfg.data_root_directory+"\n\nBack Layer:   "+layer_text(0)+
                   "\nMiddle Layer: "+layer_text(main_layer)+"\nFront Layer:  "+layer_text(12)+"\n\nUptime:       "+uptime+"\n");
            return;
        }
    }
    std::chrono::steady_clock::time_point started_=std::chrono::steady_clock::now();  // Communication::uptime (Timer)
    void global(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<3) {fail("invalid location");return;}
        if(location[3]=="TIMED_COMMAND") {
            if(verb=="DELETE") {
                if(arguments.fields()!=1) {fail("Command TIMED_COMMAND DELETE needs 1 parameter");return;}
                const auto id=atoi_prefix(arguments[0]);
                const auto found=std::find_if(delayed.begin(),delayed.end(),[&](const Delayed& d){return d.id==id;});
                if(found==delayed.end()) return; // DeleteTimedCommand false: no answer text.
                delayed.erase(found);
                answer("Deleted command with UID: "+std::to_string(id));
                return;
            }
            if(verb=="CLEANUP") {delayed.clear();answer("Deleted all commands \n");return;}
            fail("location TIMED_COMMAND needs command DELETE");return;
        }
        if(location[3]=="SHOW_INFORMATION") {
            // Global::command 005C9680: SET stores atoi != 0; GET answers "%d".
            if(verb=="SET") {show_working_information=atoi_prefix(arguments[0])!=0;return;}
            if(verb=="GET") {answer(show_working_information?"1":"0");return;}
            fail("location SHOW_INFORMATION needs command SET or GET");return;
        }
        // Global::command 005C9680, VIDEOOUT_MODE: the stored mode (the video output path that reads it is the card's, not reconstructed)
        if(location[3]=="VIDEOOUT_MODE") {
            if(verb=="SET") {
                if(arguments[0]=="INACTIVE") videoout_mode=0;
                else if(arguments[0]=="ACTIVE") videoout_mode=1;
                else if(arguments[0]=="FLIPPED") videoout_mode=2;
                else fail("Command SET needs INACTIVE, ACTIVE or FLIPPED as argument");
                return;
            }
            if(verb=="GET") {
                if(videoout_mode==0) answer("INACTIVE");
                else if(videoout_mode==1) answer("ACTIVE");
                else if(videoout_mode==2) answer("FLIPPED");
                return;
            }
            fail("Location VIDEOOUT_MODE needs command SET or GET");return;
        }
        // Global::command 005C9680, the virtual set (VBS) members. GET answers draw_cyctype + 1 / display_rgb. SET checks for exactly one argument and then reads
        // arguments[1]: OTC_Record::operator[] 00403600 calls MSVCR80 _invalid_parameter_noinfo for an index out of range, and viz.exe installs no handler, so the
        // original ends the process there (INFERRED from the CRT's default handler): the SET that the Setup editor sends is not reproduced.
        if(location[3]=="VBS_DRAW_MODE" || location[3]=="VBS_DISPLAY_MODE") {
            const bool draw=location[3]=="VBS_DRAW_MODE";
            if(verb=="GET") {answer(std::to_string(draw?vsdata_draw_cyctype+1:vsdata_display_rgb));return;}
            if(verb=="SET") {
                if(arguments.fields()!=1) {fail("Command "+location[3]+" SET needs 1 parameter");return;}
                pending("MAIN*GLOBAL*"+location[3]+" SET (the original reads the second argument of a one argument record: _invalid_parameter_noinfo)");return;
            }
            fail("Location "+location[3]+" needs command GET or SET");return;
        }
        // VBS_GEOMETRY SET hands the first argument to Global::parse_obj 005C9040 (an OBJ text: v / vn / f lines into the virtual set's vertex, normal and face
        // arrays, drawn by the virtual set display): not reconstructed.
        if(location[3]=="VBS_GEOMETRY") {
            if(verb!="SET") {fail("Location VBS_GEOMETRY requires command SET");return;}
            if(arguments.fields()==0) {fail("Command VSDATA READ needs obj-data as parameter");return;}
            pending("MAIN*GLOBAL*VBS_GEOMETRY SET (Global::parse_obj and the virtual set geometry)");return;
        }
        // LOCAL_TIME GET: sprintf "LOCAL_TIME %ld" of _time64 (the %ld reads the low 32 bits of the 64-bit value)
        if(location[3]=="LOCAL_TIME") {
            if(verb=="GET") answer("LOCAL_TIME "+std::to_string(std::int32_t(std::uint32_t(std::time(nullptr)))));
            return;
        }
        // the members that Global::command compares but Videlicet does not handle; any other word ends the chain without an answer
        static const char* const known[]={"SHOW_CURRENT_TIMECODE","NLE_MODE","SENSOR","PREVIEW_SIZE","FOREGROUND_IMAGE"};
        if(std::any_of(std::begin(known),std::end(known),[&](const char* k){return location[3]==k;})) {pending("MAIN*GLOBAL*"+location[3]);return;}
    }
    void cleanup_unreferenced() {
        std::vector<Scene*> unused;
        for(auto& scene:pool) if(scene && scene->references==0) unused.push_back(scene.get());
        for(auto* scene:unused) close_scene(scene);
    }

    // ---- SCENE pool (Scenepool::command 6564E0, Pool::_command 613EE0) ------------------------
    void scene_pool(const Record& location,const std::string& verb,const Record& arguments) {
        const std::string element=location.fields()>=2?location[2]:std::string();
        if(location.fields()>2) {
            auto* scene=find_scene(element); // AutoLoadObjects = 0 in the reference VIZ.cfg.
            if(!scene) {fail("unknown Scene");return;}
            if(gui_origin && scene->edit && location.fields()==3 && location[3]=="TREE" && tree_search(*scene,verb,arguments)) return;
            if(gui_origin && scene->edit) {edit_dispatch(*scene);return;}
            scene_object(*scene,location,verb,arguments);
            return;
        }
        if(verb=="INFO") {
            std::string text="Pool: SCENE ";
            char entry[1200];
            for(std::size_t i=0;i<pool.size();++i) {
                std::snprintf(entry,sizeof entry,"nr:%d db=%d   loc=<%s> ref=%d",int(i),1,
                              pool[i]->location.c_str(),pool[i]->references);
                text+=entry;
            }
            answer(text);return;
        }
        if(verb=="LOAD") {
            if(load_scene(element)) answer("1");else fail("Invalid Location");
            return;
        }
        if(verb=="CLOSE") {
            auto* scene=find_scene(element);
            if(!scene) {answer(" ");return;}
            if(scene->references!=0 && arguments[0]!="FORCE") {answer("ERROR CLOSE command could not be preformed.");return;}
            close_scene(scene);answer(" ");return;
        }
        if(verb=="CLEANUP") {cleanup_unreferenced();return;}
        if(verb=="IS_CHANGED" && !element.empty()) {
            // Pool::_command IS_CHANGED: "1" when the object's change counter is past the one of the last save (the editor's Close asks before dropping a changed scene)
            auto* scene=find_scene(element);
            if(!scene) {fail("Unknown SCENE: "+element);return;}
            answer(scene->edit && scene->edit_generation>scene->saved_generation?"1":"0");return;
        }
        if(pool_common("SCENE","scene",location,verb,arguments)) return;
        if(verb=="SAVE" && !element.empty() && gui_origin) {save_scene(element);return;}
        if((verb=="SAVE_AS" || verb=="SAVE_TO_DATABASE") && !element.empty() && gui_origin) {save_scene_as(element,arguments,verb=="SAVE_AS");return;}
        if(verb=="NEW" && element.empty() && gui_origin && arguments[0].empty()) {new_scene_object();return;}
        if(element.empty() && verb=="SET_ICON_EDITOR") {
            // Scenepool::command 006564E0: the editor that draws the scenes' icons (Scenepool::get_scene_editor_for_icons); icons are not reconstructed
            icon_editor=arguments[0]=="NONE"?std::string():arguments[0];
            return;
        }
        if(location.fields()<=2 && verb=="IMPORT") {scene_import(arguments);return;}
        if(pool_browse("SCENE","scene",location,verb,arguments)) return;
        if(verb=="SAVE" || verb=="SAVE_AS" || verb=="NEW" ||
           verb=="IMPORT" || verb=="COPY" || verb=="MOVE" || verb=="EXIST" || verb=="RELOAD" ||
           verb=="LOAD_ALL" || verb=="IS_CHANGED" || verb=="GET_ICON") {
            pending("SCENE "+verb);return;
        }
        fail("SCENE: unknown command <"+verb+">");
    }
    void scene_object(Scene& scene,const Record& location,const std::string& verb,const Record& arguments) {
        const auto& part=location[3];
        if(part=="STAGE") {stage(scene,location,verb,arguments);return;}
        if(part=="TREE") {tree(scene,location,verb,arguments);return;}
        pending("SCENE*"+part);
    }

    // ---- STAGE / DIRECTOR (AN_STAGE::command 45D8F0, AN_DIRECTOR::command 43BEA0) ------------
    static std::string continue_answer(int code) {
        switch(code) {case 0: return "START";case 1: return "RUNNING";case 2: return "CONTINUE";case 3: return "FINISHED";default: return "ERROR";}
    }
    // convert_frame_to_second(OTC_String) 5CBBF0: F/f fields, T/t timecode, otherwise atof seconds.
    std::optional<double> time_argument(const std::string& text) {
        if(text.size()>1 && (text[0]=='F' || text[0]=='f')) return atof_prefix(text.substr(1))/field_rate();
        if(text.size()>1 && (text[0]=='T' || text[0]=='t')) return scene_edit::convert_timecode_to_second(text.substr(1),1.0/field_rate());  // convert_timecode_to_second 005CAB90 (A5b)
        return atof_prefix(text);
    }
    std::optional<std::size_t> director_named(Scene& scene,const std::string& name) {
        const auto& directors=scene.instance->directors();
        for(std::size_t d=0;d<directors.size();++d) if(directors[d].name==name) return d;
        return std::nullopt;
    }
    void stage(Scene& scene,const Record& location,const std::string& verb,const Record& arguments) {
        auto& instance=*scene.instance;
        const auto count=instance.directors().size();
        if(location.fields()==3) {
            if(verb=="START") {
                // AN_STAGE::command 45D8F0 START [REVERSE]: Start_animation 45D030 (reverse: the stage's
                // animation end is every director's master_time_reverse).
                instance.start_stage(retrace,arguments[0]=="REVERSE");
                instance.set_stage_changed(); // AN_STAGE::Start_animation 45D030
                reset_sounds(scene,std::nullopt);
                return;
            }
            if(verb=="STOP") {
                double end=0;
                for(std::size_t d=0;d<count;++d) {instance.stop_director(d);end=std::max(end,instance.playback(d).timeline());}
                instance.set_stage_changed(); // AN_STAGE::Stop_animation 45D170
                pause_sounds(scene,std::nullopt); // AN_DIRECTOR::Stop_animation 43B010
                answer(format_double(end));return;
            }
            if(verb=="CONTINUE") {
                // 45D8F0 CONTINUE [REVERSE] -> Continue_animation 45D0C0; the first director's code.
                if(count>0) scene.directors->set_retrace(retrace);
                const int first=instance.continue_stage(retrace,arguments[0]=="REVERSE");
                instance.set_stage_changed(); // AN_STAGE::Continue_animation 45D0C0
                answer(continue_answer(first));return;
            }
            // 45D8F0 SHOW <time> -> AN_STAGE::Show_animation 45CF40; SHOW_POST <time> -> Show_animation_post 45CFB0: each director shows
            // AN_CHANNEL_EVENT::Recalulate_timeline_using_pauses 0041D270 of the time: walking the event keys in order while a key's time is not past the running
            // time, a timed pause (value 3) takes its length off (a time inside the pause stops at the key); a stop (value 0) counts only with the stage's
            // convert_stops_to_pauses, whose stop then lasts stop_to_pause_time: AN_STAGE::AN_STAGE 00646640 sets false / 1.0, AN_STAGE::Load 0045FF80 reads neither
            // (only the duration, its flag, the directors and the device manager), and only STAGE*CONVERT_STOPS_TO_PAUSES / STOP_TO_PAUSE_TIME SET change them:
            // the values come from the scene's document session when it has one. The key times are compared as stored, as the original does.
            const auto conversion=scene.edit?scene.edit->stop_conversion():std::pair<bool,double>{false,1.0};
            const auto show_all=[&](double time) {
                for(std::size_t d=0;d<count;++d) {
                    if(verb!="SHOW_POST") {instance.show_director(d,time);continue;}
                    double running=time,shown=time;
                    for(const auto& key:instance.directors()[d].events) {
                        if(key.time>running) break;
                        double length=0;
                        if(key.value==3) length=key.pause_length;
                        else if(key.value==0 && conversion.first) length=conversion.second;
                        else continue;
                        if(key.time+length>running) {shown=key.time;break;}
                        running-=length;shown=running;
                    }
                    instance.show_director(d,shown);
                }
            };
            if(verb=="SHOW" || verb=="SHOW_POST") {
                const auto& value=arguments[0];
                if(value.size()>1 && value[0]=='$') {
                    const auto name=value.substr(1);
                    for(std::size_t d=0;d<count;++d) {
                        const auto& director=instance.directors()[d];
                        for(const auto& key:director.events) {
                            if(key.name!=name) continue;
                            const auto time=director.start+key.time;
                            show_all(time);
                            instance.set_stage_changed(); // AN_STAGE::Show_animation 45CF40 / Show_animation_post 45CFB0
                            reset_sounds(scene,std::nullopt);
                            answer("1");return;
                        }
                    }
                    fail("TAG <"+name+"> not found. Timeline is unchanged");return;
                }
                const auto time=time_argument(value);
                if(!time) return;
                show_all(*time);
                instance.set_stage_changed(); // AN_STAGE::Show_animation 45CF40 / Show_animation_post 45CFB0
                reset_sounds(scene,std::nullopt);
                return;
            }
            if(verb=="START_NOSTOP" || verb=="CONTINUE_NOSTOP" || verb=="CONTINUE_IGNORE_NEXT_STOP" ||
               verb=="GET_STATUS" || verb=="ADD" || verb=="SHOW_OBJECT") {
                pending("STAGE "+verb);return;
            }
            fail("unknown command");return;
        }
        if(location[4]=="ANIMATION" && location.fields()==4) {
            if(verb=="GET_DIRECTOR_DATA") {answer(director_data(scene));return;}
            pending("STAGE*ANIMATION "+verb);return;
        }
        if(location[4]=="DIRECTOR") {
            if(location.fields()<5) {pending("STAGE*DIRECTOR "+verb);return;}
            const auto index=director_named(scene,location[5]);
            if(!index) {fail("DIRECTOR not found");return;}
            if(location.fields()==5) {director(scene,*index,verb,arguments);return;}
            if(location[6]=="KEY" && location.fields()>=8 && location[8]=="PAUSE_LENGTH") {
                if(verb!="SET") {pending("KEY*PAUSE_LENGTH "+verb);return;}
                const auto& key=location[7];
                const auto name=key.size()>1 && key[0]=='$'?key.substr(1):key;
                const auto seconds=time_argument(arguments[0]);
                if(!seconds) return;
                if(!instance.set_event_pause_length(*index,name,static_cast<float>(*seconds)))
                    fail("Event "+key+" not found in director");
                return;
            }
            // 43BEA0 DIRECTION GET: "REVERSE" while the director's reverse byte is set. INFERRED that
            // the byte is play_animation_reverse: it sits next to is_active (GET_STATUS RUNNING/STOP)
            // and GET_STATUS ORs it with a REVERSE argument.
            if(location[6]=="DIRECTION" && location.fields()==6 && verb=="GET") {answer(instance.playback(*index).reverse()?"REVERSE":"NORMAL");return;}
            pending("STAGE*DIRECTOR*"+location[6]);return;
        }
        pending("STAGE*"+location[4]);
    }
    void director(Scene& scene,std::size_t index,const std::string& verb,const Record& arguments) {
        auto& instance=*scene.instance;
        if(verb=="START") {
            instance.start_director(index,retrace,arguments[0]=="REVERSE");reset_sounds(scene,index);return;
        }
        if(verb=="STOP") {
            instance.stop_director(index);pause_sounds(scene,index); // Stop_animation 43B010
            answer(format_double(instance.playback(index).timeline()));return;
        }
        if(verb=="ADD") {
            // AN_DIRECTOR::command 43BEA0 ADD: Add_key on the event channel, optional type.
            const double time=atof_prefix(arguments[1]);
            const auto key=arguments.fields()>1?instance.add_director_event(index,time,std::string_view(arguments[2]))
                                               :instance.add_director_event(index,time);
            answer("#"+std::to_string(event_object(scene,index,instance.directors()[index].events[key].time)));
            return;
        }
        if(verb=="CONTINUE") {
            answer(continue_answer(instance.continue_director(index,retrace,arguments[0]=="REVERSE")));return;
        }
        if(verb=="SHOW") {
            const auto time=time_argument(arguments[0]);
            if(time) {instance.show_director(index,*time);reset_sounds(scene,index);}
            return;
        }
        if(verb=="GET_TIMELINE") {
            // AN_DIRECTOR::get_timeline 00434E90 (GET_TIMELINE of AN_DIRECTOR::command): "%f" of current_frame * refresh_rate
            char text[64];
            std::snprintf(text,sizeof text,"%f",instance.playback(index).timeline());
            answer(text);return;
        }
        if(verb=="GOTO_TRIO") {
            if(arguments.fields()!=2) {fail("Command GOTO needs arguments <from> and <to>");return;}
            const auto& from=arguments[1];const auto& to=arguments[2];
            if(from.size()<2 || from[0]!='$' || to.size()<2 || to[0]!='$') {pending("GOTO_TRIO time/CURRENT endpoints");return;}
            try {instance.goto_director_section(index,from.substr(1),to.substr(1),retrace);reset_sounds(scene,index);}
            catch(const std::exception&) {fail("Could not find a valid section for the GOTO request");}
            return;
        }
        pending("DIRECTOR "+verb);
    }

    // ---- TREE (SCENETREE::command 65BE50, get_node_from_string 65B730) ------------------------
    std::optional<std::size_t> next_sibling(const scene::Scene& source,std::size_t node) {
        const auto& siblings=source.containers[node].parent?source.containers[*source.containers[node].parent].children:source.roots;
        const auto at=std::find(siblings.begin(),siblings.end(),node);
        if(at==siblings.end() || at+1==siblings.end()) return std::nullopt;
        return *(at+1);
    }
    // search_for_container_name_loop 657680, excluding geometry sub-trees (not modeled).
    std::optional<std::size_t> name_loop(const scene::Scene& source,std::optional<std::size_t> current,const std::string& name) {
        for(;current;current=next_sibling(source,*current)) {
            if(source.containers[*current].name==name) return current;
            const auto& children=source.containers[*current].children;
            if(!children.empty()) if(auto found=name_loop(source,children.front(),name)) return found;
        }
        return std::nullopt;
    }
    std::optional<std::size_t> resolve(Scene& scene,const std::string& path) {
        const auto& source=scene.instance->source();
        if(path.empty() || source.roots.empty()) return std::nullopt;
        if(path[0]=='#') {
            // search_for_container_number 6575D0: global OBJECTBASE table.
            const auto* ref=object(path);
            if(!ref || ref->geometry || ref->scene!=&scene) return std::nullopt;
            return ref->container;
        }
        if(path[0]=='$') {
            auto text=path;text.erase(0,text.find_first_not_of('$'));
            const auto parts=Record::split(text,'$');
            std::optional<std::size_t> down=source.roots.front(),found;
            for(std::size_t i=1;i<=parts.fields();++i) {
                if(!down) return std::nullopt;
                found=name_loop(source,down,parts[i]);
                if(!found) return std::nullopt;
                down=found; // Non-tree-search mode continues from the match itself.
            }
            return found;
        }
        if(path[0]=='@') return std::nullopt; // Control channels not modeled.
        const auto parts=Record::split(path,'/');
        std::optional<std::size_t> node=source.roots.front();
        for(std::size_t i=1;node && i<=parts.fields();++i) {
            auto step=atoi_prefix(parts[i]);
            if(step==0) return std::nullopt;
            for(;step>1;--step) {node=next_sibling(source,*node);if(!node) return std::nullopt;}
            if(i==parts.fields()) return node;
            if(parts[i+1]=="g") return std::nullopt; // Geometry sub-trees not modeled.
            const auto& children=source.containers[*node].children;
            node=children.empty()?std::nullopt:std::optional<std::size_t>(children.front());
        }
        return std::nullopt;
    }
    // SCENETREE::get_string_from_node 657710: 1-based sibling positions from the root.
    std::string node_string(const scene::Scene& source,std::size_t node) {
        std::vector<std::size_t> positions;
        for(std::optional<std::size_t> at=node;at;at=source.containers[*at].parent) {
            const auto& siblings=source.containers[*at].parent?source.containers[*source.containers[*at].parent].children:source.roots;
            positions.push_back(std::size_t(std::find(siblings.begin(),siblings.end(),*at)-siblings.begin())+1);
        }
        std::string text;
        for(auto it=positions.rbegin();it!=positions.rend();++it) text+="/"+std::to_string(*it);
        return text.substr(1); // OTC_String::from(1) drops the leading '/'.
    }
    // root_get_object_for_location for a MOVE/COPY target: SCENE*<loc>*TREE*<path> or #n.
    std::optional<std::pair<Scene*,std::size_t>> container_location(const std::string& text) {
        if(const auto* ref=object(text);ref && !ref->geometry) return std::make_pair(ref->scene,ref->container);
        const auto location=Record::split(text,'*');
        if(location[1]!="SCENE" || location[3]!="TREE" || location.fields()!=4) return std::nullopt;
        auto* scene=find_scene(location[2]);
        if(!scene) return std::nullopt;
        const auto node=resolve(*scene,location[4]);
        if(!node) return std::nullopt;
        return std::make_pair(scene,*node);
    }
    static std::optional<runtime::TreePlace> placement(const std::string& word,bool allow_right_bottom) {
        if(word=="RIGHT") return runtime::TreePlace::first_child;
        if(word=="TOP") return runtime::TreePlace::previous_sibling;
        if(word=="BOTTOM") return runtime::TreePlace::next_sibling;
        if(allow_right_bottom && word=="RIGHT_BOTTOM") return runtime::TreePlace::last_child;
        return std::nullopt;
    }
    // The document's line for a tree verb of the port (the target by its number, the arguments as sent).
    std::optional<std::string> doc_tree_line(Scene& scene,std::optional<std::size_t> target,const std::string& verb) {
        if(!scene.edit || scene.doc_diverged) return std::nullopt;
        std::string line="SCENE*"+scene.location+"*TREE";
        if(target) {
            const auto number=scene.doc_numbers.find(*target);
            if(number==scene.doc_numbers.end()) {doc_diverge(scene,verb,"a container the document does not know");return std::nullopt;}
            line+="*#"+std::to_string(number->second);
        }
        line+=" "+verb;
        if(current_command && !current_command->arguments.empty()) line+=" "+current_command->arguments;
        return line;
    }
    // SCENETREE::command 65BE50, tree-level verbs.
    void tree(Scene& scene,const Record& location,const std::string& verb,const Record& arguments) {
        auto& instance=*scene.instance;
        const auto& source=instance.source();
        const auto target=location.fields()>=4?resolve(scene,location[4]):std::nullopt;
        if(location.fields()>4) {
            if(!target) {fail("Valid container location needed");return;}
            container(scene,*target,location,5,verb,arguments);
            return;
        }
        if(verb=="ADD") {
            if(!source.roots.empty() && !target) {fail("need container location");return;}
            const auto where=arguments.fields()>=1?placement(arguments[1],false):std::nullopt;
            if(!where && target) {fail("need position to add container");return;}
            const auto added=instance.add_container(target,where.value_or(runtime::TreePlace::next_sibling));
            doc_follow_tree(scene,doc_tree_line(scene,target,verb),added);
            answer(node_string(instance.source(),added));
            return;
        }
        if(verb=="DELETE") {
            if(!target) {answer(" ");return;}
            auto mode=runtime::TreeDelete::node;
            if(arguments.fields()!=0) {
                if(arguments[1]=="ALL") mode=runtime::TreeDelete::all;
                else if(arguments[1]=="UNDER") mode=runtime::TreeDelete::under;
                else {answer(" ");return;} // Any other argument deletes nothing.
            }
            instance.delete_container(*target,mode);
            doc_follow_tree(scene,doc_tree_line(scene,target,verb),std::nullopt);
            answer(" ");
            return;
        }
        if(verb=="MOVE" || verb=="COPY") {
            if(!target) {fail("need source container location for "+verb);return;}
            const auto destination=container_location(arguments[1]);
            if(!destination) {fail("need valid target location as paramter for "+verb);return;}
            const auto where=placement(arguments[2],true);
            if(!where) {fail("need RIGHT, TOP or BOTTOM as parameter for "+verb);return;}
            if(destination->first!=&scene) {pending("cross-scene "+verb);return;}
            if(verb=="MOVE") {instance.move_container(*target,destination->second,*where);doc_follow_tree(scene,doc_tree_line(scene,target,verb),std::nullopt);return;}
            const auto copy=instance.copy_container(*target,destination->second,*where);
            doc_follow_tree(scene,doc_tree_line(scene,target,verb),copy);
            if(scene.data) scene.data->register_new_plugins();
            answer("#"+std::to_string(object_number(scene,copy,false)));
            return;
        }
        // TREE GET (SCENETREE::command 0065BE50: `{<path> <number> <name> [1]}` per container in pre order): the document answers it (docs/OBJECT_MODEL.md)
        if(verb=="GET" && location.fields()==3 && scene.edit && !scene.doc_diverged && doc_answer(scene,"SCENE*"+scene.location+"*TREE GET")) return;
        pending("TREE "+verb);
    }
    // GEOM*#n: geometry plugin parameters and push buttons.
    void geometry(const ObjectRef& ref,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        auto& scene=*ref.scene;
        auto& instance=*scene.instance;
        if(location.fields()<at) {pending("GEOM "+verb);return;}
        const auto& parameter=location[at];
        if(verb=="INVOKE") {
            // Scroller::execAction 10007370 push buttons 1..4.
            static const std::map<std::string,int> buttons{{"reinitialize",1},{"clear",2},{"softInit",3},{"trigger",4}};
            const auto button=buttons.find(parameter);
            for(auto& session:scene.scrollers) if(session->container()==ref.container && button!=buttons.end()) {
                session->action(button->second);
                if(scene.data) scene.data->register_new_plugins();
                return;
            }
            pending("GEOM*"+parameter+" INVOKE");return;
        }
        if(verb=="SET") {
            const auto& value=arguments[0];
            if(instance.geometry_string(ref.container,parameter)) instance.set_geometry_string(ref.container,parameter,value);
            else if(instance.geometry_parameters(ref.container).contains(parameter))
                instance.set_geometry_parameter(ref.container,parameter,float(atof_prefix(value)));
            else {pending("GEOM*"+parameter+" SET (undeclared parameter)");return;}
            // Scroller::parameterChanged 100029E0 is empty; other plugins' callbacks are not run.
            if(scene.scrollers.empty()) log.push_back("stored GEOM*"+parameter+" without the plugin's change callback");
            return;
        }
        if(verb=="GET") {
            if(const auto text=instance.geometry_string(ref.container,parameter)) {answer(*text);return;}
            const auto& values=instance.geometry_parameters(ref.container);
            if(const auto it=values.find(parameter);it!=values.end()) {answer(format_double(it->second));return;}
            fail("unknown geometry parameter");return;
        }
        pending("GEOM*"+parameter+" "+verb);
    }
    // ---- one object model (docs/OBJECT_MODEL.md) ----------------------------------------------------------------------------------------------------
    // The scene's document, opened at load: its containers' numbers become the engine's `#n` (one object table for the command port and the editors).
    static void pre_order(const scene::Scene& source,const std::vector<std::size_t>& level,std::vector<std::size_t>& out) {
        for(const auto i:level) {
            if(source.containers[i].in_geometry) continue;  // members of a pooled group geometry are no document containers
            out.push_back(i);
            pre_order(source,source.containers[i].children,out);
        }
    }
    void attach_document(Scene& scene) {
        if(!open_edit_session(scene)) return;
        const auto& source=scene.instance->source();
        std::vector<std::size_t> order;
        pre_order(source,source.roots,order);
        // Scroller::init 10007150 (run by the program model's Scroller sessions at load) deletes every saved child under each Scroller container and
        // makes cache, then one SrcGrp per scroll group (children [cache, SrcGrp, SrcGrp]). The document was opened from the saved Peak tree, so
        // apply the same subtree change there before matching rows: the saved design copies under a Scroller are not live containers (the live
        // design is looked up from ScrollingDesigns etc.), and without this the counts differ (BulletinCrawl 39/37, LAS_crawl 19/15).
        if(const auto scrollers=runtime::scroller::containers(*scene.instance); !scrollers.empty()) {
            try {
                std::vector<std::size_t> runtime_position(source.containers.size(),std::size_t(-1));
                for(std::size_t pos=0;pos<order.size();++pos) runtime_position[order[pos]]=pos;
                std::vector<std::size_t> sorted;
                for(const auto c:scrollers) if(c<runtime_position.size() && runtime_position[c]!=std::size_t(-1)) sorted.push_back(c);
                std::sort(sorted.begin(),sorted.end(),[&](auto a,auto b){return runtime_position[a]<runtime_position[b];});
                for(const auto c:sorted) {
                    const auto rows_now=scene.edit->viewport_containers();
                    const auto pos=runtime_position[c];
                    if(pos>=rows_now.size()) throw std::runtime_error("the document has no container at Scroller position "+std::to_string(pos));
                    const auto& row=rows_now[pos];
                    const std::string prefix="SCENE*"+scene.location+"*TREE*#"+std::to_string(row.number);
                    (void)scene.edit->execute(prefix+" DELETE UNDER");
                    // TREE ADD RIGHT inserts at the front of the child list: add the two SrcGrp groups first, then the cache, giving
                    // the runtime order [cache, SrcGrp, SrcGrp].
                    for(const char* name:{"SrcGrp","SrcGrp","cache"}) {
                        const auto path=scene.edit->execute(prefix+" ADD RIGHT");
                        (void)scene.edit->execute("SCENE*"+scene.location+"*TREE*"+path+"*NAME SET "+name);
                    }
                }
            } catch(const std::exception& e) {
                log.push_back("document of "+scene.location+": Scroller subtree not aligned ("+e.what()+")");
            }
        }
        const auto rows=scene.edit->viewport_containers();
        scene.containers_at_load=source.containers.size();
        if(order.size()!=rows.size()) {
            scene.doc_diverged=true;
            log.push_back("document of "+scene.location+": "+std::to_string(rows.size())+" containers, the render model "+std::to_string(order.size()));
            return;
        }
        for(std::size_t i=0;i<order.size();++i) {
            objects[int(rows[i].number)]=ObjectRef{&scene,order[i],false};
            scene.doc_numbers[order[i]]=rows[i].number;
        }
    }
    void doc_diverge(Scene& scene,const std::string& line,const std::string& why) {
        scene.doc_diverged=true;
        log.push_back("document of "+scene.location+" diverged from the render model at <"+line+">: "+why);
    }
    // The document's command line for a container command of the port: the same location below the container, addressed by its number.
    std::optional<std::string> doc_line(Scene& scene,std::size_t index,const Record& location,std::size_t at,const std::string& verb) {
        if(!scene.edit || scene.doc_diverged) return std::nullopt;
        const auto number=scene.doc_numbers.find(index);
        if(number==scene.doc_numbers.end()) return std::nullopt;
        std::string line="SCENE*"+scene.location+"*TREE*#"+std::to_string(number->second);
        for(std::size_t i=at;i<=location.fields();++i) line+="*"+location[i];
        line+=" "+verb;
        if(current_command && !current_command->arguments.empty()) line+=" "+current_command->arguments;
        return line;
    }
    // A SET the render model carried out, run on the document too.
    void doc_follow(Scene& scene,const std::optional<std::string>& line) {
        if(!line) return;
        try {(void)scene.edit->execute(*line);++scene.edit_generation;}
        catch(const std::exception& e) {doc_diverge(scene,*line,e.what());}
    }
    // A SET the render model has no command handler for: the document carries it out and the program model follows (rule 4b). False (not
    // reconstructed) when the document cannot, or the program model cannot follow.
    bool doc_set(Scene& scene,std::size_t index,const std::optional<std::string>& line,const std::string& part) {
        if(!line) return false;
        const auto number=scene.doc_numbers.find(index);
        if(number==scene.doc_numbers.end()) return false;
        std::string text;
        try {text=scene.edit->execute(*line);}
        catch(const scene_edit::Unreconstructed&) {return false;}
        catch(const scene_edit::CommandError& e) {fail(e.what());return true;}
        ++scene.edit_generation;
        if(!sync_from_document(scene,number->second,part)) {doc_diverge(scene,*line,"the program model cannot follow "+part);fail("Videlicet: the program model cannot follow "+part+" SET");return true;}
        answer(text);
        return true;
    }
    // A GET the render model does not implement, answered by the document (with the render model's live pose written into it first).
    bool doc_answer(Scene& scene,const std::optional<std::string>& line) {
        if(!line) return false;
        if(scene.pose_order && scene.instance->source().containers.size()==scene.containers_at_load) write_editor_live_pose(*scene.edit,*scene.instance);
        try {answer(scene.edit->execute(*line));}
        catch(const scene_edit::Unreconstructed&) {return false;}
        catch(const scene_edit::CommandError& e) {fail(e.what());}
        return true;
    }
    // A tree verb the render model carried out, run on the document; `root` is the runtime container it made (ADD, COPY), paired with the document's
    // new containers in pre order.
    void doc_follow_tree(Scene& scene,const std::optional<std::string>& line,std::optional<std::size_t> root) {
        scene.pose_order=false;
        if(!line) return;
        try {
            const auto text=scene.edit->execute(*line);
            ++scene.edit_generation;
            if(!root) return;
            std::optional<std::uint32_t> number;
            if(!text.empty() && text[0]=='#') number=std::uint32_t(atoi_prefix(text.substr(1)));
            else number=scene.edit->object_number(text);
            if(!number) throw std::runtime_error("no container answers <"+text+">");
            const auto rows=scene.edit->viewport_containers();
            std::vector<std::uint32_t> made;
            std::vector<int> member;
            for(std::size_t i=0;i<rows.size();++i) {
                const bool in=rows[i].number==*number || (rows[i].parent>=0 && std::find(member.begin(),member.end(),rows[i].parent)!=member.end());
                if(in) {member.push_back(int(i));made.push_back(rows[i].number);}
            }
            std::vector<std::size_t> order;
            pre_order(scene.instance->source(),{*root},order);
            if(order.size()!=made.size()) throw std::runtime_error(std::to_string(made.size())+" new document containers, "+std::to_string(order.size())+" in the render model");
            for(auto it=objects.begin();it!=objects.end();)
                it=(it->second.scene==&scene && it->second.kind==Kind::container && !it->second.geometry && std::find(order.begin(),order.end(),it->second.container)!=order.end())?objects.erase(it):std::next(it);
            for(std::size_t i=0;i<order.size();++i) {
                objects[int(made[i])]=ObjectRef{&scene,order[i],false};
                scene.doc_numbers[order[i]]=made[i];
            }
            sync_new_document_containers(scene,made,order,rows);
        } catch(const std::exception& e) {doc_diverge(scene,*line,e.what());}
    }
    // A container a tree verb made (ADD, COPY): the program model's copy is taken from the document's state, part by part.
    // ADD/COPY already paired document numbers with program indices. The document
    // stays unchanged while the program follows it, so traverse its view once
    // for the entire subtree, not once per property of every copied container.
    template<class Rows>
    void sync_new_document_containers(Scene& scene,const std::vector<std::uint32_t>& numbers,
                                      const std::vector<std::size_t>& targets,const Rows& rows) {
        if(numbers.empty()) return;
        const auto* view=editor_instance(scene);
        std::vector<std::size_t> order;
        if(view && view!=scene.instance.get()) pre_order(view->source(),view->source().roots,order);
        std::unordered_map<std::uint32_t,std::size_t> indices;
        if(order.size()==rows.size())
            for(std::size_t i=0;i<rows.size();++i) indices[rows[i].number]=order[i];
        static const char* const parts[]={"NAME","ACTIVE","MATERIAL","TRANSFORMATION","TEXTURE","GEOM","FUNCTION","ALPHA","KEY","EXPERT",
                                          "WINDOW_MASK","SHADER","EXTRUSION","ANIMATION","MASK_SOURCE","MASK_TARGET","PRIORITY","ROTATION_ORDER","GEOREF"};
        for(std::size_t i=0;i<numbers.size();++i) {
            const auto from=indices.find(numbers[i]);
            for(const auto* part:parts)
                if(from==indices.end() || !sync_document_part(scene,view,from->second,targets[i],part))
                    log.push_back("program model did not follow new container #"+std::to_string(numbers[i])+" "+part);
        }
    }
    // Rule 4b (docs/OBJECT_MODEL.md): a SET the document carried out reaches the render model. The container's state is taken from the
    // document's render model (`view`, rebuilt from the document) and handed to the program model (runtime::Instance::follow_document).
    // False when the program model cannot follow it (the caller reports the SET as not reconstructed on the port, logs it for the editors).
    static bool program_follows(const std::string& part) {
        return part=="NAME" || part=="ACTIVE" || part=="MATERIAL" || part=="TRANSFORMATION" || part=="TEXTURE" || part=="IMAGE" ||
               part=="GEOM" || part=="FUNCTION" || part=="ALPHA" || part=="KEY" || part=="EXPERT" || part=="WINDOW_MASK" ||
               part=="SHADER" || part=="EXTRUSION" || part=="ANIMATION" || part=="MASK_SOURCE" || part=="MASK_TARGET" ||
               part=="PRIORITY" || part=="ROTATION_ORDER" || part=="GEOREF";
    }
    // The values of one function plugin of the document's render model copied into the program model's (Plugin::Set_Parameter 6078F0 per type). Callbacks are not run,
    // as on the port's FUNCTION SET of a plugin without a modelled callback.
    static void copy_function_values(const runtime::Instance& from,std::size_t from_plugin,runtime::Instance& to,std::size_t to_plugin) {
        for(const auto& p:to.source().function_plugins[to_plugin].parameters) {
            if(std::holds_alternative<std::string>(p.value)) {
                if(p.type==11) {const auto v=from.function_multiline(from_plugin,p.name);if(v && v!=to.function_multiline(to_plugin,p.name)) to.set_function_multiline(to_plugin,p.name,*v);}
                else if(p.type==16) {const auto v=from.function_container(from_plugin,p.name);if(v && v!=to.function_container(to_plugin,p.name)) to.set_function_container(to_plugin,p.name,*v);}
                else {const auto v=from.function_string(from_plugin,p.name);if(v && v!=to.function_string(to_plugin,p.name)) to.set_function_string(to_plugin,p.name,*v);}
            }
            else if(std::holds_alternative<std::uint32_t>(p.value)) {const auto v=from.function_integer(from_plugin,p.name);if(v && v!=to.function_integer(to_plugin,p.name)) to.set_function_integer(to_plugin,p.name,*v);}
            else if(std::holds_alternative<bool>(p.value)) {const auto v=from.function_bool(from_plugin,p.name);if(v && v!=to.function_bool(to_plugin,p.name)) to.set_function_bool(to_plugin,p.name,*v);}
            else if(std::holds_alternative<float>(p.value)) {const auto v=from.function_float(from_plugin,p.name);if(v && v!=to.function_float(to_plugin,p.name)) to.set_function_float(to_plugin,p.name,*v);}
        }
    }
    static void owned_plugins(const runtime::Instance& instance,std::size_t container,bool skip_removed,std::vector<std::size_t>& out) {
        const auto& plugins=instance.source().function_plugins;
        for(std::size_t p=0;p<plugins.size();++p) {
            if(plugins[p].container!=container) continue;
            if(skip_removed && instance.function_plugin_removed(p)) continue;
            out.push_back(p);
        }
    }
    // FUNCTION (docs/OBJECT_MODEL.md rule 4b): the container's function plugins follow the document's list (paired by name), including
    // plugins added (FUNCTION SET) and removed (FUNCTION*<name> DELETE) by the editors.
    bool sync_function_plugins(Scene& scene,const runtime::Instance& view,std::size_t from,std::size_t to) {
        auto& program=*scene.instance;
        const auto& vf=view.source().function_plugins;
        auto& pf=program.source().function_plugins;
        std::vector<std::size_t> mine,theirs;
        owned_plugins(program,to,true,mine);
        owned_plugins(view,from,false,theirs);
        std::vector<bool> used(mine.size(),false);
        std::string why;
        for(const auto tp:theirs) {
            std::size_t matched=mine.size();
            for(std::size_t k=0;k<mine.size();++k)
                if(!used[k] && pf[mine[k]].name==vf[tp].name) {matched=k;break;}
            if(matched!=mine.size()) {
                used[matched]=true;
                copy_function_values(view,tp,program,mine[matched]);
                if(!program.follow_function_plugin_document(mine[matched],vf[tp],why)) {log.push_back("program model: "+why);return false;}
            } else {
                scene::FunctionPlugin plugin=vf[tp];
                plugin.container=to;
                program.add_function_plugin(to,std::move(plugin));
            }
        }
        for(std::size_t k=0;k<mine.size();++k) if(!used[k]) program.remove_function_plugin(mine[k]);
        if(scene.data) scene.data->register_new_plugins();
        return true;
    }
    // ANIMATION: the container's channels and every derived track follow the document; parameter animation lanes of its function plugins too.
    bool sync_animation_plugins(Scene& scene,const runtime::Instance& view,std::size_t from,std::size_t to) {
        auto& program=*scene.instance;
        const auto& vf=view.source().function_plugins;
        auto& pf=program.source().function_plugins;
        std::vector<std::size_t> mine,theirs;
        owned_plugins(program,to,true,mine);
        owned_plugins(view,from,false,theirs);
        std::vector<bool> used(theirs.size(),false);
        std::string why;
        for(const auto mp:mine) {
            for(std::size_t k=0;k<theirs.size();++k) {
                if(used[k] || vf[theirs[k]].name!=pf[mp].name) continue;
                used[k]=true;
                if(!program.follow_function_plugin_document(mp,vf[theirs[k]],why)) {log.push_back("program model: "+why);return false;}
                break;
            }
        }
        return true;
    }
    // GEOM (docs/OBJECT_MODEL.md rule 4b): the container's geometry follows the document, including GEOM SET of a built-in or pool geometry and
    // GEOM DELETE. A pool geometry is attached through the pool's loader; an inline geometry is copied from the document's view.
    bool sync_geometry_from_document(Scene& scene,const runtime::Instance& view,std::size_t from,std::size_t to) {
        auto& program=*scene.instance;
        const auto& d=view.source().containers[from];
        const bool want_pool=!d.geometry_kind && d.pool_geometry_reference.has_value();
        const auto& before=program.source().containers[to];
        const bool has_group=before.geometry_location.has_value() || !before.geometry_children.empty();
        if(has_group && (!want_pool || !before.geometry_location || *before.geometry_location!=*d.pool_geometry_reference))
            program.delete_group_geometry(to);
        std::string why;
        if(!program.follow_document(to,d,"GEOM",why)) {log.push_back("program model: "+why);return false;}
        if(want_pool) {
            const auto& now=program.source().containers[to];
            if(!now.geometry_location || *now.geometry_location!=*d.pool_geometry_reference || now.geometry_children.empty()) {
                if(!geometry_pool) geometry_pool=std::make_unique<runtime::GeometryPool>(options.pool);
                const auto error=runtime::set_container_geometry(program,*geometry_pool,to,*d.pool_geometry_reference);
                if(!error.empty()) {log.push_back("program model GEOM SET "+*d.pool_geometry_reference+": "+error);return false;}
            }
            program.set_geometry_active(to,d.geometry_active);
        }
        attach_pool_pictures(program);
        return true;
    }
    bool sync_from_document(Scene& scene,std::uint32_t number,const std::string& part) {
        if(!scene.edit || scene.doc_diverged || !program_follows(part)) return false;
        std::optional<std::size_t> target;
        for(const auto& [index,n]:scene.doc_numbers) if(n==number) target=index;
        if(!target) return false;
        const auto* view=editor_instance(scene);
        if(!view || view==scene.instance.get()) return false;
        const auto rows=scene.edit->viewport_containers();
        std::vector<std::size_t> order;
        pre_order(view->source(),view->source().roots,order);
        if(order.size()!=rows.size()) return false;
        std::optional<std::size_t> from;
        for(std::size_t k=0;k<rows.size();++k) if(rows[k].number==number) from=order[k];
        if(!from) return false;
        return sync_document_part(scene,view,*from,*target,part);
    }
    bool sync_document_part(Scene& scene,const runtime::Instance* view,std::size_t from,std::size_t target,const std::string& part) {
        auto& program=*scene.instance;
        const auto& d=view->source().containers[from];
        try {
            if(part=="FUNCTION") return sync_function_plugins(scene,*view,from,target);
            if(part=="ANIMATION") {
                std::string why;
                if(!program.follow_document(target,d,"ANIMATION",why)) {log.push_back("program model: "+why);return false;}
                return sync_animation_plugins(scene,*view,from,target);
            }
            if(part=="GEOM") return sync_geometry_from_document(scene,*view,from,target);
            if(part=="IMAGE") {
                std::string why;
                if(!program.follow_document(target,d,"TEXTURE",why) || !program.follow_document(target,d,"GEOM",why)) {
                    log.push_back("program model: "+why);return false;
                }
                attach_pool_pictures(program);
                return true;
            }
            if(part=="TEXTURE") {
                std::string why;
                if(!program.follow_document(target,d,"TEXTURE",why)) {log.push_back("program model: "+why);return false;}
                attach_pool_pictures(program);
                return true;
            }
            std::string why;
            if(!program.follow_document(target,d,part,why)) {log.push_back("program model: "+why);return false;}
        } catch(const std::exception& e) {log.push_back(std::string("program model did not follow the document: ")+e.what());return false;}
        return true;
    }
    bool container_unhandled=false;
    // CONTAINER parts; `at` is the location field holding the part name. The render model answers the parts it implements; the SETs among them are
    // run on the document as well; every other GET is the document's.
    void container(Scene& scene,std::size_t index,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        const auto& part=location[at];
        container_unhandled=false;
        container_render(scene,index,location,at,verb,arguments);
        if(container_unhandled) {
            container_unhandled=false;
            if(verb=="GET" && doc_answer(scene,doc_line(scene,index,location,at,verb))) return;
            if(verb!="GET" && program_follows(part) && doc_set(scene,index,doc_line(scene,index,location,at,verb),part)) return;
            pending("CONTAINER*"+part);
            return;
        }
        const bool stored=(part=="NAME" || part=="ACTIVE") || (part=="GEOM" && location.fields()==at);
        if(stored && verb!="GET" && !(current && current->failed)) doc_follow(scene,doc_line(scene,index,location,at,verb));
    }
    void container_render(Scene& scene,std::size_t index,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        auto& instance=*scene.instance;
        const auto& part=location[at];
        if(part=="NAME") {
            // CONTAINER NAME (inferred from the controller's NAME SET use; not decompiled).
            if(verb=="SET") {instance.set_container_name(index,arguments[0]);return;}
            if(verb=="GET") {answer(instance.source().containers[index].name);return;}
            fail("Location NAME needs command SET or GET");return;
        }
        if(part=="GEOM" && location.fields()==at) {
            const auto& node=instance.source().containers[index];
            // CONTAINER::command 57B9D0: GEOM SET / DELETE follows the document first (rule 4b: a built-in geometry, a pool
            // reference, replacing or deleting one), which then drives the program model (sync_geometry_from_document).
            if((verb=="SET" || verb=="DELETE") && scene.edit && !scene.doc_diverged) {container_unhandled=true;return;}
            // Without a document: SET GEOM*<pool path> gives the container a copy of a pooled group geometry (see runtime::set_group_geometry).
            if(verb=="SET") {
                if(node.geometry_kind) {pending("CONTAINER*GEOM SET replacing non-group geometry");return;}
                if(!geometry_pool) geometry_pool=std::make_unique<runtime::GeometryPool>(options.pool);
                try {
                    if(const auto error=runtime::set_container_geometry(instance,*geometry_pool,index,arguments[0]);!error.empty()) {fail(error);return;}
                } catch(const std::exception& e) {pending("CONTAINER*GEOM SET "+arguments[0]+": "+e.what());return;}
                if(scene.data) scene.data->register_new_plugins();
                return;
            }
            if(verb=="DELETE") {
                if(node.geometry_kind) {pending("CONTAINER*GEOM DELETE of non-group geometry");return;}
                instance.delete_group_geometry(index);return;
            }
            if(verb!="GET") {pending("CONTAINER*GEOM "+verb);return;}
            // Answer shape from the controller's own parser: ^GEOM\*#(?<nodeId>[0-9]+)$.
            // CONTAINER::command 57B9D0 GEOM GET: no geometry, or the picture geometry a texture made (type 3), answers " " (stock: `$FULL_BG*GEOM GET` of
            // SCENE*domestic/Nemo/LDL/Back/Back, a container with only a texture)
            if((!node.geometry_kind && !node.geometry_location) || (node.geometry_kind && *node.geometry_kind==3)) {answer(" ");return;}
            answer("GEOM*#"+std::to_string(object_number(scene,index,true)));
            return;
        }
        if(part=="ACTIVE") {
            if(verb=="SET") {
                const auto& value=arguments[0];
                if(value!="0" && value!="1") {fail("ACTIVE SET needs 0 or 1");return;}
                instance.set_visible(index,value=="1");return;
            }
            if(verb=="GET") {answer(instance.visible(index)?"1":"0");return;}
            fail("Location ACTIVE needs command SET or GET");return;
        }
        if(part=="FUNCTION") {function(scene,index,location,at,verb,arguments);return;}
        if(part=="TRANSFORMATION" && location.fields()==at+1 && location[at+1]=="SCREEN_SIZE") {screen_size(scene,index,verb,arguments);return;}
        if(part=="TRANSFORMATION" && location.fields()==at+1 && (location[at+1]=="SCREEN_POSITION" || location[at+1]=="FULL_2D_SCREEN_DATA")) {
            screen_position(scene,index,location[at+1],verb,arguments);return;
        }
        container_unhandled=true;
    }
    // TRANSFORMATION::command 6767B0 SCREEN_SIZE: GET answers "<size x> <size y> <ok>" (get_screen_data 674790, %f %f %d), SET <x> <y> scales the
    // container so that its screen rectangle gets that size (set_screen_size 676210), RESET to the size of its texture's image, or the output size
    // when it has none. The rectangle is the projected subtree box at the output size (VID_output_size).
    void screen_size(Scene& scene,std::size_t index,const std::string& verb,const Record& arguments) {
        if(verb!="GET" && verb!="SET" && verb!="RESET") {fail("Location SCREEN_SIZE need command SET or GET");return;}
        if(verb=="SET" && (arguments.fields()!=2)) {fail("Command SET need position X, Y as argument");return;}
        const auto output=gui_output_size().value_or(std::make_pair(720,480));
        if(!scene.measure) scene.measure=std::make_unique<render::RenderSession>();
        render::FrameSelection selection;selection.screen_data={index};selection.readback=false;selection.measure_only=true;
        const auto result=scene.measure->render(*scene.instance,options.pool,unsigned(output.first),unsigned(output.second),0,selection);
        const auto found=result.screen_corners.find(index);
        if(found==result.screen_corners.end()) {
            for(const auto& warning:result.warnings) log.push_back("SCREEN_SIZE: "+warning);
            pending("TRANSFORMATION*SCREEN_SIZE (no screen data for the container)");return;
        }
        // A text geometry without a font: get_screen_data returns false before writing, so GET answers the output size it was
        // initialised with, and SET/RESET leave the scaling alone.
        const auto current=found->second.no_font?runtime::ScreenSize{float(output.first),float(output.second),false}:
                                                  runtime::screen_size(found->second.corner);
        if(verb=="GET") {
            char text[96];std::snprintf(text,sizeof text,"%f %f %d",current.x,current.y,current.ok?1:0);
            answer(text);return;
        }
        float target_x=float(output.first),target_y=float(output.second);
        if(verb=="RESET") {
            if(found->second.texture_size) {target_x=float((*found->second.texture_size)[0]);target_y=float((*found->second.texture_size)[1]);}
        } else {
            target_x=float(std::atof(arguments[1].c_str()));target_y=float(std::atof(arguments[2].c_str()));
        }
        const auto scaling=scene.instance->pose()[index].scaling.value_or(scene::Vec3{1,1,1});
        const auto next=runtime::screen_size_scaling({scaling.x,scaling.y,scaling.z},current,target_x,target_y,found->second.text);
        if(!next) {log.push_back("SCREEN_SIZE "+verb+": "+scene.instance->source().containers[index].name+" has no axis-aligned screen rectangle; unchanged");return;}
        scene.instance->command_transform_vector(index,3,scene::Vec3{(*next)[0],(*next)[1],(*next)[2]});
    }
    // TRANSFORMATION::command 6767B0 SCREEN_POSITION: GET answers the left top corner of the screen rectangle "%f %f 1" (get_screen_position 6761E0,
    // get_screen_data bForce false; failing "0.0 0.0 0"), SET <x> <y> moves the container so that corner lands there (set_screen_position 675F90);
    // FULL_2D_SCREEN_DATA GET (get_screen_data bForce true) the centre and size of the projected extent, "%.1f %.1f %.1f %.1f". Output pixels, y down.
    void screen_position(Scene& scene,std::size_t index,const std::string& sub,const std::string& verb,const Record& arguments) {
        if(sub=="FULL_2D_SCREEN_DATA" && verb!="GET") {fail("Location SCREEN_POSITION need command  GET");return;}
        if(sub=="SCREEN_POSITION" && verb!="SET" && verb!="GET") {fail("Location SCREEN_POSITION need command SET or GET");return;}
        if(verb=="SET" && arguments.fields()!=2) {fail("Command SET need position X, Y as argument");return;}
        const auto output=gui_output_size().value_or(std::make_pair(720,480));
        if(!scene.measure) scene.measure=std::make_unique<render::RenderSession>();
        render::FrameSelection selection;selection.screen_data={index};selection.readback=false;selection.measure_only=true;
        const auto result=scene.measure->render(*scene.instance,options.pool,unsigned(output.first),unsigned(output.second),0,selection);
        const auto found=result.screen_corners.find(index);
        if(found==result.screen_corners.end()) {
            for(const auto& warning:result.warnings) log.push_back(sub+": "+warning);
            pending("TRANSFORMATION*"+sub+" (no screen data for the container)");return;
        }
        const auto& p=found->second;
        const float output_y=float(output.second);
        if(sub=="FULL_2D_SCREEN_DATA") {
            const auto d=runtime::screen_data(p.corner,p.origin,p.text,p.no_font,output_y,true);
            if(!d.ok) {answer("0.0 0.0 0");return;}
            char text[160];std::snprintf(text,sizeof text,"%.1f %.1f %.1f %.1f",double(d.pos_x),double(d.pos_y),double(d.size_x),double(d.size_y));
            answer(text);return;
        }
        const auto d=runtime::screen_data(p.corner,p.origin,p.text,p.no_font,output_y,false);
        if(verb=="GET") {
            if(!d.ok) {answer("0.0 0.0 0");return;}
            char text[96];std::snprintf(text,sizeof text,"%f %f 1",double(d.pos_x),double(d.pos_y));
            answer(text);return;
        }
        const auto delta=runtime::screen_position_delta(d,float(std::atof(arguments[1].c_str())),float(std::atof(arguments[2].c_str())),p.parent_world,p.projection,
                                                        float(output.first),output_y);
        if(!delta) {log.push_back("SCREEN_POSITION SET: "+scene.instance->source().containers[index].name+" has no axis-aligned screen rectangle; unchanged");return;}
        const auto position=scene.instance->pose()[index].position.value_or(scene::Vec3{0,0,0});
        scene.instance->command_transform_vector(index,1,scene::Vec3{position.x+(*delta)[0],position.y+(*delta)[1],position.z+(*delta)[2]});
    }
    std::optional<std::size_t> container_plugin(const runtime::Instance& instance,std::size_t container,const std::string& name) {
        const auto& source=instance.source();
        for(std::size_t p=0;p<source.function_plugins.size();++p)
            if(source.function_plugins[p].container==container && source.function_plugins[p].name==name) return p;
        return std::nullopt;
    }
    // State the ControlObject callbacks read from the saved parameters (PLUGIN_INIT_FUNCTION 10019520 parses
    // `entries` and `map` with set_entry_map) and from the scene around it (see ControlObjectState).
    void refresh_control_object(Scene& scene,std::size_t plugin,runtime::control::ControlObjectState& state) {
        const auto& instance=*scene.instance;
        const auto& source=instance.source();
        state.has_entries=runtime::control::control_object_entry_count(instance.function_multiline(plugin,"entries").value_or(""))>0 ||
                          runtime::control::control_object_entry_count(instance.function_multiline(plugin,"map").value_or(""))>0;
        state.remap=instance.function_bool(plugin,"remap").value_or(false);
        state.bound_controls=false;
        const auto owner=source.function_plugins[plugin].container;
        if(!owner) return;
        for(const auto& f:source.function_plugins) {
            if(f.name!="ControlDPObject" || !f.container) continue;
            std::optional<std::size_t> at=f.container;
            for(std::size_t steps=0;at && steps<=source.containers.size();++steps) {
                if(*at==*owner) {state.bound_controls=true;return;}
                at=source.containers[*at].parent;
            }
        }
    }
    // FUNCTION::command 5C5C00, "FUNCTION SET <location>" -> create_func_plugin 5C55E0.
    void add_function(Scene& scene,std::size_t container,const std::string& verb,const Record& arguments) {
        if(verb=="GET") {pending("FUNCTION GET (function type list)");return;}
        if(verb!="SET") {fail("invalid command");return;}
        const auto& argument=arguments[0];
        const auto star=argument.rfind('*');
        if(star==std::string::npos) {fail("Invalid FUNCTION location "+argument);return;}
        const auto name=argument.substr(star+1);
        // An existing plugin of that name on the container is kept, not re-created.
        if(container_plugin(*scene.instance,container,name)) return;
        if(argument!="BUILT_IN*FUNCTION*"+name || name!="ControlAction") {
            // the document adds the plugin from its catalog and the program model follows (rule 4b)
            container_unhandled=true;return;
        }
        const auto plugin=scene.instance->add_function_plugin(container,runtime::control::control_action_plugin());
        // FUNC_PLUGIN::init_instance -> PLUGIN_INIT_FUNCTION 100046A0: fresh state;
        // its ControlObject binding registration is not reconstructed.
        scene.control_actions[plugin]={};
        if(scene.data) scene.data->register_new_plugins();
    }
    void function(Scene& scene,std::size_t container,const Record& location,std::size_t at,const std::string& verb,const Record& arguments) {
        auto& instance=*scene.instance;
        const auto& source=instance.source();
        if(location.fields()==at) {add_function(scene,container,verb,arguments);return;}
        const auto& name=location[at+1];
        const auto plugin=container_plugin(instance,container,name);
        if(!plugin) {
            // FUNCTION::command 5C5C00: no plugin of that name and not ANIMATION.
            if(name=="ANIMATION") {pending("FUNCTION*ANIMATION");return;}
            fail("Invalid Location");return;
        }
        if(location.fields()==at+1) {
            if(verb=="DELETE") {container_unhandled=true;return;}  // the document removes the plugin; the program model follows (rule 4b)
            pending("FUNCTION "+name+" "+verb);return;
        }
        const auto& parameter=location[at+2];
        if(name=="ControlObject") {
            // Registered after the saved parameters (PLUGIN_INIT 10009C80): in, result, error, stops, iconpath,
            // pending_result_chunks, push buttons store_stops/restore_stops/remove_stops (0-2) and
            // get_next_result_chunk (3, PLUGIN_EXEC_ACTION 10019920; the stop-point buttons are not reconstructed).
            auto& state=scene.control_objects[*plugin];
            refresh_control_object(scene,*plugin,state);
            const auto note=[this](const std::string& line) {log.push_back("ControlObject: "+line);};
            if(verb=="SET" && parameter=="in") {
                try {
                    runtime::control::control_object_input(state,arguments[0],
                        runtime::control::control_object_default_evaluator(state,note),note);
                } catch(const std::exception& e) {pending(std::string("ControlObject in: ")+e.what());}
                return;
            }
            if(verb=="GET" && (parameter=="result" || parameter=="error" || parameter=="pending_result_chunks")) {
                answer(parameter=="result"?state.result:parameter=="error"?state.error:std::to_string(state.pending_result_chunks));
                return;
            }
            if(verb=="INVOKE" && parameter=="get_next_result_chunk") {
                runtime::control::control_object_next_result_chunk(state);
                return;
            }
        }
        if(verb=="INVOKE") {
            {
                // Plugin::command 607C60: only a push-button parameter (type 6) with an EXEC_ACTION runs; any other
                // parameter makes INVOKE a silent no-op. MoViz buttons only drive its DirectShow graph.
                const auto& declared_parameters=source.function_plugins[*plugin].parameters;
                const auto declared=std::find_if(declared_parameters.begin(),declared_parameters.end(),
                                                 [&](const auto& p) {return p.name==parameter;});
                const auto disposition=runtime::plugin_buttons::classify_invoke(name,parameter,declared==declared_parameters.end()?0:declared->type);
                if(disposition.kind==runtime::plugin_buttons::Invoke::no_effect) return;
                if(disposition.kind==runtime::plugin_buttons::Invoke::graph_command) {
                    log.push_back(name+"*"+parameter+" INVOKE: "+disposition.graph_commands+" sent to the media graph (not modelled; no frames)");
                    return;
                }
            }
            if(name=="I2Scroller") {
                // Push buttons OnElementSourceChanged (1) and OnScrollEvent (2).
                const int button=parameter=="OnElementSourceChanged"?1:parameter=="OnScrollEvent"?2:0;
                for(auto& session:scene.i2_scrollers) if(button && session->plugin()==*plugin) {session->command(button);return;}
            }
            if(name=="LabelManager" && parameter=="TakecurrentHeight") {
                // CLabelManager::OnCommand 10010800 case 3 acts only in a navigator scene (CGeoObject::m_bIsNavigatorScene, set only by the Navigator plugin:
                // CNavigator::CNavigator 100072C0); anywhere else it does nothing
                const bool navigator=std::any_of(source.function_plugins.begin(),source.function_plugins.end(),[](const auto& f) {return f.name=="Navigator";});
                if(navigator) {pending("FUNCTION LabelManager*TakecurrentHeight INVOKE in a navigator scene");return;}
                return;
            }
            if(name=="I2Map" && parameter=="getCmr") {
                // CI2Map::OnCommand(2) 10002550: EVEREST::get_aspect / get_out_renderer_size.
                const auto width=options.video?int(options.video->width):0,height=options.video?int(options.video->height):0;
                const double aspect=options.video?options.video->aspect:0.0;
                for(auto& line:render::i2map_get_cmr(instance,*plugin,options.map_directories,aspect,width,height))
                    log.push_back(line);
                return;
            }
            if(name=="I2RoadLabelManager" || name=="I2DesignAutoLayout") {
                // Cut (2), Place (3) and Recalculate (1) of I2RoadLabelManager (sub_10005960) and
                // I2DesignAutoLayout Place (DoLayout, docs/MAP_LABEL_SOLVER.md). The original runs Cut on
                // a worker thread and answers WORKING to Place meanwhile; here Cut completes at once.
                render::MapLabelOptions label_options;
                label_options.pool=options.pool;label_options.map_directories=options.map_directories;
                label_options.output_width=options.video?options.video->width:720;
                label_options.output_height=options.video?options.video->height:486;
                label_options.output_aspect=options.video?options.video->aspect:4.0/3.0;
                // The layout passes share the scene's persistent measure session (see MapLabelOptions).
                label_options.measure_frame=[this,&scene,&label_options](const render::FrameSelection& selection) {
                    if(!scene.measure) scene.measure=std::make_unique<render::RenderSession>();
                    return scene.measure->render(*scene.instance,options.pool,label_options.output_width,label_options.output_height,
                                                 label_options.output_aspect,selection);
                };
                const auto note=[&](const render::RoadLabelState& state) {for(const auto& line:state.diagnostics) log.push_back("map labels: "+line);};
                try {
                    if(name=="I2RoadLabelManager" && (parameter=="Cut" || parameter=="Recalculate")) {
                        auto& state=scene.road_labels[*plugin];
                        state=render::road_label_cut(instance,*plugin,label_options);note(state);
                        if(parameter=="Cut") return;
                    }
                    if(name=="I2RoadLabelManager" && (parameter=="Place" || parameter=="Recalculate")) {
                        auto& state=scene.road_labels[*plugin];
                        if(!state.cut_done) {state=render::road_label_cut(instance,*plugin,label_options);note(state);}
                        if(state.cut_done) render::road_label_place(instance,*plugin,state,label_options);
                        return;
                    }
                    if(name=="I2DesignAutoLayout" && parameter=="Place") {
                        // DoLayout runs on whatever sits under this container: road designs a manager placed (its
                        // state, when there is one) and data point (city) designs the controller copied in.
                        render::RoadLabelState* matched=nullptr;
                        for(auto& [manager,state]:scene.road_labels) {
                            const auto layout=render::road_label_layout_plugin(instance,manager);
                            if(layout && *layout==*plugin) {matched=&state;break;}
                        }
                        const auto report=render::design_auto_layout(instance,*plugin,matched,label_options);
                        for(const auto& line:report.diagnostics) log.push_back("map labels: "+line);
                        log.push_back("map labels: "+std::to_string(report.designs)+" road designs, "+std::to_string(report.with_candidates)+" with candidates, "+std::to_string(report.shown)+" shown; "+
                                      std::to_string(report.cities)+" city designs kept, "+std::to_string(report.cities_shown)+" shown");
                        return;
                    }
                } catch(const std::exception& e) {log.push_back(std::string("map labels: ")+e.what());return;}
            }
            if(name=="imageClip") {
                // Pushbuttons (registration order): play 2, stop 3, init 1 ("Reinitialize").
                const int button=parameter=="init"?1:parameter=="play"?2:parameter=="stop"?3:0;
                for(auto& session:scene.image_clips) if(button && session->plugin()==*plugin) {session->command(button);return;}
                pending("FUNCTION imageClip*"+parameter+" INVOKE callback");return;
            }
            if(name=="Magnify" && parameter=="rebuild") {
                // Pushbutton 4 -> CHANGED_CALLBACK 1000113D: re-initialise and run the field.
                for(auto& session:scene.magnifiers) if(session->plugin()==*plugin) {session->rebuild(&log);return;}
                pending("FUNCTION Magnify*rebuild INVOKE callback");return;
            }
            if(name=="ImageLink") {
                // Pushbuttons 10001119: 1 "initalize" (re-resolve links), 2 "doitnow" (the per-field copy).
                for(auto& session:scene.image_links) if(session->plugin()==*plugin) {
                    if(parameter=="initalize") session->initialize();
                    else if(parameter=="doitnow") session->field(&log);
                    else break;
                    return;
                }
                pending("FUNCTION ImageLink*"+parameter+" INVOKE callback");return;
            }
            if(name=="CWMClient" && parameter=="getCmr") { // OnCommand(2) -> getCmr
                if(auto line=render::cwm_get_cmr(instance,*plugin,options.map_directories)) log.push_back(*line);
                return;
            }
            if(name=="Maxsize" && parameter=="INITIALIZE") {
                // Maxsize.evp PLUGIN_EXEC_ACTION 10001243 case 1: copies DEFAULT_SCALE_X / DEFAULT_SCALE_Y / WIDTH_X into the plugin's working copies, then
                // scene_redraw. The per-field step here reads the parameters themselves (render.cpp, include/videlicet/maxsize.hpp), so the copies always
                // match and the next frame is drawn anyway: nothing is left to do.
                return;
            }
            if(name=="DataTime" && (parameter=="Init" || parameter=="Reset")) {
                // DataTime's PLUGIN_EXEC_ACTION forwards to the helper's action (vtable +0x40, docs/PLUGIN_BUTTONS_EVIDENCE.md section 3): the buttons in
                // registration order, Init = action 0 (re-read the names, clear the caches), Reset = action 1 (clear the caches)
                if(scene.data) if(auto* binding=scene.data->find_time_binding(*plugin)) {binding->action(parameter=="Init"?0u:1u);return;}
                pending("FUNCTION DataTime*"+parameter+" INVOKE without a DataTime binding");return;
            }
            if(name=="TFXPlusPlus") {
                // TextFXPlusPlus.evp PLUGIN_EXEC_ACTION 10002FA0 -> 10002D30 (src/tfx_plusplus.cpp): the spline buttons write samples of
                // their curve into return_value, the reset buttons restore a curve and its maximum. The text effect itself is not drawn here.
                if(const auto curve=runtime::tfx_plusplus::spline_button_curve(parameter)) {
                    if(const auto text=instance.function_string(*plugin,*curve)) {
                        if(const auto samples=runtime::tfx_plusplus::spline_samples(*text)) {instance.set_function_string(*plugin,"return_value",*samples);return;}
                    }
                }
                if(const auto reset=runtime::tfx_plusplus::reset_button(parameter)) {
                    instance.set_function_string(*plugin,reset->curve,reset->text);
                    if(!reset->max_parameter.empty()) instance.set_function_float(*plugin,reset->max_parameter,reset->max);
                    return;
                }
            }
            pending("FUNCTION "+name+"*"+parameter+" INVOKE callback");return;
        }
        if(verb=="GET") {
            // Plugin::command 607C60 GET: the value as text by registered type. Float "%f", integer and radio "%d",
            // bool "%d" of (value != 0), string-like types verbatim. Types 4, 9, 13, 14, 16 are not answered here.
            const auto& declared_parameters=source.function_plugins[*plugin].parameters;
            const auto declared=std::find_if(declared_parameters.begin(),declared_parameters.end(),
                                             [&](const auto& p) {return p.name==parameter;});
            // A parameter with an animation lane holds whatever the animation last wrote: not answered from storage.
            const auto& lanes=source.function_plugins[*plugin].parameter_channels;
            const bool animated=std::any_of(lanes.begin(),lanes.end(),[&](const auto& lane) {return lane.name==parameter;});
            if(declared!=declared_parameters.end() && !animated) {
                const auto type=declared->type;
                if(type==1) if(const auto v=instance.function_float(*plugin,parameter)) {
                    char text[64];std::snprintf(text,sizeof text,"%f",double(*v));answer(text);return;
                }
                if(type==2 || type==5) if(const auto v=instance.function_integer(*plugin,parameter)) {answer(std::to_string(*v));return;}
                if(type==3) if(const auto v=instance.function_bool(*plugin,parameter)) {answer(*v?"1":"0");return;}
                // Plugin::Load_Parameter 606290 expands a leading "$DATA_ROOT" of a type-7 path at load
                // (global_convert_path_from_data_root 5CB290); the saved text is not the loaded value then.
                if(type==7 || type==8) if(const auto v=instance.function_string(*plugin,parameter)) {
                    if(!(type==7 && v->starts_with("$DATA_ROOT"))) {answer(*v);return;}
                }
                if(type==11) if(const auto v=instance.function_multiline(*plugin,parameter)) {answer(*v);return;}
            }
        }
        if(verb!="SET") {pending("FUNCTION "+name+"*"+parameter+" "+verb);return;}
        const auto value=arguments[0];
        if(name=="ControlDPObject" && parameter=="input") {
            if(!scene.data) {pending("ControlDPObject without a DataPool session");return;}
            scene.directors->set_retrace(retrace);
            try {scene.data->control_input(*plugin,trim_spaces(value));}
            catch(const std::out_of_range&) {pending("ControlDPObject on a runtime copy");}
            return;
        }
        const auto& declared=source.function_plugins[*plugin].parameters;
        const auto found=std::find_if(declared.begin(),declared.end(),[&](const auto& p){return p.name==parameter;});
        if(found==declared.end()) {pending("FUNCTION "+name+"*"+parameter+" (undeclared parameter)");return;}
        const auto previous_integer=instance.function_integer(*plugin,parameter);
        if(std::holds_alternative<std::string>(found->value)) {
            // Multiline text (type 11, e.g. ControlObject entries/map) has its own storage.
            if(found->type==11) instance.set_function_multiline(*plugin,parameter,value);
            // Plugin::Set_Parameter 6078F0 case 16: the text as given (set_par_string), resolved
            // only by the plugin's own changed callback.
            else if(found->type==16) instance.set_function_container(*plugin,parameter,value);
            else instance.set_function_string(*plugin,parameter,value);
        }
        else if(std::holds_alternative<std::uint32_t>(found->value)) instance.set_function_integer(*plugin,parameter,static_cast<std::int32_t>(atoi_prefix(value)));
        else if(std::holds_alternative<bool>(found->value)) instance.set_function_bool(*plugin,parameter,atoi_prefix(value)!=0);
        else if(std::holds_alternative<float>(found->value)) instance.set_function_float(*plugin,parameter,static_cast<float>(atof_prefix(value)));
        else {pending("FUNCTION "+name+"*"+parameter+" SET for this parameter type");return;}
        // Plugin::command 607C60 calls the changed callback on every SET, even an unchanged value.
        if(name=="ControlAction") {
            if(parameter=="input") control_action_changed(scene,*plugin);
            // Other parameters only rebind to a parent ControlObject (not reconstructed).
            return;
        }
        if(name=="I2Scroller") return; // CI2Scroller::OnChanged 10003600 is empty.
        if(name=="MoViz") {
            // PLUGIN_CHANGED_CALLBACK -> CVMoViz::OnChanged 1000AE80. Parameter 0 (ClipURI) rewrites the stored
            // path's backslashes in place (changed_arg_clip_file_ 1000AF90) and loads the clip into the graph
            // (not modelled). The other parameters only forward values to the graph.
            if(parameter=="ClipURI") instance.set_function_string(*plugin,parameter,runtime::plugin_buttons::moviz_clip_uri_changed(value));
            log.push_back("MoViz*"+parameter+" SET stored; the media graph is not modelled");
            return;
        }
        if(name=="I2Map") return; // CI2Map::OnChanged 10002080 is empty.
        if(name=="ImageLink") { // PLUGIN_CHANGED_CALLBACK -> sub_10001119(1): links resolved again
            for(auto& session:scene.image_links) if(session->plugin()==*plugin) {session->initialize();return;}
        }
        if(name=="imageClip") { // PLUGIN_CHANGED_CALLBACK 1000B4A0
            for(auto& session:scene.image_clips) if(session->plugin()==*plugin) {session->changed(parameter);return;}
        }
        if(name=="CWMClient") {
            static const std::set<std::string> handled{"textureWidth","textureHeight","lockAspect","UseCmr","CMR",
                                                       "CmrLon","CmrLat","CmrSizeUnits","CmrWidth"};
            if(handled.contains(parameter)) {
                for(auto& line:render::cwm_changed(instance,*plugin,parameter,previous_integer,options.map_directories))
                    log.push_back(line);
                return;
            }
        }
        if((name=="DataKeyFrame" || name=="DataKeyFrame2") && scene.data) { // DataKeyFrame::onParamChange 10001340
            scene.data->function_changed(*plugin,parameter);
            return;
        }
        log.push_back("stored "+name+"*"+parameter+" without executing the plugin's change callback");
    }

    // ---- RENDERER (RENDERER_BASE::renderbase_command 6375E0) -----------------------------------
    std::optional<std::size_t> layer_of(const std::string& text) {
        // GetLayerFromString 62CE80.
        if(text.empty()) return std::nullopt;
        if(text=="FRONT_LAYER") return 12;
        if(text=="BACK_LAYER") return 0;
        if(text=="MAIN_LAYER") return main_layer;
        const auto value=atoi_prefix(text)-1;
        if(value<0 || value>12) return std::nullopt;
        return static_cast<std::size_t>(value);
    }
    void renderer(const Record& location,const std::string& verb,const Record& arguments) {
        auto layer=main_layer;
        if(location.fields()>=2) if(const auto chosen=layer_of(location[2])) layer=*chosen;
        // RENDER_EDITOR::command 00629F50 SET_CAMERA: the on-air renderer's layer scene changes its render camera index (scene + 19680 = value - 1).
        // The layer comes from FRONT_LAYER / BACK_LAYER on the location, else the main layer (6). Argument 1: MULTI selects index 0, else atoi(value) - 1.
        if(verb=="SET_CAMERA") {
            if(arguments.fields()<1) {fail("need camera number as argument");return;}
            std::size_t camera_layer=main_layer;
            if(location.fields()>=2 && location[2]=="FRONT_LAYER") camera_layer=12;
            else if(location.fields()>=2 && location[2]=="BACK_LAYER") camera_layer=0;
            Scene* target=layers[camera_layer];
            if(!target) {fail("No SCENE in RENDERER");return;}
            const std::string& which=arguments[1];
            target->renderer_camera=(which=="MULTI"?1:std::atoi(which.c_str()))-1;
            return;
        }
        if(verb=="SET_OBJECT" || verb=="SET_OBJECT_ONCE") {
            const auto& object=arguments[0];
            if(object.empty()) {set_layer(layer,nullptr,false);return;}
            if(!object.starts_with("SCENE*")) {
                // root_get_object_for_location: a pool object (loaded from its pool) or an object number; nothing else resolves ("unknown object")
                std::string other;
                static const std::pair<const char*,const char*> pools[]={{"GEOM","geom"},{"IMAGE","image"},{"MATERIAL","material"},{"FONT","font"}};
                for(const auto& [name,directory]:pools) {
                    const std::string prefix=std::string(name)+"*";
                    if(!object.starts_with(prefix)) continue;
                    const auto location=object.substr(prefix.size());
                    if(PoolStore::valid_location(location) && store_of(name,directory).object_exists(location)) other=object;
                }
                if(other.empty() && object.size()>1 && object[0]=='#' && this->object(object)) other=object;
                if(other.empty()) {fail("unknown object");return;}
                // set_scene 62C940: the layer's scene leaves it (its sounds stop, its reference goes); the object takes its place
                if(layers[layer]) set_layer(layer,nullptr,false);
                layer_other[layer]=other;
                log.push_back("RENDERER SET_OBJECT "+other+": not a scene; the original draws it as one (undefined), the layer is left empty");
                return;
            }
            // root_get_object_for_location -> Scenepool get_object_for_location, which loads.
            auto* scene=load_scene(object.substr(6));
            if(!scene) {fail("unknown object");return;}
            if(layers[layer]!=scene) set_layer(layer,scene,verb=="SET_OBJECT_ONCE");
            return;
        }
        if(verb=="GET_OBJECT") {
            answer(layers[layer]?"SCENE*"+layers[layer]->location:layer_other[layer]);
            return;
        }
        if(verb=="CLEANUP") {for(std::size_t l=0;l<layer_count;++l) set_layer(l,nullptr,false);return;}
        // RENDER_EDITOR::command 00629F50 INITIALIZE -> RENDER_EDITOR::initialize 00629B80 sets up the on-air window and its GL state; there is no on-air window here
        if(verb=="INITIALIZE" && location.fields()==1) return;
        if(verb=="SNAPSHOT") {
            if(arguments.fields()<1) {fail("SNAPSHOT syntax RENDERER SNAPSHOT <ImagePath> <RGB or RGBA> [<widthSize>  <heightSize>]");return;}
            std::string extension=std::filesystem::path(arguments[1]).extension().string();
            for(auto& c:extension) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if(extension!=".png") {pending("SNAPSHOT to non-PNG image formats");return;}
            unsigned width=options.video?options.video->width:720,height=options.video?options.video->height:480;
            if(arguments.fields()>=4) {width=unsigned(atoi_prefix(arguments[3]));height=unsigned(atoi_prefix(arguments[4]));}
            const auto image=snapshot(width,height);
            render::save_png(arguments[1],image);
            return;
        }
        // START / STOP / CONTINUE are RAMpler words (renderbase_command 6375E0, RENDERER*RAMPLER only): without a location renderbase_command does not take them and
        // RENDER_EDITOR::command 00629F50 ends with its unknown-command error
        if(location.fields()==1 && (verb=="START" || verb=="STOP" || verb=="CONTINUE")) {fail("RENDER_EDITOR: unknown command <"+verb+">");return;}
        // the POST / SAA words of the on-air renderer's own RENDERER_BASE (renderbase_command 006375E0): its fields, its main layer scene
        if(location.fields()>=2 && (location[2]=="POST" || location[2]=="SAA" || location[2]=="KEY_INTERNAL")) {
            Scene* main_scene=layers[main_layer];
            if(post_fields(onair_post_,main_scene?"SCENE*"+main_scene->location:std::string(),location,verb)) return;
        }
        // RENDERER*RAMPLER <verb>: the RAMpler memory (Global::m_MemFrame) exists only when VIZ.cfg rampler_active is set (WinMain 006980D0, CONFIGURATION+0x1340);
        // without it every verb is the error below
        if(location.fields()==2 && location[2]=="RAMPLER") {
            const auto active=runtime::viz_cfg_value(options.config_directory,"rampler_active");
            if(!active || atoi_prefix(*active)==0) {fail("RAMpling is not enabled in the configuration or not enough memory to RAMple");return;}
            pending("RENDERER*RAMPLER "+verb+" (RAMpler playback)");return;
        }
        if(location.fields()==1 && (verb=="WINDOW_OPEN_ON_PARENT" || verb=="WINDOW_OPEN" || verb=="WINDOW_REPARENT" || verb=="WINDOW_RESIZE" ||
           verb=="WINDOW_SHOW" || verb=="WINDOW_HIDE" || verb=="WINDOW_OPEN_PBUFFER" || verb=="WINDOW_GET_ID")) {
            onair_window(onair_renderer_,onair_pbuffer_,onair_pbuffer_visible_,"RENDERER",verb,arguments);return;
        }
        // RENDER_EDITOR::command 00629F50 `UPDATE`: GET answers the update switch ("%d"); SET "0" clears it, anything else runs RENDER_EDITOR::initialize 00629B80 (the
        // on-air window's GL state) and sets it. The switch is stored and answered; the program frames here are drawn whatever it says (INFERRED: the original redraws the
        // on-air window only while it is set; REDRAW sets it for one redraw)
        if(location.fields()==2 && location[2]=="UPDATE") {
            if(verb=="GET") {answer(std::to_string(onair_update_));return;}
            if(verb!="SET") {fail("Location UPDATE needs GET or SET as commands");return;}
            onair_update_=arguments[1]=="0"?0:1;
            return;
        }
        // The settings every RENDERER_BASE keeps (renderbase_command 006375E0; shared with the scene editors, src/editor_pool.cpp): the safe / title /
        // user area and marker switches, SET_PERFORMANCE, HUD and CSC. They are stored and answered; the on-air output here has no window to draw the
        // area frames or the HUD into, and the program frame never draws them.
        std::vector<std::string> words;
        for(std::size_t i=1;i<=arguments.fields();++i) words.push_back(arguments[i]);
        std::optional<EditorReply> settings;
        if(location.fields()==1) settings=renderbase_area_command(onair_renderer_,verb,words);
        if(!settings) {
            std::vector<std::string> rest;
            for(std::size_t i=2;i<=location.fields();++i) rest.push_back(location[i]);
            settings=renderbase_hud_csc_command(onair_renderer_,rest,verb,words);
        }
        if(settings) {
            if(settings->error) fail(*settings->error);
            else if(settings->answer) answer(*settings->answer);
            return;
        }
        if(location.fields()>=2) {
            // RENDER_EDITOR::command 00629F50 with a location field, when renderbase_command 006375E0 did not take it: OBJECT_TYPE, TEXT_EDITOR, UPDATE and CURRENT_CAMERA are
            // its own words; any other field is a layer (GetLayerFromString 0062CE80: FRONT_LAYER, BACK_LAYER, MAIN_LAYER or 1..13, which is consumed) or, when it is none,
            // the main layer with the field kept, and the command goes to that layer's scene (its command with the rest of the location); a layer without a scene is
            // "Requested layer <GetStringFromLayer 0062CF10> has no scene".
            static const std::set<std::string> own{"OBJECT_TYPE","TEXT_EDITOR","UPDATE","CURRENT_CAMERA"};
            // the words renderbase_command compares (whole); they are its own commands, reconstructed or not
            static const std::set<std::string> renderbase{"ACTIVE","ANTIALIASE","BACK_LAYER","CAMERA","CLEANUP","CONTINUE","CSC","DATA","DEFAULT_CAMERA_GET","DEVICE","END","EXIT",
                "FRONT_LAYER","FULLSCREEN","GET","GET_AREA_MARKER","GET_CENTER_MARKER","GET_FOR_XY","GET_OBJECT","GET_SAFE_AREA","GET_TITLE_AREA","GET_USER_AREA","HIDE","HUD",
                "INFO","KEY_INTERNAL","NAME","POST","PREVIEW","RAMPLER","RECORD","RENDER_TIME","RGB","SAA","SAMPLES","SET","SET_AREA_MARKER","SET_CENTER_MARKER","SET_OBJECT",
                "SET_OBJECT_ONCE","SET_PERFORMANCE","SET_RAMPLE_AREA","SET_SAFE_AREA","SET_TITLE_AREA","SET_USER_AREA","SHOW","SIZE","SNAPSHOT","SNAPSHOT_CYL","START","STATUS",
                "STOP","STOP_RECORDING","TIMECODE","UNPROJECT","UPDATE_GUI","USE_STOPS","VIEWPORT","VIEWPORT_MASK","WINDOW","WINDOW_GET_ID","WINDOW_HIDE","WINDOW_OPEN",
                "WINDOW_OPEN_ON_PARENT","WINDOW_OPEN_PBUFFER","WINDOW_REPARENT","WINDOW_RESIZE","WINDOW_SHOW"};
            const std::string& head=location[2];
            if(!own.count(head) && !renderbase.count(head)) {
                const auto chosen=layer_of(head);
                const std::size_t l=chosen?*chosen:main_layer;
                Scene* scene=layers[l];
                if(!scene) {
                    const std::string name=l==0?"BACK_LAYER":l==main_layer?"MAIN_LAYER":l==12?"FRONT_LAYER":std::to_string(l+1);
                    fail("Requested layer "+name+" has no scene");return;
                }
                std::string text="SCENE*"+scene->location;
                for(std::size_t i=chosen?3:2;i<=location.fields();++i) text+="*"+location[i];
                // a scene the GUI edits takes the command in its edit session: with the rewritten location (edit_dispatch would otherwise send the raw RENDERER* text)
                if(gui_origin && scene->edit && current_command) {
                    Command forwarded=*current_command;  // the edit session and the editor's playback read the command's location
                    forwarded.location=text;
                    const auto* saved=current_command;
                    current_command=&forwarded;
                    edit_dispatch(*scene);
                    current_command=saved;
                    return;
                }
                scene_pool(Record::split(text,'*'),verb,arguments);return;
            }
        }
        pending("RENDERER "+verb);
    }
    EditorState onair_renderer_=[]{EditorState e;e.type="RENDERER";e.window_type=2;return e;}();  // the RENDERER_BASE settings of the on-air RENDER_EDITOR (gp_render_editor; RENDER_EDITOR::RENDER_EDITOR 00628A50 sets window_type 2)
    int onair_update_=1;          // RENDER_EDITOR's update switch (RENDERER*UPDATE): "1" after construction, stock depthstock2-viz; SET 0 clears it, any other SET runs initialize and sets it
    bool onair_pbuffer_=false,onair_pbuffer_visible_=false;  // WINDOW_OPEN_PBUFFER: the renderer draws into an offscreen PBuffer (OCS_open device 4); WINDOW_SHOW / HIDE set m_PBufferVisible
    // The on-air renderer's window (renderbase_command 006375E0 -> Editor::Open_Editor_Window 005AA910 / Resize_Editor_Window 005AB100, ShowWindow). The window comes from the
    // host's editor window hooks (EngineOptions::editor_windows: in the Artist host a child of the Tk frame the script names, on its own desktop); a host without them (the
    // command server) has no on-air window and the verbs stay unreconstructed there. Nothing is drawn into the window: the program frames are the engine's output.
    // The post renderer (gp_post_renderer, a RENDER_EDITOR like the on-air one: RENDER_EDITOR::command 00629F50 / renderbase_command 006375E0), what post_production.itk and
    // clip_edit.itk send when the Post application opens and closes: its window, SET_OBJECT / GET_OBJECT of its own layers, and the POST*<word> clip settings
    // (RENDERER_BASE::renderbase_command 006375E0: plain fields, no device needed). RECORD with a device (record_animation_field / _realtime) stays unreconstructed: this
    // project never records; without one the original refuses it.
    struct PostRenderer {
        EditorState r=[]{EditorState e;e.type="RENDERER";return e;}();
        bool pbuffer=false,pbuffer_visible=false;
        std::array<std::string,13> layers;  // CUR_SCENE: the scenes' global locations ("SCENE*...")
        float start=0,end=0,restart=0;      // post_start_time / post_end_time / post_restart_time
        // RENDERER_BASE::RENDERER_BASE 00635BB0: post_render_status "Post rendering is not active", post_name / post_timecode empty, post_device -1,
        // the times 0, post_use_stops 0, saa_post_active false, saa_samples 0
        std::string status="Post rendering is not active",name,timecode;
        int device=-1,use_stops=0;
        bool saa_active=false;
        int saa_samples=0;
        bool key_internal_active=false;     // key_internal_active (RENDERER_BASE::RENDERER_BASE 00635BB0 sets false)
    };
    PostRenderer post_;
    PostRenderer onair_post_;   // the on-air RENDER_EDITOR's own RENDERER_BASE post fields (RENDERER*POST*..., RENDERER*SAA*...)
    // RENDERER_BASE::renderbase_command 006375E0, the POST and SAA words every renderer keeps (the post renderer and the on-air RENDERER alike): `main_scene` is the
    // renderer's main layer scene ("SCENE*..." or ""). True when the words were taken.
    bool post_fields(PostRenderer& p,const std::string& main_scene,const Record& location,const std::string& verb) {
        const auto whole=[&] {return current_command?current_command->arguments:std::string();};
        if(location.fields()==3 && location[2]=="POST") {
            const std::string& word=location[3];
            const auto number=[](float v) {char b[64];std::snprintf(b,sizeof b,"%f",double(v));return std::string(b);};
            if(word=="STATUS") {if(verb=="GET") answer(p.status);else fail("Location STATUS needs command GET");return true;}
            if(word=="DATA") {
                if(verb!="GET") {fail("Location DATA needs command GET");return true;}
                char b[128];std::snprintf(b,sizeof b,"%f %f ",double(p.start),double(p.end));
                std::string text=b;
                text+=p.device==-1?std::string("NONE "):"DEVICE*"+std::to_string(p.device)+" ";
                text+=p.name.empty()?std::string("{} "):p.name+" ";
                text+=p.timecode.empty()?std::string("{} "):p.timecode+" ";
                text+=std::to_string(p.use_stops)+" ";
                text+=main_scene.empty()?std::string("{} "):main_scene+" ";
                answer(text);return true;
            }
            const auto text_field=[&](std::string& field,const char* name) {
                if(verb=="SET") field=whole();
                else if(verb=="GET") answer(field);
                else fail(std::string("Location ")+name+" needs command GET or SET");
            };
            if(word=="NAME") {text_field(p.name,"NAME");return true;}
            if(word=="TIMECODE") {text_field(p.timecode,"TIMECODE");return true;}
            if(word=="USE_STOPS") {
                if(verb=="SET") p.use_stops=std::atoi(whole().c_str());
                else if(verb=="GET") answer(std::to_string(p.use_stops));
                else fail("Location USE_STOPS needs command GET or SET");
                return true;
            }
            if(word=="DEVICE") {
                if(verb=="SET") {
                    // root_get_object_for_location(argument): the device object, whose stored number is its 0-based slot, so GET / DATA GET answer DEVICE*<n - 1>
                    // (stock: `POST*POST*DEVICE SET DEVICE*4` then GET -> DEVICE*3, integ/runs/devcmd-viz). root_get_object_for_location 00696CC0 hands "DEVICE*..."
                    // to DEVICEMANAGER::get_object_for_location 00595C10: atoi(first field) - 1 in 0..9 gives &device[n - 1] whether or not a plugin is loaded
                    // (the slots' ids 0..9 come from DEVICEMANAGER::DEVICEMANAGER 00696450); a further field goes to the slot's own get_object_for_location
                    const std::string a=whole();
                    const long n=a.rfind("DEVICE*",0)==0?atoi_prefix(a.substr(7)):0;
                    if(n>=1 && n<=10 && a.find('*',7)==std::string::npos) {p.device=int(n-1);return true;}
                    p.device=-1;
                    fail("Invalid DEVICE <"+a+">");return true;
                }
                if(verb=="GET") {answer(p.device==-1?std::string("NONE"):"DEVICE*"+std::to_string(p.device));return true;}
                fail("Location DEVICE needs command GET or SET");return true;
            }
            if(word=="START" || word=="END" || word=="CONTINUE") {
                float& value=word=="START"?p.start:word=="END"?p.end:p.restart;
                if(verb=="SET") {
                    // START SET START / END SET END take the main layer scene's animation start / end (AN_STAGE::get_animation_start / _end)
                    if(word!="CONTINUE" && whole()==word) {pending("POST*POST*"+word+" SET "+word+" (the scene's animation "+(word=="START"?"start":"end")+")");return true;}
                    value=static_cast<float>(std::atof(whole().c_str()));
                    return true;
                }
                if(verb=="GET") {answer(number(value));return true;}
                fail("Location "+word+" needs command GET or SET");return true;
            }
            fail("Location POST needs sublocation START, END, DEVICE, NAME, STATUS, TIMECODE or USE_STOPS");return true;
        }
        // SAA (renderbase_command): without a field GET answers the current context's GL_MULTISAMPLE bit (0 here: no multisampled context, as MAIN*SYSTEM*MULTISAMPLE);
        // ACTIVE is saa_post_active (SET: any argument but "0"), SAMPLES saa_samples (atoi)
        // KEY_INTERNAL*ACTIVE (renderbase_command 006375E0): key_internal_active, SET atoi != 0, every layer marked changed; any other KEY_INTERNAL word goes to
        // the renderer's key_internal_bg_texture (a TEXTURE's own command), which this engine does not keep
        if(location.fields()==3 && location[2]=="KEY_INTERNAL" && location[3]=="ACTIVE") {
            if(verb=="SET") p.key_internal_active=std::atoi(whole().c_str())!=0;
            else if(verb=="GET") answer(p.key_internal_active?"1":"0");
            else fail("Location ACTIVE needs command GET or SET");
            return true;
        }
        if(location.fields()>=2 && location[2]=="SAA") {
            if(location.fields()==2) {if(verb=="GET") answer(options.video && options.video->samples>1?"1":"0");else fail("Location SAA needs command GET");return true;}
            if(location[3]=="ACTIVE") {
                if(verb=="SET") p.saa_active=whole()!="0";
                else if(verb=="GET") answer(p.saa_active?"1":"0");
                else fail("Location ACTIVE needs command GET or SET");
                return true;
            }
            if(location[3]=="SAMPLES") {
                if(verb=="SET") p.saa_samples=std::atoi(whole().c_str());
                else if(verb=="GET") answer(std::to_string(p.saa_samples));
                else fail("Location SAMPLES needs command GET or SET");
                return true;
            }
            fail("Location SAA needs sublocation ACTIVE or SAMPLES");return true;
        }
        if(location.fields()==2 && location[2]=="POST") {
            if(verb=="RECORD") {
                if(p.device==-1) {fail("Can not record without a Device");return true;}
                pending("POST*POST RECORD (recording is not reconstructed)");return true;
            }
            if(verb=="STOP_RECORDING") return true;   // post_stop_record_flag: nothing is recording here
            if(verb=="UPDATE_GUI") {pending("POST*POST UPDATE_GUI (answers \"\", then sends CLIP_RECORD UPDATE_GUI)");return true;}
            fail("Location POST needs command RECORD, STOP_RECORDING or UPDATE_GUI");return true;
        }
        return false;
    }
    void post_renderer(const Record& location,const std::string& verb,const Record& arguments) {
        auto& p=post_;
        const auto whole=[&] {return current_command?current_command->arguments:std::string();};  // OTC_Record [0]: the whole argument text
        const auto layer_at=[&](std::size_t field) {
            if(location.fields()>=field) {if(const auto l=layer_of(location[field])) return *l;}
            return main_layer;
        };
        if(location.fields()==1) {
            if(verb=="WINDOW_OPEN_ON_PARENT" || verb=="WINDOW_OPEN" || verb=="WINDOW_REPARENT" || verb=="WINDOW_RESIZE" || verb=="WINDOW_SHOW" || verb=="WINDOW_HIDE" ||
               verb=="WINDOW_OPEN_PBUFFER" || verb=="WINDOW_GET_ID") {onair_window(p.r,p.pbuffer,p.pbuffer_visible,"POST",verb,arguments);return;}
            if(verb=="START" || verb=="STOP" || verb=="CONTINUE") {fail("RENDER_EDITOR: unknown command <"+verb+">");return;}
        }
        if(verb=="SET_OBJECT" || verb=="SET_OBJECT_ONCE") {
            // renderbase_command: the layer is the location word after POST when it names one (GetLayerFromString), else the main layer; "" clears it, else
            // root_get_object_for_location must find the object ("unknown object")
            const std::size_t l=layer_at(2);
            const std::string object=whole();
            if(object.empty()) {p.layers[l].clear();return;}
            Scene* scene=object.rfind("SCENE*",0)==0?find_scene(object.substr(6)):nullptr;
            if(!scene) {fail("unknown object");return;}
            p.layers[l]="SCENE*"+scene->location;
            return;
        }
        if(verb=="GET_OBJECT") {answer(p.layers[layer_at(2)]);return;}
        if(location.fields()==1) {
            std::vector<std::string> words;
            for(std::size_t i=1;i<=arguments.fields();++i) words.push_back(arguments[i]);
            if(const auto settings=renderbase_area_command(p.r,verb,words)) {
                if(settings->error) fail(*settings->error);
                else if(settings->answer) answer(*settings->answer);
                return;
            }
        }
        if(post_fields(p,p.layers[main_layer],location,verb)) return;
        pending("POST "+verb);
    }
    // System::command 00666CD0 (MAIN*SYSTEM*<word>): the words are tried in this order, a GET-only word with another verb falls through to the end ("invalid location")
    void system_command(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<3) {fail("invalid location");return;}
        const std::string& word=location[3];
        if(word=="CHANNEL") {fail("CHANNEL not available");return;}
        if(word=="MAIN_MEMORY_INFO" && verb=="GET") {pending("MAIN*SYSTEM*MAIN_MEMORY_INFO (CVHeap::GetInfo)");return;}
        if(word=="TEXTURE_MEMORY_INFO" && verb=="GET") {pending("MAIN*SYSTEM*TEXTURE_MEMORY_INFO (System::texture_memory, Texturemanager::texture_size)");return;}
        // "1" when the current OCS context has GL_MULTISAMPLE enabled (m_adwGLState[0] bit 0x100000, System::command 00666CD0): the engine's program context is
        // multisampled when the video configuration asks for samples > 1 (serve --samples default 8, as OCS_Context::Create), so 1 on the on-air stack
        // (integ/runs/depthstock2-viz) and 0 without a multisampled context (integ/runs/hwcfg-viz).
        const auto multisample=[&] {return options.video && options.video->samples>1 ? "1" : "0";};
        if(word=="MULTISAMPLE" && verb=="GET") {answer(multisample());return;}
        // PBUFFER when VIZ.cfg renderwindow_state is 1 and the PBuffer capability is there (cap_list[12] and not slow; INFERRED available), else SCREEN
        if(word=="RENDERWINDOW_STATE" && verb=="GET") {
            const auto state=runtime::viz_cfg_value(options.config_directory,"renderwindow_state");
            answer(state && atoi_prefix(*state)==1?"PBUFFER":"SCREEN");return;
        }
        if(word=="PBUFFER" && verb=="GET") {answer("1");return;}  // cap_list[12] && !slow_cap_list[12] (INFERRED: PBuffers available)
        if(word=="HARDWARE_TYPE" && verb=="GET") {answer(hardware_name);return;}  // System::command 00666CD0 answers System::hardware_name ("INCA"; MAIN*HARDWARE*SYSTEM GET, integ/runs/hwcfg-viz)
        if(word=="FLICKER_FILTER_SUPPORTED" && verb=="GET") {answer("1");return;}  // "0" only with a Quadro FX 4000 SDI video output
        if(word!="CUSTOM_SETTING") {fail("invalid location");return;}
        if(arguments.fields()==0) {fail("Location CUSTOM_SETTING needs command GET or SET and at least 1 argument");return;}
        if(verb!="GET" && verb!="SET") {fail("Location CUSTOM_SETTING needs command GET or SET");return;}
        pending("MAIN*SYSTEM*CUSTOM_SETTING "+verb+" (System::GetCustomSettingValue / SetCustomSettingValue)");
    }
    void onair_window(EditorState& r,bool& pbuffer,bool& pbuffer_visible,const std::string& name,const std::string& verb,const Record& arguments) {
        const auto type_word=[&](const std::string& word) {
            switch(four_letters(word)) {  // S4L of the type word
                case 0x4D41494Eu: r.window_type=1; break;  // MAIN
                case 0x53494445u: r.window_type=2; break;  // SIDE
                case 0x4F4E4149u: r.window_type=3; break;  // ONAI(R)
                case 0x504F5354u: r.window_type=5; break;  // POST
                default: break;
            }
        };
        if(verb=="WINDOW_GET_ID") {char text[32];std::snprintf(text,sizeof text,"0x%x",unsigned(r.parent));answer(text);return;}
        if(verb=="WINDOW_SHOW" || verb=="WINDOW_HIDE") {
            if(pbuffer) pbuffer_visible=verb=="WINDOW_SHOW";
            else {
                r.visible=verb=="WINDOW_SHOW";
                if(r.window && options.editor_windows.show) options.editor_windows.show(r.window,r.visible);
            }
            return;
        }
        if(verb=="WINDOW_OPEN_PBUFFER") {
            // Open_Editor_Window: at least width and height, a third word is the type; OCS_open(device 4) makes the offscreen PBuffer; the answer is the empty string
            if(arguments.fields()<2) {fail("WINDOW_OPEN_PBUFFER needs width, height and type as argument");return;}
            if(arguments.fields()==3) type_word(arguments[3]);
            r.width=int(atoi_prefix(arguments[1]));r.height=int(atoi_prefix(arguments[2]));
            pbuffer=true;
            answer("");return;
        }
        if(!options.editor_windows.open) {pending(name+" "+verb+" (no on-air window: the host has no editor windows)");return;}
        if(verb=="WINDOW_REPARENT") {
            if(arguments.fields()<1) {fail("WINDOW_REPARENT needs parentWindowID as argument");return;}
            pending(name+" WINDOW_REPARENT (OCS::ReparentWindow)");return;
        }
        if(verb=="WINDOW_RESIZE") {
            if(arguments.fields()!=2) {fail("WINDOW_RESIZE needs width and height as argument");return;}
            const int w=int(atoi_prefix(arguments[1])),h=int(atoi_prefix(arguments[2]));
            if(r.window && (w!=r.width || h!=r.height)) {
                r.width=w;r.height=h;
                if(options.editor_windows.resize) options.editor_windows.resize(r.window,w,h);
            }
            return;
        }
        // WINDOW_OPEN_ON_PARENT <hex window id> <width> <height> [<type word>], WINDOW_OPEN <width> <height>
        std::uintptr_t parent=0;
        if(verb=="WINDOW_OPEN_ON_PARENT") {
            if(arguments.fields()<3) {fail("WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument");return;}
            parent=static_cast<std::uintptr_t>(std::strtoull(arguments[1].c_str(),nullptr,16));
            r.width=int(atoi_prefix(arguments[2]));r.height=int(atoi_prefix(arguments[3]));
            if(arguments.fields()==4) type_word(arguments[4]);
        } else {
            if(arguments.fields()!=2) {fail("WINDOW_OPEN needs width and height as argument");return;}
            r.width=int(atoi_prefix(arguments[1]));r.height=int(atoi_prefix(arguments[2]));
        }
        // WINDOW_OPEN (and a parent 0) makes a top-level window in the original; this project creates on-air windows only as children of the host's frame
        if(parent==0) {pending(name+" "+verb+" (a top-level on-air window is not created)");return;}
        if(r.window && options.editor_windows.close) options.editor_windows.close(r.window);
        r.parent=parent;
        r.window=options.editor_windows.open(parent,r.width,r.height);
        if(!r.window) {fail("visual not possible");return;}
        answer(std::to_string(static_cast<unsigned long>(r.window)));
    }
    // Program frames, one framebuffer per requested output size. Scene pool
    // changes bump the generation so closed scenes' reused GL objects are freed.
    std::map<std::array<unsigned,3>,std::unique_ptr<render::ProgramOutput>> outputs;
    std::uint64_t pool_generation=0,pruned_generation=0;
    std::string last_clear_warning;
    std::set<std::string> frame_warnings_seen; // scene location + warning text, already logged
    // RENDER_EDITOR::do_redraw 62A8A0 draws every occupied layer 0..12 into one
    // framebuffer: recompute_camera 62FB20 takes the clear color from the MAIN
    // layer (6) and the stencil clear from the first of layers 0, 6, 12;
    // calculate_zsort 62FF40 clears color/depth/stencil once; zbuffer_clear
    // 62D3B0 clears only depth and stencil (to that layer's mask_invert) before
    // each later layer. Earlier layers' color stays under later ones.
    // Hands the scene's first frame the assets its worker decoded. Waiting here
    // (rather than decoding again) is never slower than the on-demand decode.
    template<class Adopt>
    void adopt_prefetch(Scene& scene,Adopt&& adopt) {
        if(!scene.prefetch) return;
        const bool waited=!scene.prefetch->ready();
        const auto start=std::chrono::steady_clock::now();
        auto assets=scene.prefetch->take();
        if(std::getenv("VIDELICET_LOAD_TRACE"))
            std::cerr<<"[prefetch] "<<scene.location<<" images="<<assets.images.size()<<" fonts="<<assets.fonts.size()
                     <<" decode_ms="<<scene.prefetch->decode_ms()<<" waited="<<(waited?1:0)<<" wait_ms="
                     <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";
        scene.prefetch.reset();
        adopt(std::move(assets));
    }
    void join_scene_prewarm(Scene& scene) {
        if(scene.prewarm.joinable()) scene.prewarm.join();
    }
    // A background-loaded scene is pre-rendered once on a worker thread with its
    // own GL context/cloned Instance; only the deterministic geometry cache
    // (map overlays, GeoImages) is shared with the on-air camera session, so the
    // heavy first-use 3DBorder/3DRoads builds leave the cue field.
    void start_scene_prewarm(Scene& scene) {
        if(scene.prewarm_started || !options.video) return;
        if(std::find(layers.begin(),layers.end(),&scene)!=layers.end()) return;
        // Only scenes with embedded/dynamic images need the heavy projected
        // map/GeoImage warming; static scenes (V, backgrounds) are cheap and
        // must not compete with the on-air field loop.
        bool has_map_work=false;
        for(const auto& container:scene.instance->source().containers) {
            if(container.embedded_image) {has_map_work=true;break;}
            for(const auto& name:container.plugin_names)
                if(name=="GeoImage" || name=="3DBorder" || name=="3DRoads") {has_map_work=true;break;}
            if(has_map_work) break;
        }
        if(!has_map_work) return;
        if(!scene.camera) scene.camera=std::make_unique<render::CameraTextureSession>(*scene.instance,*options.video);
        if(scene.prefetch) adopt_prefetch(scene,[&](render::PrefetchedAssets&& assets){scene.camera->adopt_assets(std::move(assets));});
        auto& camera_resources=const_cast<render::FrameResources&>(scene.camera->resources());
        if(!camera_resources.decoded_assets->derived)
            camera_resources.decoded_assets->derived=std::make_shared<render::detail::DerivedCache>();
        auto derived=camera_resources.decoded_assets->derived;
        scene.prewarm_started=true;
        const auto video=*options.video;
        const auto pool=options.pool;
        scene.prewarm=std::thread([copy=*scene.instance,pool,video,derived]() mutable {
            static std::mutex warmup_lock;
            std::lock_guard<std::mutex> guard(warmup_lock);
            try {
                render::CameraTextureSession session(copy,video);
                const_cast<render::FrameResources&>(session.resources()).decoded_assets->derived=derived;
                render::ProgramOutput output(video.width,video.height,video.samples);
                render::FrameSelection selection;
                selection.samples=video.samples;selection.key_output=video.main_key_profile;selection.keep_alpha=video.main_keep_alpha;
                selection.readback=false;selection.check_errors=false;
                render::set_prewarm_geometry_only(true);
                session.render_into(output,pool,selection);
                render::set_prewarm_geometry_only(false);
            } catch(...) {}
        });
    }
    render::ProgramOutput& program_frame(unsigned width,unsigned height,bool live=false) {
        const unsigned samples=options.video?options.video->samples:1;
        auto& output=outputs[{width,height,samples}];
        if(!output) output=std::make_unique<render::ProgramOutput>(width,height,samples);
        if(pruned_generation!=pool_generation) {
            std::vector<std::uint64_t> live;
            for(const auto& scene:pool) {
                if(scene->camera && scene->camera->resources().decoded_assets) live.push_back(scene->camera->resources().decoded_assets->id);
                if(scene->plain) live.push_back(scene->plain->assets_id());
            }
            for(auto& [key,existing]:outputs) existing->prune(live);
            pruned_generation=pool_generation;
        }
        const auto now=options.wall_clock?options.wall_clock():std::chrono::system_clock::now();
        const bool perf_debug=std::getenv("VIDELICET_SNAPSHOT_PERF")!=nullptr;
        using PerfClock=std::chrono::steady_clock;
        const auto ms=[](PerfClock::time_point a,PerfClock::time_point b){return std::chrono::duration<double,std::milli>(b-a).count();};
        std::string warning;
        const auto* main_scene=layers[6]?layers[6]->instance.get():nullptr;
        const auto clear=render::program_clear_color(main_scene,
            options.video?options.video->default_key_mode:std::nullopt,
            options.video?options.video->preshaped_key:std::nullopt,&warning);
        if(!warning.empty() && warning!=last_clear_warning) log.push_back("program frame: "+warning);
        last_clear_warning=warning;
        int stencil=0;
        for(std::size_t layer:{std::size_t(0),std::size_t(6),std::size_t(12)})
            if(layers[layer]) {stencil=int(layers[layer]->instance->source().mask_invert);break;}
        bool first=true;
        frame_profile=Engine::FrameProfile{};
        // Diagnostic only: VIDELICET_SNAPSHOT_LAYER=<1-based layer> snapshots that layer alone.
        const char* only_layer=std::getenv("VIDELICET_SNAPSHOT_LAYER");
        for(std::size_t layer=0;layer<layer_count;++layer) {
            auto* scene=layers[layer];
            if(!scene) continue;
            if(only_layer && long(layer)+1!=std::atol(only_layer)) continue;
            join_scene_prewarm(*scene);
            const auto t0=PerfClock::now();
            for(const auto& line:runtime::update_system_time(*scene->instance,now)) log.push_back(line);
            const auto t1=PerfClock::now();
            // The scene's render session is created, and its worker-decoded assets
            // adopted, before Temo runs, so Temo's tile-sheet sizes share those
            // decodes instead of repeating them inside the field.
            std::string setup_error;
            render::FrameResources::DecodedAssets* scene_assets=nullptr;
            try {
                if(options.video) {
                    if(!scene->camera) scene->camera=std::make_unique<render::CameraTextureSession>(*scene->instance,*options.video);
                    adopt_prefetch(*scene,[&](render::PrefetchedAssets&& assets){scene->camera->adopt_assets(std::move(assets));});
                    scene_assets=scene->camera->resources().decoded_assets.get();
                } else {
                    if(!scene->plain) scene->plain=std::make_unique<render::RenderSession>();
                    adopt_prefetch(*scene,[&](render::PrefetchedAssets&& assets){scene->plain->adopt_assets(std::move(assets));});
                    scene_assets=&scene->plain->assets();
                }
            } catch(const std::exception& error) {setup_error=error.what();}
            for(const auto& line:scene->temo->update(options.pool,scene_assets)) log.push_back(line);
            const auto t2=PerfClock::now();
            render::FrameSelection selection;
            selection.readback=false;
            if(scene->renderer_camera>=0) selection.camera=static_cast<unsigned>(scene->renderer_camera);
            if(options.video) {selection.key_output=options.video->main_key_profile;selection.keep_alpha=options.video->main_keep_alpha;}
            selection.check_errors=!live; // live frames check every program_error_interval frames
            selection.preserve_color=!first;
            if(first) {selection.clear_color=clear;selection.clear_stencil=stencil;}
            render::Result result;
            try {
                if(!setup_error.empty()) throw std::runtime_error(setup_error);
                if(options.video) result=scene->camera->render_into(*output,options.pool,selection);
                else result=scene->plain->render_into(*output,*scene->instance,options.pool,0,selection);
                first=false;
            } catch(const std::exception& error) {
                log.push_back("layer "+std::to_string(layer+1)+": "+error.what());
            }
            frame_profile.system_ms+=ms(t0,t1);frame_profile.temo_ms+=ms(t1,t2);frame_profile.render_ms+=ms(t2,PerfClock::now());
            if(perf_debug)
                std::cerr<<"[perf] program layer "<<layer+1<<": system_time="<<ms(t0,t1)<<"ms temo="<<ms(t1,t2)
                         <<"ms render="<<ms(t2,PerfClock::now())<<"ms\n";
            // The same warning repeats every frame (a missing icon image, say): log each once.
            for(const auto& line:result.warnings) {
                auto text="layer "+std::to_string(layer+1)+": "+line;
                if(frame_warnings_seen.size()>=4096) frame_warnings_seen.clear();
                if(frame_warnings_seen.insert(scene->location+'\n'+text).second) log.push_back(std::move(text));
            }
        }
        if(first) output->clear(clear,stencil); // No layer drew: calculate_zsort still clears.
        return *output;
    }
    render::Image snapshot(unsigned width,unsigned height) {
        const bool keyed=options.video && (options.video->main_key_profile!=render::FrameSelection::KeyOutput::disabled || options.video->main_keep_alpha);
        return program_frame(width,height).read(keyed);
    }
    Engine::FrameProfile frame_profile;
    std::string on_air_summary() const {
        std::string text;
        for(std::size_t layer=0;layer<layer_count;++layer) {
            if(!layers[layer]) continue;
            auto name=layers[layer]->location;
            if(const auto slash=name.find_last_of('/');slash!=std::string::npos) name=name.substr(slash+1);
            if(!text.empty()) text+='+';
            text+=std::to_string(layer+1)+":"+name;
        }
        return text.empty()?std::string("-"):text;
    }
    std::uint64_t presented=0;
    static constexpr std::uint64_t program_error_interval=60;
    bool present(void* window,unsigned width,unsigned height) {
        auto& frame=program_frame(width,height,true);
        const auto start=std::chrono::steady_clock::now();
        const bool ok=frame.present(window);
        if(std::getenv("VIDELICET_SNAPSHOT_PERF"))
            std::cerr<<"[perf] program present="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"ms\n";
        if(++presented%program_error_interval==0)
            if(const auto errors=frame.take_error();!errors.empty()) log.push_back("program output: OpenGL error "+errors);
        return ok;
    }

    // ---- FEEDBACK (CommandFeedBack::command 54ABC0) ------------------------------------------
    void feedback_command(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<2) {if(verb=="DEBUG") return;fail("Location FEEDBACK suports only command DEBUG");return;}
        if(location[2]=="CLIENT") {
            if(verb=="ADD") {
                if(arguments.fields()<2) {fail("Missing 2 argument");return;}
                const auto port=static_cast<std::uint16_t>(atoi_prefix(arguments[2]));
                for(auto& client:clients) if(client && client->host==arguments[1] && client->port==port) {fail("Client already resisted");return;}
                for(auto& client:clients) if(!client) {client=Client{arguments[1],port,true};answer("Client added");return;}
                fail("Max numbers of clients reached");return;
            }
            if(verb=="REMOVE") {
                if(arguments.fields()<2) {fail("Missing 2 argument");return;}
                const auto port=static_cast<std::uint16_t>(atoi_prefix(arguments[2]));
                for(auto& client:clients) if(client && client->host==arguments[1] && client->port==port) client.reset();
                return;
            }
            if(verb=="ACTIVE") {
                if(arguments.fields()<3) {fail("Missing 3 argument");return;}
                pending("FEEDBACK*CLIENT ACTIVE");return;
            }
            fail("Location FEEDBACK*CLIENT supports only command ADD or ACTIVE");return;
        }
        if(location[2]=="COMMAND") {
            if(verb=="ADD" || verb=="REMOVE") {
                if(arguments.fields()<3) {fail("Missing 3 argument");return;}
                const auto port=static_cast<std::uint16_t>(atoi_prefix(arguments[2]));
                std::optional<std::size_t> slot;
                for(std::size_t i=0;i<clients.size();++i) if(clients[i] && clients[i]->host==arguments[1] && clients[i]->port==port) slot=i;
                auto& list=feedback_commands[arguments[3]];
                if(verb=="ADD") {
                    if(!slot) {fail("Fail to add command "+arguments[3]+" for Client  "+arguments[1]+" "+std::to_string(port));return;}
                    if(std::find(list.begin(),list.end(),*slot)==list.end()) list.push_back(*slot);
                    answer("Command added");return;
                }
                if(!slot || std::find(list.begin(),list.end(),*slot)==list.end()) {
                    fail("Fail to remove command "+arguments[3]+" for Client  "+arguments[1]+" "+std::to_string(port));return;
                }
                list.erase(std::remove(list.begin(),list.end(),*slot),list.end());
                answer("Command removed");return;
            }
            if(verb=="GET") {pending("FEEDBACK*COMMAND GET");return;}
            fail("Location FEEDBACK*COMMAND supports only command ADD or REMOVE");return;
        }
        fail("Location FEEDBACK supports only Locations CLIENT or COMMAND");
    }

    // ---- BACKGROUND (CVBackgroundLoader::command 40D9F0, OnLoad 40D7D0, OnReport 40AF30) -------
    void background(const Record& location,const std::string& verb,const Record& arguments) {
        if(location.fields()<2) {
            if(verb=="LOAD" || verb=="LOAD_EXECUTE") {
                if(verb=="LOAD_EXECUTE" || arguments[2]=="FORCE" || arguments[2]=="RELOAD") {pending("BACKGROUND reload/LOAD_EXECUTE");return;}
                const auto& file=arguments[1];
                if(!file.starts_with("SCENE*")) {fail(" ERROR loading file failed!");return;}
                if(find_scene(file.substr(6))) {answer("OK - already loaded!");return;}
                if(std::find(background_todo.begin(),background_todo.end(),file)!=background_todo.end()) {
                    answer("OK - already waiting in background loading queue!");return;
                }
                feedback("BACKGROUND_LOADING","BACKGROUND BEGIN "+file);
                background_todo.push_back(file);
                answer("OK");return;
            }
            if(verb=="CLEAR") {background_todo.clear();answer("CLEAR");return;}
            if(verb=="IS_LOADING") {answer(background_todo.empty() && background_finishing.empty()?"NO":"YES");return;}
            if(verb=="SET_FOREGROUND" || verb=="SET_BACKGROUND") {pending("BACKGROUND "+verb);return;}
            fail("ERROR unknown command");return;
        }
        if(location[2]=="REPORT") {
            if(verb=="GET") {report(arguments.fields()>=1?arguments[1]:std::string(),arguments[2].rfind("REMOVE",0)==0);return;}
            if(verb=="CLEAR") {
                if(arguments.fields()>=1) reports.erase(arguments[1]);else reports.clear();
                return;
            }
        }
        if(location[2]=="STATISTICS" || location[2]=="DEFINE" || location[2]=="PRIORITY") {pending("BACKGROUND*"+location[2]);return;}
        fail("ERROR unknown location");
    }
    void report(const std::string& file,bool remove) {
        const auto entry=[&](const std::string& key,const Report& report) {
            std::string text="#"+std::to_string(report.id)+" <"+key+"> { ";
            for(const auto& error:report.errors) {
                text+=" { "+error;
                if(!text.empty() && text.back()=='\n') {text.back()=' ';text+="}";}
                else text+=" }";
            }
            text+=" } \n";
            return text;
        };
        if(!file.empty()) {
            const auto found=reports.find(file);
            if(found==reports.end()) {
                if(auto* scene=file.starts_with("SCENE*")?find_scene(file.substr(6)):nullptr)
                    answer("#"+std::to_string(scene->object_id)+" <SCENE*"+scene->location+"> { { } } ");
                fail("ERROR <"+file+"> not loaded");
                return;
            }
            const auto text=entry(found->first,found->second);
            if(remove) reports.erase(found);
            answer(text);return;
        }
        std::string text;
        for(const auto& [key,value]:reports) text+=entry(key,value);
        if(remove) reports.clear();
        answer(text);
    }
    void run_background_load() {
        if(background_todo.empty()) return;
        const auto file=background_todo.front();background_todo.pop_front();
        Report report;
        auto* scene=load_scene(file.substr(6),&report.errors);
        report.id=scene?scene->object_id:-1;
        reports[file]=std::move(report);
        if(scene && scene->prefetch && !scene->prefetch->ready()) {background_finishing.push_back(file);return;}
        if(scene) start_scene_prewarm(*scene);
        feedback("BACKGROUND_LOADING","BACKGROUND END "+file);
    }
    // Emits BACKGROUND END for loads whose asset decode has finished (or whose
    // scene was closed or has already taken its assets). `wait` blocks for them.
    void finish_background_loads(bool wait=false) {
        for(auto it=background_finishing.begin();it!=background_finishing.end();) {
            auto* scene=find_scene(it->substr(6));
            if(scene && scene->prefetch) {
                if(wait) scene->prefetch->wait();
                else if(!scene->prefetch->ready()) {++it;continue;}
            }
            if(scene) start_scene_prewarm(*scene);
            feedback("BACKGROUND_LOADING","BACKGROUND END "+*it);
            it=background_finishing.erase(it);
        }
    }

    // IME_EDITOR::command 006E4670: ACTIVE GET answers "1" when ./VizScribeIME.dll loaded its open/close/setOnChange/settext exports
    // (IME_EDITOR::Init 006E44E0; the unit's install holds VizScribeIME.dll next to viz.exe), else "0". The editor UI shows its IME button only for 1.
    // IME OPEN/CLOSE parent the external IME window; this engine hosts no IME window, so they are accepted no-ops (the text is edited through the
    // engine's own commands). IME*OBJECT SET resolves a geometry/text object in the stock editor; not used by the Artist text editor.
    bool ime_available() const {
        std::error_code error;
        const auto root=options.pool.parent_path();
        return std::filesystem::is_regular_file(root/"VizScribeIME.dll",error);
    }
    void ime(const Record& location,const std::string& verb,const Record& arguments) {
        (void)arguments;
        if(location.fields()<2) {
            if(verb=="OPEN" || verb=="CLOSE") return;
            if(verb=="OBJECT") {pending("IME*OBJECT "+verb);return;}
            fail("Need location");return;
        }
        if(location[2]=="ACTIVE" && verb=="GET") {answer(ime_available()?"1":"0");return;}
        if(location[2]=="OBJECT") {pending("IME*OBJECT "+verb);return;}
        fail("Need location");
    }
    // ---- DEVICE (DEVICEMANAGER::command 595E30) -----------------------------------------------
    std::set<long> deactivated_devices;   // devices whose TYPE SET named no device plugin (DEVICE_PLUGIN::Set_plugin: plugin null)
    std::string device_plugin_name(long number) const {
        if(deactivated_devices.count(number)) return {};
        return number==long(options.audio_device)?"I2AudioControl":number==long(options.datapool_device)?"DataDevice":std::string();
    }
    // A string parameter of a Peak_Deviceconfig file (DEVICE_PLUGIN::Save 00593290 / Load 00593400): tag 0x20 the parameter name, 0x21 its type (8: string), 0x3E the
    // string value; tags are FE 02 <id>, strings a 32-bit length and the bytes.
    std::optional<std::string> device_config_string(long number,const std::string& parameter) const {
        try {
            const auto file=options.pool/"device"/("Config-"+std::to_string(number));
            std::ifstream in(file,std::ios::binary);
            if(!in) return std::nullopt;
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            const auto loaded=peak::load(bytes);
            if(loaded.header.kind!="Peak_Deviceconfig") return std::nullopt;
            const auto& p=loaded.payload;
            const auto u32=[&](std::size_t at) {return std::uint32_t(p[at])|std::uint32_t(p[at+1])<<8|std::uint32_t(p[at+2])<<16|std::uint32_t(p[at+3])<<24;};
            const auto tag_string=[&](std::size_t at,std::uint8_t id,std::string& out)->std::optional<std::size_t> {
                if(at+7>p.size() || p[at]!=0xFE || p[at+1]!=0x02 || p[at+2]!=id) return std::nullopt;
                const auto length=u32(at+3);
                if(at+7+length>p.size()) return std::nullopt;
                out.assign(reinterpret_cast<const char*>(p.data())+at+7,length);
                return at+7+length;
            };
            for(std::size_t at=0;at+3<p.size();++at) {
                std::string name;
                const auto after=tag_string(at,0x20,name);
                if(!after || name!=parameter) continue;
                if(*after+7>p.size() || p[*after]!=0xFE || p[*after+1]!=0x02 || p[*after+2]!=0x21 || u32(*after+3)!=8) return std::nullopt;
                std::string value;
                if(tag_string(*after+7,0x3E,value)) return value;
                return std::nullopt;
            }
        } catch(const std::exception&) {}
        return std::nullopt;
    }
    void device(const Record& location,const std::string& verb,const Record& arguments,const Command& command) {
        if(location.fields()<2) {
            // DEVICEMANAGER::command 00595E30 with no device number. GET_BUILT_IN lists the device plugins (plugin types 10 and 11) loaded
            // in the engine as " BUILT_IN*DEVICE*<name>" each; this engine hosts the two the units use (I2AudioControl, DataDevice), not
            // the full plugin directory.
            if(verb=="GET_MAX_NUMBER") {answer("10");return;}
            if(verb=="GET_BUILT_IN") {
                // the device plugins (types 10 / 11) in name order, as stock lists the unit's (integ/runs/hwcfg-viz: Accom_Axess DataDevice I2AudioControl QT_Render_Device
                // Render_Disk_Device VizRemotingService): the catalog's registrations of those types, the two hosted ones, and the plugin files of the unit's plugin
                // directory that register through the C++ plugin interface rather than evRegisterPlugin (DataDevice, VizRemotingService; not in the catalog)
                std::set<std::string> names{"I2AudioControl","DataDevice"};
                if(have_plugin_registry) for(const auto& plugin:plugin_registry.all()) if(plugin.type==10 || plugin.type==11) names.insert(plugin.name);
                std::error_code ec;
                for(const char* file:{"DataDevice","VizRemotingService"})
                    if(std::filesystem::exists(options.pool.parent_path()/"plugin"/(std::string(file)+".evp"),ec)) names.insert(file);
                std::string text;
                for(const auto& name:names) text+=" BUILT_IN*DEVICE*"+name;
                answer(text);return;
            }
            fail("DEVICE needs command GET_BUILT_IN");return;
        }
        if(location[2]=="DATA") {
            if(verb!="GET") {fail("DEVICE*DATA needs command GET");return;}
            std::string text;
            for(long index=1;index<=10;++index) text+=device_data(index);
            answer(text);return;
        }
        long number=atoi_prefix(location[2]);
        if(number<1 || number>10) {
            // DEVICEMANAGER::command 00595E30: a field outside 1 .. 10 names a device by "$<name>" (DEVICE_PLUGIN::get_name 00593DE0 of each slot: the plugin's
            // string parameter "name" when it has one, else Plugin::name; the same string get_device_data 005959E0 answers first, which device_plugin_name holds),
            // else "LOCATION Devicenumber must be between 1 and 10"
            number=0;
            if(!location[2].empty() && location[2][0]=='$')
                for(long n=1;n<=10;++n) if(!device_plugin_name(n).empty() && device_plugin_name(n)==location[2].substr(1)) {number=n;break;}
            if(number==0) {fail("LOCATION Devicenumber must be between 1 and 10");return;}
        }
        if(location.fields()==3 && location[3]=="DATA" && verb=="GET" && number>=1 && number<=10) {answer(device_data(number));return;}
        const std::string plugin=device_plugin_name(number);
        if(location.fields()==3 && (location[3]=="NAME" || location[3]=="TYPE") && verb=="GET" && number>=1 && number<=10) {
            // DEVICE*n*NAME / TYPE GET: the plugin name of an active device, else "Inactive".
            answer(plugin.empty()?"Inactive":plugin);
            return;
        }
        if(number>=1 && number<=10 && location.fields()>=3 && location[3]=="TYPE") {
            // DEVICEMANAGER::command 00595E30 TYPE SET -> DEVICE_PLUGIN::Set_plugin 00594580: the old plugin is cleaned up, PluginHandler::get_device_plugin finds the new one
            // by name; none found leaves the device without a plugin (Inactive, location "").
            if(verb!="SET") {fail("DEVICE*DEVICE_NUMBER*TYPE needs command SET or GET");return;}
            const std::string& name=arguments[0];
            const bool hosted=name=="I2AudioControl" || name=="DataDevice";
            if(!hosted && plugin.empty()) return;                                              // an Inactive device stays Inactive
            if(!hosted) {deactivated_devices.insert(number);log.push_back("DEVICE*"+std::to_string(number)+" deactivated (no device plugin "+name+")");return;}
            pending("DEVICE*n*TYPE SET "+name+" (Set_plugin re-initialises or activates a device plugin)");return;
        }
        if(number>=1 && number<=10 && plugin.empty() && !(location.fields()>=3 && location[3]=="CHANNELS")) return;  // DEVICE_PLUGIN::command 00594950: no plugin, no answer
        if(number>=1 && number<=10 && location.fields()==4 && location[3]=="PARAMETER" && verb=="GET") {
            // Plugin::command PARAMETER <name> GET of the device plugin: the value DEVICE_PLUGIN::Load 00593400 read from the unit's device configuration
            // (data/device/Config-<n>, a Peak_Deviceconfig); string parameters only here
            if(const auto value=device_config_string(number,location[4])) {answer(*value);return;}
        }
        if(number==long(options.datapool_device) && !plugin.empty() && location[3]=="PARAMETER") {
            if(location[4]=="Data" && verb=="SET") {
                auto* data_pool=registry->get(-1);
                const auto writes=datapool::execute_data(*data_pool,command.arguments);
                log.push_back("DataPool Data SET: "+std::to_string(writes)+" scalar writes");
                return;
            }
            pending("DataPool device parameter "+location[4]+" "+verb);return;
        }
        if(number==long(options.audio_device) && !plugin.empty() && location[3]=="PARAMETER") {
            // I2AudioControl.evp PLUGIN_CHANGED_CALLBACK 10001360 / EXEC_ACTION 10001340.
            const auto& parameter=location[4];
            if(parameter=="PlayUntil" && verb=="SET") {ducker.play_until(command.arguments);return;}
            if(parameter=="CancelPlaylist" && verb=="SET") {ducker.cancel_playlist(command.arguments);return;}
            if(parameter=="Reset" && verb=="INVOKE") {ducker.reset();return;}
            pending("I2AudioControl parameter "+parameter+" "+verb);return;
        }
        if(location.fields()>=3 && location[3]=="PARAMETER") {pending("DEVICE*"+location[2]+" PARAMETER "+verb);return;}
        device_plugin_command(location,verb);
    }
    // DEVICE_PLUGIN::command 00594950 past PARAMETER, for a device with a plugin: an optional channel number, then INPOINT / OUTPOINT SET, CURRENT_CLIP, CLIP, or the
    // transport verbs, each a call of the plugin's PLUGIN_DEVICE_CMD (op codes: PLAY 3, STOP 2, CUE / SET_TIMECODE 12, SHUTTLE 8 / 10, GET_TIMECODE 17, CURRENT_CLIP 21 / 22,
    // CLIP 23 .. 26, CHECK_IMAGE_SIZE 35). The units' two device plugins answer 0 to all of them: DataDevice.evp's PLUGIN_DEVICE_CMD (100016C0) is `xor eax,eax; ret`,
    // I2AudioControl.evp's (10001050 -> 100019E0) handles only op codes 27 .. 67 and returns 0 for the rest (35 included). So: no clip, no timecode, nothing moves,
    // and CHECK_IMAGE_SIZE keeps the size asked for. A deck that answers these (a VTR / clip server plugin) is hardware no unit has.
    void device_plugin_command(const Record& location,const std::string& verb) {
        const auto whole=[&] {return current_command?current_command->arguments:std::string();};
        const auto words=[&] {std::size_t n=0;std::istringstream in(whole());std::string w;while(in>>w) ++n;return n;};
        std::size_t at=3;
        if(location.fields()>=at && !location[at].empty() && location[at][0]>='0' && location[at][0]<='9') ++at;   // the channel
        if(location.fields()>=at) {
            const std::string& word=location[at];
            if((word=="INPOINT" || word=="OUTPOINT") && verb=="SET") {
                if(words()!=1) fail(word+" SET needs timecode as parameter");
                return;
            }
            if(word=="CURRENT_CLIP") {
                if(verb=="GET") {answer("");return;}            // device_cmd 22 returns NULL: INFERRED an empty OTC_String
                if(verb=="SET") return;
                fail("DEVICE*DEVICE_NUMBER*CURRENT_CLIP needs command SET or GET");return;
            }
            if(word=="CLIP") {
                if(verb=="GET") answer("");                     // device_cmd 23: no first group
                else fail("DEVICE*DEVICE_NUMBER*CLIP needs command GET");
                return;
            }
        }
        if(verb=="CHECK_IMAGE_SIZE") {
            if(words()!=2) {fail("Command CHECK_IMAGE_SIZE needs Width and Height as arguments");return;}
            answer(whole());return;                             // device_cmd 35 returns 0: the arguments as they came
        }
        // PLAY_NODELAY, STOP_NODELAY, CUE_NODELAY, PLAY, STOP, CUE, SET_TIMECODE, FAST_FORWARD, FAST_REWIND, INC_FRAME, DEC_FRAME, PLAY_REVERSE, PREROLL, SHUTTLE: the
        // plugin's call, no answer; GET_TIMECODE: device_cmd 17 returns NULL, no answer; any other verb: no answer
    }

    // ---- PLAY (CVPlayList::command 470E50); see viz_playlist.cpp -----------------------------
    void play(const Record& location,const std::string& verb,const Record& arguments) {
        std::vector<std::string> sub,args;
        for(std::size_t i=2;i<=location.fields();++i) sub.push_back(location[i]);
        for(std::size_t i=1;i<=arguments.fields();++i) args.push_back(arguments[i]);
        const auto reply=playlist->command(sub,verb,args);
        switch(reply.kind) {
            case PlayReply::Kind::none: return;
            case PlayReply::Kind::answer: answer(reply.text);return;
            case PlayReply::Kind::error: fail(reply.text);return;
            case PlayReply::Kind::pending: pending(reply.text);return;
        }
    }

    // ---- PlayListHost ------------------------------------------------------------------------
    static Scene* as_scene(PlayScene scene) {return static_cast<Scene*>(scene);}
    PlayScene scene_for_location(const std::string& location) override {return load_scene(location);}
    bool scene_in_database(const std::string& location) override {
        const auto name=location.starts_with("/")?location.substr(1):location;
        std::error_code error;
        return find_scene(name) || std::filesystem::is_regular_file(scene_path(name),error);
    }
    PlayScene layer_scene(int layer) override {
        return layer>=0 && std::size_t(layer)<layer_count?layers[std::size_t(layer)]:nullptr;
    }
    void set_layer_scene(int layer,PlayScene scene) override {
        if(layer>=0 && std::size_t(layer)<layer_count) set_layer(std::size_t(layer),as_scene(scene),false);
    }
    void reference(PlayScene scene,int delta) override {
        auto* s=as_scene(scene);
        if(delta<0 && s->references==0) return; // OBJECTBASE reference_counter guard
        s->references+=delta;
    }
    void stage_show(PlayScene scene,double seconds) override {
        auto& instance=*as_scene(scene)->instance;
        for(std::size_t d=0;d<instance.directors().size();++d) instance.show_director(d,seconds);
        instance.set_stage_changed(); // AN_STAGE::Show_animation 45CF40
    }
    void stage_start(PlayScene scene,bool use_stops) override {
        auto* s=as_scene(scene);
        auto& instance=*s->instance;
        if(!use_stops)
            for(const auto& director:instance.directors())
                if(!director.events.empty()) {
                    log.push_back("PLAY: "+s->location+": Start_animation(use_stops=false) does not bypass its stop events in Videlicet");
                    break;
                }
        s->directors->set_retrace(retrace);
        for(std::size_t d=0;d<instance.directors().size();++d) instance.start_director(d,retrace);
        instance.set_stage_changed(); // AN_STAGE::Start_animation 45D030
    }
    void stage_stop(PlayScene scene) override {
        auto& instance=*as_scene(scene)->instance;
        for(std::size_t d=0;d<instance.directors().size();++d) instance.stop_director(d);
        instance.set_stage_changed(); // AN_STAGE::Stop_animation 45D170
    }
    // The stage's own duration record (AN_STAGE::Load) is not parsed, so an
    // inactive duration is assumed: get_duration_end falls to get_animation_end.
    double stage_duration_end(PlayScene scene) override {return as_scene(scene)->instance->stage_animation_end();}
    // Scaling authored keys by f and playing them in real time equals playing the
    // authored keys at 1/f of the field period.
    void stage_time_scale(PlayScene scene,double factor) override {
        if(!(factor>0) || !std::isfinite(factor)) {log.push_back("PLAY: invalid transition time scale");return;}
        as_scene(scene)->instance->configure_playback(1.0/field_rate()/factor);
    }
    bool dynamic_scene_image(const std::string& location) override {
        if(!location.starts_with("IMAGE*")) return false;
        try {
            const auto file=peak::load(options.pool/"image"/(location.substr(6)+".peak"));
            return file.header.kind=="Peak_Image" && scene::read_subscene_image(peak::parse_tags(file.payload)).has_value();
        } catch(const std::exception&) {return false;}
    }
    std::uint32_t retrace_count() override {return retrace;}
    // (int)Get_Vertical_Phase: the retrace rate, i.e. the field rate on the i2.
    int refresh_rate() override {return static_cast<int>(field_rate());}
    void print(const std::string& message) override {log.push_back("PLAY: "+message);}

    // ---- per field ------------------------------------------------------------------------------
    // Sound actors animate with the scenes that render (the layers). The
    // I2AudioControl cycle then sets the live-input level, and one field of
    // 48 kHz program audio is mixed.
    void mix_audio(std::uint32_t timecode) {
        std::vector<Scene*> on_air;
        for(auto* scene:layers) if(scene && std::find(on_air.begin(),on_air.end(),scene)==on_air.end()) on_air.push_back(scene);
        for(auto* scene:on_air) {
            auto& instance=*scene->instance;
            for(auto& sound:scene->sounds) {
                try {
                    const auto local=instance.playback(sound.director).pose_time()-instance.directors()[sound.director].start;
                    if(sound.reset) {sound.track->reset(local,mixer);sound.reset=false;}
                    sound.track->animate(local,mixer);
                } catch(const std::exception& e) {log.push_back("scene "+scene->location+": SOUND: "+e.what());}
            }
        }
        // api__get_time_code: the reference setup has no timecode card (0 = none).
        mixer.set_input_gain(ducker.cycle(timecode?std::optional<std::uint32_t>(timecode):std::nullopt)/100.0f);
        audio_carry+=double(audio::output_rate)/field_rate();
        const auto frames=static_cast<std::size_t>(audio_carry);
        audio_carry-=double(frames);
        audio_block.assign(frames*2,0.0f);
        mixer.mix(audio_block.data(),frames);
        for(auto& message:mixer.take_messages()) log.push_back(message);
        if(options.audio_sink && frames) options.audio_sink(audio_block.data(),frames);
    }
    // VIDELICET_SLOW_FIELD_TRACE=<ms> (see Engine::field): a scope that logs
    // itself when it takes longer; free when the trace is off.
    static double slow_field_threshold() {
        static const double value=[]{const char* v=std::getenv("VIDELICET_SLOW_FIELD_TRACE");return v?std::atof(v):-1.0;}();
        return value;
    }
    struct SlowScope {
        Impl& engine;std::string name;std::chrono::steady_clock::time_point start;bool on;
        SlowScope(Impl& e,std::string n):engine(e),on(slow_field_threshold()>=0) {if(on) {name=std::move(n);start=std::chrono::steady_clock::now();}}
        ~SlowScope() {
            if(!on) return;
            const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            if(ms>=slow_field_threshold()) engine.log.push_back("slow field "+std::to_string(engine.retrace)+":   "+name+" "+std::to_string(ms)+" ms");
        }
    };
    void advance(std::uint64_t accurate,std::uint32_t timecode) {
        // Check_Command 555661: CVPlayList::perField after this field's command,
        // before the renderer update that animates and draws.
        {SlowScope scope(*this,"playlist");playlist->field();}
        for(auto& scene:pool) {
            try {
                scene->directors->set_retrace(retrace);
                {SlowScope scope(*this,"tick "+scene->location);scene->instance->tick(retrace);}
                // Azul loops replace the scene instances to refresh their weather.
                // Keep only the framing director at its authored open pause. The
                // Looping director still advances the radar and forecast panels.
                static const bool continuous_azul=std::getenv("VIDELICET_AZUL_LOOP")!=nullptr;
                if(continuous_azul && (scene.get()==layers[6] || scene.get()==layers[7]) &&
                   (scene->location.find("Azul/SideBar_top/")!=std::string::npos ||
                    scene->location.find("Azul/SideBar_radar/")!=std::string::npos)) {
                    auto& inst=*scene->instance;
                    const auto& dirs=inst.directors();
                    if(!dirs.empty() && dirs[0].name=="Default" && dirs[0].events.size()==1) {
                        const double open=dirs[0].events.front().time;
                        if(open>0 && std::abs(inst.playback(0).pose_time()-open)>0.0001)
                            inst.show_director(0,open);
                    }
                }
                run_fired_actions(*scene);
                run_push_buttons(*scene,false);
                if(scene->view_playing && scene->view) {
                    // the editors' stage playback (editor_playback): the render model advances one field at a time like the program model and is drawn again
                    scene->view->tick(retrace);
                    run_view_fired_actions(*scene);
                    if(scene->view) run_push_buttons(*scene,true);
                    if(scene->view) {
                        if(scene->edit) write_editor_live_pose(*scene->edit,*scene->view);  // A5b
                        bool any=false;
                        for(std::size_t d=0;d<scene->view->directors().size();++d) {
                            scene->view_shown[d]=scene->view->playback(d).timeline();
                            any=any||scene->view->playback(d).active();
                        }
                        scene->view_playing=any;
                        ++scene->view_pose_stamp;
                    }
                }
                if(scene->view && (scene->view_data || !scene->view_scrollers.empty())) {
                    // The editor view's data plugins (DataText, DataImage, Data3DObject, ControlDPObject, ...) and Scroller geometry plugins
                    // run on the edited scene's render model, as the program model's do on `instance` below.
                    const auto now=options.wall_clock?options.wall_clock():std::chrono::system_clock::now();
                    if(scene->view_data) scene->view_data->begin_field(now);
                    std::map<std::size_t,runtime::scroller::Session*> view_scroller_at;
                    for(auto& session:scene->view_scrollers) view_scroller_at[session->container()]=session.get();
                    for(const auto& step:runtime::per_field_order(*scene->view)) {
                        if(!step.plugin) {
                            if(const auto found=view_scroller_at.find(step.container);found!=view_scroller_at.end()) {
                                try {found->second->field();}
                                catch(const std::exception& e) {log.push_back("scene "+scene->location+" editor view: Scroller: "+e.what());}
                            }
                            continue;
                        }
                        if(scene->view_data) try {scene->view_data->field_plugin(*step.plugin);}
                        catch(const std::exception& e) {log.push_back("scene "+scene->location+" editor view: "+e.what());}
                    }
                    if(scene->view_data) scene->view_data->end_field();
                    if(!scene->view_scrollers.empty()) {
                        ++scene->view_pose_stamp;  // the live Scroller copies change the edited view every field
                        if(scene->view_data) scene->view_data->register_new_plugins();
                    }
                }
            } catch(const std::exception& e) {
                log.push_back("scene "+scene->location+": "+e.what());
            }
            // PLUGIN_EXEC_PER_FIELD, after animation, in the original's tree walk (runtime::per_field_order:
            // calculate_zsort 62FF40 -> SCENE::update_local_data 641070 -> CONTAINER::calculate_local_data
            // 58E8E0): scene plugins, then per container its geometry plugin (Scroller) before its function
            // plugins (data plugins, trackers, I2Scroller, imageClip, ImageLink, Magnify) in list order.
            {
                SlowScope field_scope(*this,"per-field plugins "+scene->location);
                std::map<std::size_t,runtime::scroller::Session*> scroller_at;
                for(auto& session:scene->scrollers) scroller_at[session->container()]=session.get();
                std::map<std::size_t,std::function<void()>> function_at;
                const auto add=[&](std::size_t plugin,const char* name,auto run) {
                    function_at[plugin]=[this,scene=scene.get(),name,run] {
                        try {run();}
                        catch(const std::exception& e) {log.push_back("scene "+scene->location+": "+name+": "+e.what());}
                    };
                };
                for(auto& session:scene->i2_scrollers) add(session->plugin(),"I2Scroller",[s=session.get()]{s->field();});
                for(auto& session:scene->image_clips) add(session->plugin(),"imageClip",[this,s=session.get()]{s->field(retrace);});
                for(auto& session:scene->image_links) add(session->plugin(),"ImageLink",[this,s=session.get()]{s->field(&log);});
                for(auto& session:scene->magnifiers) add(session->plugin(),"Magnify",[this,s=session.get()]{s->field(&log);});
                const auto now=options.wall_clock?options.wall_clock():std::chrono::system_clock::now();
                if(scene->data) scene->data->begin_field(now);
                for(const auto& step:runtime::per_field_order(*scene->instance)) {
                    if(!step.plugin) {
                        if(const auto found=scroller_at.find(step.container);found!=scroller_at.end()) {
                            try {found->second->field();}
                            catch(const std::exception& e) {log.push_back("scene "+scene->location+": Scroller: "+e.what());}
                        }
                        continue;
                    }
                    if(const auto found=function_at.find(*step.plugin);found!=function_at.end()) found->second();
                    else if(scene->data) {
                        try {scene->data->field_plugin(*step.plugin);}
                        catch(const std::exception& e) {log.push_back("scene "+scene->location+": "+e.what());}
                    }
                }
                if(scene->data) scene->data->end_field();
                if(!scene->scrollers.empty() && scene->data) scene->data->register_new_plugins();
            }
            // ShowTimeCode.evp PLUGIN_EXEC_PER_FIELD 100010D0: when its own container has a
            // geometry, api__get_time_code_char 5E89E0 (Global::IntTimeToChar of
            // Get_current_time_code, the clock the T-scheduled commands use) is written
            // to the geometry's Text plugin parameter "text" (PLUGIN_PARAMETER("Text","text")).
            try {runtime::update_show_time_code(*scene->instance,frames_to_timecode(timecode));}
            catch(const std::exception& e) {log.push_back("scene "+scene->location+": ShowTimeCode: "+e.what());}
            // ImageLink 100011DC and Magnify 10001177 PLUGIN_EXEC_PER_FIELD (docs/IMAGE_LINK.md,
            // docs/MAGNIFY.md) run in the per-field walk above, so a link feeds a Magnify after it.
        }
        {SlowScope scope(*this,"audio");mix_audio(timecode);}
        char text[96];
        // CommandFeedBack::sendFrameNumber 548CB0: "FN %d %d %I64u %d" (frame, ring delay, time, wait).
        std::snprintf(text,sizeof text,"FN %d %d %llu %d",static_cast<int>(retrace),0,static_cast<unsigned long long>(accurate),0);
        feedback("FN",text);
    }
};

Engine::Engine(EngineOptions options):impl_(std::make_unique<Impl>(std::move(options))) {}
Engine::~Engine()=default;

void Engine::queue(std::uint64_t connection,std::string command,std::uint32_t client_address) {
    impl_->incoming.push_back({connection,std::move(command),client_address});
}
double Engine::field_rate() const {return impl_->field_rate();}
void Engine::field(std::uint32_t timecode,std::uint64_t accurate) {
    auto& d=*impl_;
    // Get_Vertical_Retrace_Counter 664B20: the TSii VITC frame count on air (VideoOutStar::WaitForNextField 725B10), else one per field.
    if(d.options.retrace_from_timecode) d.retrace=timecode;
    else ++d.retrace;
    // VIDELICET_SLOW_FIELD_TRACE=<ms>: log the part of a field that took longer.
    const double slow_ms=Engine::Impl::slow_field_threshold();
    using Clock=std::chrono::steady_clock;
    auto mark=Clock::now();
    const auto lap=[&](const char* part,const std::string& detail) {
        if(slow_ms<0) return;
        const auto now=Clock::now();
        const double ms=std::chrono::duration<double,std::milli>(now-mark).count();
        mark=now;
        if(ms>=slow_ms) d.log.push_back("slow field "+std::to_string(d.retrace)+": "+part+" "+std::to_string(ms)+" ms "+detail.substr(0,160));
    };
    d.finish_background_loads();
    lap("finish_background_loads","");
    d.run_background_load();
    lap("run_background_load","");
    // Check_Command 554F30: one timed or ext_queue command per field; the GUI queue is read in the same field unless that command went through
    // Process_Command in control mode (command_type 1 skips LABEL_49's GUI read).
    bool control_mode_command=false;
    // Execute every timed command due for this field: the controller queues
    // clear + STAGE SHOW + REND SET_OBJECT_ONCE + STAGE START at the same
    // timestamp for product and loop boundaries; running one per field turned
    // that batch into visible blank/rebuild fields.
    bool had_timed=false;
    while(auto timed=d.due(timecode,accurate)) {
        control_mode_command=d.read_ext_command || control_mode_command;
        d.check(*timed,Impl::Origin::timed,0x0100007Fu,timecode);
        lap("timed command",*timed);
        had_timed=true;
        if(control_mode_command) break;
    }
    if(!had_timed && !d.incoming.empty()) {
        auto next=std::move(d.incoming.front());d.incoming.pop_front();
        control_mode_command=d.read_ext_command;
        if(auto reply=d.check(next.command,Impl::Origin::tcp,next.address,timecode))
            d.replies.push_back({next.connection,*reply+std::string(1,'\0')});
        lap("queued command",next.command);
    }
    if(!control_mode_command && !d.gui_incoming.empty()) {
        auto command=std::move(d.gui_incoming.front());d.gui_incoming.pop_front();
        if(auto reply=d.check(command,Impl::Origin::gui,0x0100007Fu,timecode)) d.gui_outgoing.push_back(*reply);
        lap("gui command",command);
    }
    d.advance(accurate,timecode);
    lap("advance","");
    // Data-bound image references (e.g. ControlDPObject input SET or DataImage
    // updates) can replace a scene's texture image after load; decode those on
    // the worker before the scene reaches an on-air field.
    for(auto& scene:d.pool) if(scene && scene->instance) {
        for(std::size_t i=0;i<scene->instance->source().containers.size();++i) {
            const auto& ref=scene->instance->texture_image(i);
            if(ref.rfind("IMAGE*",0)==0 && d.prefetched_image_refs.insert(ref).second)
                render::prefetch_image_async(d.options.pool,ref);
        }
    }
}
void Engine::queue_gui(std::string command) {impl_->gui_incoming.push_back(std::move(command));}
std::vector<std::string> Engine::take_gui_messages() {return std::exchange(impl_->gui_outgoing,{});}
std::vector<Reply> Engine::take_replies() {return std::exchange(impl_->replies,{});}
std::vector<Datagram> Engine::take_datagrams() {return std::exchange(impl_->datagrams,{});}
std::vector<std::string> Engine::take_log() {return std::exchange(impl_->log,{});}
std::optional<std::string> Engine::execute(std::string_view command,std::uint32_t timecode,std::uint32_t address) {
    return impl_->check(std::string(command),Impl::Origin::tcp,address,timecode);
}
void Engine::complete_background_loads() {
    while(!impl_->background_todo.empty()) impl_->run_background_load();
    impl_->finish_background_loads(true);
}
render::Image Engine::snapshot(unsigned width,unsigned height) {return impl_->snapshot(width,height);}
void Engine::read_program_slot(unsigned width,unsigned height,std::uint8_t* destination) {impl_->program_frame(width,height,true).read_slot_order(destination);}
std::vector<Engine::EditorFrame> Engine::redraw_editors() {return impl_->redraw_editors();}
bool Engine::editor_input(std::uintptr_t window,const viewport::Event& event) {return impl_->editor_input(window,event);}
std::vector<std::uint8_t> Engine::edited_scene_payload(const std::string& scene_location) const {return impl_->edited_payload(scene_location);}
std::optional<Engine::IconImage> Engine::icon_for_request(const std::string& request) const {return impl_->icon_for_request(request);}
bool Engine::present(void* window,unsigned width,unsigned height) {return impl_->present(window,width,height);}
const Engine::FrameProfile& Engine::last_frame_profile() const {return impl_->frame_profile;}
std::string Engine::on_air_summary() const {return impl_->on_air_summary();}
bool Engine::exit_requested() const {return impl_->exit;}
std::uint32_t Engine::field_counter() const {return impl_->retrace;}
float Engine::input_level() const {return impl_->ducker.level();}

std::string task_action_error(const std::string& command,int error_number) {
    switch(error_number) {
        case 2: return "\nCommand interpreter cannot be found.";
        case 7: return "\nArgument list (which is system-dependent) is too big.";
        case 8: return "\nCommand-interpreter file has invalid format and is not executable.";
        case 12: return "\nNot enough memory is available to execute command";
        default: return "Could not execute ACTION <"+command+">";
    }
}
void run_task_action(const std::string& command,std::function<void(const std::string&)> report) {
    if(command.empty()) return;
    std::thread([command,report=std::move(report)] {
        errno=0;
        if(std::system(command.c_str())==-1 && report) report(task_action_error(command,errno));
    }).detach();
}
} // namespace videlicet::viz
