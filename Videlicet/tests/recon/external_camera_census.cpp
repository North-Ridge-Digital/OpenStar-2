#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
// Which saved scenes have a camera on an external source (scene::Camera::use_external, CAMERA*EXTERNAL; render.cpp stops on it as
// "external camera/scene-to-video path not reconstructed").
// external_camera_census <scene-directory>...
int main(int argc,char** argv) {
    using namespace videlicet;
    std::size_t scenes=0,cameras=0,external=0,failed=0;
    for(int a=1;a<argc;++a)
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[a])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            try {
                const auto file=peak::load(entry.path());
                if(file.header.kind!="Peak_Scene") continue;
                const auto source=scene::read(file,peak::parse_tags(file.payload));
                ++scenes;
                for(std::size_t i=0;i<source.cameras.size();++i) {
                    ++cameras;
                    if(!source.cameras[i].use_external) continue;
                    ++external;
                    std::cout<<"EXTERNAL "<<entry.path().string()<<" camera "<<i+1<<'\n';
                }
            } catch(const std::exception& e) {++failed;}
        }
    std::cout<<"scenes "<<scenes<<" cameras "<<cameras<<" external "<<external<<" unreadable "<<failed<<'\n';

}
