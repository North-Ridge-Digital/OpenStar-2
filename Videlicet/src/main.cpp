#include "videlicet/cmr_licence.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/system_time.hpp"
#include "videlicet/session.hpp"
#include "videlicet/render.hpp"
#include "videlicet/map_labels.hpp"
#include "videlicet/viz_engine.hpp"
#include "videlicet/data_census.hpp"
#include "videlicet/plugin_census.hpp"
#include "videlicet/scroller.hpp"
#include "videlicet/scroller_data.hpp"
#include "videlicet/image_clip_session.hpp"
#include "videlicet/image_link.hpp"
#include "videlicet/magnify.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/datapool_registry.hpp"
#include "videlicet/director_trigger.hpp"
#include "videlicet/audio.hpp"
#include "videlicet/audio_output.hpp"
#include "videlicet/narration.hpp"
#include "videlicet/viz_config.hpp"
#include "videlicet/cfg_data.hpp"
#include "videlicet/cwm_basemap.hpp"
#include "videlicet/geometry_pool.hpp"

#include <filesystem>
#include <iostream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <string_view>
#include <map>
#include <set>
#include <algorithm>
#include <vector>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cctype>
#include <memory>

namespace {

std::filesystem::path datapool_config_directory; // --datapool-config; empty: beside the pool.
videlicet::runtime::image_clip::PathAliases image_clip_aliases; // --path-alias FROM=TO (render, render-sequence).

// Offline counterpart of a scene freshly loaded by `videlicet serve`
// (viz::Engine load_scene): the same DataPool session, Scroller.evp sessions
// with the same DataPool hooks, then one field per 1/59.94 s. There is no
// command engine offline, so Scroller element commands are only reported.
class OfflineScene {
public:
    OfflineScene(videlicet::runtime::Instance& instance,std::filesystem::path pool,unsigned width,unsigned height)
        :instance_(instance),pool_(std::move(pool)),width_(width),height_(height),directors_(instance) {
        namespace sc=videlicet::runtime::scroller;
        namespace dp=videlicet::datapool;
        // viz::Engine loads DataPool schemas from the *.dp files beside the pool.
        dp::Schemas schemas;
        std::error_code error;
        const auto schema_directory=datapool_config_directory.empty()?pool_.parent_path():datapool_config_directory;
        for(const auto& entry:std::filesystem::directory_iterator(schema_directory,error)) {
            if(!dp::is_type_file(entry.path())) continue;
            std::ifstream in(entry.path(),std::ios::binary);std::ostringstream text;text<<in.rdbuf();  // readTypesTable 1000AB60: _open(_O_BINARY), CR kept
            schemas.load(text.str());
        }
        registry_=std::make_shared<dp::PoolRegistry>(false,schemas);
        // The engine's step: CONFIGURATION_DATA::Set_Output 005661C0 derives VID_refresh_rate from VIZ.cfg's output_system
        // (USER_DEFINED 720 480 29.970001 on the SD units, 1080P_2997_SMPTE274 on i2HD / i2xD: 1/29.97 s both); see
        // docs/ENGINE_FIELD_RATE.md. Without a VIZ.cfg beside the pool, 59.94.
        if(const auto rate=videlicet::cfg::output_field_rate(pool_.parent_path()/"VIZ.cfg")) field_rate=*rate;
        if(const char* forced=std::getenv("VIDELICET_DIAG_FIELD_RATE")) field_rate=std::atof(forced);  // A/B diagnostic only
        instance_.set_field_period(1.0/field_rate);
        // ConvertCase queries MAIN*CONFIGURATION*FONT_CODE; offline that is VIZ.cfg's font_code.
        std::shared_ptr<videlicet::runtime::ConvertCaseContext> case_context;
        if(const auto stored=videlicet::runtime::viz_cfg_value(pool_.parent_path(),"font_code"))
            if(const auto token=videlicet::runtime::font_code_token(*stored))
                case_context=std::make_shared<videlicet::runtime::ConvertCaseContext>([code=*token]{return code;});
        // CONTAINER::Load 578FF0 case 0x309: a container's pooled geometry is part of the loaded scene.
        for(const auto& line:videlicet::runtime::apply_pool_geometry_references(instance_,geometry_pool_)) warn("WARNING GEOM "+line);
        try {
            // Diagnostic (tests/recon/preview_compare.py --variants nodata): render the saved
            // scene state without load-time data, which is what the editor serialises into
            // <scene>_ScenePreview.jpg at PLUGIN_SAVE. Never set on air or in replays.
            if(std::getenv("VIDELICET_DIAG_NO_OFFLINE_DATA")) throw std::runtime_error("diagnostic: offline data session disabled");
            data_=std::make_unique<dp::LocalDataSession>(
                instance,dp::Schemas{},1.0/field_rate,true,
                [this](const videlicet::runtime::DirectorTriggerRequest& r) {directors_.dispatch(r);},
                case_context,dp::PoolSelection{registry_,-1});
            for(const auto plugin:data_->unsupported_plugins())
                warn("WARNING data plugin "+instance.source().function_plugins[plugin].name+" not reconstructed");
            // Same per-field tracker feedback as viz::Engine: a layout-only pass.
            data_->set_container_command([this](std::size_t container,const std::string& command) {
                // Data3DObject's "#id*GEOM SET GEOM*<location>" runs the engine's
                // CONTAINER GEOM SET (57B9D0); nothing else executes offline.
                if(command.starts_with("GEOM SET ")) {
                    try {
                        const auto error=videlicet::runtime::set_container_geometry(instance_,geometry_pool_,container,command.substr(9));
                        if(!error.empty()) warn("#<"+instance_.source().containers.at(container).name+">*"+command+": "+error);
                    } catch(const std::exception& e) {
                        warn("#<"+instance_.source().containers.at(container).name+">*"+command+": "+e.what());
                    }
                    return;
                }
                warn("offline render does not execute: #<"+instance_.source().containers.at(container).name+">*"+command);
            });
            // Measurement needs sizes, not pixels: reuse one decoded-asset snapshot.
            data_->set_measure([this,assets=std::make_shared<videlicet::render::FrameResources::DecodedAssets>()]
                               (const std::vector<std::size_t>& containers) {
                videlicet::render::FrameSelection selection;
                selection.measure=containers;selection.readback=false;selection.measure_only=true;
                videlicet::render::FrameResources resources;resources.decoded_assets=assets;
                auto result=measure_.render(instance_,pool_,width_,height_,0,selection,resources);
                return dp::FieldMeasurements{std::move(result.measured),std::move(result.measured_parameters),std::move(result.measured_visibility)};
            });
        } catch(const std::exception& e) {
            warn(std::string("WARNING DataPool session: ")+e.what());
        }
        for(const auto container:sc::containers(instance)) {
            sc::Hooks hooks;
            hooks.bounds=[this](std::size_t index)->std::optional<std::array<float,6>> {
                videlicet::render::FrameSelection selection;selection.measure={index};selection.readback=false;
                const auto result=measure_.render(instance_,pool_,width_,height_,0,selection);
                if(const auto it=result.measured.find(index);it!=result.measured.end()) return it->second;
                return std::nullopt;
            };
            hooks.execute=[this](const std::string& command) {warn("scroller: offline render does not execute: "+command);};
            hooks.log=[this](const std::string& message) {warn(message.ends_with('\n')?message.substr(0,message.size()-1):message);};
            if(data_) sc::attach_data_session(hooks,instance,*data_,[this](const std::string& message) {warn(message);});
            try {sessions_.push_back(std::make_unique<sc::Session>(instance,container,std::move(hooks)));}
            catch(const std::exception& e) {warn(std::string("WARNING Scroller init: ")+e.what());}
        }
        // PLUGIN_LOAD 1000BD50: every imageClip loads with its saved parameters.
        for(const auto plugin:videlicet::runtime::image_clip::plugins(instance)) {
            videlicet::runtime::image_clip::SessionHooks hooks;
            hooks.convert_path=[](std::string_view path) {
                return videlicet::runtime::image_clip::apply_path_aliases(path,image_clip_aliases).string();
            };
            hooks.log=[this](const std::string& message) {warn(message);};
            try {
                clips_.push_back(std::make_unique<videlicet::runtime::image_clip::Session>(instance,plugin,std::move(hooks)));
                clip_plugins_.push_back(plugin);
                clips_.back()->load();
            } catch(const std::exception& e) {warn(std::string("WARNING imageClip load: ")+e.what());}
        }
        for(const auto plugin:videlicet::runtime::image_link::plugins(instance))
            links_.push_back(std::make_unique<videlicet::runtime::image_link::Session>(instance,plugin));
        for(const auto plugin:videlicet::runtime::magnify::plugins(instance))
            magnifiers_.push_back(std::make_unique<videlicet::runtime::magnify::Session>(instance,plugin));
        if(data_) data_->register_new_plugins();
    }
    // One engine field each: DataPool per-frame work, then Scroller fields
    // (viz::Engine advance order).
    void run_until(double seconds) {
        const auto target=videlicet::runtime::scroller::fields_at(seconds,field_rate);
        const auto started=done_;
        for(;done_<target;++done_) {
            if(data_) {
                directors_.set_retrace(static_cast<std::uint32_t>(done_+1));
                try {data_->per_frame();} catch(const std::exception& e) {warn(std::string("DataPool: ")+e.what());}
            }
            for(auto& session:sessions_) {
                try {session->field();} catch(const std::exception& e) {warn(std::string("Scroller: ")+e.what());}
            }
            if(!sessions_.empty() && data_) data_->register_new_plugins();
            for(std::size_t k=0;k<clips_.size();++k) {
                // The engine hands a plugin the animated value of every field (a clip whose animPos has left its frames keeps showing the last frame it displayed,
                // imageClip 10006F50 mode 3: -1 selects nothing); the render seeks the stage once, so give the clip each field's value here.
                try {instance_.sample_function_plugin(clip_plugins_[k],std::min(seconds,double(done_+1)/field_rate));}
                catch(const std::exception& e) {warn(std::string("imageClip: ")+e.what());}
                try {clips_[k]->field(static_cast<std::uint32_t>(done_+1));}
                catch(const std::exception& e) {warn(std::string("imageClip: ")+e.what());}
            }
            link_field();
        }
        // The frame drawn at the requested time follows at least one field's
        // PLUGIN_EXEC_PER_FIELD; ImageLink's copy is idempotent, so a render
        // at time 0 (no whole field elapsed) still sees the linked images.
        if(target==started) link_field();
        if(target>started) for(const auto plugin:clip_plugins_) instance_.sample_function_plugin(plugin,seconds); // the pose of the requested time again
        for(const auto& diagnostic:directors_.diagnostics()) warn("DirectorTrigger: "+diagnostic);
    }
private:
    videlicet::runtime::Instance& instance_;
    std::filesystem::path pool_;
    double field_rate=60000.0/1001.0;
    videlicet::runtime::GeometryPool geometry_pool_{pool_};
    unsigned width_,height_;
    videlicet::runtime::DirectorCommandContext directors_;
    std::shared_ptr<videlicet::datapool::PoolRegistry> registry_;
    std::unique_ptr<videlicet::datapool::LocalDataSession> data_;
    videlicet::render::RenderSession measure_;
    std::vector<std::unique_ptr<videlicet::runtime::scroller::Session>> sessions_;
    std::vector<std::unique_ptr<videlicet::runtime::image_clip::Session>> clips_;
    std::vector<std::size_t> clip_plugins_;
    std::vector<std::unique_ptr<videlicet::runtime::image_link::Session>> links_;
    std::vector<std::unique_ptr<videlicet::runtime::magnify::Session>> magnifiers_;
    // ImageLink and Magnify per-field passes in function-plugin order.
    void link_field() {
        std::vector<std::string> log;
        std::size_t a=0,b=0;
        while(a<links_.size() || b<magnifiers_.size()) {
            const bool link=b==magnifiers_.size() || (a<links_.size() && links_[a]->plugin()<magnifiers_[b]->plugin());
            try {if(link) links_[a++]->field(&log);else magnifiers_[b++]->field(&log);}
            catch(const std::exception& e) {warn(std::string(link?"ImageLink: ":"Magnify: ")+e.what());}
        }
        for(const auto& line:log) warn(line);
    }
    std::set<std::string> warned_;
    std::uint64_t done_=0;
    void warn(const std::string& message) {if(warned_.insert(message).second) std::cerr<<message<<'\n';}
};

void usage() {
    std::cout << "Videlicet C++ engine (foundation build)\n"
                 "Usage:\n"
                 "  videlicet inspect <file.peak>\n"
                 "  videlicet inspect-scene <scene.peak>\n"
                 "  videlicet verify <corpus-directory>\n"
                 "  videlicet inventory <scene-directory>\n"
                 "  videlicet data-census <scene-directory> <pool-directory>  (data plugins a serve session cannot bind)\n"
                 "  videlicet plugin-census <scene-directory>  (every function plugin in the corpus: implemented / engine-inert / unhandled, with evidence)\n"
                 "  videlicet sample <file.peak> <seconds> [seconds ...]\n"
                 "  videlicet sample-stage <file.peak> <seconds> [seconds ...]\n"
                 "  videlicet console  (local diagnostic commands on stdin)\n"
                 "  videlicet render <scene.peak> <pool-directory> <output.png> [seconds]\n"
                 "  videlicet render-sequence <scene.peak> <pool-directory> <new-output-directory> <frames> <fps> [start-seconds]\n"
                 "    render/render-sequence: append --video <width> <height> <aspect> <default-key-mode> for progressive camera textures\n"
                 "      optionally followed by --preshaped-key <0|1> (defaults to preshaped_key in VIZ.cfg beside the pool directory; required for key mode 4 captures)\n"
                 "      and/or --samples <1|2|4|8|16> (engine context multisampling; default 8 as the on-air engine requests; needs the driver backend)\n"
                 "      and/or --key-output <rgb|multipass|separate|constant> (key output; rgb, the default, keeps alpha 1; framebuffer keeps the colour passes' accumulated alpha)\n"
                 "  videlicet serve <pool-directory> [--port <n>] [--local-timecode] [--wall-timecode] [--feedback-port <n>] [--tsii] [--bind-localhost] [--verbose] [--video <width> <height> <aspect> <default-key-mode>] [--samples <n>] [--window [monitor]]\n"
                 "      [--audio] [--audio-wav <capture.wav>] [--audio-input <live-input.wav>] [--path-alias FROM=TO]... [--delete-runtime-scenes]\n"
                 "    --delete-runtime-scenes: SCENE DELETE of <folder>/_runtime/<name> removes that file from the pool (the RenderController's runtime copies;\n"
                 "      use a scratch copy of the pool, never a unit's own data folder)\n"
                 "    --window: live program output every field it fits (fullscreen on a monitor index, else windowed)\n"
                 "    Viz 2.8 command server (TCP 6100 by default); see docs/VIZ_COMMAND_PROTOCOL.md\n"
                 "  videlicet render-audio <scene.peak> <pool-directory> <output.wav> <seconds> [start-seconds] [--path-alias FROM=TO]...\n"
                 "    stage SOUND tracks on the stage timeline, 48 kHz stereo; see docs/AUDIO_EVIDENCE.md\n"
                 "      [--narrate <observation|daypart|composite|headline>=<vocal code> --managed <...\\TWC\\i2\\Managed> --audio-root <...\\viz\\data\\audio>]\n"
                 "      [--narration-wav <phrase.wav>] [--narration-track <n>] [--narration-at <seconds>] [--narration-span <seconds>] [--narration-truncate]\n"
                 "    --narrate builds the unit's VocalLocal phrases for the code (docs/NARRATION_EVIDENCE.md), picks the variant that fits\n"
                 "    the span as VizI2Audio.ResolveAudioClip does, and keys it on the scene's SOUND track at the given director time\n"
                 "  videlicet narration plan|batch|inventory ...  (VocalLocal phrase assembly; run with no arguments for options)\n"
                 "  render, render-sequence and serve accept --maps <directory> (repeatable): CWMClient CMR\n"
                 "    basemaps are looked up there by file name when the scene's saved path is absent\n"
                 "  render, render-sequence, serve and data-census accept --datapool-config <directory>: DataPool\n"
                 "    *.dp type definitions to use instead of those beside the pool directory\n"
                 "  render, render-sequence and serve accept --path-alias FROM=TO (repeatable): imageClip lists and\n"
                 "    frames saved under an i2's C:\\Program Files\\TWC\\i2\\... are read from TO (see docs/IMAGE_CLIP_SESSION.md);\n"
                 "    VIDELICET_IMAGECLIP_TRACE=1 logs every displayed radar/satellite frame\n"
                 "  videlicet --help\n";
}

bool has_tags(const videlicet::peak::File& file) {
    return file.header.kind == "Peak_Scene" || file.header.kind == "Peak_Geom";
}

int inventory(const std::filesystem::path& root) {
    if(!std::filesystem::is_directory(root)) throw std::invalid_argument("inventory path is not a directory");
    struct Count {std::size_t instances=0,scenes=0;};
    std::map<std::pair<std::string,std::string>,Count> counts;
    std::size_t scenes=0,failures=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(root)) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        try {
            const auto file=videlicet::peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            const auto tags=videlicet::peak::parse_tags(file.payload);
            const auto scene=videlicet::scene::read(file,tags);
            ++scenes;
            std::set<std::pair<std::string,std::string>> seen;
            const auto count=[&](std::string category,std::string name) {
                const auto key=std::make_pair(category,name);
                ++counts[key].instances;seen.insert(key);
            };
            for(const auto& c:scene.containers) {
                if(c.geometry_kind) count("geometry-kind",std::to_string(*c.geometry_kind));
                for(const auto& name:c.plugin_names) count("geometry-plugin",name);
                if(c.material_lit) count("function","lit-material");
                if(c.cache_source_active) count("function","cache-source-0315");
                if(c.cache_target_active) count("function","cache-target-0316");
                if(c.texture_state) count("texture-mode",std::to_string(c.texture_state->type));
                for(const auto& channel:c.channels)
                    count("animation",channel.runtime_fed?"runtime-fed":"keyed-property-"+std::to_string(channel.property));
            }
            for(const auto& plugin:scene.function_plugins) {
                count("function-plugin",plugin.name);
                if(plugin.has_animation) count("function","animated-plugin-record");
            }
            // Raw registered names include geometry and function/effect plugins.
            // Keep this separate: counts are serialized records, not executions.
            for(const auto& node:tags.nodes) if(node.group==2 && node.subtype==0x1e) {
                std::string name(node.raw.begin(),node.raw.end());
                for(auto& c:name) if(c=='\t' || c=='\r' || c=='\n') c=' ';
                count("registered-plugin",name);
            }
            for(const auto& key:seen) ++counts[key].scenes;
        } catch(const std::exception& e) {++failures;std::cerr<<entry.path()<<": "<<e.what()<<'\n';}
    }
    if(!scenes && !failures) throw std::runtime_error("inventory contains no scenes");
    std::vector<std::pair<std::pair<std::string,std::string>,Count>> rows(counts.begin(),counts.end());
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b) {
        if(a.first.first!=b.first.first) return a.first.first<b.first.first;
        if(a.second.scenes!=b.second.scenes) return a.second.scenes>b.second.scenes;
        if(a.second.instances!=b.second.instances) return a.second.instances>b.second.instances;
        return a.first.second<b.first.second;
    });
    std::cout<<"category\tname\tinstances\tscenes\n";
    for(const auto& [key,n]:rows) std::cout<<key.first<<'\t'<<key.second<<'\t'<<n.instances<<'\t'<<n.scenes<<'\n';
    std::cerr<<"inventory scenes="<<scenes<<" failures="<<failures<<'\n';
    return failures?1:0;
}

