#include "videlicet/runtime.hpp"
#include "videlicet/replay_scene.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
// Locate data producer/geometry consumer through their shared field, not IDs.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=2 && argc!=4) throw std::runtime_error("dial_trace <Now.peak> [schema-dir replay-plan]");
        const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
        std::optional<std::size_t> producer,consumer,number,position;
        const auto string=[](const scene::FunctionPlugin& p,std::string_view name) {
            for(const auto& param:p.parameters) if(param.name==name)
                if(const auto value=std::get_if<std::string>(&param.value)) return *value;
            return std::string{};
        };
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
            const auto& p=instance.source().function_plugins[i];
            if(string(p,"FieldName")!="#misc_19") continue;
            if(p.name=="DataAnim") producer=i;
            if(p.name=="DataParameter" && string(p,"paramName")=="Angle") consumer=p.container;
            if(p.name=="DataNumber") number=p.container;
            if(p.name=="DataPosition") position=p.container;
        }
        if(!producer || !consumer) throw std::runtime_error("dial binding not found");
        std::unique_ptr<presentation::ReplayScene> replay;
        if(argc==4) {
            datapool::Schemas schemas;
            for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
                std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
            }
            std::ifstream in(argv[3]);const auto plan=presentation::read_controller_replay(in);
            std::size_t target=0;while(target<plan.targets.size() && !plan.targets[target].scene.ends_with("/Now.peak")) ++target;
            replay=std::make_unique<presentation::ReplayScene>(instance,schemas,plan,target,1.0/30,true);
            for(const auto& warning:replay->data_session().binding_diagnostics()) std::cout<<"UNSUPPORTED "<<warning<<'\n';
        }
        for(double t:{0.0,0.25,0.5,1.0,1.5,2.0}) {
            if(replay) replay->advance(120+static_cast<unsigned>(t*30));else instance.seek_stage(t);
            std::cout<<"seconds="<<t<<" DataAnim.IntValue="<<instance.function_integer(*producer,"IntValue").value()
                     <<" Ring.Angle="<<instance.geometry_parameters(*consumer).at("Angle");
            if(number) std::cout<<" DataNumber.Text="<<instance.text(*number);
            if(position) std::cout<<" DataPosition.X="<<instance.pose()[*position].position->x;
            std::cout<<'\n';
            for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
                const auto& p=instance.source().function_plugins[i];
                if(p.name=="DataNumber" && p.container)
                    std::cout<<"  DataNumber #"<<i<<" field="<<string(p,"FieldName")
                             <<" text="<<instance.text(*p.container)<<'\n';
            }
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
