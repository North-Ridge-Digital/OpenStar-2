#include "videlicet/local_data_session.hpp"
#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc<5) return 2;
    bool trace=false;double stage=1;
    for(int i=5;i<argc;++i) {
        if(std::string(argv[i])=="--trace") trace=true;
        else if(std::string(argv[i])=="--stage" && i+1<argc) {
            const std::string value=argv[++i];std::size_t used=0;stage=std::stod(value,&used);
            if(used!=value.size() || !std::isfinite(stage) || stage<0) throw std::invalid_argument("invalid stage time");
        } else throw std::invalid_argument("unknown render probe option");
    }
    const std::filesystem::path output=argv[4];
    if(std::filesystem::exists(output)) throw std::runtime_error("output directory exists");
    std::filesystem::create_directories(output);
    const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    auto registry=std::make_shared<datapool::PoolRegistry>(false,schemas);
    datapool::LocalDataSession session(instance,{},1.0/30,true,{}, {},{registry,1});
    instance.seek_stage(stage);
    std::cout<<"stage="<<stage<<'\n';
    for(unsigned sample=0;sample<3;++sample) {
        const auto time=std::chrono::sys_days{std::chrono::year{2026}/9/25}+
            std::chrono::hours(14+sample)+std::chrono::minutes(15*sample)+std::chrono::seconds(20*sample);
        session.per_frame(time);
        const auto local=datapool::machine_calendar(time);
        render::FrameSelection selection;selection.trace_mask_submissions=trace;
        const auto result=render::frame(instance,argv[3],960,720,0,selection);
        render::save_png(output/("sample-"+std::to_string(sample)+".png"),result.image);
        std::cout<<"clock="<<local.hour<<':'<<local.minute<<':'<<local.second<<" drawn="<<result.drawn<<" skipped="<<result.skipped<<'\n';
        if(trace) for(const auto& plugin:instance.source().function_plugins) {
            if(!plugin.container) continue;
            const auto owner=*plugin.container;
            if(plugin.name=="DataText") std::cout<<"TEXT\t"<<owner<<'\t'<<instance.text(owner)<<'\n';
            if(plugin.name=="DataRotation" && instance.pose()[owner].rotation)
                std::cout<<"ROTATION\t"<<owner<<'\t'<<instance.pose()[owner].rotation->z<<'\n';
        }
        for(const auto& warning:result.warnings) std::cout<<"WARNING\t"<<warning<<'\n';
        if(trace && sample==0) {
            for(std::size_t i=0;i<instance.source().containers.size();++i) {
                const auto& c=instance.source().containers[i];
                std::cout<<"NODE\t"<<i<<" name="<<c.name<<" visible="<<instance.visible(i)
                    <<" geometry_active="<<c.geometry_active<<" plugins=";
                for(const auto& name:c.plugin_names) std::cout<<name<<',';
                for(const auto& [name,value]:instance.geometry_parameters(i)) std::cout<<' '<<name<<'='<<value;
                std::cout<<'\n';
            }
            for(const auto& item:result.mask_submissions)
                std::cout<<"DRAW\t"<<item.container<<" alpha="<<item.inherited_alpha
                    <<" scissor="<<item.scissor_enabled<<':'<<item.scissor[0]<<','<<item.scissor[1]<<','<<item.scissor[2]<<','<<item.scissor[3]
                    <<" translation="<<item.modelview[12]<<','<<item.modelview[13]<<','<<item.modelview[14]<<'\n';
        }
    }
    for(const auto& diagnostic:session.binding_diagnostics()) std::cout<<"UNSUPPORTED\t"<<diagnostic<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