int sample(int argc, char** argv) {
    const auto file = videlicet::peak::load(std::filesystem::path(argv[2]));
    videlicet::runtime::Instance instance(videlicet::scene::read(file, videlicet::peak::parse_tags(file.payload)));
    std::cout << std::setprecision(17);
    for (int arg = 3; arg < argc; ++arg) {
        std::size_t consumed = 0;
        const std::string text = argv[arg];
        const auto seconds = std::stod(text, &consumed);
        if (consumed != text.size()) throw std::invalid_argument("invalid sample time");
        if (std::string_view(argv[1]) == "sample-stage") instance.seek_stage(seconds);
        else instance.seek(seconds);
        for (std::size_t i = 0; i < instance.source().containers.size(); ++i) {
            for (const auto& channel : instance.source().containers[i].channels) {
                if (channel.keys.empty()) continue;
                const auto& pose = instance.pose()[i];
                std::optional<videlicet::scene::Vec3> value;
                switch (channel.property) {
                    case 1: value = pose.position; break;
                    case 2: value = pose.rotation; break;
                    case 3: value = pose.scaling; break;
                    case 4: value = pose.center; break;
                    // Preserve the diagnostic's six-column shape. Alpha is the
                    // evaluated local fraction, not authored percent or inherited opacity.
                    case 5: value = videlicet::scene::Vec3{pose.alpha.value_or(1.0f),0,0}; break;
                    default: throw std::invalid_argument("unsupported sampled property");
                }
                const auto xyz = value.value_or(videlicet::scene::Vec3{});
                std::cout << i << '\t' << unsigned(channel.property) << '\t' << seconds
                          << '\t' << xyz.x << '\t' << xyz.y << '\t' << xyz.z << '\n';
            }
        }
    }
    return 0;
}

