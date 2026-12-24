#include "videlicet/map_labels.hpp"
#include "videlicet/camera.hpp"
#include "videlicet/container_reference.hpp"
#include "videlicet/cwm_basemap.hpp"
#include "videlicet/data_point_design.hpp"
#include "videlicet/label_manager.hpp"
#include "videlicet/map_lines.hpp"
#include "videlicet/navigator.hpp"
#include "videlicet/render.hpp"
#include "videlicet/shapefile.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>

namespace videlicet::render {
namespace {
using runtime::Instance;

std::optional<std::size_t> plugin_on(const Instance& instance,const std::string& name,std::optional<std::size_t> container) {
    const auto& plugins=instance.source().function_plugins;
    for(std::size_t p=0;p<plugins.size();++p)
        if(plugins[p].name==name && plugins[p].container==container && (!container || !instance.removed(*container))) return p;
    return std::nullopt;
}
double number(const Instance& instance,std::size_t plugin,const std::string& name,double fallback) {
    if(const auto f=instance.function_float(plugin,name)) return *f;
    if(const auto i=instance.function_integer(plugin,name)) return *i;
    if(const auto b=instance.function_bool(plugin,name)) return *b;
    return fallback;
}
std::filesystem::path data_path(const std::filesystem::path& pool,const std::string& path) {
    std::string lower=path;for(auto& c:lower) c=char(std::tolower((unsigned char)c));
    if(lower.rfind("$data_root",0)==0) return pool/std::filesystem::path(path.substr(10)).relative_path();
    if(const auto at=lower.find("\\viz\\data\\");at!=std::string::npos) return pool/std::filesystem::path(path.substr(at+10));
    return path;
}
// The container above the manager that carries I2Map (sub_10005960 case 2 walks level_up until found).
std::optional<std::size_t> map_container(const Instance& instance,std::size_t manager) {
    const auto& source=instance.source();
    for(auto at=source.function_plugins[manager].container;at;at=source.containers[*at].parent)
        if(plugin_on(instance,"I2Map",at)) return at;
    return std::nullopt;
}
std::optional<std::size_t> target_container(const Instance& instance,std::size_t manager,std::size_t hop) {
    const auto& source=instance.source();
    const auto reference=instance.function_string(manager,"DesignTargetContainer").value_or("");
    if(!reference.empty() && reference[0]!='#') {
        try {if(const auto found=scene::numeric_container_reference(source,reference)) return found;}
        catch(const std::exception&) {}
    }
    // The saved path is authoring-time; otherwise the container under the map that runs DoLayout.
    std::optional<std::size_t> found;
    const auto walk=[&](auto&& self,std::size_t c)->void {
        if(found || instance.removed(c)) return;
        if(plugin_on(instance,"I2DesignAutoLayout",c)) {found=c;return;}
        for(const auto child:source.containers[c].children) self(self,child);
    };
    walk(walk,hop);
    return found;
}
// Scale and translation accumulated from the roots down to (and including) `container`.
struct Chain {scene::Vec3 scale{1,1,1},position{0,0,0};};
Chain chain_of(const Instance& instance,std::size_t container,bool include_self) {
    const auto& source=instance.source();
    std::vector<std::size_t> path;
    for(auto at=std::optional<std::size_t>(container);at;at=source.containers[*at].parent) path.push_back(*at);
    std::reverse(path.begin(),path.end());
    if(!include_self && !path.empty()) path.pop_back();
    Chain chain;
    for(const auto c:path) {
        const auto& pose=instance.pose()[c];
        const auto s=pose.scaling.value_or(scene::Vec3{1,1,1});
        const auto p=pose.position.value_or(scene::Vec3{});
        chain.position={chain.position.x+chain.scale.x*p.x,chain.position.y+chain.scale.y*p.y,chain.position.z+chain.scale.z*p.z};
        chain.scale={chain.scale.x*s.x,chain.scale.y*s.y,chain.scale.z*s.z};
    }
    return chain;
}
bool has_plugin(const Instance& instance,std::size_t container,const std::string& name) {
    return plugin_on(instance,name,container).has_value();
}
void set_label_text(Instance& instance,std::size_t design,const std::string& text) {
    // I2RoadLabelDesign OnChanged (RoadLabel): the descendant named "Label" gets the text.
    const auto& source=instance.source();
    const auto walk=[&](auto&& self,std::size_t c)->bool {
        for(const auto child:source.containers[c].children) {
            std::string lower=source.containers[child].name;for(auto& ch:lower) ch=char(std::tolower((unsigned char)ch));
            if(lower=="label" && source.containers[child].text_state) {instance.set_text(child,text+std::string(1,char(10)));return true;}
            if(self(self,child)) return true;
        }
        return false;
    };
    walk(walk,design);
}
Result measure_pass(const Instance& instance,const MapLabelOptions& options,const FrameSelection& selection) {
    if(options.measure_frame) return options.measure_frame(selection);
    return frame(instance,options.pool,options.output_width,options.output_height,options.output_aspect,selection);
}
}

std::optional<std::size_t> road_label_layout_plugin(const Instance& instance,std::size_t manager) {
    const auto hop=map_container(instance,manager);
    if(!hop) return std::nullopt;
    const auto target=target_container(instance,manager,*hop);
    if(!target) return std::nullopt;
    return plugin_on(instance,"I2DesignAutoLayout",target);
}

RoadLabelState road_label_cut(Instance& instance,std::size_t manager,const MapLabelOptions& options) {
    RoadLabelState state;
    const auto hop=map_container(instance,manager);
    if(!hop) {state.diagnostics.push_back("I2DesignAutoLayout: can't get geo ref or image size (no I2Map above the manager)");return state;}
    const auto client=plugin_on(instance,"CWMClient",hop);
    if(!client) {state.diagnostics.push_back("I2DesignAutoLayout: can't get geo ref or image size (no CWMClient)");return state;}
    std::string diagnostic;
    const auto view=cwm_view(instance,*client,options.map_directories,&diagnostic);
    if(!view) {state.diagnostics.push_back("I2DesignAutoLayout: can't get geo ref or image size: "+diagnostic);return state;}
    try {
        const auto shp_path=data_path(options.pool,instance.function_string(manager,"FileName").value_or(""));
        const auto shapes=geometry::shape_data(shp_path,true);
        const auto& shp=shapes->shp;
        const auto& dbf=shapes->dbf;
        road_labels::CutParameters cut;
        cut.window={view->west,view->south,view->east,view->north};
        state.window={view->west,view->south,view->east,view->north};state.have_window=true;
        cut.image_width=view->width;cut.image_height=view->height;
        cut.type_column=std::size_t(number(instance,manager,"ShpRoadTypeColumn",0));
        cut.label_column=std::size_t(number(instance,manager,"ShpRoadLabelColumn",1));
        state.roads=road_labels::cut(shp,dbf,cut);
        road_labels::order(state.roads);
        state.cut_done=true;
    } catch(const std::exception& e) {state.diagnostics.push_back(std::string("I2RoadLabelManager cut: ")+e.what());}
    return state;
}

void road_label_place(Instance& instance,std::size_t manager,RoadLabelState& state,const MapLabelOptions&) {
    state.designs.clear();
    const auto hop=map_container(instance,manager);
    if(!hop) return;
    const auto target=target_container(instance,manager,*hop);
    const auto layout=target?plugin_on(instance,"I2DesignAutoLayout",target):std::nullopt;
    if(!target || !layout) {state.diagnostics.push_back("I2DesignAutoLayout: dest not valid");return;}
    // Existing designs under the target are deleted first (the container_delete in Place's first loop).
    const auto existing=instance.source().containers[*target].children;
    for(const auto child:existing) if(has_plugin(instance,child,"I2RoadLabelDesign")) instance.delete_container(child,runtime::TreeDelete::all);
    // OPTS: MaxLabels.
    const int max_labels=int(number(instance,*layout,"MaxLabels",15));
    // Designs are the manager container's own I2RoadLabelDesign children.
    const auto manager_container=*instance.source().function_plugins[manager].container;
    std::vector<std::size_t> templates;
    std::vector<std::string> types;
    for(const auto child:instance.source().containers[manager_container].children) {
        const auto design=plugin_on(instance,"I2RoadLabelDesign",child);
        if(!design) continue;
        templates.push_back(child);
        types.push_back(instance.function_string(*design,"RoadType").value_or(""));
    }
    const auto steps=road_labels::plan_place(state.roads,max_labels,types);
    for(const auto& step:steps) {
        const auto& children=instance.source().containers[*target].children;
        std::size_t clone;
        if(children.empty()) clone=instance.copy_container(templates[step.design],*target,runtime::TreePlace::first_child);
        else clone=instance.copy_container(templates[step.design],children.back(),runtime::TreePlace::next_sibling);
        if(const auto design=plugin_on(instance,"I2RoadLabelDesign",clone)) instance.set_function_string(*design,"RoadLabel",state.roads[step.road].label);
        set_label_text(instance,clone,state.roads[step.road].label);
        state.designs.push_back({clone,step.road});
    }
}

namespace {
data_point::Transform transform_of(const Instance& instance,std::size_t container) {
    const auto& pose=instance.pose()[container];
    data_point::Transform t;
    if(pose.position) t.position={pose.position->x,pose.position->y,pose.position->z};
    if(pose.rotation) t.rotation={pose.rotation->x,pose.rotation->y,pose.rotation->z};
    if(pose.scaling) t.scaling={pose.scaling->x,pose.scaling->y,pose.scaling->z};
    if(pose.center) t.center={pose.center->x,pose.center->y,pose.center->z};
    return t;
}
// Transforms from the scene root down to `container` (inclusive or not).
std::vector<data_point::Transform> chain_transforms(const Instance& instance,std::size_t container,bool include_self) {
    const auto& source=instance.source();
    std::vector<std::size_t> path;
    for(auto at=std::optional<std::size_t>(container);at;at=source.containers[*at].parent) path.push_back(*at);
    std::reverse(path.begin(),path.end());
    if(!include_self && !path.empty()) path.pop_back();
    std::vector<data_point::Transform> chain;
    for(const auto c:path) chain.push_back(transform_of(instance,c));
    return chain;
}
// CONTAINER::get_bounding_box leaves the plugin's zero-initialised corners when the subtree has no geometry.
data_point::Box box_of(const std::map<std::size_t,std::array<float,6>>& boxes,std::size_t container) {
    const auto found=boxes.find(container);
    return found==boxes.end()?data_point::Box{}:found->second;
}
}

MapLabelReport design_auto_layout(Instance& instance,std::size_t layout,RoadLabelState* roads,const MapLabelOptions& options) {
    MapLabelReport report;
    if(roads) {report.roads=roads->roads.size();report.diagnostics=roads->diagnostics;}
    const auto& source0=instance.source();
    const auto target=source0.function_plugins[layout].container;
    if(!target) return report;
    // The designs DoLayout works on are the children of the I2DesignAutoLayout container, in order.
    const auto live_children=[&]{
        std::vector<std::size_t> list;
        for(const auto child:instance.source().containers[*target].children) if(!instance.removed(child)) list.push_back(child);
        return list;
    };
    const auto city_plugin=[&](std::size_t container)->std::optional<std::size_t> {return plugin_on(instance,"I2DataPointDesign",container);};
    const auto city_type=[&](std::size_t container)->int {const auto p=city_plugin(container);return p?int(number(instance,*p,"DesignType",0)):2;};
    std::vector<std::pair<std::size_t,std::size_t>> road_designs; // container, road index
    if(roads) road_designs=roads->designs;
    bool any_city=false;
    for(const auto child:live_children()) if(city_plugin(child) && city_type(child)<2) any_city=true;
    if(road_designs.empty() && !any_city) return report;
    // Find the I2Map container above the target.
    std::optional<std::size_t> hop;
    for(auto at=target;at;at=source0.containers[*at].parent) if(plugin_on(instance,"I2Map",at)) {hop=at;break;}
    if(!hop) {report.diagnostics.push_back("I2DesignAutoLayout: no I2Map above the design target");return report;}
    const auto i2map=*plugin_on(instance,"I2Map",hop);
    const int max_labels=int(number(instance,layout,"MaxLabels",15));
    data_point::AutoLayoutData auto_layout;
    auto_layout.move_amount=float(number(instance,layout,"MoveAmount",0));
    auto_layout.move_steps=int(number(instance,layout,"MoveStep",4));
    auto_layout.max_labels=max_labels;
    // Pass 2 measurements: the I2Map plane (its children hidden) and each design's box.
    std::array<float,6> plane{};
    try {
        std::map<std::size_t,bool> saved;
        for(const auto child:instance.source().containers[*hop].children) {saved[child]=instance.visible(child);instance.set_visible(child,false);}
        FrameSelection selection;selection.measure={*hop};selection.readback=false;selection.measure_only=true;
        const auto frame_result=measure_pass(instance,options,selection);
        for(const auto& [child,was] : saved) instance.set_visible(child,was);
        const auto found=frame_result.measured.find(*hop);
        if(found==frame_result.measured.end()) {report.diagnostics.push_back("I2Map plane bounds unavailable (basemap not applied?)");return report;}
        plane=found->second;
    } catch(const std::exception& e) {report.diagnostics.push_back(std::string("I2Map plane: ")+e.what());return report;}
    // Containers whose local subtree box the designs need: road labels, city designs and, for the multi
    // design type, each child (CalcMultiDesign measures the child, not the design).
    std::map<std::size_t,std::array<float,6>> boxes;
    std::vector<Result::FocusCameraChange> focus_cameras;
    std::map<std::size_t,scene::Vec3> wposition;
    try {
        FrameSelection selection;selection.readback=false;selection.measure_only=true;
        for(const auto& design:road_designs) selection.measure.push_back(design.first);
        for(const auto child:live_children()) {
            if(!city_plugin(child) || city_type(child)>=2) continue;
            selection.measure.push_back(child);
            if(city_type(child)==1) for(const auto grandchild:instance.source().containers[child].children) selection.measure.push_back(grandchild);
        }
        const auto frame_result=measure_pass(instance,options,selection);
        boxes=frame_result.measured;
        focus_cameras=frame_result.focus_camera_changes;
        wposition=frame_result.wposition_positions;
        for(const auto& warning:frame_result.warnings) if(warning.find(": measurement: ")!=std::string::npos) report.diagnostics.push_back(warning);
        // INIT sends NavScale "RFSH" first: the design's scale follows the navigator distance.
        for(const auto& change:frame_result.navscale_changes) {
            bool is_design=false;
            for(const auto& design:road_designs) is_design=is_design||design.first==change.container;
            for(const auto child:live_children()) is_design=is_design||(child==change.container && city_plugin(child));
            if(is_design) instance.set_override(change.container,3,{change.scale,change.scale,change.scale});
        }
    } catch(const std::exception& e) {report.diagnostics.push_back(std::string("label boxes: ")+e.what());return report;}
    // I2Map's world matrix (translation and scale of the chain) and OPTS clip percentages.
    const auto map_chain=chain_of(instance,*hop,true);
    road_labels::DesignView base;
    base.min_x=plane[0];base.max_x=plane[3];base.min_y=plane[1];base.max_y=plane[4];
    base.view_min_x=float(double(plane[0])*map_chain.scale.x+map_chain.position.x);
    base.view_max_x=float(double(plane[3])*map_chain.scale.x+map_chain.position.x);
    base.view_min_y=float(double(plane[1])*map_chain.scale.y+map_chain.position.y);
    base.view_max_y=float(double(plane[4])*map_chain.scale.y+map_chain.position.y);
    const road_labels::ClipPercent clip_percent{float(number(instance,i2map,"clipLeft",0)),float(number(instance,i2map,"clipRight",0)),
                                                float(number(instance,i2map,"clipTop",0)),float(number(instance,i2map,"clipBottom",0))};
    road_labels::apply_clip(base,clip_percent);
    // The manager's step and margin were sent with ROAD; recover them from the state's manager plugin.
    int pixel_step=10,pixel_margin=60;
    for(std::size_t p=0;p<instance.source().function_plugins.size();++p)
        if(instance.source().function_plugins[p].name=="I2RoadLabelManager" && !instance.removed(instance.source().function_plugins[p].container.value_or(0))) {
            pixel_step=int(number(instance,p,"PixelStep",10));pixel_margin=int(number(instance,p,"PixelMargin",60));break;
        }
    // ROAD sends the georeference window centre; the road design reports it as the label's lat/lon (30 degree prefilter).
    float road_lon=0,road_lat=0;
    if(roads && roads->have_window) {
        road_lon=float((roads->window[0]+roads->window[2])/2.0);
        road_lat=float((roads->window[1]+roads->window[3])/2.0);
    }
    // Road candidates exist only from pass 2 on (I2RoadLabelDesign INIT).
    struct RoadCandidates {std::vector<road_labels::Candidate> list;road_labels::SolverLabel label;};
    std::map<std::size_t,RoadCandidates> road_candidates;
    const auto build_road_candidates=[&]{
        if(!road_candidates.empty() || !roads) return;
        for(const auto& design:road_designs) {
            const auto container=design.first;
            auto view=base;
            const auto bx=boxes.find(container);
            const auto own=chain_of(instance,container,true);
            if(bx!=boxes.end()) {
                view.label_width=float(double(bx->second[3]-bx->second[0])*own.scale.x);
                view.label_height=float(double(bx->second[4]-bx->second[1])*own.scale.y);
            }
            view.z=instance.pose()[container].position.value_or(scene::Vec3{}).z;
            RoadCandidates entry;
            entry.list=road_labels::candidates(roads->roads[design.second],pixel_step,pixel_margin,view);
            entry.label.lat=road_lat;entry.label.lon=road_lon;
            for(const auto& c:entry.list)
                entry.label.presets.push_back({c.x-view.label_width*0.5f,c.y-view.label_height*0.5f,view.label_width*0.5f+c.x,view.label_height*0.5f+c.y,c.x,c.y});
            if(std::getenv("LABEL_DEBUG_CANDIDATES") && road_candidates.size()==std::size_t(std::atoi(std::getenv("LABEL_DEBUG_CANDIDATES")))) {
                std::cerr<<"label "<<road_candidates.size()<<" size=("<<view.label_width<<","<<view.label_height<<") plane x=["<<view.min_x<<","<<view.max_x<<"] y=["<<view.min_y<<","<<view.max_y<<"] view=["<<view.view_min_x<<","<<view.view_max_x<<"]x["<<view.view_min_y<<","<<view.view_max_y<<"]"<<'\n';
                for(std::size_t k=0;k<entry.list.size();++k) std::cerr<<"  cand "<<k<<" ("<<entry.list[k].x<<","<<entry.list[k].y<<") edge="<<road_labels::edge_distance(view,entry.list[k].x,entry.list[k].y)<<'\n';
            }
            road_candidates.emplace(container,std::move(entry));
        }
    };
    // UpdateMapData 10004DE0: the I2Map container's geometry frame, clipped by the I2Map percentages.
    data_point::Clip city_clip;
    if(any_city) {
        try {
            const auto frame0=data_point::container_frame(plane,data_point::absolute_matrix(chain_transforms(instance,*hop,true)));
            city_clip=data_point::clip_box(frame0,{clip_percent.left,clip_percent.right,clip_percent.top,clip_percent.bottom});
        } catch(const std::exception& e) {report.diagnostics.push_back(std::string("I2DataPointDesign: ")+e.what());return report;}
    }
    struct City {
        data_point::Design design;
        std::array<float,3> initial{0,0,0};
        float lon=0,lat=0;
        std::optional<std::size_t> wposition_plugin;
    };
    std::map<std::size_t,City> cities;
    for(const auto child:live_children()) {
        if(!city_plugin(child)) continue;
        City city;
        city.design.type=city_type(child);
        // WPosition.setContPosition 100016E0 sends LALO {lon, lat, x, y, z} to the design (found by CheckLabel) whenever it
        // updates the position; without a WPosition the constructor values stay (0, 0, 0).
        city.wposition_plugin=plugin_on(instance,"WPosition",child);
        if(city.wposition_plugin && city.design.is_label()) {
            const auto found=wposition.find(child);
            if(found==wposition.end()) {
                report.diagnostics.push_back("I2DataPointDesign: WPosition position unavailable on "+instance.source().containers[child].name+" (no georeference?)");
                continue;
            }
            city.initial={found->second.x,found->second.y,found->second.z};
            city.lon=float(number(instance,*city.wposition_plugin,"longitude",0)+number(instance,*city.wposition_plugin,"LongitudeOffset",0));
            city.lat=float(number(instance,*city.wposition_plugin,"latitude",0)+number(instance,*city.wposition_plugin,"LatitudeOffset",0));
        }
        cities.emplace(child,std::move(city));
    }
    // HideAndShowLabels through the map camera (FocusOnMap "Camera", 1-based).
    road_labels::ScreenCulling screen_culling=road_labels::ScreenCulling::center;
    road_labels::ScreenWindow screen_window{0,double(options.output_width),0,double(options.output_height)};
    road_labels::Projector project_point=[](double x,double y){return std::array<double,2>{x,y};};
    bool projected=false;
    {
        const auto& source=instance.source();
        std::optional<std::size_t> settings;
        for(std::size_t p=0;p<source.function_plugins.size();++p) if(source.function_plugins[p].name=="LabelManager" && !source.function_plugins[p].container) {
            screen_culling=road_labels::ScreenCulling(int(number(instance,p,"ScreenCullingMode",0)));break;
        }
        for(std::size_t p=0;p<source.function_plugins.size();++p) if(source.function_plugins[p].name=="3DMapSetting" && !source.function_plugins[p].container) settings=p;
        std::optional<std::size_t> focus;
        for(std::size_t p=0;p<source.function_plugins.size();++p) if(source.function_plugins[p].name=="FocusOnMap" && source.function_plugins[p].stored_flag) focus=p;
        try {
            if(focus) {
                const std::size_t slot=std::size_t(std::max(1.0,number(instance,*focus,"Camera",1))-1);
                auto camera=slot<source.cameras.size()?source.cameras[slot]:scene::Camera{};
                // FocusOnMap keeps this camera over the live map window (docs/FOCUS_ON_MAP_CAMERA.md).
                for(const auto& moved:focus_cameras) if(moved.camera_slot==slot) {
                    camera.position=moved.position;camera.pan=camera.tilt=camera.twist=0;
                }
                runtime::NavigatorWindow nav;
                const int out_w=int(options.output_width),out_h=int(options.output_height);
                if(settings) {
                    float ww=float(number(instance,*settings,"windowWidthPixels",out_w)),wh=float(number(instance,*settings,"windowHeightPixels",out_h));
                    // windowUnits 0 is " Percents" (3DMapSetting sUnits; ConvertPercentsToPixels 10001E90).
                    if(number(instance,*settings,"windowUnits",0)==0) {
                        ww=runtime::navigator_window_pixels(float(number(instance,*settings,"windowWidthPercents",100)),out_w);
                        wh=runtime::navigator_window_pixels(float(number(instance,*settings,"windowHeightPercents",100)),out_h);
                    }
                    nav=runtime::navigator_window(number(instance,*settings,"windowActive",0)!=0,ww,wh,out_w,out_h);
                    if(nav.on) {
                        const int offx=int(number(instance,*settings,"windowOffsetPixelsX",0)),offy=int(number(instance,*settings,"windowOffsetPixelsY",0));
                        const int half_w=int(ww)/2,half_h=int(wh)/2;
                        screen_window={double(offx+out_w/2-half_w),double(half_w+offx+out_w/2),double(offy+out_h/2-half_h),double(half_h+offy+out_h/2)};
                    }
                }
                auto frustum=camera_frustum(camera,camera_aspect(source,options.output_aspect));
                const auto view=camera_view(camera);
                const double n=camera.near_clip;
                const double out_width=options.output_width,out_height=options.output_height;
                project_point=[=](double x,double y)->std::array<double,2> {
                    const double ex=view[0]*x+view[4]*y+view[12],ey=view[1]*x+view[5]*y+view[13],ez=view[2]*x+view[6]*y+view[14];
                    const double cx=2*n/(frustum[1]-frustum[0])*ex+(frustum[1]+frustum[0])/(frustum[1]-frustum[0])*ez;
                    const double cy=2*n/(frustum[3]-frustum[2])*ey+(frustum[3]+frustum[2])/(frustum[3]-frustum[2])*ez;
                    const double w=-ez;
                    return {(cx/w+1)*0.5*out_width,(cy/w+1)*0.5*out_height};
                };
                projected=true;
            }
        } catch(const std::exception& e) {report.diagnostics.push_back(std::string("map camera: ")+e.what());}
    }
    if(!projected) screen_culling=road_labels::ScreenCulling::none;
    // LabelManager scene settings that change what Init does (docs/LABELMANAGER_MODES_EVIDENCE.md). I2 designs report
    // supportedAlgorithms 2, so Init forces the preset algorithm whatever "algorithm" says; the overlay transform is
    // a LabelManager feature this layer does not apply (label_manager::ScreenTransformer is its tested model).
    bool focus_on_map=false;
    {
        const auto& source=instance.source();
        for(std::size_t p=0;p<source.function_plugins.size();++p)
            if(source.function_plugins[p].name=="FocusOnMap" && source.function_plugins[p].stored_flag) focus_on_map=true;
        for(std::size_t p=0;p<source.function_plugins.size();++p)
            if(focus_on_map && source.function_plugins[p].name=="LabelManager" && !source.function_plugins[p].container && number(instance,p,"EnableOverlay",0)!=0)
                report.diagnostics.push_back("LabelManager EnableOverlay is set: the overlay screen transform is not applied to this layout");
    }
    label_manager::Trigger manager;
    manager.init_message(); // I2DesignAutoLayout::DoLayout sends INIT to the LabelManager first
    // ---- one LabelManager pass ---------------------------------------------------------------------------------------
    unsigned current_pass=0;
    std::map<std::size_t,float> alphas; // SetAlpha results (percent), by container
    struct Entry {std::size_t container=0;bool city=false;std::size_t road=0;road_labels::SolverLabel label;};
    std::vector<Entry> last_entries;
    road_labels::SubsetSolveResult last_solved;
    std::vector<int> last_visibility;
    const auto alpha_of=[&](std::size_t container)->std::optional<float> {
        const auto found=alphas.find(container);
        if(found!=alphas.end()) return found->second;
        if(!instance.source().containers[container].alpha_active) return std::nullopt;
        return instance.pose()[container].alpha.value_or(1.0f)*100.0f;
    };
    std::string failure;
    // LabelManager Recalculate (Init + HideAndShowLabels(0)) over the current children.
    const auto recalculate=[&]{
        std::vector<Entry> entries;
        for(const auto child:live_children()) {
            Entry entry;entry.container=child;
            if(has_plugin(instance,child,"I2RoadLabelDesign")) {
                std::size_t at=road_designs.size();
                for(std::size_t i=0;i<road_designs.size();++i) if(road_designs[i].first==child) at=i;
                if(current_pass==2 && at<road_designs.size()) {
                    build_road_candidates();
                    entry.road=road_designs[at].second;
                    entry.label=road_candidates.at(child).label;
                } else {entry.label.lat=road_lat;entry.label.lon=road_lon;}
                entries.push_back(std::move(entry));
                continue;
            }
            const auto found=cities.find(child);
            if(found==cities.end() || !found->second.design.is_label()) continue;
            auto& city=found->second;
            entry.city=true;
            // INIT 10004F70: the container goes to m_InitialPos before the presets are measured.
            instance.set_plugin_position(child,{city.initial[0],city.initial[1],city.initial[2]});
            if(city.wposition_plugin) instance.settle_wposition(child,city.lon,city.lat);
            const auto children=instance.source().containers[child].children;
            const auto chain=chain_transforms(instance,child,false);
            const data_point::Transform own=transform_of(instance,child);
            std::function<std::optional<data_point::Preset>(int)> calc;
            if(city.design.type==0) {
                data_point::SingleInput input;
                input.ancestors=chain;input.own=own;input.box=box_of(boxes,child);input.initial=city.initial;
                input.layout=auto_layout;input.clip=city_clip;
                calc=[input](int k){return data_point::calc_single(input,k);};
            } else {
                data_point::MultiInput input;
                input.chain=chain;input.chain.push_back(own);input.clip=city_clip;
                for(const auto grandchild:children) input.children.push_back({transform_of(instance,grandchild),box_of(boxes,grandchild)});
                calc=[input](int k){return data_point::calc_multi(input,k);};
            }
            city.design.init(auto_layout,children.size(),calc);
            if(std::getenv("LABEL_DEBUG")) {
                const auto box=box_of(boxes,child);
                std::cerr<<"  city container "<<child<<" type "<<city.design.type<<" initial=("<<city.initial[0]<<","<<city.initial[1]<<","<<city.initial[2]<<") box=["<<box[0]<<","<<box[1]<<","<<box[2]<<" .. "<<box[3]<<","<<box[4]<<","<<box[5]
                         <<"] clip=["<<city_clip.left<<","<<city_clip.bottom<<" .. "<<city_clip.right<<","<<city_clip.top<<"] presets="<<city.design.presets().size()<<" locked="<<city.design.locked()
                         <<" scale="<<own.scaling[0]<<" pos=("<<own.position[0]<<","<<own.position[1]<<")\n";
            }
            entry.label.lat=city.lat;entry.label.lon=city.lon;
            entry.label.view_distance_mode=1; // I2DataPointDesign INIT 10004F70: viewDistanceMode 1, priorityMode 1 (roads report 0 and 1)
            for(const auto& p:city.design.presets()) entry.label.presets.push_back({p.left,p.bottom,p.right,p.top,p.tip_x,p.tip_y});
            entries.push_back(std::move(entry));
        }
        std::vector<road_labels::SolverLabel> labels;
        for(const auto& entry:entries) labels.push_back(entry.label);
        road_labels::SubsetSolveResult solved;
        road_labels::SubsetOptions subset_options;
        subset_options.focus_on_map=focus_on_map;
        // Init (Recalculate) clears m_bInit and runs the per-subset solve.
        manager.recalculate();
        try {solved=road_labels::solve_subsets(labels,subset_options);}
        catch(const std::exception& e) {failure=std::string("solver: ")+e.what();return;}
        // SETP: a road label moves to the chosen candidate and becomes active; a data point design runs MoveToPreset.
        for(const auto& [li,pi] : solved.set_calls) {
            const auto& entry=entries[std::size_t(li)];
            if(entry.city) {
                auto& city=cities.at(entry.container);
                const auto preset=city.design.move_to_preset(std::size_t(pi));
                if(city.design.type==0) instance.set_plugin_position(entry.container,{preset.x,preset.y,preset.z});
                else {
                    int index=0;
                    for(const auto grandchild:instance.source().containers[entry.container].children) instance.set_visible(grandchild,index++==preset.child);
                }
                if(city.wposition_plugin) instance.settle_wposition(entry.container,city.lon,city.lat);
            } else {
                const auto& c=road_candidates.at(entry.container).list[std::size_t(pi)];
                instance.set_plugin_position(entry.container,{c.x,c.y,c.z});
                instance.set_visible(entry.container,true);
            }
        }
        // HideAndShowLabels walks m_LabelData: the labels subset by subset (one subset in a FocusOnMap scene,
        // where this is the child order).
        std::vector<road_labels::ShownLabel> shown(entries.size());
        for(std::size_t k=0;k<solved.label_order.size();++k) {
            const std::size_t i=solved.label_order[k];
            auto& label=shown[k];
            label.has_presets=!labels[i].presets.empty();
            label.selected=solved.selected[i];
            label.lat=labels[i].lat;label.lon=labels[i].lon;
            label.collision_mode=labels[i].collision_mode;label.priority=labels[i].priority;
            if(solved.selected[i]>=0) label.box=labels[i].presets[std::size_t(solved.selected[i])];
        }
        const auto ordered_visibility=road_labels::visibility(shown,screen_culling,screen_window,project_point);
        last_visibility.assign(entries.size(),0);
        for(std::size_t k=0;k<solved.label_order.size();++k) last_visibility[solved.label_order[k]]=ordered_visibility[k];
        if(std::getenv("LABEL_DEBUG")) {
            std::cerr<<"pass "<<current_pass<<" culling="<<int(screen_culling)<<" window=("<<screen_window.left<<","<<screen_window.right<<","<<screen_window.bottom<<","<<screen_window.top<<") projected="<<projected<<'\n';
            for(std::size_t i=0;i<entries.size();++i) if(shown[i].has_presets) {
                const auto cx=(shown[i].box.left+shown[i].box.right)*0.5,cy=(shown[i].box.bottom+shown[i].box.top)*0.5;
                const auto pp=project_point(cx,cy);
                std::cerr<<"  "<<(entries[i].city?"city":"road")<<" "<<i<<" container "<<entries[i].container<<" presets="<<labels[i].presets.size()<<" selected="<<solved.selected[i]
                         <<" center=("<<cx<<","<<cy<<") screen=("<<pp[0]<<","<<pp[1]<<") vis="<<last_visibility[i]<<'\n';
            }
        }
        for(std::size_t i=0;i<entries.size();++i) {
            const float alpha=road_labels::alpha_for(last_visibility[i]);
            instance.set_override(entries[i].container,5,{alpha/100.0,0,0});
            alphas[entries[i].container]=alpha;
        }
        last_entries=std::move(entries);
        last_solved=std::move(solved);
    };
    // DeleteInactive("I2DataPointDesign") 10001F20: children that carry the plugin and are inactive or alpha 0.
    const auto delete_inactive=[&]()->bool {
        bool modified=false;
        for(const auto child:live_children()) {
            if(!city_plugin(child)) continue;
            const auto alpha=alpha_of(child);
            if(instance.visible(child) && (!alpha || *alpha>0.0f)) continue;
            instance.delete_container(child,runtime::TreeDelete::all);
            cities.erase(child);
            alphas.erase(child);
            modified=true;
        }
        return modified;
    };
    // HideInactiveRoadLables 10001E10.
    const auto hide_inactive=[&]{
        std::vector<road_labels::LayoutChild> children;
        const auto list=live_children();
        for(const auto child:list) {
            road_labels::LayoutChild lc;
            lc.active=instance.visible(child);
            lc.alpha=alpha_of(child);
            lc.road_design=has_plugin(instance,child,"I2RoadLabelDesign");
            children.push_back(lc);
        }
        const auto active=road_labels::hide_inactive_road_labels(children,max_labels);
        for(std::size_t k=0;k<list.size();++k) if(active[k]!=children[k].active) instance.set_visible(list[k],active[k]);
    };
    data_point::LayoutSteps steps;
    steps.pass=[&](unsigned pass) {
        current_pass=pass;
        for(auto& [container,city]:cities) city.design.pass(pass);
    };
    steps.recalculate=[&]{if(failure.empty()) recalculate();};
    steps.delete_inactive=delete_inactive;
    steps.hide_inactive_road_labels=hide_inactive;
    try {data_point::do_layout(steps);}
    catch(const std::exception& e) {report.diagnostics.push_back(std::string("I2DataPointDesign: ")+e.what());return report;}
    if(!failure.empty()) {report.diagnostics.push_back(failure);return report;}
    for(std::size_t i=0;i<last_entries.size();++i) {
        const auto& entry=last_entries[i];
        if(entry.city) {
            if(!instance.removed(entry.container)) {++report.cities;if(last_visibility[i]==2) ++report.cities_shown;}
            continue;
        }
        MapLabelReport::Label l;
        l.container=entry.container;
        const bool has_road=roads && road_candidates.count(entry.container);
        if(has_road) l.road=std::string(1,roads->roads[entry.road].type)+"-"+roads->roads[entry.road].label;
        l.candidates=entry.label.presets.size();
        l.preset=last_solved.selected[i];
        l.shown=last_visibility[i]==2 && instance.visible(l.container);
        if(l.preset>=0 && has_road) {
            const auto& list=road_candidates.at(entry.container).list;
            l.x=list[std::size_t(l.preset)].x;l.y=list[std::size_t(l.preset)].y;
        }
        report.labels.push_back(l);
        report.with_candidates+=l.candidates>0;
        report.shown+=l.shown;
    }
    report.designs=road_designs.size();
    // Once the three Recalculate commands have run m_bInit is clear: a following field does not re-solve (PLUGIN_EXEC_PER_FIELD).
    report.init_runs=manager.inits();
    report.per_field_inits=manager.per_field(false)?1:0;
    return report;
}

MapLabelReport road_label_layout(Instance& instance,std::size_t layout,RoadLabelState& state,const MapLabelOptions& options) {
    return design_auto_layout(instance,layout,&state,options);
}

std::vector<MapLabelReport> place_map_labels(Instance& instance,const MapLabelOptions& options) {
    std::vector<MapLabelReport> reports;
    std::map<std::size_t,RoadLabelState> states; // by I2DesignAutoLayout plugin
    const auto count=instance.source().function_plugins.size();
    for(std::size_t p=0;p<count;++p) {
        const auto& record=instance.source().function_plugins[p];
        if(record.name!="I2RoadLabelManager" || !record.container || instance.removed(*record.container)) continue;
        auto state=road_label_cut(instance,p,options);
        if(state.cut_done) road_label_place(instance,p,state,options);
        else {MapLabelReport r;r.diagnostics=state.diagnostics;reports.push_back(std::move(r));}
        if(const auto layout=road_label_layout_plugin(instance,p)) states[*layout]=std::move(state);
    }
    // DoLayout runs for every I2DesignAutoLayout, with or without a road manager (RadSat has none).
    for(std::size_t p=0;p<count;++p) {
        const auto& record=instance.source().function_plugins[p];
        if(record.name!="I2DesignAutoLayout" || !record.container || instance.removed(*record.container)) continue;
        const auto found=states.find(p);
        reports.push_back(design_auto_layout(instance,p,found==states.end()?nullptr:&found->second,options));
    }
    return reports;
}
}
