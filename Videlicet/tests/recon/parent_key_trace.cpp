#include "videlicet/local_data_session.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
// Diagnostic injections into real scene bindings, not a weather replay.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=3) throw std::runtime_error("parent_key_trace scene.peak schema-dir");
    const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream input(entry.path());std::ostringstream text;text<<input.rdbuf();schemas.load(text.str());
    }
    datapool::LocalDataSession session(instance,schemas,1.0/30,true);
    for(const auto& message:session.binding_diagnostics()) std::cout<<"UNSUPPORTED "<<message<<'\n';
    unsigned checked=0;
    for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
        const auto& p=instance.source().function_plugins[i];if(p.name!="DataKeyFrame" || !p.container) continue;
        std::string field,key;bool other=false;
        for(const auto& parameter:p.parameters) {
            if(parameter.name=="FieldName") field=std::get<std::string>(parameter.value);
            if(parameter.name=="Keyframe") key=std::get<std::string>(parameter.value);
            if(parameter.name=="IsOther") other=std::get<bool>(parameter.value);
        }
        if(!other) continue;
        const auto target=instance.source().containers.at(*p.container).parent.value();
        auto* value=dynamic_cast<datapool::Value*>(session.scope(i).get_field(field));
        if(!value) throw std::runtime_error("missing scalar input");
        for(const auto text:{"12.5","-7.25"}) {
            value->set(text);bool found=false;
            for(const auto& function:instance.source().function_plugins) if(function.container==target)
                for(const auto& lane:function.parameter_channels) for(const auto& k:lane.channel.keys) if(k.name==key) {
                    if(k.value.at(0)!=std::stof(text)) throw std::runtime_error("key update mismatch");
                    found=true;std::cout<<"plugin="<<i<<" owner="<<*p.container<<" target="<<target<<" field="<<field<<" key="<<key<<" value="<<k.value[0]<<'\n';
                }
            if(!found) throw std::runtime_error("target key missing");
        }
        ++checked;
    }
    if(!checked) throw std::runtime_error("no parent keys checked");
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