int inspect(const std::filesystem::path& path,bool details=false) {
    const auto file = videlicet::peak::load(path);
    std::cout << "kind=" << file.header.kind << " type=" << file.header.type_id
              << " version=" << file.header.version << " flags=" << file.header.flags
              << " chunks=" << file.chunks.size()
              << " payload_bytes=" << file.payload.size();
    if (has_tags(file)) {
        const auto tree = videlicet::peak::parse_tags(file.payload);
        std::cout << " tag_nodes=" << tree.nodes.size() - 1
                  << " root_nodes=" << tree.nodes[0].children.size()
                  << " recovered_closes=" << tree.recovered_ancestor_closes
                  << " duplicate_closes=" << tree.recovered_duplicate_closes
                  << " orphan_child_closes=" << tree.recovered_orphan_child_closes;
        if (file.header.kind == "Peak_Scene") {
            const auto scene = videlicet::scene::read(file, tree);
            std::size_t channels = 0, keys = 0, runtime_fed = 0;
            for (const auto& container : scene.containers) {
                for (const auto& channel : container.channels) {
                    channels += !channel.runtime_fed;
                    runtime_fed += channel.runtime_fed;
                    keys += channel.keys.size();
                }
            }
            std::cout << " containers=" << scene.containers.size()
                      << " scene_roots=" << scene.roots.size()
                      << " timelines=" << scene.timelines.size()
                      << " channels=" << channels << " keys=" << keys
                      << " runtime_fed=" << runtime_fed;
            if (!scene.roots.empty()) {
                std::cout << " first_root=" << scene.containers[scene.roots[0]].name;
            }
            if(details) {
                std::cout << " zsort=0x" << std::hex << scene.zsort << std::dec << " depth_buffer=" << scene.depth_buffer_enabled
                          << " mask_invert=" << scene.mask_invert << " shadows=" << scene.enable_shadows
                          << " key_mode=" << (scene.key_mode?std::to_string(*scene.key_mode):"none")
                          << " background_image=" << scene.background_image_block << ':' << scene.background_image_active
                          << " background_animated=" << scene.background_animated << " background=";
                for(auto v:scene.background) std::cout << v << ',';
            }
            if(details) for(std::size_t i=0;i<scene.containers.size();++i) {
                const auto& c=scene.containers[i];
                std::cout << "\ncontainer=" << i << " name=" << c.name << " parent=";
                if(c.parent) std::cout << *c.parent;else std::cout << "none";
                std::cout << " geometry=" << (c.geometry_kind?std::to_string(*c.geometry_kind):"none") << " active=" << c.geometry_active
                          << " material=" << c.material_enabled << " lit=" << c.material_lit;
                if(c.color) {std::cout << " rgba=";for(auto v:*c.color) std::cout << v << ',';}
                if(c.material_reference) std::cout << " material_ref=" << *c.material_reference;
                for(const auto& ref:c.texture_refs) std::cout << " image=" << ref;
                if(c.text_state) std::cout << " font=" << c.text_state->font_reference
                    << " style=" << c.text_state->font_style << " shadow=" << c.text_state->drop_shadow;
                std::cout << " director=" << c.director_name.value_or("<inherited>");
                std::cout << " visible=" << c.visible << " alpha_active=" << c.alpha_active
                          << " alpha=" << c.transform.alpha.value_or(1);
                if(c.text_state) std::cout << " text_box=" << c.text_state->box_active;
                if(c.window_mask) std::cout << " window_mask=" << c.window_mask_active << ':'
                    << c.window_mask->x << ',' << c.window_mask->y << ',' << c.window_mask->width << ',' << c.window_mask->height
                    << " inherit=" << c.window_mask->inherit << " tracking=" << c.window_mask->tracking
                    << " animated=" << c.window_mask->animated;
                std::cout << " mask_source=" << c.cache_source_active << ':' << c.cache_source_layer.value_or(0)
                          << " mask_target=" << c.cache_target_active << ':' << c.cache_target_layer.value_or(0);
                for(const auto& plugin:c.plugin_names) std::cout << " geometry_plugin=" << plugin;
                for(const auto& [name,value]:c.geometry_parameters) std::cout << " " << name << '=' << value;
                for(const auto& [name,value]:c.geometry_strings) std::cout << " " << name << "=\"" << value << '"';
                for(const auto& channel:c.channels) {
                    std::cout << "\n  channel=" << unsigned(channel.property) << " runtime_fed=" << channel.runtime_fed;
                    for(const auto& key:channel.keys) {
                        std::cout << " key=" << key.time << ':';
                        for(auto v:key.value) std::cout << v << ',';
                    }
                }
            }
            if(details) for(const auto& plugin:scene.function_plugins) {
                std::cout << "\nfunction_plugin=" << plugin.name << " container=";
                if(plugin.container) std::cout << *plugin.container;else std::cout << "scene";
                for(const auto& p:plugin.parameters) {
                    std::cout << ' ' << p.name << '=';
                    std::visit([](const auto& v) {
                        using T=std::decay_t<decltype(v)>;
                        if constexpr(std::is_same_v<T,std::monostate>) std::cout << '?';
                        else if constexpr(std::is_same_v<T,std::string>) std::cout << '"' << v << '"';
                        else if constexpr(std::is_same_v<T,std::vector<std::uint8_t>>) std::cout << "<" << v.size() << " bytes>";
                        else std::cout << v;
                    },p.value);
                }
                for(const auto& lane:plugin.parameter_channels) {
                    std::cout << " channel(" << lane.name << " kind=" << unsigned(lane.kind)
                              << " keys=" << lane.channel.keys.size() << " loop=" << lane.channel.loop
                              << " swing=" << lane.channel.swing;
                    if(!lane.channel.keys.empty())
                        for(const auto* key:{&lane.channel.keys.front(),&lane.channel.keys.back()})
                            std::cout << ' ' << key->time << ':' << (key->value.empty()?0.0f:key->value.front());
                    std::cout << ')';
                }
            }
        }
    }
    std::cout << '\n';
    return 0;
}

