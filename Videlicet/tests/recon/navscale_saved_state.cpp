#include "videlicet/cwm_basemap.hpp"
#include "videlicet/navigator.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <vector>
// Ground-truth check for NavScale and the FocusOnMap navigator distance: viz.exe
// saved each map scene after the plugins ran, so (a) FocusOnMap's saved
// AbsoluteDistance is CalcPosition's own output and (b) each NavScale owner's
// authored scaling is NavScale's own output for that distance, where NavScale ran.
// Recompute both from the saved scene (basemap georeference supplied by --maps) and
// report every container or scene where they differ.
//
//   navscale_saved_state <scene-directory> <pool-directory> [--maps <dir>] [--width W --height H] [--aspect A] [--tolerance T]
// The frame is W x H (default 720x480 at 4:3; otherwise the aspect is W/H unless --aspect is given). --tolerance is the relative FocusOnMap distance tolerance
// (default 1e-4; an HD scene saved in Viz Artist's 1368x770 window is only within ~3e-3 of a 1920x1080 render).
// Also reports, per scene, how the FocusOnMap camera the renderer places compares with the saved camera
// (CFocusOnMap::UpdateCameraNow reproduces it at the saved view; x and y must agree, z follows the distance).
//
// NavScale instances are classified with CONTAINER::calculate_local_data 0058E8E0 (runtime::container_visited): where it visits the
// container the engine runs OnExecPerField every field and the saved scaling must equal the computed one ("visited"); where it does not
// (a label-design template under an inactive container) nothing recomputes the scaling and the saved value is whatever was last stored
// ("unvisited"), so a difference there is reported as UNVISITED-STALE, not as a formula error. Exit status is nonzero only for a
// visited difference, a distance or camera difference, or a scene failure. NAVSCALE_ALL=1 also lists every matching visited instance.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc<3) throw std::runtime_error("navscale_saved_state <scene-directory> <pool-directory> [--maps <dir>]");
        std::vector<std::filesystem::path> maps;
        unsigned frame_width=720,frame_height=480;
        std::optional<double> frame_aspect;
        float tolerance=1e-4f;
        std::size_t camera_match=0,camera_differ=0;
        for(int i=3;i<argc;++i) {
            const std::string_view option=argv[i];
            if(option=="--maps" && i+1<argc) maps.emplace_back(argv[++i]);
            else if(option=="--width" && i+1<argc) frame_width=unsigned(std::stoul(argv[++i]));
            else if(option=="--height" && i+1<argc) frame_height=unsigned(std::stoul(argv[++i]));
            else if(option=="--aspect" && i+1<argc) frame_aspect=std::stod(argv[++i]);
            else if(option=="--tolerance" && i+1<argc) tolerance=std::stof(argv[++i]);
        }
        if(!frame_aspect) frame_aspect=frame_width==720 && frame_height==480?4.0/3.0:double(frame_width)/frame_height;
        std::size_t matched_visited=0,differed_visited=0,matched_unvisited=0,stale_unvisited=0;
        std::set<float> scene_distances;
        std::vector<std::pair<std::string,double>> all_distances,stale_implied;
        std::size_t scenes=0,distance_match=0,distance_differ=0,plugins=0,matched=0,differed=0,unavailable=0,failures=0;
        const auto close=[](float a,float b,float tolerance){return std::abs(a-b)<=tolerance*std::max(1.0f,std::abs(b));};
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            const auto source=scene::read(file,peak::parse_tags(file.payload));
            std::size_t navscales=0;
            for(const auto& plugin:source.function_plugins) if(plugin.name=="NavScale" && plugin.stored_flag && plugin.container) ++navscales;
            if(navscales==0) continue;
            ++scenes;
            std::cout<<"SCENE "<<entry.path().generic_string()<<'\n';
            runtime::Instance instance(source);
            if(!maps.empty()) (void)render::apply_cwm_basemaps(instance,maps);
            render::FrameSelection selection;
            // Render through the camera FocusOnMap drives (Camera parameter, 1-based).
            for(std::size_t p=0;p<source.function_plugins.size();++p)
                if(source.function_plugins[p].name=="FocusOnMap" && source.function_plugins[p].stored_flag)
                    if(const auto camera=instance.function_integer(p,"Camera")) {selection.camera=unsigned(std::max(1,int(*camera))-1);break;}
            render::Result result;
            try {result=render::frame(instance,argv[2],frame_width,frame_height,*frame_aspect,selection);}
            catch(const std::exception& error) {++failures;std::cout<<"FAIL "<<entry.path().filename().string()<<": "<<error.what()<<'\n';continue;}
            if(result.navscale_changes.empty()) {
                ++unavailable;
                std::cout<<"UNAVAILABLE "<<entry.path().filename().string()<<" (no navigator distance; basemap georeference needed)\n";
                continue;
            }
            for(std::size_t p=0;p<source.function_plugins.size();++p) {
                const auto& plugin=source.function_plugins[p];
                if(plugin.name!="FocusOnMap" || !plugin.stored_flag) continue;
                const auto saved_absolute=instance.function_float(p,"AbsoluteDistance").value_or(0);
                const auto saved_zoom=instance.function_float(p,"fExtraZoom").value_or(0);
                const float expected=float((100.0-double(saved_zoom))*double(saved_absolute)/100.0);
                if(close(result.navscale_changes.front().distance,expected,tolerance)) ++distance_match;
                else {
                    ++distance_differ;
                    std::cout<<"DISTANCE "<<entry.path().filename().string()<<" saved="<<expected<<" computed="<<result.navscale_changes.front().distance<<'\n';
                }
                break;
            }
            for(const auto& change:result.focus_camera_changes) {
                const auto& before=change.authored;const auto& after=change.position;
                const bool same=close(after.x,before.x,1e-3f) && close(after.y,before.y,1e-3f) && close(after.z,before.z,tolerance*2);
                if(same) ++camera_match;
                else {
                    ++camera_differ;
                    std::cout<<"CAMERA "<<entry.path().filename().string()<<" slot "<<change.camera_slot<<" saved=("<<before.x<<','<<before.y<<','<<before.z
                             <<") placed=("<<after.x<<','<<after.y<<','<<after.z<<")\n";
                }
            }
            // CONTAINER::calculate_local_data 0058E8E0 runs a container's plugins (NavScale::OnExecPerField included) only when
            // `function != nullptr || (active && scaling > 0)` holds for it and every ancestor; runtime::container_visited is that
            // test. A NavScale on a container it skips never recomputes: the saved scaling is what the engine keeps (until a label
            // design INIT sends 'RFSH'), so the saved value is not evidence about the formula there.
            std::vector<char> has_function(source.containers.size(),0);
            for(const auto& other:source.function_plugins) if(other.container && *other.container<has_function.size()) has_function[*other.container]=1;
            const auto gate_of=[&](std::size_t c) {
                const auto& node=source.containers[c];
                const auto scale=node.transform.scaling.value_or(scene::Vec3{1,1,1});
                return runtime::ContainerGate{has_function[c]!=0,node.visible,scale.x,scale.y,scale.z};
            };
            const auto parent_of=[&](std::size_t c) {return source.containers[c].parent;};
            const auto drawn=[&](std::size_t index) {
                for(std::optional<std::size_t> c=index;c;c=source.containers[*c].parent) if(!source.containers[*c].visible) return false;
                return true;
            };
            const auto host_plugins=[&](std::size_t container) {
                std::string names;
                for(const auto& other:source.function_plugins)
                    if(other.container==container && other.name!="NavScale") names+=(names.empty()?"":"+")+other.name;
                return names;
            };
            for(const auto& change:result.navscale_changes) {
                ++plugins;
                const auto saved=source.containers[change.container].transform.scaling.value_or(scene::Vec3{1,1,1});
                const bool agrees=close(change.scale,saved.x,1e-3f) && close(change.scale,saved.y,1e-3f) && close(change.scale,saved.z,1e-3f);
                const auto blocking=runtime::first_unvisited_container(change.container,parent_of,gate_of);
                // The scale implied for this container at the saved value, as a distance (near is negligible).
                const double implied=change.scale>0?double(change.distance)*saved.x/change.scale:0.0;
                scene_distances.insert(change.distance);
                if(agrees) ++matched;
                if(change.per_field==bool(blocking)) {std::cout<<"INCONSISTENT per_field flag for container "<<change.container<<'\n';++differed;}
                if(!blocking) {
                    if(agrees) {
                        ++matched_visited;
                        if(std::getenv("NAVSCALE_ALL") || !drawn(change.container)) {
                            std::cout<<"MATCH "<<entry.path().filename().string()<<" container "<<change.container<<" ("<<source.containers[change.container].name<<") "
                                     <<(drawn(change.container)?"drawn":"inactive-but-visited");
                            // The inactive containers on the way up and whether each carries a function (the short-circuit that visits it).
                            if(!drawn(change.container))
                                for(std::optional<std::size_t> c=change.container;c;c=source.containers[*c].parent)
                                    if(!source.containers[*c].visible) std::cout<<" [inactive "<<*c<<" '"<<source.containers[*c].name<<"' function="<<int(has_function[*c])<<"]";
                            std::cout<<" distance="<<change.distance<<" scale="<<change.scale<<'\n';
                        }
                        continue;
                    }
                    ++differed;++differed_visited;
                    std::cout<<"DIFFER "<<entry.path().filename().string()<<" container "<<change.container<<" ("<<source.containers[change.container].name
                             <<") VISITED distance="<<change.distance<<" saved=("<<saved.x<<','<<saved.y<<','<<saved.z<<") got="<<change.scale<<'\n';
                    continue;
                }
                if(agrees) ++matched_unvisited;else ++stale_unvisited;
                const auto& block=source.containers[*blocking];
                const auto block_scale=block.transform.scaling.value_or(scene::Vec3{1,1,1});
                std::cout<<(agrees?"UNVISITED-CONSISTENT ":"UNVISITED-STALE      ")<<entry.path().filename().string()<<" container "<<change.container
                         <<" ("<<source.containers[change.container].name<<" +"<<host_plugins(change.container)<<") blocked at "<<*blocking<<" ('"<<block.name
                         <<"' active="<<block.visible<<" function="<<int(has_function[*blocking])<<" scale="<<block_scale.x<<','<<block_scale.y<<','<<block_scale.z
                         <<") distance="<<change.distance<<" implied="<<implied<<" saved="<<saved.x<<" computed="<<change.scale
                         <<" ratio="<<(saved.x!=0?change.scale/saved.x:0.0f)<<'\n';
                if(!agrees) stale_implied.push_back({entry.path().filename().string()+"#"+std::to_string(change.container),implied});
            }
            for(const auto distance:scene_distances) all_distances.push_back({entry.path().filename().string(),distance});
            scene_distances.clear();
        }
        // Does a stale value equal the navigator distance of some scene in this pool (a template copied between scenes)?
        for(const auto& stale:stale_implied) {
            std::string hits;
            for(const auto& distance:all_distances)
                if(std::abs(distance.second-stale.second)<=2e-4*std::max(1.0,stale.second))
                    hits+=" "+distance.first+"("+std::to_string(distance.second)+")";
            std::cout<<"STALE-IMPLIED "<<stale.first<<" implied="<<stale.second
                     <<(hits.empty()?" equals no scene's navigator distance in this pool":" equals the navigator distance of"+hits)<<'\n';
        }
        std::cout<<"scenes="<<scenes<<" unavailable="<<unavailable<<" focus_distance_matches_saved="<<distance_match
                 <<" focus_distance_differs="<<distance_differ<<" navscale_plugins="<<plugins<<" matched_saved_scaling="<<matched
                 <<" differed(visited)="<<differed<<" scene_failures="<<failures
                 <<" focus_camera_matches_saved="<<camera_match<<" focus_camera_differs="<<camera_differ<<'\n';
        std::cout<<"visited: matched="<<matched_visited<<" differed="<<differed_visited
                 <<"; unvisited by calculate_local_data: consistent_with_computed="<<matched_unvisited<<" stale="<<stale_unvisited<<'\n';
        return differed==0 && distance_differ==0 && camera_differ==0 && failures==0?0:1;
    } catch(const std::exception& error) {
        std::cerr<<"navscale_saved_state: "<<error.what()<<'\n';return 2;
    }
}
