#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=4) return 2;
    const std::filesystem::path root=argv[1],pool=argv[2],output=argv[3];
    if(!std::filesystem::create_directory(output)) throw std::runtime_error("output must be new");
    std::ofstream report(output/"report.txt");
    std::vector<std::filesystem::path> paths;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(root))
        if(entry.is_regular_file() && entry.path().extension()==".peak") paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());unsigned count=0,containers=0;
    for(const auto& path:paths) {
        const auto file=peak::load(path);const auto source=scene::read(file,peak::parse_tags(file.payload));
        bool found=false;
        for(std::size_t i=0;i<source.containers.size();++i) {
            const auto& c=source.containers[i];if(c.plugin_names!=std::vector<std::string>{"GeoImage"}) continue;
            if(!found) report<<"SCENE\t"<<std::filesystem::relative(path,root).generic_string()<<'\n';
            found=true;++containers;report<<"NODE\t"<<i<<'\t'<<c.name;
            for(const auto& [name,value]:c.geometry_parameters) report<<' '<<name<<'='<<value;
            for(const auto& [name,value]:c.geometry_strings) report<<' '<<name<<"='"<<value<<'\'';
            report<<'\n';
        }
        if(!found) continue;
        runtime::Instance instance(source);instance.seek_stage(1);
        const auto rendered=render::frame(instance,pool,960,720);
        const auto name="scene-"+std::to_string(count++)+".png";
        render::save_png(output/name,rendered.image);
        report<<"FRAME\t"<<name<<" drawn="<<rendered.drawn<<" skipped="<<rendered.skipped<<'\n';
        for(const auto& warning:rendered.warnings) report<<"WARNING\t"<<warning<<'\n';
        report.flush();std::cout<<name<<' '<<path.filename()<<" drawn="<<rendered.drawn<<" skipped="<<rendered.skipped<<std::endl;
    }
    report<<"scenes="<<count<<" containers="<<containers<<'\n';
    if(!report) throw std::runtime_error("report write failed");
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
