#include "videlicet/local_data_session.hpp"
#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=5) return 2;
    const std::filesystem::path output=argv[4];
    if(std::filesystem::exists(output)) throw std::runtime_error("output directory exists");
    std::filesystem::create_directories(output);
    const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    datapool::LocalDataSession session(instance,schemas,1.0/30,true);
    instance.seek_stage(2);session.per_frame();
    std::optional<std::size_t> driver;std::string field;float low=0,high=100;
    for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
        const auto& p=instance.source().function_plugins[i];if(p.name!="DataRotation") continue;
        if(driver) throw std::runtime_error("probe expects one rotation driver");driver=i;
        for(const auto& param:p.parameters) {
            if(param.name=="FieldName") field=std::get<std::string>(param.value);
            if(param.name=="dataMin") low=std::get<float>(param.value);
            if(param.name=="dataMax") high=std::get<float>(param.value);
        }
    }
    if(!driver) throw std::runtime_error("no DataRotation");
    auto* value=dynamic_cast<datapool::Value*>(session.scope(*driver).get_field(field));
    if(!value) throw std::runtime_error("no rotation scalar");
    const auto owner=*instance.source().function_plugins[*driver].container;
    unsigned index=0;
    for(const float input:{low,(low+high)/2,high}) {
        value->set(std::to_string(input));
        const auto result=render::frame(instance,argv[3]);
        render::save_png(output/("sample-"+std::to_string(index++)+".png"),result.image);
        std::cout<<"input="<<input<<" rotation_z="<<instance.pose()[owner].rotation->z
                 <<" drawn="<<result.drawn<<" skipped="<<result.skipped<<'\n';
        for(const auto& warning:result.warnings) std::cout<<"WARNING\t"<<warning<<'\n';
    }
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