int verify(const std::filesystem::path& root) {
    if (!std::filesystem::is_directory(root)) {
        throw std::runtime_error("corpus path is not a directory");
    }
    std::size_t files = 0, scenes = 0, geoms = 0, nodes = 0, failures = 0;
    std::size_t containers = 0, timelines = 0, channels = 0, keys = 0;
    std::size_t runtime_fed = 0;
    std::size_t recovered_closes = 0, duplicate_closes = 0;
    std::size_t orphan_child_closes = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
        ++files;
        try {
            const auto file = videlicet::peak::load(entry.path());
            if (has_tags(file)) {
                const auto tree = videlicet::peak::parse_tags(file.payload);
                nodes += tree.nodes.size() - 1;
                recovered_closes += tree.recovered_ancestor_closes;
                duplicate_closes += tree.recovered_duplicate_closes;
                orphan_child_closes += tree.recovered_orphan_child_closes;
                scenes += file.header.kind == "Peak_Scene";
                geoms += file.header.kind == "Peak_Geom";
                if (file.header.kind == "Peak_Scene") {
                    const auto scene = videlicet::scene::read(file, tree);
                    containers += scene.containers.size();
                    timelines += scene.timelines.size();
                    for (const auto& container : scene.containers) {
                        for (const auto& channel : container.channels) {
                            channels += !channel.runtime_fed;
                            runtime_fed += channel.runtime_fed;
                            keys += channel.keys.size();
                        }
                    }
                }
            }
        } catch (const std::exception& error) {
            ++failures;
            if (failures <= 20) {
                std::cerr << entry.path().string() << ": " << error.what() << '\n';
            }
        }
    }
    if (files == 0) throw std::runtime_error("corpus contains no .peak files");
    std::cout << "files=" << files << " scenes=" << scenes << " geoms=" << geoms
              << " tag_nodes=" << nodes << " containers=" << containers
              << " timelines=" << timelines << " channels=" << channels
              << " keys=" << keys << " runtime_fed=" << runtime_fed
              << " recovered_closes=" << recovered_closes
              << " duplicate_closes=" << duplicate_closes
              << " orphan_child_closes=" << orphan_child_closes
              << " failures=" << failures << '\n';
    return failures == 0 ? 0 : 1;
}

// The real engine reads renderoption preshaped_key from VIZ.cfg.
std::optional<bool> viz_cfg_preshaped_key(const std::filesystem::path& pool) {
    const auto value=videlicet::runtime::viz_cfg_value(pool.parent_path(),"preshaped_key");
    if(value && (*value=="0" || *value=="1")) return *value=="1";
    return std::nullopt;
}

// --key-output: which recovered key-capability profile the frames replay
// (FrameSelection::KeyOutput). rgb keeps the RGB diagnostic (alpha 1).
struct KeyChoice {videlicet::render::FrameSelection::KeyOutput profile=videlicet::render::FrameSelection::KeyOutput::disabled;bool keep_alpha=false;};
KeyChoice parse_key_output(std::string_view value) {
    using K=videlicet::render::FrameSelection::KeyOutput;
    if(value=="rgb") return {K::disabled,false};
    if(value=="framebuffer") return {K::disabled,true};
    if(value=="multipass") return {K::multipass_without_separate_blend,false};
    if(value=="separate") return {K::separate_blend,false};
    if(value=="constant") return {K::separate_blend_and_constant_alpha,false};
    throw std::invalid_argument("--key-output requires rgb, framebuffer, multipass, separate or constant");
}

