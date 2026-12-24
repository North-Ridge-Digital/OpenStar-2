#include "videlicet/scene.hpp"
#include <iostream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    bool census=argc==3 && std::string_view(argv[1])=="--census";
    std::vector<std::filesystem::path> paths;
    if(census) {
        for(const auto& e:std::filesystem::recursive_directory_iterator(argv[2]))
            if(e.path().extension()==".peak") paths.push_back(e.path());
    } else for(int i=1;i<argc;++i) paths.emplace_back(argv[i]);
    unsigned camera_count=0,tracking=0,animated=0;
    for(const auto& path:paths) {
        const auto file=peak::load(path);const auto tree=peak::parse_tags(file.payload);
        const auto s=scene::read(file,tree);
        for(const auto& n:tree.nodes) if(n.group==13 && n.subtype==0) {
            ++camera_count;
            for(auto id:n.children) {
                const auto& c=tree.nodes[id];
                if(c.group==13 && (c.subtype==10 || c.subtype==12) && !c.raw.empty() && c.raw[0]) {
                    ++tracking;std::cout<<"TRACKING\t"<<path.generic_string()<<" tag="<<unsigned(c.subtype)<<'\n';
                }
                if(c.group==12 && c.subtype==0x55) {
                    ++animated;std::cout<<"ANIMATION\t"<<path.generic_string()<<" children="<<c.children.size()<<'\n';
                }
            }
        }
        if(census) continue;
        std::cout<<path.generic_string()<<" default="<<s.default_camera<<" aspect="<<s.camera_aspect
            <<" custom="<<s.custom_camera_aspect.value_or(-1)<<'\n';
        for(std::size_t i=0;i<s.cameras.size();++i) {
            const auto& c=s.cameras[i];
            std::cout<<"camera="<<i<<" pos="<<c.position.x<<','<<c.position.y<<','<<c.position.z
                <<" fov="<<c.fovy<<" angles="<<c.pan<<','<<c.tilt<<','<<c.twist
                <<" center="<<c.center_x_percent<<','<<c.center_y_percent<<" projection="<<c.projection<<'\n';
        }
        for(std::size_t i=0;i<s.containers.size();++i) {
            const auto& c=s.containers[i];
            std::cout<<"container="<<i<<" name="<<c.name<<'\n';
        }
    }
    std::cout<<"scenes="<<paths.size()<<" camera_records="<<camera_count<<" enabled_tracking_flags="<<tracking<<" animation_blocks="<<animated<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
