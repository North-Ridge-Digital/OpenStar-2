#include "videlicet/local_data_session.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=3) return 2;
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    unsigned checked=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());const auto source=scene::read(file,peak::parse_tags(file.payload));
        const auto string=[](const scene::FunctionPlugin& p,std::string_view name) {
            for(const auto& v:p.parameters) if(v.name==name)
                if(const auto s=std::get_if<std::string>(&v.value)) return *s;
            return std::string{};
        };
        bool has=false;for(const auto& p:source.function_plugins) if(p.name=="DirectorTrigger") has=true;
        if(!has) continue;
        runtime::Instance instance(source);instance.configure_playback(1.0/30);
        runtime::DirectorCommandContext commands(instance);commands.set_retrace(100);
        datapool::LocalDataSession session(instance,schemas,1.0/30,true,[&](const auto& r){commands.dispatch(r);});
        bool audio=false;for(const auto& d:instance.directors()) if(d.name=="Audio") audio=true;
        std::cout<<"SCENE\t"<<entry.path().generic_string()<<"\taudio="<<audio<<'\n';
        for(std::size_t i=0;i<source.function_plugins.size();++i) {
            const auto& p=source.function_plugins[i];
            if(p.name!="DataParameter" || string(p,"functionName")!="DirectorTrigger") continue;
            for(const auto id:session.unsupported_plugins()) if(id==i) {
                for(const auto& diagnostic:session.binding_diagnostics()) std::cerr<<diagnostic<<'\n';
                throw std::runtime_error("trigger driver not constructed");
            }
            auto* field=dynamic_cast<datapool::Value*>(session.scope(i).get_field(string(p,"FieldName")));
            if(!field) throw std::runtime_error("missing trigger scalar");
            const auto before=commands.applied(),errors=commands.diagnostics().size();
            field->set("1");
            if(commands.applied()!=before+unsigned(audio) || commands.diagnostics().size()!=errors+unsigned(!audio))
                throw std::runtime_error("unexpected valid-map dispatch result");
            field->set("13"); // Original overlapping EWW/TSW interval is not a legal section.
            if(commands.diagnostics().size()!=errors+unsigned(!audio)+1) throw std::runtime_error("missing rejected-section diagnostic");
            field->set("unmapped");
            if(commands.diagnostics().size()!=errors+unsigned(!audio)+1) throw std::runtime_error("unmapped input dispatched");
            std::cout<<"DRIVER\t"<<i<<"\tapplied="<<commands.applied()-before<<"\trejected="<<commands.diagnostics().size()-errors<<'\n';
            for(const auto& diagnostic:commands.diagnostics()) std::cout<<"DIAGNOSTIC\t"<<diagnostic<<'\n';
            ++checked;
        }
    }
    if(checked!=5) throw std::runtime_error("expected five corpus trigger drivers");
    std::cout<<"checked="<<checked<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