unsigned parse_samples(std::string_view value) {
    if(value!="1" && value!="2" && value!="4" && value!="8" && value!="16")
        throw std::invalid_argument("--samples requires 1, 2, 4, 8 or 16");
    return unsigned(std::stoul(std::string(value)));
}

}  // namespace

std::pair<std::string,std::filesystem::path> parse_path_alias(std::string_view text) {
    const auto eq=text.find('=');
    if(eq==std::string_view::npos || eq==0) throw std::invalid_argument("--path-alias needs FROM=TO");
    return {std::string(text.substr(0,eq)),std::filesystem::path(std::string(text.substr(eq+1)))};
}

// Stage-timeline program audio (every director runs at stage time, as
// render/render-sequence seek_stage does), 48 kHz stereo WAVE.
int render_audio(int argc,char** argv) {
    if(argc<6) throw std::invalid_argument("render-audio <scene.peak> <pool-directory> <output.wav> <seconds> [start-seconds] [--path-alias FROM=TO]...");
    std::vector<std::pair<std::string,std::filesystem::path>> aliases;
    std::vector<std::string> positional;
    struct NarrationOptions {
        std::string request,wav;
        std::filesystem::path managed,audio_root;
        int track=1;double at=0,span=-1;bool truncate=false;
    } narration;
    for(int i=2;i<argc;++i) {
        const std::string_view arg=argv[i];
        const auto value=[&]()->std::string {
            if(i+1>=argc) throw std::invalid_argument("missing value for "+std::string(arg));
            return argv[++i];
        };
        if(arg=="--path-alias") aliases.push_back(parse_path_alias(value()));
        else if(arg=="--narrate") narration.request=value();
        else if(arg=="--narration-wav") narration.wav=value();
        else if(arg=="--managed") narration.managed=value();
        else if(arg=="--audio-root") narration.audio_root=value();
        else if(arg=="--narration-track") narration.track=std::stoi(value());
        else if(arg=="--narration-at") narration.at=std::stod(value());
        else if(arg=="--narration-span") narration.span=std::stod(value());
        else if(arg=="--narration-truncate") narration.truncate=true;
        else positional.emplace_back(argv[i]);
    }
    if(positional.size()<4 || positional.size()>5) throw std::invalid_argument("render-audio needs scene, pool, output, seconds [start]");
    const double seconds=std::stod(positional[3]),start=positional.size()==5?std::stod(positional[4]):0.0;
    if(!(seconds>0) || !(start>=0)) throw std::invalid_argument("invalid render-audio duration or start");
    const auto file=videlicet::peak::load(std::filesystem::path(positional[0]));
    const auto source=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
    const auto resolve=[&](const std::string& name) {
        std::string normalized=name;for(auto& c:normalized) if(c=='/') c='\\';
        const auto lower=[](std::string s){for(auto& c:s) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;};
        for(const auto& [from,to]:aliases) {
            std::string prefix=from;for(auto& c:prefix) if(c=='/') c='\\';
            while(!prefix.empty() && prefix.back()=='\\') prefix.pop_back();
            if(prefix.empty() || normalized.size()<prefix.size() || lower(normalized.substr(0,prefix.size()))!=lower(prefix)) continue;
            auto rest=normalized.substr(prefix.size());while(!rest.empty() && rest.front()=='\\') rest.erase(0,1);
            return rest.empty()?to:to/rest;
        }
        return std::filesystem::path(name);
    };
    videlicet::audio::Mixer mixer(resolve);
    int next_id=1;
    const auto next=[&]{return next_id++;};
    struct Track {double director_start=0;std::unique_ptr<videlicet::audio::SoundTrack> track;};
    std::vector<Track> tracks;
    for(const auto& s:source.sound_tracks) {
        const auto director=std::find_if(source.timelines.begin(),source.timelines.end(),[&](const auto& t){return t.name==s.director;});
        if(director==source.timelines.end()) {std::cerr<<"SOUND track "<<s.channel+1<<": director <"<<s.director<<"> not found\n";continue;}
        Track track{director->start,std::make_unique<videlicet::audio::SoundTrack>(s,mixer,next)};
        track.track->load(mixer);
        tracks.push_back(std::move(track));
    }
    // VizAudio.CreateKeyFrames: the controller keys the chosen phrase on the scene's SOUND track
    // (clip channel ADD, CLIPNAME SET, START 0, END duration); here that is done before the timeline runs.
    if(!narration.request.empty() || !narration.wav.empty()) {
        std::filesystem::path phrase=narration.wav;
        double duration=0;
        if(!narration.request.empty()) {
            const auto eq=narration.request.find('=');
            const auto kind=videlicet::narration::parse_kind(narration.request.substr(0,eq));
            if(eq==std::string::npos || !kind) throw std::invalid_argument("--narrate needs <observation|daypart|composite|headline>=<vocal code>");
            if(narration.managed.empty() || narration.audio_root.empty()) throw std::invalid_argument("--narrate needs --managed and --audio-root");
            videlicet::narration::Unit unit;unit.managed=narration.managed;unit.audio_root=narration.audio_root;
            const auto out_dir=std::filesystem::path(positional[2]).parent_path()/(std::filesystem::path(positional[2]).stem().string()+"-narration");
            const auto built=videlicet::narration::build_narration(unit,*kind,narration.request.substr(eq+1),out_dir);
            for(const auto& line:built.built.log) std::cerr<<"narration: "<<line<<'\n';
            if(!built.built.error.empty() || built.built.clips.empty()) throw std::runtime_error("narration produced no phrase: "+built.built.error);
            std::vector<double> lengths;
            for(const auto& c:built.built.clips) lengths.push_back(c.seconds());
            const double span_frames=narration.span<0?1e12:narration.span*30.0;
            const auto pick=videlicet::narration::pick_variant(lengths,span_frames,narration.truncate);
            if(!pick) {
                phrase.clear();
                std::cout<<"narration: no variant fits the span ("<<narration.span<<" s); the product stays silent\n";
            } else {
                const auto& clip=built.built.clips[*pick];
                phrase=built.files[*pick];
                duration=narration.truncate && narration.span>=0?std::min(clip.seconds(),narration.span):clip.seconds();
                std::cout<<"narration: variant "<<clip.index<<" ("<<clip.max_duration<<" s slot) "<<clip.seconds()<<" s "<<phrase.string()<<'\n';
                for(const auto& part:clip.parts)
                    std::cout<<"  "<<part.code<<" "<<part.start<<"-"<<part.end<<" s  "<<part.file<<'\n';
            }
        } else {
            const auto info=videlicet::narration::read_wav_info(phrase);
            if(!info.exists) throw std::invalid_argument("--narration-wav does not exist");
            duration=double(info.milliseconds())/1000.0;
        }
        if(!phrase.empty() && duration>0) {
            const auto owner=std::find_if(tracks.begin(),tracks.end(),[&](const Track& t){return t.track->channel()==std::size_t(narration.track-1);});
            if(owner==tracks.end()) throw std::invalid_argument("the scene has no SOUND track "+std::to_string(narration.track));
            auto& key=owner->track->add_key(narration.at,mixer,next);
            if(!owner->track->set_clipname(key,phrase.string(),mixer,[](const std::string& f){return std::filesystem::exists(f);}))
                throw std::runtime_error("phrase file not found: "+phrase.string());
            owner->track->set_start(key,0,mixer);
            owner->track->set_end(key,float(duration),mixer);
        }
    }
    for(const auto& message:mixer.take_messages()) std::cerr<<message<<'\n';
    const double field_rate=60000.0/1001.0;
    std::vector<float> all,block;
    double carry=0;
    const auto fields=static_cast<std::size_t>(std::ceil(seconds*field_rate));
    for(std::size_t field=0;field<fields;++field) {
        const double time=start+double(field)/field_rate;
        for(auto& t:tracks) {
            const double local=std::max(0.0,time-t.director_start);
            if(field==0) t.track->reset(local,mixer);
            t.track->animate(local,mixer);
        }
        carry+=double(videlicet::audio::output_rate)/field_rate;
        const auto frames=static_cast<std::size_t>(carry);carry-=double(frames);
        block.assign(frames*2,0.0f);
        mixer.mix(block.data(),frames);
        all.insert(all.end(),block.begin(),block.end());
    }
    for(const auto& message:mixer.take_messages()) std::cerr<<message<<'\n';
    const auto samples=static_cast<std::size_t>(std::llround(seconds*videlicet::audio::output_rate))*2;
    all.resize(samples,0.0f);
    videlicet::audio::write_wav(positional[2],all,videlicet::audio::output_rate);
    float peak=0;for(const float v:all) peak=std::max(peak,std::fabs(v));
    std::cout<<"tracks="<<tracks.size()<<" seconds="<<seconds<<" peak="<<peak<<'\n';
    return 0;
}

