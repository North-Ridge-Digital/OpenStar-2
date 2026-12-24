#include "videlicet/cwm_basemap.hpp"
#include "videlicet/map_labels.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include <cstdlib>
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
// Re-runs the whole label placement (Cut, Place, DoLayout) on a saved scene and
// compares it with the placement viz.exe saved: same design order, same chosen
// positions, same shown/hidden state.
//
//   label_place_check <scene.peak> <pool-directory> --maps <dir> [--size W H] [--session]
//
// --session runs the layout passes on one persistent RenderSession (the live
// engine's path) instead of a fresh context per pass; the placement must not change.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc<3) throw std::runtime_error("label_place_check <scene.peak> <pool> --maps <dir> [--size W H]");
        render::MapLabelOptions options;
        options.pool=argv[2];
        bool persistent_session=false;
        for(int i=3;i<argc;++i) if(std::string_view(argv[i])=="--session") persistent_session=true;
        for(int i=3;i<argc;++i) {
            if(std::string_view(argv[i])=="--maps" && i+1<argc) options.map_directories.emplace_back(argv[++i]);
            else if(std::string_view(argv[i])=="--aspect" && i+1<argc) options.output_aspect=std::atof(argv[++i]);
            else if(std::string_view(argv[i])=="--size" && i+2<argc) {options.output_width=unsigned(std::atoi(argv[i+1]));options.output_height=unsigned(std::atoi(argv[i+2]));i+=2;}
        }
        const bool maps_mounted=std::any_of(options.map_directories.begin(),options.map_directories.end(),[](const std::filesystem::path& d){return !d.empty() && std::filesystem::is_directory(d);});
        if(!std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2]) || !maps_mounted) {std::cout<<"skipped: reference data not mounted"<<char(10);return 77;}
        const auto file=peak::load(argv[1]);
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        runtime::Instance instance(source);
        for(const auto& line:render::apply_cwm_basemaps(instance,options.map_directories)) std::cerr<<line<<'\n';
        // The saved placement: children of the design target carrying I2RoadLabelDesign.
        struct Saved {std::string road;scene::Vec3 position;float alpha=1;bool active=true;};
        std::vector<Saved> saved;
        std::size_t layout_plugin=0;
        for(std::size_t p=0;p<source.function_plugins.size();++p) if(source.function_plugins[p].name=="I2DesignAutoLayout") layout_plugin=p;
        const auto target=*source.function_plugins[layout_plugin].container;
        for(const auto child:source.containers[target].children)
            for(std::size_t p=0;p<source.function_plugins.size();++p) {
                const auto& plugin=source.function_plugins[p];
                if(plugin.name!="I2RoadLabelDesign" || plugin.container!=child) continue;
                Saved s;
                s.road=instance.function_string(p,"RoadType").value_or("")+"-"+instance.function_string(p,"RoadLabel").value_or("");
                s.position=source.containers[child].transform.position.value_or(scene::Vec3{});
                s.alpha=source.containers[child].transform.alpha.value_or(1.0f);
                s.active=source.containers[child].visible;
                saved.push_back(s);
            }
        render::RenderSession session;
        std::size_t session_passes=0;
        if(persistent_session) options.measure_frame=[&](const render::FrameSelection& selection) {
            ++session_passes;
            return session.render(instance,options.pool,options.output_width,options.output_height,options.output_aspect,selection);
        };
        const auto reports=render::place_map_labels(instance,options);
        if(const char* list=std::getenv("LABEL_MEASURE")) {
            render::FrameSelection selection;selection.readback=false;selection.measure_only=true;
            std::string text=list;std::size_t at=0;
            while(at<text.size()) {const auto comma=text.find(',',at);selection.measure.push_back(std::size_t(std::stoul(text.substr(at,comma-at))));if(comma==std::string::npos) break;at=comma+1;}
            const auto measured=render::frame(instance,options.pool,options.output_width,options.output_height,options.output_aspect,selection);
            for(const auto& [c,b]:measured.measured) std::cout<<"measure "<<c<<" ("<<instance.source().containers[c].name<<") x=["<<b[0]<<","<<b[3]<<"] y=["<<b[1]<<","<<b[4]<<"] z=["<<b[2]<<","<<b[5]<<"]"<<char(10);
        }
        std::size_t exact=0,order_matches=0,shown_matches=0,compared=0,placed=0,position_mismatches=0;
        for(const auto& report:reports) {
            for(const auto& d:report.diagnostics) std::cout<<"diagnostic: "<<d<<'\n';
            std::cout<<"roads="<<report.roads<<" designs="<<report.designs<<" with candidates="<<report.with_candidates<<" shown="<<report.shown<<" cities="<<report.cities<<" cities shown="<<report.cities_shown<<'\n';
            for(std::size_t i=0;i<report.labels.size();++i) {
                const auto& ours=report.labels[i];
                const bool have=i<saved.size();
                std::cout<<i<<": "<<ours.road<<" candidates="<<ours.candidates<<" preset="<<ours.preset<<" pos=("<<ours.x<<','<<ours.y<<") shown="<<ours.shown;
                if(have) {
                    const auto& s=saved[i];
                    const bool same_road=s.road==ours.road;
                    const bool saved_shown=s.alpha>0 && s.active;
                    const bool same_position=ours.preset<0?true:(std::abs(s.position.x-ours.x)<1e-3 && std::abs(s.position.y-ours.y)<1e-3);
                    placed+=ours.preset>=0;position_mismatches+=!same_position;
                    std::cout<<"  | saved "<<s.road<<" pos=("<<s.position.x<<','<<s.position.y<<") alpha="<<s.alpha<<" active="<<s.active
                             <<(same_road?"":" ROAD-DIFFERS")<<(same_position?"":" POSITION-DIFFERS")<<(saved_shown==ours.shown?"":" SHOWN-DIFFERS");
                    ++compared;order_matches+=same_road;exact+=same_road&&same_position;shown_matches+=saved_shown==ours.shown;
                }
                std::cout<<'\n';
            }
        }
        std::cout<<"compared="<<compared<<" same road="<<order_matches<<" same road and position="<<exact<<" same shown state="<<shown_matches<<'\n';
        std::cout<<"placed="<<placed<<" position mismatches="<<position_mismatches<<char(10);
        if(persistent_session) {
            std::cout<<"layout passes on the persistent session="<<session_passes<<char(10);
            if(session_passes<2) {std::cerr<<"label_place_check: the layout passes did not use the persistent session"<<char(10);return 1;}
        }
        return position_mismatches==0 && shown_matches==compared && placed>0?0:1;
    } catch(const std::exception& e) {std::cerr<<"label_place_check: "<<e.what()<<'\n';return 2;}
}
