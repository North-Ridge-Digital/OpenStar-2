#include "../../src/render_context.hpp"
#include "../../src/render_frame.hpp"
#include "videlicet/cwm_basemap.hpp"
#include "videlicet/presentation_timing.hpp"
#include "videlicet/replay_scene.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>

using namespace videlicet;
struct Slot {
    int layer;double start_time,duration=0,timeline=0;
    std::string path;std::vector<presentation::Pause> pauses;bool scheduled=false;
};
struct Segment {unsigned begin,end;std::vector<Slot> slots;};
int main(int argc,char** argv) {
    FILE* encoder=nullptr;
    try {
        // Value-carrying options may appear in any position; positional order is preserved.
        const char* const usage=
            "lot8_record <scenes-root> <pool> <new-output-dir> [probe|frame:N|frame-limit]"
            " [--video width height aspect] [--maps directory]..."
            " [--replay schemas replay.tsv [--clock-start unix-seconds]] < segment-manifest";
        unsigned width=960,height=720;double aspect=4.0/3.0;
        std::vector<std::filesystem::path> maps;
        std::optional<std::filesystem::path> schema_root;std::string replay_plan_path;
        bool clock_configured=false;
        auto wall_origin=std::chrono::system_clock::now();
        std::vector<std::string> positional;
        for(int i=1;i<argc;++i) {
            const std::string_view arg=argv[i];
            const auto need_values=[&](int count) {if(i+count>=argc) throw std::runtime_error(std::string(arg)+" has missing values");};
            if(arg=="--maps") {
                need_values(1);
                if(!std::filesystem::is_directory(argv[i+1])) throw std::runtime_error("--maps directory does not exist");
                maps.emplace_back(argv[++i]);
            } else if(arg=="--video") {
                need_values(3);
                const auto number=[](const char* text) {
                    std::size_t used=0;const std::string input=text;const double value=std::stod(input,&used);
                    if(used!=input.size() || !std::isfinite(value)) throw std::runtime_error("invalid video configuration number");
                    return value;
                };
                const auto w=number(argv[++i]),h=number(argv[++i]),a=number(argv[++i]);
                if(w<1 || w>4096 || w!=std::floor(w) || h<1 || h>4096 || h!=std::floor(h) || !(a>0) || !std::isfinite(a))
                    throw std::runtime_error("invalid video dimensions or aspect");
                width=unsigned(w);height=unsigned(h);aspect=a;
            } else if(arg=="--replay") {
                need_values(2);
                if(!replay_plan_path.empty()) throw std::runtime_error("duplicate --replay");
                schema_root=argv[++i];replay_plan_path=argv[++i];
            } else if(arg=="--clock-start") {
                need_values(1);
                if(clock_configured) throw std::runtime_error("duplicate --clock-start");
                std::size_t used=0;const std::string stamp=argv[++i];const auto epoch=std::stoll(stamp,&used);
                if(used!=stamp.size() || epoch<0 || epoch>8000000000LL) throw std::runtime_error("invalid clock epoch");
                wall_origin=runtime::WallTime{std::chrono::seconds(epoch)};clock_configured=true;
            } else if(arg.size()>1 && arg[0]=='-') throw std::runtime_error("unknown option: "+std::string(arg));
            else positional.emplace_back(arg);
        }
        if(positional.size()<3 || positional.size()>4) throw std::runtime_error(usage);
        if(clock_configured && replay_plan_path.empty()) throw std::runtime_error("--clock-start requires --replay");
        const std::filesystem::path root=positional[0],pool=positional[1],output=std::filesystem::absolute(positional[2]);
        // _popen uses cmd.exe: accept only non-metacharacter output paths.
        const auto safe_path=output.generic_string();
        if(safe_path.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /:._-\\")!=std::string::npos)
            throw std::runtime_error("output path contains unsupported shell characters");
        if(std::filesystem::exists(output)) throw std::runtime_error("output directory already exists");
        std::vector<Segment> segments;std::string line;
        while(std::getline(std::cin,line)) {
            if(line.empty()) continue;
            std::istringstream row(line);std::string token;row>>token;
            if(token=="segment") {
                Segment s;if(!(row>>s.begin>>s.end) || s.end<=s.begin || s.end>1000000 ||
                    s.begin!=(segments.empty()?0:segments.back().end)) throw std::runtime_error("invalid segment range");
                if(row>>token) throw std::runtime_error("unexpected segment field");
                segments.push_back(std::move(s));continue;
            }
            if(segments.empty()) throw std::runtime_error("slot outside segment");
            row.clear();row.str(line);Slot slot;
            if(!(row>>slot.layer>>slot.start_time>>slot.path) || slot.layer<2 || slot.layer>12 ||
                !std::isfinite(slot.start_time) || slot.start_time<0 ||
                (!segments.back().slots.empty() && slot.layer<=segments.back().slots.back().layer))
                throw std::runtime_error("invalid slot");
            const std::filesystem::path relative=slot.path;
            if(relative.has_root_path()) throw std::runtime_error("absolute scene path rejected");
            for(const auto& part:relative) if(part=="..") throw std::runtime_error("scene traversal rejected");
            if(row>>token) {
                unsigned count;
                if(token!="default" || !(row>>slot.duration>>slot.timeline>>count) || count>10000)
                    throw std::runtime_error("invalid Default schedule");
                slot.scheduled=true;slot.pauses.resize(count);
                for(auto& p:slot.pauses) if(!(row>>p.frame>>p.weight>>p.name)) throw std::runtime_error("incomplete pause");
                if(row>>token) throw std::runtime_error("unexpected slot field");
            }
            segments.back().slots.push_back(std::move(slot));
        }
        if(segments.empty()) throw std::runtime_error("empty manifest");
        for(const auto& s:segments) if(s.slots.empty()) throw std::runtime_error("empty segment");
        const bool replay_enabled=!replay_plan_path.empty();
        presentation::ControllerReplay replay_plan;datapool::Schemas schemas;
        std::map<std::pair<int,std::string>,unsigned> replay_ends;
        if(replay_enabled) {
            std::ifstream input(replay_plan_path);if(!input) throw std::runtime_error("cannot open replay plan");
            replay_plan=presentation::read_controller_replay(input);
            if(!std::filesystem::is_directory(*schema_root)) throw std::runtime_error("schema directory does not exist");
            for(const auto& file:std::filesystem::directory_iterator(*schema_root)) if(file.path().extension()==".dp") {
                std::ifstream schema(file.path());if(!schema) throw std::runtime_error("cannot open schema");
                std::ostringstream text;text<<schema.rdbuf();schemas.load(text.str());
            }
            if(!schemas.diagnostics().empty()) throw std::runtime_error("schema diagnostics present");
            // One contiguous scene lifetime, including later scene loads.
            for(std::size_t t=0;t<replay_plan.targets.size();++t) {
                const auto& target=replay_plan.targets[t];bool left=false;unsigned end=0,start=0;
                for(const auto& segment:segments) {
                    bool found=false;
                    for(const auto& slot:segment.slots) if(slot.layer==int(target.window+1) && slot.path==target.scene) {
                        if(!end) start=segment.begin;
                        if(left || std::abs(slot.start_time*30-(segment.begin-start))>0.001) throw std::runtime_error("replay scene reload is unsupported");
                        found=true;end=segment.end;
                    }
                    if(!found && end) left=true;
                }
                if(!end || target.delay<start || target.delay>=end) throw std::runtime_error("invalid replay target lifetime");
                for(const auto& command:replay_plan.commands) if(command.target==t && command.frame>=end)
                    throw std::runtime_error("replay command outside target lifetime");
                replay_ends[{int(target.window+1),target.scene}]=end;
            }
        }
        const std::string mode=positional.size()==4?positional[3]:std::string();
        const bool probe=mode=="probe";
        std::optional<unsigned> single_frame;
        if(std::string_view(mode).starts_with("frame:")) {
            const std::string text=mode.substr(6);std::size_t used=0;
            const auto value=std::stoul(text,&used);
            if(used!=text.size() || value>=segments.back().end) throw std::runtime_error("invalid selected frame");
            single_frame=static_cast<unsigned>(value);
        }
        const bool stills=probe || single_frame.has_value();
        unsigned limit=segments.back().end;
        if(!mode.empty() && !stills) {limit=std::stoul(mode);if(!limit || limit>segments.back().end) throw std::runtime_error("invalid frame limit");}
        std::filesystem::create_directories(output);
        std::ofstream report(output/"report.txt"),frames(output/"frames.tsv");
        report<<"DIAGNOSTIC ONLY: Default pauses mapped; non-replay scenes directly sought.\n"
                 "No full weather-data replay, radar feed, audio, or full plugin lifecycle.\n"
              <<"scroller_replay="<<replay_enabled<<'\n';
        report<<"clock_source=frame-paced wall time; local timezone unless plugin overrides it\nclock_start_unix="
              <<std::chrono::duration_cast<std::chrono::seconds>(wall_origin.time_since_epoch()).count()<<'\n';
        report<<"resolution="<<width<<'x'<<height<<" aspect="<<aspect<<" frames_per_second=30\n";
        for(const auto& directory:maps) report<<"maps="<<directory.string()<<'\n';
        frames<<"frame\tdrawn\tskipped\tmilliseconds\n";
        render::detail::Context context(width,height,1);
        if(!context.driver) throw std::runtime_error("GPU export required; software fallback rejected");
        report<<"driver="<<reinterpret_cast<const char*>(glGetString(GL_RENDERER))<<'\n';
        render::FrameResources resources;resources.decoded_assets=std::make_shared<render::FrameResources::DecodedAssets>();
        const auto apply_basemaps=[&](runtime::Instance& instance,const std::string& label) {
            for(const auto& line:render::apply_cwm_basemaps(instance,maps)) report<<"basemap "<<label<<": "<<line<<'\n';
        };
        std::map<std::pair<int,std::string>,std::unique_ptr<runtime::Instance>> instances;
        std::map<std::pair<int,std::string>,std::unique_ptr<presentation::ReplayScene>> replay_sessions;
        std::map<std::pair<int,std::string>,std::uint32_t> replay_delays;
        for(std::size_t t=0;t<replay_plan.targets.size();++t) {
            const auto& target=replay_plan.targets[t];const auto key=std::make_pair(int(target.window+1),target.scene);
            const auto file=peak::load(root/target.scene);
            auto& instance=instances[key];instance=std::make_unique<runtime::Instance>(scene::read(file,peak::parse_tags(file.payload)));
            apply_basemaps(*instance,target.scene);
            auto& replay=replay_sessions[key];replay=std::make_unique<presentation::ReplayScene>(*instance,schemas,replay_plan,t,1.0/30,true);
            replay_delays[key]=target.delay;
            report<<"replay_target="<<target.scene<<" delay="<<target.delay<<" data_writes="<<replay->scalar_writes()
                  <<" unsupported_data_plugins="<<replay->data_session().unsupported_plugins().size()<<'\n';
            for(const auto& diagnostic:replay->data_session().binding_diagnostics()) report<<"UNSUPPORTED "<<target.scene<<": "<<diagnostic<<'\n';
        }
        std::map<runtime::Instance*,std::unique_ptr<render::TemoImageSession>> temo_sessions;
        if(!stills) {
            const auto command="ffmpeg -hide_banner -loglevel error -n -f rawvideo -pixel_format rgba -video_size "+
                std::to_string(width)+"x"+std::to_string(height)+
                " -framerate 30 -i pipe:0 -an -c:v libx264 -preset veryfast -crf 18 -pix_fmt yuv420p -movflags +faststart \""+
                (output/"diagnostic.mp4").string()+"\"";
            encoder=_popen(command.c_str(),"wb");if(!encoder) throw std::runtime_error("cannot start video encoder");
        }
        std::set<std::string> warnings;
        const auto started=std::chrono::steady_clock::now();unsigned rendered=0;
        for(const auto& segment:segments) {
            if(segment.begin>=limit) break;
            if(single_frame && (*single_frame<segment.begin || *single_frame>=segment.end)) continue;
            report<<"segment="<<segment.begin<<':'<<segment.end<<'\n';
            for(const auto& slot:segment.slots) report<<"  layer="<<slot.layer<<" "<<slot.path<<'\n';
            const unsigned begin=single_frame?*single_frame:probe?segment.begin+std::min(60u,(segment.end-segment.begin)/2):segment.begin;
            const unsigned end=stills?begin+1:std::min(segment.end,limit);
            for(unsigned frame=begin;frame<end;++frame) {
                const auto frame_start=std::chrono::steady_clock::now();
                render::Result result;std::size_t drawn=0,skipped=0;
                for(auto& [key,replay]:replay_sessions) replay->advance(std::min(frame,replay_ends.at(key)-1),true);
                std::vector<const Slot*> visible_slots;
                for(const auto& slot:segment.slots) {
                    const auto replay=replay_sessions.find({slot.layer,slot.path});
                    if(replay==replay_sessions.end() || replay->second->started()) visible_slots.push_back(&slot);
                }
                if(visible_slots.empty()) throw std::runtime_error("no visible layers");
                for(std::size_t n=0;n<visible_slots.size();++n) {
                    const auto& slot=*visible_slots[n];const auto key=std::make_pair(slot.layer,slot.path);
                    auto& instance=instances[key];
                    if(!instance) {
                        const auto file=peak::load(root/slot.path);
                        instance=std::make_unique<runtime::Instance>(scene::read(file,peak::parse_tags(file.payload)));
                        apply_basemaps(*instance,slot.path);
                    }
                    auto time=slot.start_time+double(frame-segment.begin)/30;
                    const bool replayed=replay_sessions.contains(key);
                    if(replayed) time=double(frame-replay_delays.at(key))/30;
                    else instance->seek_stage(time);
                    if(slot.scheduled) {
                        if(!replayed) instance->configure_playback(1.0/30);
                        bool found=false;
                        for(std::size_t d=0;d<instance->directors().size();++d) if(instance->directors()[d].name=="Default") {
                            instance->show_director(d,presentation::pause_timeline_frame(time*30,slot.duration,slot.timeline,slot.pauses)/30);found=true;
                        }
                        if(!found) throw std::runtime_error("missing Default director");
                    }
                    const auto warn=[&](const std::string& text) {
                        const auto message=slot.path+": "+text;
                        if(warnings.insert(message).second) report<<"WARNING frame="<<frame<<" "<<message<<'\n';
                    };
                    const auto wall_time=wall_origin+std::chrono::duration_cast<runtime::WallTime::duration>(std::chrono::duration<double>(double(frame)/30));
                    if(replayed) {
                        replay_sessions.at(key)->evaluate_data_frame(wall_time);
                        for(const auto& message:replay_sessions.at(key)->clock_diagnostics()) warn(message);
                    } else for(const auto& message:runtime::update_system_time(*instance,wall_time)) warn(message);
                    auto& temo=temo_sessions[instance.get()];
                    if(!temo) temo=std::make_unique<render::TemoImageSession>(*instance);
                    for(const auto& warning:temo->update(pool)) warn(warning);
                    render::FrameSelection selection;selection.preserve_color=n!=0;selection.readback=n+1==visible_slots.size();
                    glPushAttrib(GL_ALL_ATTRIB_BITS);
                    try {result=render::detail::frame_in_context(*instance,pool,context,aspect,selection,resources);}
                    catch(...) {glPopAttrib();throw;}
                    glPopAttrib();drawn+=result.drawn;skipped+=result.skipped;
                    for(const auto& warning:result.warnings) warn(warning);
                }
                if(encoder && fwrite(result.image.rgba.data(),1,result.image.rgba.size(),encoder)!=result.image.rgba.size())
                    throw std::runtime_error("encoder input failed");
                if(stills || frame==174 || frame==segment.begin+std::min(60u,(segment.end-segment.begin)/2) || frame+1==limit) {
                    std::ostringstream name;name<<"frame_"<<std::setw(6)<<std::setfill('0')<<frame<<".png";
                    render::save_png(output/name.str(),result.image);
                }
                const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-frame_start).count();
                frames<<frame<<'\t'<<drawn<<'\t'<<skipped<<'\t'<<ms<<'\n';++rendered;
                if(stills || rendered%30==0 || frame+1==limit) {
                    frames.flush();report.flush();
                    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
                    std::cout<<"frame="<<frame+1<<'/'<<limit<<" drawn="<<drawn<<" skipped="<<skipped<<" export_fps="<<rendered/elapsed<<std::endl;
                }
            }
        }
        if(encoder) {const auto status=_pclose(encoder);encoder=nullptr;if(status!=0) throw std::runtime_error("encoder exited unsuccessfully");}
        for(const auto& [key,replay]:replay_sessions) report<<"replay_commands="<<replay->commands_applied()<<" scene="<<key.second<<'\n';
        report<<"complete frames="<<rendered<<" seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count()
              <<" decoded_images="<<resources.decoded_assets->images.size()<<" decoded_fonts="<<resources.decoded_assets->fonts.size()<<'\n';
        if(!report || !frames) throw std::runtime_error("report write failed");
    } catch(const std::exception& e) {if(encoder) _pclose(encoder);std::cerr<<e.what()<<'\n';return 1;}
}
