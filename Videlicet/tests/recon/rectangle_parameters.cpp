#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <iomanip>

int main(int argc,char** argv) {
    if(argc!=2) return 2;
    unsigned scenes=0,rectangles=0,outside=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;
        const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));++scenes;
        for(const auto& c:scene.containers) {
            if(c.plugin_names!=std::vector<std::string>{"Rectangle"}) continue;
            ++rectangles;bool exceeded=false;
            for(const auto& [key,value]:c.geometry_parameters) {
                if((key=="width" || key=="height") && (value<0 || value>1000)) exceeded=true;
                if(key=="bevel" && (value<0 || value>50)) exceeded=true;
                if(key=="Tesselation" && (value<1 || value>100)) exceeded=true;
                if(key=="corners" && (value<0 || value>100)) exceeded=true;
            }
            if(!exceeded) continue;
            ++outside;std::cout<<entry.path()<<" container="<<c.name<<" source="<<c.cache_source_active<<'\n';
            for(const auto& [key,value]:c.geometry_parameters) std::cout<<key<<'='<<std::setprecision(9)<<value<<' ';
            std::cout<<'\n';
        }
    }
    std::cout<<"scenes="<<scenes<<" rectangles="<<rectangles<<" outside_ui_ranges="<<outside<<'\n';
}
