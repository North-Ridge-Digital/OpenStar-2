#include "videlicet/cwm_basemap.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include "videlicet/road_labels.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/shapefile.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
// Ground-truth check for the map label-placement chain. viz.exe saved the map
// scene after I2RoadLabelManager Cut/Place and I2DesignAutoLayout Place had run,
// so the design containers under DesignTargetContainer are the placement's own
// output: their order is Cut's road order and their labels are Place's picks.
//
//   label_saved_state <scene.peak> <pool-directory> --maps <dir>
namespace {
using namespace videlicet;
std::string text_param(const scene::FunctionPlugin& plugin,const std::string& name) {
    for(const auto& p:plugin.parameters) if(p.name==name) if(const auto* s=std::get_if<std::string>(&p.value)) return *s;
    return {};
}
int int_param(const scene::FunctionPlugin& plugin,const std::string& name,int fallback) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(const auto* u=std::get_if<std::uint32_t>(&p.value)) return int(*u);
        if(const auto* f=std::get_if<float>(&p.value)) return int(*f);
    }
    return fallback;
}
std::filesystem::path data_path(const std::filesystem::path& pool,const std::string& path) {
    std::string lower=path;for(auto& c:lower) c=char(std::tolower((unsigned char)c));
    if(lower.rfind("$data_root",0)==0) return pool/std::filesystem::path(path.substr(10)).relative_path();
    if(const auto at=lower.find("\\viz\\data\\");at!=std::string::npos) return pool/std::filesystem::path(path.substr(at+10));
    return path;
}
}
int main(int argc,char** argv) {
    try {
        if(argc<3) throw std::runtime_error("label_saved_state <scene.peak> <pool-directory> --maps <dir>");
        std::vector<std::filesystem::path> maps;
        std::filesystem::path shp_override;
        for(int i=3;i<argc;++i) if(std::string_view(argv[i])=="--maps" && i+1<argc) maps.emplace_back(argv[++i]);
            else if(std::string_view(argv[i])=="--shp" && i+1<argc) shp_override=argv[++i];
        const auto file=peak::load(argv[1]);
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        runtime::Instance instance(source);
        const auto find=[&](const std::string& name,std::optional<std::size_t> container={})->std::optional<std::size_t> {
            for(std::size_t p=0;p<source.function_plugins.size();++p)
                if(source.function_plugins[p].name==name && (!container || source.function_plugins[p].container==container)) return p;
            return std::nullopt;
        };
        const auto manager=find("I2RoadLabelManager");
        if(!manager) throw std::runtime_error("scene has no I2RoadLabelManager");
        const auto& mp=source.function_plugins[*manager];
        // The container that carries I2Map is the one whose CWMClient sets the georeference.
        const auto map_plugin=find("I2Map");
        const auto client=map_plugin?find("CWMClient",source.function_plugins[*map_plugin].container):std::nullopt;
        if(!client) throw std::runtime_error("no CWMClient beside the I2Map");
        std::string diagnostic;
        if(getenv("LABEL_REPLAY_GETCMR")) {
            // LABEL_REPLAY_GETCMR="width height aspect": press I2Map getCmr as the controller does.
            double aspect=4.0/3.0;int width=720,height=486;
            std::sscanf(getenv("LABEL_REPLAY_GETCMR"),"%d %d %lf",&width,&height,&aspect);
            for(const auto& line:render::i2map_get_cmr(instance,*map_plugin,maps,aspect,width,height)) std::cerr<<line<<'\n';
        }
        const auto view=render::cwm_view(instance,*client,maps,&diagnostic);
        if(!view) throw std::runtime_error(diagnostic);
        std::cout<<"window west="<<view->west<<" east="<<view->east<<" south="<<view->south<<" north="<<view->north
                 <<" texture="<<view->width<<"x"<<view->height<<'\n';
        const auto shp_path=shp_override.empty()?data_path(argv[2],text_param(mp,"FileName")):shp_override;
        auto shp=shapefile::read_shp(shp_path);
        auto dbf_path=shp_path;dbf_path.replace_extension(".dbf");
        const auto dbf=shapefile::read_dbf(dbf_path);
        road_labels::CutParameters cut;
        cut.window={view->west,view->south,view->east,view->north};
        cut.image_width=view->width;cut.image_height=view->height;
        cut.type_column=std::size_t(int_param(mp,"ShpRoadTypeColumn",0));
        cut.label_column=std::size_t(int_param(mp,"ShpRoadLabelColumn",1));
        road_labels::CutSummary summary;
        auto roads=road_labels::cut(shp,dbf,cut,&summary);
        std::cout<<"records="<<summary.records<<" ignored="<<summary.ignored<<" full="<<summary.full<<" cut="<<summary.cut<<" roads="<<roads.size()<<'\n';
        if(getenv("LABEL_MIN_LEN")) {
            const int minimum=std::atoi(getenv("LABEL_MIN_LEN"));
            roads.erase(std::remove_if(roads.begin(),roads.end(),[&](const road_labels::Road& r){return r.length()<minimum;}),roads.end());
        }
        if(getenv("LABEL_MIN_VERTICES")) {
            const std::size_t minimum=std::size_t(std::atoi(getenv("LABEL_MIN_VERTICES")));
            roads.erase(std::remove_if(roads.begin(),roads.end(),[&](const road_labels::Road& r){return r.vertices.size()<minimum;}),roads.end());
        }
        const auto original=roads;
        road_labels::order(roads);
        if(getenv("LABEL_TIE_DEBUG")) {
            // Print the file-order position of each road whose length ties with a neighbour.
            for(std::size_t i=0;i<roads.size();++i) {
                std::size_t at=0;
                for(;at<original.size();++at) if(original[at].label==roads[i].label && original[at].type==roads[i].type && original[at].length()==roads[i].length() && original[at].vertices.size()==roads[i].vertices.size()) break;
                std::cout<<"sorted "<<i<<" "<<roads[i].type<<'-'<<roads[i].label<<" len="<<roads[i].length()<<" file-order-index="<<at<<'\n';
            }
        }
        // Saved design containers under DesignAutoLayout's container (children in order).
        std::vector<std::pair<char,std::string>> saved;
        const auto layout=find("I2DesignAutoLayout");
        if(layout && source.function_plugins[*layout].container)
            for(const auto child:source.containers[*source.function_plugins[*layout].container].children)
                for(std::size_t p=0;p<source.function_plugins.size();++p) {
                    const auto& plugin=source.function_plugins[p];
                    if(plugin.name=="I2RoadLabelDesign" && plugin.container==child) {
                        const auto type=instance.function_string(p,"RoadType").value_or("");
                        saved.push_back({type.empty()?'\0':type[0],instance.function_string(p,"RoadLabel").value_or("")});
                    }
                }
        std::size_t mismatches=0;
        const std::size_t shown=std::max<std::size_t>(saved.size(),std::min<std::size_t>(roads.size(),getenv("LABEL_LIST_ALL")?std::size_t(400):std::size_t(30)));
        for(std::size_t i=0;i<shown;++i) {
            std::string ours="-",theirs="-";
            if(i<roads.size()) ours=std::string(1,roads[i].type)+"-"+roads[i].label+" len="+std::to_string(roads[i].length());
            if(i<saved.size()) theirs=std::string(1,saved[i].first)+"-"+saved[i].second;
            std::cout<<i<<": cut="<<ours<<"  saved="<<theirs<<'\n';
        }
        for(std::size_t i=0;i<saved.size();++i)
            if(i>=roads.size() || roads[i].type!=saved[i].first || roads[i].label!=saved[i].second) ++mismatches;
        std::cout<<"saved designs="<<saved.size()<<" mismatches="<<mismatches<<'\n';
        // Geometry-only bounds of the I2Map container (its children hidden), and the
        // saved label positions expressed back as longitude/latitude.
        {
            runtime::Instance measured(source);
            for(const auto& line:render::apply_cwm_basemaps(measured,maps)) std::cerr<<line<<'\n';
            const auto hop=*source.function_plugins[*map_plugin].container;
            for(const auto child:source.containers[hop].children) measured.set_visible(child,false);
            render::FrameSelection selection;selection.measure={hop};selection.readback=false;selection.measure_only=true;
            const auto frame=render::frame(measured,argv[2],720,480,0,selection);
            const auto found=frame.measured.find(hop);
            if(found==frame.measured.end()) throw std::runtime_error("no bounds for the I2Map container");
            const auto b=found->second;
            {
                // The base map (parent) geometry alone, for the plane aspect.
                runtime::Instance base(source);
                for(const auto& line:render::apply_cwm_basemaps(base,maps)) std::cerr<<line<<'\n';
                const auto parent=*source.containers[hop].parent;
                base.set_visible(hop,false);
                render::FrameSelection sel;sel.measure={parent};sel.readback=false;sel.measure_only=true;
                const auto pf=render::frame(base,argv[2],720,480,0,sel);
                const auto pb=pf.measured.find(parent);
                if(pb!=pf.measured.end()) std::cout<<"base bounds x=["<<pb->second[0]<<','<<pb->second[3]<<"] y=["<<pb->second[1]<<','<<pb->second[4]<<"]\n";
            }
            std::cout<<"hop bounds x=["<<b[0]<<','<<b[3]<<"] y=["<<b[1]<<','<<b[4]<<"] z=["<<b[2]<<','<<b[5]<<"]\n";
            if(layout && source.function_plugins[*layout].container)
                for(const auto child:source.containers[*source.function_plugins[*layout].container].children) {
                    const auto& pos=source.containers[child].transform.position.value_or(scene::Vec3{});
                    const double lon=view->west+(pos.x-b[0])/(b[3]-b[0])*(view->east-view->west);
                    const double lat=view->south+(pos.y-b[1])/(b[4]-b[1])*(view->north-view->south);
                    std::cout<<"  container "<<child<<" pos=("<<pos.x<<','<<pos.y<<") lon="<<lon<<" lat="<<lat<<"\n";
                    // Is there a vertex of one of our roads with this type and label at that position?
                    for(std::size_t p=0;p<source.function_plugins.size();++p) {
                        const auto& plugin=source.function_plugins[p];
                        if(plugin.name!="I2RoadLabelDesign" || plugin.container!=child) continue;
                        const auto type=instance.function_string(p,"RoadType").value_or("");
                        const auto label=instance.function_string(p,"RoadLabel").value_or("");
                        if(pos.x<-1000) {std::cout<<"    (unplaced template position)\n";continue;}
                        bool found_vertex=false;
                        for(std::size_t r=0;r<roads.size() && !found_vertex;++r) {
                            if(roads[r].label!=label || std::string(1,roads[r].type)!=type) continue;
                            for(std::size_t v=0;v<roads[r].vertices.size();++v) {
                                const double x=(b[3]-b[0])*roads[r].vertices[v][0]+b[0],y=(b[4]-b[1])*roads[r].vertices[v][1]+b[1];
                                if(std::abs(x-pos.x)<2e-3 && std::abs(y-pos.y)<2e-3) {
                                    std::cout<<"    vertex "<<v<<" of road #"<<r<<" (length "<<roads[r].length()<<", vertices "<<roads[r].vertices.size()
                                             <<", cumulative before "<<(v?roads[r].cumulative[v-1]:0)<<" at "<<roads[r].cumulative[v]<<")\n";
                                    found_vertex=true;break;
                                }
                            }
                        }
                        if(!found_vertex) {
                            std::cout<<"    no matching vertex in the cut; raw shapefile search:\n";
                            const double nx=(pos.x-b[0])/(b[3]-b[0]),ny=(pos.y-b[1])/(b[4]-b[1]);
                            const double wx=view->west+nx*(view->east-view->west),wy=view->south+ny*(view->north-view->south);
                            double nearest=1e9;std::size_t nearest_r=0,nearest_part=0,nearest_v=0,records_with_label=0;
                            for(std::size_t r=0;r<shp.records.size();++r) {
                                const auto& row=dbf.rows[r];
                                if(row.size()<2 || row[1]!=label || row[0].substr(0,1)!=type) continue;
                                ++records_with_label;
                                for(std::size_t part=0;part<shp.records[r].parts.size();++part)
                                    for(std::size_t v=0;v<shp.records[r].parts[part].size();++v) {
                                        const auto& pt=shp.records[r].parts[part][v];
                                        const double d=std::hypot(pt[0]-wx,pt[1]-wy);
                                        if(d<nearest) {nearest=d;nearest_r=r;nearest_part=part;nearest_v=v;}
                                    }
                            }
                            {
                                double best_segment=1e9,best_t=0;std::size_t br=0,bp=0,bv=0;
                                for(std::size_t r=0;r<shp.records.size();++r) {
                                    const auto& row=dbf.rows[r];
                                    if(row.size()<2 || row[1]!=label || row[0].substr(0,1)!=type) continue;
                                    for(std::size_t part=0;part<shp.records[r].parts.size();++part) {
                                        const auto& poly=shp.records[r].parts[part];
                                        for(std::size_t v=0;v+1<poly.size();++v) {
                                            const double ax=poly[v][0],ay=poly[v][1],bx=poly[v+1][0],by=poly[v+1][1];
                                            const double dx=bx-ax,dy=by-ay,len2=dx*dx+dy*dy;
                                            double t=len2>0?((wx-ax)*dx+(wy-ay)*dy)/len2:0;t=std::clamp(t,0.0,1.0);
                                            const double d=std::sqrt((ax+t*dx-wx)*(ax+t*dx-wx)+(ay+t*dy-wy)*(ay+t*dy-wy));
                                            if(d<best_segment) {best_segment=d;best_t=t;br=r;bp=part;bv=v;}
                                        }
                                    }
                                }
                                std::cout<<"      nearest segment distance "<<best_segment<<" deg, t="<<best_t<<" record "<<br<<" part "<<bp<<" vertex "<<bv<<"\n";
                                {
                                    const auto& poly=shp.records[br].parts[bp];
                                    const double px=poly[bv][0]+best_t*(poly[bv+1][0]-poly[bv][0]),py=poly[bv][1]+best_t*(poly[bv+1][1]-poly[bv][1]);
                                    std::cout<<"      offset (saved - polyline) dlon="<<wx-px<<" dlat="<<wy-py<<" normalized saved=("<<nx<<","<<ny<<")\n";
                                }
                            }
                            std::cout<<"      target lon/lat "<<wx<<","<<wy<<" records with label "<<records_with_label<<" nearest vertex "<<nearest<<" deg at record "<<nearest_r<<" part "<<nearest_part<<" vertex "<<nearest_v<<"\n";
                            {
                                const auto& pt=shp.records[nearest_r].parts[nearest_part][nearest_v];
                                std::cout<<"      nearest vertex offset dlon="<<wx-pt[0]<<" dlat="<<wy-pt[1]<<"\n";
                            }
                            for(std::size_t r=0;r<shp.records.size();++r) {
                                const auto& row=dbf.rows[r];
                                if(row.size()<2 || row[1]!=label || row[0].substr(0,1)!=type) continue;
                                std::size_t flat=0;
                                for(std::size_t part=0;part<shp.records[r].parts.size();++part)
                                    for(std::size_t v=0;v<shp.records[r].parts[part].size();++v,++flat) {
                                        const auto& pt=shp.records[r].parts[part][v];
                                        if(std::abs(pt[0]-wx)<2e-4 && std::abs(pt[1]-wy)<2e-4)
                                            std::cout<<"      record "<<r<<" part "<<part<<" vertex "<<v<<" (flat "<<flat<<" of "<<[&]{std::size_t n=0;for(const auto& q:shp.records[r].parts) n+=q.size();return n;}()<<") parts="<<shp.records[r].parts.size()<<"\n";
                                    }
                            }
                        }
                    }
                }
        }
        return mismatches==0?0:1;
    } catch(const std::exception& e) {std::cerr<<"label_saved_state: "<<e.what()<<'\n';return 2;}
}