int serve(int argc,char** argv,std::vector<std::filesystem::path> maps) {
    videlicet::viz::EngineOptions engine;
    videlicet::viz::ServerOptions server;
    engine.pool=argv[2];
    engine.map_directories=std::move(maps);
    engine.datapool_config_directory=datapool_config_directory;
    // On air the retrace counter is the VITC frame count (VideoOutStar::WaitForNextField 725B10): slow fields do not slow director time.
    engine.retrace_from_timecode=true;
    bool live_audio=false;
    std::filesystem::path audio_capture;
    unsigned samples=8; // OCS_Context::Create 0x006C0930 requests an 8-sample pixel format.
    KeyChoice key_choice;
    for(int i=3;i<argc;++i) {
        const std::string_view arg=argv[i];
        const auto number=[&](int at) {
            if(at>=argc) throw std::invalid_argument("missing serve option value");
            std::size_t used=0;const std::string text=argv[at];const double value=std::stod(text,&used);
            if(used!=text.size() || !std::isfinite(value)) throw std::invalid_argument("invalid serve option number");
            return value;
        };
        if(arg=="--port") {const auto port=number(++i);if(port<1 || port>65535 || port!=std::floor(port)) throw std::invalid_argument("invalid port");server.port=static_cast<std::uint16_t>(port);}
        else if(arg=="--local-timecode") server.local_timecode=true;
        else if(arg=="--wall-timecode") server.drop_frame_vitc=false;
        else if(arg=="--tsii") server.tsii=true;
        else if(arg=="--feedback-port") {const auto port=number(++i);if(port<0 || port>65535 || port!=std::floor(port)) throw std::invalid_argument("invalid port");server.feedback_port=static_cast<std::uint16_t>(port);}
        else if(arg=="--bind-localhost") server.bind_localhost=true;
        else if(arg=="--delete-runtime-scenes") engine.delete_runtime_scenes=true;
        else if(arg=="--verbose") server.verbose=true;
        else if(arg=="--video") {
            const auto width=number(i+1),height=number(i+2),aspect=number(i+3),key=number(i+4);i+=4;
            if(width<1 || width>4096 || height<1 || height>4096 || aspect<=0 || key<0 || key>4)
                throw std::invalid_argument("invalid video dimensions, aspect or default key mode");
            engine.video=videlicet::render::VideoConfiguration{unsigned(width),unsigned(height),aspect,false,0,unsigned(key),
                                                               viz_cfg_preshaped_key(engine.pool)};
        }
        else if(arg=="--samples") {
            if(i+1>=argc) throw std::invalid_argument("missing serve option value");
            samples=parse_samples(argv[++i]);
        }
        else if(arg=="--key-output") {
            if(i+1>=argc) throw std::invalid_argument("missing serve option value");
            key_choice=parse_key_output(argv[++i]);
        }
        else if(arg=="--audio") live_audio=true;
        else if(arg=="--audio-wav") {if(i+1>=argc) throw std::invalid_argument("missing serve option value");audio_capture=argv[++i];}
        else if(arg=="--audio-input") {if(i+1>=argc) throw std::invalid_argument("missing serve option value");engine.audio_input=argv[++i];}
        else if(arg=="--path-alias") {if(i+1>=argc) throw std::invalid_argument("missing serve option value");engine.path_aliases.push_back(parse_path_alias(argv[++i]));}
        else if(arg=="--window") {
            // Optional monitor index: fullscreen on that monitor; absent: windowed.
            server.window_monitor=-1;
            if(i+1<argc && argv[i+1][0]>='0' && argv[i+1][0]<='9') {
                const auto monitor=number(++i);
                if(monitor<0 || monitor>64 || monitor!=std::floor(monitor)) throw std::invalid_argument("invalid --window monitor index");
                server.window_monitor=int(monitor);
            }
        }
        else throw std::invalid_argument("unknown serve option");
    }
    if(engine.video) {
        engine.video->samples=samples;
        engine.video->capture_key_profile=engine.video->main_key_profile=key_choice.profile;
        engine.video->main_keep_alpha=key_choice.keep_alpha;
        server.window_width=engine.video->width;server.window_height=engine.video->height;
    }
    if(!std::filesystem::is_directory(engine.pool)) throw std::invalid_argument("serve pool is not a directory");
    std::unique_ptr<videlicet::audio::WaveOut> output;
    if(live_audio) output=std::make_unique<videlicet::audio::WaveOut>(videlicet::audio::output_rate);
    std::vector<float> captured;
    if(output || !audio_capture.empty()) {
        engine.audio_sink=[&](const float* samples_in,std::size_t frames) {
            if(output) output->submit(samples_in,frames);
            if(!audio_capture.empty()) captured.insert(captured.end(),samples_in,samples_in+frames*2);
        };
    }
    const int result=videlicet::viz::run_server(std::move(engine),server);
    if(!audio_capture.empty()) videlicet::audio::write_wav(audio_capture,captured,videlicet::audio::output_rate);
    return result;
}

namespace videlicet::viz {int program_host(int argc,char** argv);}
namespace videlicet::narration {int narration_main(int argc,char** argv);}

int azariel_render_geom(int argc,char** argv);  // Project Azariel add-on (src/azariel_render_geom.cpp)

