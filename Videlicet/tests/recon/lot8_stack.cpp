#include "../../src/render_context.hpp"
#include "../../src/render_frame.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>
#include "videlicet/presentation_timing.hpp"

// Combined-first diagnostic. No intermediate scene images or CPU compositing.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=4) {std::cerr<<"lot8_stack <scenes-root> <pool> <new-output-dir> < selected-window-manifest\n";return 2;}
        const std::filesystem::path root=argv[1],pool=argv[2],output=argv[3];
        if(std::filesystem::exists(output)) throw std::runtime_error("output directory already exists");
        std::vector<std::string> paths;
        std::vector<double> times;
        std::vector<int> layers;
        std::vector<std::optional<double>> default_times;
        std::string line;
        while(std::getline(std::cin,line)) {
            if(line.empty()) continue;
            std::istringstream row(line);
            int layer; double time; std::string path;
            if(!(row>>layer>>time>>path)||layer<2||layer>12||!std::isfinite(time)||time<0)
                throw std::runtime_error("invalid selected-window manifest row");
            std::string extra;
            std::optional<double> default_time;
            if(row>>extra) {
                double duration,timeline; unsigned count;
                if(extra!="default"||!(row>>duration>>timeline>>count)||count>10000)
                    throw std::runtime_error("invalid Default schedule");
                std::vector<presentation::Pause> pauses(count);
                for(auto& pause:pauses) if(!(row>>pause.frame>>pause.weight))
                    throw std::runtime_error("incomplete pause schedule");
                default_time=presentation::pause_timeline_frame(time*30,duration,timeline,pauses)/30;
            }
            if(row>>extra) throw std::runtime_error("unexpected manifest field");
            if(!layers.empty()&&layer<=layers.back()) throw std::runtime_error("layers must be unique and increasing");
            paths.push_back(path);times.push_back(time);layers.push_back(layer);
            default_times.push_back(default_time);
        }
        if(paths.empty()) throw std::runtime_error("no selected windows");
        std::vector<runtime::Instance> instances;
        for(const auto& path:paths) {
            const auto file=peak::load(root/path);
            instances.emplace_back(scene::read(file,peak::parse_tags(file.payload)));
            instances.back().seek_stage(times[instances.size()-1]);
            if(default_times[instances.size()-1]) {
                auto& instance=instances.back();
                instance.configure_playback(1.0/30);
                bool found=false;
                for(std::size_t d=0;d<instance.directors().size();++d)
                    if(instance.directors()[d].name=="Default") {
                        instance.show_director(d,*default_times[instances.size()-1]);found=true;
                    }
                if(!found) throw std::runtime_error("layout Default director missing from scene");
            }
        }
        std::filesystem::create_directories(output);
        std::ofstream log(output/"report.txt");
        log<<"Playlist-selected diagnostic; ascending Viz layer submission.\n"
              "Default pause-only schedule sampled when supplied; other directors direct-seek.\n"
              "No resolved data, engine event dispatch, scroller routing, or audio.\n"
              "NOT a faithful full presentation replay.\n";
        render::detail::Context context(960,720,1);
        render::Result last;
        for(std::size_t i=0;i<instances.size();++i) {
            log<<"\nVIZ LAYER "<<layers[i]<<" seconds="<<times[i]<<" "<<paths[i]<<'\n';
            if(default_times[i]) log<<"Default scheduled seconds="<<*default_times[i]<<'\n';
            for(const auto& warning:render::TemoImageSession(instances[i]).update(pool)) log<<warning<<'\n';
            render::FrameSelection selection;selection.preserve_color=i!=0;
            glPushAttrib(GL_ALL_ATTRIB_BITS);
            try {
                last=render::detail::frame_in_context(instances[i],pool,context,4.0/3.0,selection,{});
            } catch(...) {glPopAttrib();throw;}
            glPopAttrib();
            log<<"drawn="<<last.drawn<<" skipped="<<last.skipped<<" driver="<<last.driver<<'\n';
            for(const auto& change:last.layout_changes)
                log<<"Autofollow owner="<<change.container<<" reference="<<change.reference
                   <<" before="<<change.before.x<<','<<change.before.y<<','<<change.before.z
                   <<" after="<<change.after.x<<','<<change.after.y<<','<<change.after.z
                   <<" reference_extent="<<change.reference_extent<<" distance="<<change.distance<<'\n';
            for(const auto& warning:last.warnings) log<<warning<<'\n';
            std::cout<<"layer="<<i<<" drawn="<<last.drawn<<" skipped="<<last.skipped<<'\n';
        }
        render::save_png(output/"combined.png",last.image);
        if(!log) throw std::runtime_error("diagnostic report write failed");
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
