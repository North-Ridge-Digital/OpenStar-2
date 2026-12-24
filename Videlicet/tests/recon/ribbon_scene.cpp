#include "videlicet/scene.hpp"
#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>

// Inspect the authored requirements before implementing a ribbon mesh.
// Binary data remains opaque: its name alone is not a layout specification.
int main(int argc,char** argv) {
    try {
        if(argc!=2) return 2;
        unsigned scenes=0,ribbons=0;
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=videlicet::peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
            bool found=false;
            for(std::size_t i=0;i<scene.containers.size();++i) {
                const auto& c=scene.containers[i];
                if(std::find(c.plugin_names.begin(),c.plugin_names.end(),"2DRibbon")==c.plugin_names.end()) continue;
                found=true;++ribbons;
                std::cout<<entry.path()<<" node="<<i<<" name="<<c.name<<'\n';
                for(const auto& [name,value]:c.geometry_parameters) std::cout<<"  "<<name<<'='<<std::setprecision(9)<<value<<'\n';
                for(const auto& [name,bytes]:c.geometry_data) {
                    std::cout<<"  blob="<<name<<" raw_bytes="<<bytes.size()<<" prefix=";
                    for(std::size_t j=0;j<std::min<std::size_t>(bytes.size(),32);++j)
                        std::cout<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(bytes[j]);
                    std::cout<<std::dec<<std::setfill(' ')<<'\n';
                }
                if(c.geometry_parameters.at("periodic")==0 && c.geometry_parameters.at("nofPolygons")>1) {
                    std::vector<std::array<float,3>> points;
                    const auto count=static_cast<unsigned>(c.geometry_parameters.at("nofControlPoints"));
                    if(count>50) throw std::runtime_error("probe needs recovered extra control-point data");
                    for(unsigned j=1;j<=count;++j) {
                        const auto suffix=std::to_string(j);
                        points.push_back({c.geometry_parameters.at("controlPointX_"+suffix),
                            c.geometry_parameters.at("controlPointY_"+suffix),
                            c.geometry_parameters.at("controlPointW_"+(c.geometry_parameters.at("constantWidth")!=0?"1":suffix))});
                    }
                    const auto spline=videlicet::geometry::ribbon_open_spline(points);
                    double error=0;
                    for(std::size_t j=0;j<spline.size();++j) for(unsigned axis=0;axis<3;++axis) {
                        const auto& s=spline[j];
                        const auto endpoint=s.point[axis]+s.b[axis]+s.c[axis]+s.d[axis];
                        if(!std::isfinite(endpoint)) throw std::runtime_error("nonfinite ribbon spline coefficient");
                        error=std::max(error,std::abs(endpoint-points[j+1][axis]));
                    }
                    if(error>1e-8) throw std::runtime_error("ribbon endpoint reconstruction failed");
                    std::cout<<"  spline_segments="<<spline.size()<<" endpoint_error="<<error<<'\n';
                    const videlicet::geometry::RibbonOpenSpline measured(points);
                    const auto samples=measured.sample_batch_pseudo(measured.node_lengths());
                    if(samples.size()!=points.size()) throw std::runtime_error("ribbon sample count differs");
                    double sample_error=0;
                    for(std::size_t j=0;j<samples.size();++j) for(unsigned axis=0;axis<3;++axis) {
                        if(!std::isfinite(samples[j].position[axis]) || !std::isfinite(samples[j].slope[axis]))
                            throw std::runtime_error("nonfinite ribbon sample");
                        sample_error=std::max(sample_error,std::abs(double(samples[j].position[axis])-points[j][axis]));
                    }
                    if(sample_error>1e-4) throw std::runtime_error("ribbon sampled control point differs");
                    std::cout<<"  measured_length="<<measured.node_lengths().back()<<" sample_error="<<sample_error<<'\n';
                    const auto mesh=videlicet::geometry::ribbon(c.geometry_parameters);
                    const auto expected=2+2*(count-1)*static_cast<unsigned>(c.geometry_parameters.at("nofPolygons"));
                    if(mesh.primitives.size()!=1 || mesh.primitives[0].vertices.size()!=expected ||
                       mesh.primitives[0].texcoords.size()!=expected || mesh.outlines.size()!=1 || mesh.outlines[0].size()!=expected)
                        throw std::runtime_error("ribbon mesh topology differs");
                    for(const auto& v:mesh.primitives[0].vertices) for(float component:v)
                        if(!std::isfinite(component)) throw std::runtime_error("nonfinite ribbon mesh vertex");
                    std::cout<<"  strip_vertices="<<expected<<" outline_vertices="<<mesh.outlines[0].size()<<'\n';
                }
            }
            scenes+=found;
        }
        std::cout<<"SUMMARY scenes="<<scenes<<" ribbons="<<ribbons<<'\n';
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
