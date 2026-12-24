// Distinct parameter sets of the SDK geometry plugins (Circle, Ring, Rectangle, Noggi, Sphere) in scene corpora, one per line:
//   <plugin> <name>=<float> ... [#<color name>=<hex RGBA word>...]
// Input for the original-plugin oracle (docs/GEOMETRY_ORACLE.md). usage: geometry_oracle_cases <output> <corpus>...
#include "videlicet/render.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

int main(int argc,char** argv) {
    using namespace videlicet;
    if(argc<3) return 2;
    std::set<std::string> lines;
    unsigned instances=0,scenes=0;
    for(int a=2;a<argc;++a)
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[a])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            try {
                const auto file=peak::load(entry.path());
                if(file.header.kind!="Peak_Scene") continue;
                const auto scene=scene::read(file,peak::parse_tags(file.payload));
                ++scenes;
                for(const auto& c:scene.containers) {
                    if(c.geometry_kind!=4u || c.plugin_names.size()!=1) continue;
                    const auto& name=c.plugin_names[0];
                    if(name!="Circle" && name!="Ring" && name!="Rectangle" && name!="Noggi" && name!="Sphere") continue;
                    std::ostringstream line;
                    line<<name;
                    char text[64];
                    for(const auto& [key,value]:c.geometry_parameters) {std::snprintf(text,sizeof text,"%.9g",double(value));line<<' '<<key<<'='<<text;}
                    for(const auto& [key,value]:c.geometry_colors) {std::snprintf(text,sizeof text,"%08x",unsigned(value));line<<" #"<<key<<'='<<text;}
                    lines.insert(line.str());
                    ++instances;
                }
            } catch(const std::exception&) {}
        }
    std::ofstream out(argv[1]);
    for(const auto& l:lines) out<<l<<'\n';
    std::cout<<scenes<<" scenes, "<<instances<<" instances, "<<lines.size()<<" distinct parameter sets\n";
}
