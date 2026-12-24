#include "videlicet/local_data_session.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=3) return 2;
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    unsigned total=0,consumers=0,rotations=0,failures=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());auto scene=scene::read(file,peak::parse_tags(file.payload));
        bool has=false;for(const auto& p:scene.function_plugins) if(p.name=="DataTime") has=true;
        if(!has) continue;
        runtime::Instance instance(std::move(scene));
        auto registry=std::make_shared<datapool::PoolRegistry>(false,schemas);
        datapool::LocalDataSession session(instance,{},1.0/30,true,{}, {},{registry,1});
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
            const auto& p=instance.source().function_plugins[i];if(p.name!="DataTime") continue;
            for(auto id:session.unsupported_plugins()) if(id==i) throw std::runtime_error("real DataTime binding rejected");
            ++total;const auto prefix=*instance.function_string(i,"VarPrefix");
            unsigned checked=0,rotation_checks=0;
            for(unsigned sample=0;sample<2;++sample) {
                const auto instant=std::chrono::sys_days{std::chrono::year{2026}/9/25}+
                    std::chrono::hours(14+sample)+std::chrono::minutes(37+sample)+std::chrono::seconds(43+sample);
                const auto local=datapool::machine_calendar(instant);
                session.per_frame(instant);
                const auto field=[&](const std::string& name) {
                    auto* v=dynamic_cast<datapool::Value*>(session.pool().get_field(name));
                    if(!v || !v->initialized()) throw std::runtime_error("unpublished DataTime field");return v->get();
                };
                if(std::stoi(field(prefix+"_MIN"))!=int(local.minute) || std::stoi(field(prefix+"_SEC"))!=int(local.second) ||
                   std::stoi(field(prefix+"_HOUR_SHORT"))!=int(local.hour%12?local.hour%12:12))
                    throw std::runtime_error("real clock field mismatch");
                for(std::size_t j=0;j<instance.source().function_plugins.size();++j) {
                    const auto& consumer=instance.source().function_plugins[j];
                    const auto input=instance.function_string(j,"FieldName");
                    if(!input || !input->starts_with(prefix+"_")) continue;
                    const auto data=field(*input);
                    if(consumer.name=="DataRotation") {
                        float lo=0,hi=100,out_lo=0,out_hi=100;bool clamp=false;
                        for(const auto& param:consumer.parameters) {
                            if(param.name=="dataMin") lo=std::get<float>(param.value);
                            if(param.name=="dataMax") hi=std::get<float>(param.value);
                            if(param.name=="rotMin") out_lo=std::get<float>(param.value);
                            if(param.name=="rotMax") out_hi=std::get<float>(param.value);
                            if(param.name=="clamp") clamp=std::get<bool>(param.value);
                        }
                        auto fraction=(std::stof(data)-lo)/(hi-lo);if(clamp) fraction=std::clamp(fraction,0.f,1.f);
                        const auto expected=out_lo+fraction*(out_hi-out_lo);
                        if(std::abs(instance.pose()[*consumer.container].rotation->z-expected)>0.001f) {
                            ++failures;std::cout<<"FAIL rotation "<<entry.path().generic_string()<<" plugin="<<j<<'\n';
                        }
                        if(sample==0) ++rotation_checks;
                    } else if(consumer.name=="DataText") {
                        if(instance.text(*consumer.container).find(data)==std::string::npos) {
                            ++failures;std::cout<<"FAIL text "<<entry.path().generic_string()<<" plugin="<<j<<" input="<<data
                                <<" text="<<instance.text(*consumer.container)<<" scope="<<session.scope(j).name()<<'\n';
                        }
                    } else throw std::runtime_error("unvalidated clock consumer kind");
                    if(sample==0) ++checked;
                }
            }
            consumers+=checked;rotations+=rotation_checks;
            std::cout<<entry.path().generic_string()<<"\tplugin="<<i<<"\tconsumers="<<checked<<"\trotations="<<rotation_checks<<'\n';
        }
    }
    std::cout<<"bindings="<<total<<" consumers="<<consumers<<" rotations="<<rotations<<" failures="<<failures<<'\n';
    if(total!=14 || consumers!=43 || rotations!=32 || failures) return 1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
