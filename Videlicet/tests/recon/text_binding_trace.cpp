#include "videlicet/local_data_session.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
// Exercise real scene callbacks with explicit test data, not captured weather.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=6 && argc!=7) throw std::runtime_error("text_binding_trace scene schema-dir field input expected [plugin-index]");
    const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    datapool::LocalDataSession session(instance,schemas,1.0/30,true);
    unsigned checked=0;
    for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
        if(argc==7 && i!=std::stoul(argv[6])) continue;
        const auto& p=instance.source().function_plugins[i];
        if((p.name!="DataText" && p.name!="DataParameter") || !p.container) continue;
        bool matches=false;
        for(const auto& param:p.parameters) if(param.name=="FieldName") matches=std::get<std::string>(param.value)==argv[3];
        if(!matches) continue;
        auto* field=dynamic_cast<datapool::Value*>(session.scope(i).get_field(argv[3]));
        if(!field) throw std::runtime_error("missing scalar field");
        field->set(argv[4]);
        const auto& text=instance.text(*p.container);
        std::cout<<"plugin="<<i<<" owner="<<*p.container<<" input="<<argv[4]<<" output="<<text<<'\n';
        if(text!=argv[5]) throw std::runtime_error("unexpected transformed text");
        ++checked;
    }
    if(!checked) throw std::runtime_error("no matching DataText bindings");
    std::cout<<"checked="<<checked<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
