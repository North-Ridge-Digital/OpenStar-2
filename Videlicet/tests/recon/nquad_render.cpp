// Synthetic Nquad border visual check; not an original-engine comparison.
#include "videlicet/render.hpp"
#include <iostream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2 && !(argc==3 && std::string(argv[2])=="--extrusion")) return 2;
    if(std::filesystem::exists(argv[1])) throw std::runtime_error("output exists");
    scene::Scene s;s.containers.resize(4);s.roots={0,1,2,3};
    const std::array<std::array<float,4>,4> colors={{{1,.3f,.1f,1},{.2f,1,.4f,1},{.1f,.5f,1,1},{.9f,.3f,1,1}}};
    for(unsigned i=0;i<4;++i) {
        auto& c=s.containers[i];c.name="Nquad border "+std::to_string(i);
        c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"Nquad"};
        c.material_enabled=true;c.color=colors[i];
        c.transform.position=scene::Vec3{i%2?130.0f:-130.0f,i<2?115.0f:-115.0f,0};
        c.transform.scaling=scene::Vec3{.8f,.8f,.8f};
        c.geometry_parameters={{"isBorder",1},{"widthL",150},{"widthT",150},{"height",150},
            {"borderH",10},{"borderL",10},{"II",3},{"JJ",2}};
    }
    s.containers[1].geometry_parameters["borderL"]=30;
    s.containers[2].geometry_parameters["widthT"]=70;
    s.containers[2].geometry_parameters["shift"]=40;
    s.containers[3].geometry_parameters["orientation"]=1;
    s.containers[3].geometry_parameters["borderL"]=30;
    s.containers[3].geometry_parameters["depth"]=80;
    if(argc==3) for(auto& c:s.containers) {
        c.extrusion_active=c.has_extrusion=true;c.extrusion.emplace();
        c.extrusion->bevel_size=2;
        c.transform.rotation=scene::Vec3{20,30,0};
    }
    const auto result=render::frame(runtime::Instance(s),{},960,720);
    render::save_png(argv[1],result.image);
    for(const auto& w:result.warnings) std::cout<<w<<'\n';
    std::cout<<"drawn="<<result.drawn<<" skipped="<<result.skipped<<'\n';
    return result.drawn==4 && result.skipped==0?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