// The viz.exe front (docs/TSII_OUTPUT.md, "viz.exe front"): this program copied as viz.exe and started the way
// ProcessMonitor's VizProcess starts the engine, `<VizRoot>\viz.exe -n -W [-C] [-v] -J [-w]` with the working directory
// VizRoot, runs `serve <cwd>\data` on the TSii. Flags as Cmd_line_arguments::Init reads them: -n / -o[scene] on-air mode
// (a startup scene after the letter), -W no restart on crash, -J time-based preview licence, -C no console, -v verbose,
// -w no dump file; the rest are accepted and ignored. VIDELICET_VIZ_FRONT_ARGS appends serve options (space separated),
// VIDELICET_VIZ_FRONT_NO_TSII=1 leaves out --tsii (a smoke test without a pipeline).
std::vector<std::string> viz_front_arguments(int argc,char** argv) {
    const auto stem=[&] {
        auto name=std::filesystem::path(argv[0]).stem().string();
        for(auto& c:name) c=char(std::tolower(static_cast<unsigned char>(c)));
        return name;
    }();
    if(stem!="viz" || (argc>=2 && argv[1][0]!='-')) return {};
    std::vector<std::string> args{argv[0],"serve",(std::filesystem::current_path()/"data").string(),"--port","6100",
                                  "--delete-runtime-scenes","--video","1920","1080","1.777778","0"};
    if(!std::getenv("VIDELICET_VIZ_FRONT_NO_TSII")) args.push_back("--tsii");
    for(int i=1;i<argc;++i) {
        const std::string_view flag=argv[i];
        if(flag.size()<2 || flag[0]!='-') {std::cerr<<"viz front: ignoring argument "<<flag<<"\n";continue;}
        switch(flag[1]) {
        case 'n': case 'o':
            std::cerr<<"running viz|engine in OnAir mode.\n";
            if(flag.size()>2) std::cerr<<"viz front: startup scene "<<flag.substr(2)<<" is not loaded (not reconstructed)\n";
            break;
        case 'v': args.push_back("--verbose");std::cerr<<"verbose mode: ENABLED\n";break;
        case 'W': case 'J': case 'C': case 'w': break;  // restart on crash, preview licence, console, dump file
        default: std::cerr<<"viz front: ignoring flag "<<flag<<"\n";
        }
    }
    if(const char* extra=std::getenv("VIDELICET_VIZ_FRONT_ARGS")) {
        std::istringstream words(extra);
        for(std::string word;words>>word;) args.push_back(word);
    }
    return args;
}

