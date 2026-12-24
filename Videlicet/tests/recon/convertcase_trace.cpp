#include "videlicet/local_data_session.hpp"
#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
// Explicit diagnostic data, not a captured forecast or alert.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=5) return 2;
    const std::filesystem::path output=argv[4];
    if(std::filesystem::exists(output)) throw std::runtime_error("output directory already exists");
    std::filesystem::create_directories(output);
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    auto context=std::make_shared<runtime::ConvertCaseContext>([]{return "DEFAULT";});
    unsigned checked=0;
    for(const auto& relative:{"domesticSD/Azul/Main/NearbyAreaForecast.peak","domesticSD/PiP/Bottom/WeatherBulletin.peak"}) {
        const auto file=peak::load(std::filesystem::path(argv[1])/relative);
        runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
        datapool::LocalDataSession session(instance,schemas,1.0/30,true,{},context);
        const auto string=[](const scene::FunctionPlugin& p,std::string_view name) {
            for(const auto& v:p.parameters) if(v.name==name) if(const auto s=std::get_if<std::string>(&v.value)) return *s;
            return std::string{};
        };
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
            const auto& p=instance.source().function_plugins[i];
            if(p.name!="DataParameter" || string(p,"functionName")!="ConvertCase") continue;
            for(auto id:session.unsupported_plugins()) if(id==i) throw std::runtime_error("ConvertCase binding rejected");
            auto* field=dynamic_cast<datapool::Value*>(session.scope(i).get_field(string(p,"FieldName")));
            if(!field) throw std::runtime_error("missing ConvertCase scalar field");
            field->set("Mixed Case");
            if(instance.text(*p.container)!="MIXED CASE\n") throw std::runtime_error("ConvertCase text output mismatch");
            bool target=false;
            for(std::size_t j=0;j<instance.source().function_plugins.size();++j) {
                const auto& f=instance.source().function_plugins[j];
                if(f.name=="ConvertCase" && f.container==p.container) {
                    target=true;if(instance.function_multiline(j,"text")!="MIXED CASE") throw std::runtime_error("ConvertCase stored input mismatch");
                }
            }
            if(!target) throw std::runtime_error("missing ConvertCase target");
            std::cout<<relative<<"\tdriver="<<i<<"\towner="<<*p.container<<"\tfield="<<string(p,"FieldName")<<"\tinput=Mixed Case\toutput=MIXED CASE+LF\n";
            ++checked;
        }
        instance.seek_stage(2);
        render::TemoImageSession temo(instance);for(const auto& warning:temo.update(argv[3])) std::cout<<"TEMO\t"<<warning<<'\n';
        const auto rendered=render::frame(instance,argv[3]);
        const auto name=std::filesystem::path(relative).stem().string()+".png";
        render::save_png(output/name,rendered.image);
        std::cout<<"RENDER\t"<<name<<"\tdrawn="<<rendered.drawn<<"\tskipped="<<rendered.skipped<<'\n';
        for(const auto& warning:rendered.warnings) std::cout<<"WARNING\t"<<warning<<'\n';
    }
    if(checked!=4) throw std::runtime_error("expected four ConvertCase bindings");
    std::cout<<"checked="<<checked<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
