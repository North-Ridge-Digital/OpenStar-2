#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
// Which saved text geometries run as clocks (GEOM_TEXT clock flag, token 0x43, GEOM_TEXT_REBUILD::rebuild_clock 4AE2C0).
// text_clock_census <scene-directory>...
int main(int argc,char** argv) {
    using namespace videlicet;
    std::size_t scenes=0,texts=0,clocks=0,failed=0;
    for(int a=1;a<argc;++a)
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[a])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            try {
                const auto file=peak::load(entry.path());
                if(file.header.kind!="Peak_Scene") continue;
                const auto source=scene::read(file,peak::parse_tags(file.payload));
                ++scenes;
                for(const auto& c:source.containers) {
                    if(!c.text_state) continue;
                    ++texts;
                    const auto it=c.text_state->stored_fields.find(0x43);
                    if(it!=c.text_state->stored_fields.end() && !it->second.empty() && it->second[0]!=0) {
                        ++clocks;std::cout<<"CLOCK "<<entry.path().string()<<" "<<c.name<<'\n';
                    }
                }
            } catch(const std::exception& e) {++failed;}
        }
    std::cout<<"scenes "<<scenes<<" texts "<<texts<<" clock texts "<<clocks<<" unreadable "<<failed<<'\n';
}