int main(int argc, char** argv) {
    std::vector<std::string> front_storage=viz_front_arguments(argc,argv);
    std::vector<char*> front_argv;
    if(!front_storage.empty()) {
        videlicet::viz::install_console_ctrl_handler();
        for(auto& a:front_storage) front_argv.push_back(a.data());
        argc=int(front_argv.size());front_argv.push_back(nullptr);argv=front_argv.data();
    }
    try {
        if(argc>=3 && std::string_view(argv[1])=="program-host") return videlicet::viz::program_host(argc,argv);
        if(argc>=2 && std::string_view(argv[1])=="narration") return videlicet::narration::narration_main(argc,argv);
        // --maps <directory> (repeatable, any position): where CWMClient CMR
        // basemaps are found by file name when the scene's saved i2 path is absent.
        std::vector<std::filesystem::path> maps;
        videlicet::cmr::licence::Options licences;
        std::vector<char*> kept;
        for(int i=0;i<argc;++i) {
            // --viz-licences <Viz Licenses directory> [--vizkey <id>]: read licensed CMR maps with the owner's licence (cmr_licence.hpp)
            if(i>0 && std::string_view(argv[i])=="--viz-licences") {
                if(i+1>=argc) throw std::invalid_argument("--viz-licences requires a directory");
                licences.licences=argv[++i];
                continue;
            }
            if(i>0 && std::string_view(argv[i])=="--vizkey") {
                if(i+1>=argc) throw std::invalid_argument("--vizkey requires a host id");
                licences.vizkey=argv[++i];
                continue;
            }
            if(i>0 && std::string_view(argv[i])=="--maps") {
                if(i+1>=argc) throw std::invalid_argument("--maps requires a directory");
                if(!std::filesystem::is_directory(argv[i+1])) throw std::invalid_argument("--maps directory does not exist");
                maps.emplace_back(argv[++i]);
                continue;
            }
            // --datapool-config <directory>: DataPool *.dp type definitions to use
            // instead of those beside the pool (scene/config schema generations differ).
            if(i>0 && std::string_view(argv[i])=="--datapool-config") {
                if(i+1>=argc) throw std::invalid_argument("--datapool-config requires a directory");
                if(!std::filesystem::is_directory(argv[i+1])) throw std::invalid_argument("--datapool-config directory does not exist");
                datapool_config_directory=argv[++i];
                continue;
            }
            // --path-alias FROM=TO (repeatable): render and render-sequence map deployment
            // paths (an i2's C:\Program Files\TWC\i2\Data) onto a mounted copy for imageClip
            // lists and frames. serve and render-audio parse their own copy.
            if(i>0 && std::string_view(argv[i])=="--path-alias" && argc>=2 &&
               (std::string_view(argv[1])=="render" || std::string_view(argv[1])=="render-sequence")) {
                if(i+1>=argc) throw std::invalid_argument("--path-alias requires FROM=TO");
                image_clip_aliases.push_back(parse_path_alias(argv[++i]));
                continue;
            }
            kept.push_back(argv[i]);
        }
        argc=int(kept.size());kept.push_back(nullptr);argv=kept.data();
        if(!licences.licences.empty()) videlicet::cmr::licence::configure(licences);
        else if(licences.vizkey) throw std::invalid_argument("--vizkey needs --viz-licences");
        // After the basemaps: I2RoadLabelManager Cut/Place and I2DesignAutoLayout Place, as the controller
        // runs them on load (needs the CMR georeference, so only with --maps).
        const auto apply_basemaps=[&](videlicet::runtime::Instance& instance,const std::filesystem::path& pool,unsigned width,unsigned height) {
            for(const auto& line:videlicet::render::apply_cwm_basemaps(instance,maps)) std::cerr<<line<<'\n';
            if(maps.empty()) return;
            videlicet::render::MapLabelOptions options;
            options.pool=pool;options.map_directories=maps;options.output_width=width;options.output_height=height;
            options.output_aspect=height?double(width)/double(height):4.0/3.0;
            try {
                for(const auto& report:videlicet::render::place_map_labels(instance,options))
                    for(const auto& line:report.diagnostics) std::cerr<<"map labels: "<<line<<'\n';
            } catch(const std::exception& e) {std::cerr<<"map labels: "<<e.what()<<'\n';}
        };
        if(argc>=3 && std::string_view(argv[1])=="serve") return serve(argc,argv,maps);
        if(argc>=2 && std::string_view(argv[1])=="render-audio") return render_audio(argc,argv);
        if(argc>=2 && std::string_view(argv[1])=="render-geom") return azariel_render_geom(argc,argv);  // Project Azariel add-on (src/azariel_render_geom.cpp)
        std::optional<videlicet::render::VideoConfiguration> video;
        std::optional<bool> preshaped_key;
        std::optional<unsigned> samples;
        std::optional<KeyChoice> key_choice;
        // Trailing --video options, in any order, each at most once.
        bool peeled_option=false;
        while(argc>=9) {
            const std::string_view option=argv[argc-2],value=argv[argc-1];
            if(option=="--preshaped-key" && !preshaped_key) {
                if(value!="0" && value!="1") throw std::invalid_argument("--preshaped-key requires 0 or 1");
                preshaped_key=value=="1";
            } else if(option=="--samples" && !samples) {
                samples=parse_samples(value);
            } else if(option=="--key-output" && !key_choice) {
                key_choice=parse_key_output(value);
            } else break;
            argc-=2;
            peeled_option=true;
        }
        if(peeled_option && (argc<7 || std::string_view(argv[argc-5])!="--video"))
            throw std::invalid_argument("--preshaped-key, --samples and --key-output must follow --video");
        if(argc>=7 && std::string_view(argv[argc-5])=="--video") {
            if(std::string_view(argv[1])!="render" && std::string_view(argv[1])!="render-sequence")
                throw std::invalid_argument("--video requires render or render-sequence");
            const auto number=[](const char* text) {
                std::size_t used=0;const std::string input=text;const double value=std::stod(input,&used);
                if(used!=input.size() || !std::isfinite(value)) throw std::invalid_argument("invalid video configuration number");
                return value;
            };
            const auto width=number(argv[argc-4]),height=number(argv[argc-3]);
            const auto aspect=number(argv[argc-2]),key=number(argv[argc-1]);
            if(width<1 || width>4096 || width!=std::floor(width) || height<1 || height>4096 ||
               height!=std::floor(height) || aspect<=0 || key<0 || key>4 || key!=std::floor(key))
                throw std::invalid_argument("invalid video dimensions, aspect or default key mode");
            if(!preshaped_key && argc>=4) preshaped_key=viz_cfg_preshaped_key(argv[3]);
            video=videlicet::render::VideoConfiguration{unsigned(width),unsigned(height),aspect,false,0,unsigned(key),preshaped_key};
            // The on-air engine context is 8x multisampled (OCS_Context::Create 6C0930).
            video->samples=samples.value_or(8);
            video->capture_key_profile=video->main_key_profile=key_choice.value_or(KeyChoice{}).profile;
            video->main_keep_alpha=key_choice.value_or(KeyChoice{}).keep_alpha;
            argc-=5;
        }
        if((argc==7 || argc==8) && std::string_view(argv[1])=="render-sequence") {
            const auto number=[](const char* text) {
                std::size_t used=0;const std::string input=text;const auto result=std::stod(input,&used);
                if(used!=input.size() || !std::isfinite(result)) throw std::invalid_argument("invalid sequence number");
                return result;
            };
            const double count=number(argv[5]),fps=number(argv[6]),start=argc==8?number(argv[7]):0;
            if(count<1 || count>1000000 || count!=std::floor(count) || fps<=0 || fps>240 || start<0)
                throw std::invalid_argument("invalid sequence frame count, rate or start time");
            const auto file=videlicet::peak::load(std::filesystem::path(argv[2]));
            videlicet::runtime::Instance instance(videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload)));
            apply_basemaps(instance,argv[3],video?video->width:960,video?video->height:720);
            const std::filesystem::path output=argv[4];
            videlicet::render::TemoImageSession temo(instance);
            std::unique_ptr<videlicet::render::CameraTextureSession> camera_textures;
            if(video) camera_textures=std::make_unique<videlicet::render::CameraTextureSession>(instance,*video);
            videlicet::render::RenderSession plain_session;
            OfflineScene scrollers(instance,argv[3],video?video->width:960,video?video->height:720);
            if(std::filesystem::exists(output) || !std::filesystem::create_directories(output))
                throw std::runtime_error("sequence output must be a new directory");
            std::ofstream manifest(output/"frames.tsv");
            if(!manifest) throw std::runtime_error("cannot create sequence manifest");
            manifest<<"frame\ttime\tdrawn\tskipped\n"<<std::setprecision(17);
            std::set<std::string> warnings;
            const unsigned frames=static_cast<unsigned>(count);
            const auto wall_origin=std::chrono::system_clock::now();
            const bool perf_debug=std::getenv("VIDELICET_PERF_DEBUG")!=nullptr;
            std::array<double,4> phase_ms{}; // seek, update, render, png (frames after the first)
            for(unsigned frame=0;frame<frames;++frame) {
                using Clock=std::chrono::steady_clock;
                const auto t0=Clock::now();
                const double time=start+double(frame)/fps;
                instance.seek_stage(time);
                scrollers.run_until(time);
                const auto t1=Clock::now();
                const auto wall_time=wall_origin+std::chrono::duration_cast<videlicet::runtime::WallTime::duration>(std::chrono::duration<double>(double(frame)/fps));
                for(const auto& warning:videlicet::runtime::update_system_time(instance,wall_time))
                    if(warnings.insert(warning).second) std::cerr<<warning<<'\n';
                // Temo's tile-sheet sizes share the render session's decodes.
                auto* temo_assets=camera_textures?camera_textures->resources().decoded_assets.get():&plain_session.assets();
                for(const auto& warning:temo.update(argv[3],temo_assets)) if(warnings.insert(warning).second) std::cerr<<warning<<'\n';
                const auto t2=Clock::now();
                const auto result=camera_textures?camera_textures->render(argv[3],video->width,video->height):plain_session.render(instance,argv[3]);
                const auto t3=Clock::now();
                std::ostringstream name;name<<"frame_"<<std::setw(6)<<std::setfill('0')<<frame<<".png";
                videlicet::render::save_png(output/name.str(),result.image);
                if(frame) {
                    const auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
                    phase_ms[0]+=ms(t0,t1);phase_ms[1]+=ms(t1,t2);phase_ms[2]+=ms(t2,t3);phase_ms[3]+=ms(t3,Clock::now());
                }
                if(perf_debug && frame+1==frames && frames>1)
                    std::cerr<<"[perf] per-frame average after the first: seek="<<phase_ms[0]/(frames-1)<<"ms update="<<phase_ms[1]/(frames-1)
                             <<"ms render="<<phase_ms[2]/(frames-1)<<"ms png="<<phase_ms[3]/(frames-1)<<"ms\n";
                manifest<<frame<<'\t'<<time<<'\t'<<result.drawn<<'\t'<<result.skipped<<'\n';manifest.flush();
                if(!manifest) throw std::runtime_error("sequence manifest write failed");
                for(const auto& warning:result.warnings) if(warnings.insert(warning).second) std::cerr<<warning<<'\n';
                if(frame==0 || (frame+1)%30==0 || frame+1==frames)
                    std::cout<<"frame="<<frame+1<<'/'<<frames<<" time="<<time<<" driver="<<result.driver<<std::endl;
            }
            std::cout<<"sequence complete: "<<frames<<" frames at "<<fps<<" fps; duration="<<count/fps<<" seconds\n";
            return 0;
        }
        if(argc==3 && std::string_view(argv[1])=="inventory") return inventory(argv[2]);
        if(argc==3 && std::string_view(argv[1])=="plugin-census") return videlicet::census::plugin_census(argv[2]);
        if(argc==4 && std::string_view(argv[1])=="data-census") return videlicet::datapool::data_census(argv[2],argv[3],datapool_config_directory);
        if ((argc==5 || argc==6) && std::string_view(argv[1])=="render") {
            const auto file=videlicet::peak::load(std::filesystem::path(argv[2]));
            videlicet::runtime::Instance instance(videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload)));
            apply_basemaps(instance,argv[3],video?video->width:960,video?video->height:720);
            OfflineScene scrollers(instance,argv[3],video?video->width:960,video?video->height:720);
            double seconds=0;
            if(argc==6) {
                std::size_t used=0;const std::string t=argv[5];seconds=std::stod(t,&used);
                if(used!=t.size()) throw std::invalid_argument("invalid render time");
                instance.seek_stage(seconds);
            }
            scrollers.run_until(seconds);
            for(const auto& warning:videlicet::runtime::update_system_time(instance)) std::cerr<<warning<<'\n';
            for(const auto& warning:videlicet::render::TemoImageSession(instance).update(argv[3])) std::cerr<<warning<<'\n';
            const auto result=video?videlicet::render::CameraTextureSession(instance,*video).render(argv[3],video->width,video->height):
                                    videlicet::render::frame(instance,argv[3]);
            videlicet::render::save_png(argv[4],result.image);
            std::cout << "drawn=" << result.drawn << " skipped=" << result.skipped << " driver=" << result.driver << '\n';
            for(const auto& warning:result.warnings) std::cerr << warning << '\n';
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "console") {
            videlicet::Session session;
            std::string line;
            while (std::getline(std::cin, line)) std::cout << session.execute(line) << std::endl;
            return std::cin.bad() ? 1 : 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--help") {
            usage();
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "inspect") return inspect(argv[2]);
        if (argc == 3 && std::string_view(argv[1]) == "inspect-scene") return inspect(argv[2],true);
        if (argc == 3 && std::string_view(argv[1]) == "verify") return verify(argv[2]);
        if (argc >= 4 && std::string_view(argv[1]) == "sample") return sample(argc, argv);
        if (argc >= 4 && std::string_view(argv[1]) == "sample-stage") return sample(argc, argv);
        usage();
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "videlicet: " << error.what() << '\n';
        return 1;
    }
}
