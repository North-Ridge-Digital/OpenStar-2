#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
// Diagnostic variants only: never modifies the source PEAK scene or pool.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=4) return 2;
        const auto file=peak::load(argv[1]);const auto source=scene::read(file,peak::parse_tags(file.payload));
        const std::filesystem::path output=argv[3];
        if(std::filesystem::exists(output)) throw std::runtime_error("output directory already exists");
        std::filesystem::create_directories(output);std::ofstream report(output/"report.txt");
        runtime::Instance instance(source);
        for(const auto& [name,text]:std::vector<std::pair<std::string,std::string>>{
                {"authored","STEAMBOAT SPRINGS"},{"short","PECOS"},{"long","STEAMBOAT SPRINGS COLORADO"},{"empty",""},{"short-again","PECOS"}}) {
            for(std::size_t i=0;i<source.containers.size();++i)
                if(source.containers[i].name=="locName" && source.containers[i].text_state) instance.set_text(i,text);
            instance.seek_stage(1.8);
            instance.configure_playback(1.0/30);
            for(std::size_t d=0;d<instance.directors().size();++d)
                if(instance.directors()[d].name=="Default") instance.show_director(d,22.0/30);
            auto result=render::frame(instance,argv[2],960,720,4.0/3.0);
            render::save_png(output/(name+".png"),result.image);
            report<<name<<" drawn="<<result.drawn<<" skipped="<<result.skipped<<'\n';
            for(const auto& c:result.textbg_changes)
                report<<"TextBG owner="<<c.container<<" reference="<<c.reference<<" width="<<c.width<<" height="<<c.height
                      <<" x="<<c.position.x<<" y="<<c.position.y<<" active="<<c.active<<'\n';
            for(const auto& c:result.layout_changes)
                report<<"owner="<<c.container<<" reference="<<c.reference<<" x="<<c.before.x<<" -> "<<c.after.x
                      <<" reference_extent="<<c.reference_extent<<" distance="<<c.distance<<'\n';
            for(const auto& warning:result.warnings) report<<warning<<'\n';
        }
        if(!report) throw std::runtime_error("report write failed");
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
