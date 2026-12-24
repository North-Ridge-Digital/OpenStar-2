#include "videlicet/render.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

// Authored-scene diagnostic, not an original-engine parity oracle.
// Disable target tests only in the control: source geometry remains invisible.
int main(int argc,char** argv) {
    using namespace videlicet;
    if(argc!=4) return 2;
    const std::filesystem::path corpus=argv[1],pool=argv[2],output=argv[3];
    if(!std::filesystem::create_directory(output)) {
        std::cerr<<"output directory must be new\n";return 2;
    }
    std::ofstream report(output/"frames.tsv"),warnings(output/"warnings.tsv");
    if(!report || !warnings) return 2;
    report<<"scene\tdrawn\tskipped\tcontrol_drawn\tcontrol_skipped\tchanged_pixels\n";
    std::vector<std::filesystem::path> paths;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(corpus))
        if(entry.is_regular_file() && entry.path().extension()==".peak") paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    unsigned scenes=0,changed=0,failed=0,unsupported=0;std::uint64_t pixels=0;
    std::map<std::string,unsigned> warning_counts;
    for(const auto& path:paths) {
        try {
            const auto file=peak::load(path);if(file.header.kind!="Peak_Scene") continue;
            auto scene=scene::read(file,peak::parse_tags(file.payload));
            if(std::none_of(scene.containers.begin(),scene.containers.end(),[](const auto& c) {
                return c.cache_source_active || c.cache_target_active;
            })) continue;
            runtime::Instance instance(scene);instance.seek_stage(1);
            const auto result=render::frame(instance,pool,320,240);
            for(auto& c:scene.containers) c.cache_target_active=false;
            runtime::Instance control(scene);control.seek_stage(1);
            const auto unmasked=render::frame(control,pool,320,240);
            std::uint64_t difference=0;
            for(std::size_t i=0;i<result.image.rgba.size();i+=4)
                difference+=!std::equal(result.image.rgba.begin()+i,result.image.rgba.begin()+i+3,
                                       unmasked.image.rgba.begin()+i);
            const auto name=std::filesystem::relative(path,corpus).generic_string();
            report<<name<<'\t'<<result.drawn<<'\t'<<result.skipped<<'\t'<<unmasked.drawn<<'\t'
                  <<unmasked.skipped<<'\t'<<difference<<'\n';report.flush();
            for(const auto& warning:result.warnings) {warnings<<name<<'\t'<<warning<<'\n';++warning_counts[warning];}
            ++scenes;unsupported+=result.skipped!=0;pixels+=difference;
            if(difference) {
                ++changed;
                if(changed<=4) {
                    const auto stem=std::to_string(changed)+"-"+path.stem().string();
                    render::save_png(output/(stem+"-masked.png"),result.image);
                    render::save_png(output/(stem+"-control.png"),unmasked.image);
                }
            }
            std::cout<<"scene="<<scenes<<" changed="<<difference<<" skipped="<<result.skipped<<' '<<name<<std::endl;
        } catch(const std::exception& e) {++failed;std::cerr<<path<<": "<<e.what()<<std::endl;}
    }
    std::cout<<"SUMMARY scenes="<<scenes<<" changed="<<changed<<" pixels="<<pixels
             <<" scenes_with_skips="<<unsupported<<" failures="<<failed<<'\n';
    for(const auto& [message,count]:warning_counts) std::cout<<"warning_count="<<count<<' '<<message<<'\n';
    return failed || !report || !warnings?1:0;
}
