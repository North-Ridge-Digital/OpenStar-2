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
    unsigned total=0,checked=0,rejected=0;std::map<unsigned,unsigned> formats;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());auto source=scene::read(file,peak::parse_tags(file.payload));
        bool has=false;for(const auto& p:source.function_plugins) if(p.name=="DataRotation") has=true;
        if(!has) continue;
        runtime::Instance instance(std::move(source));datapool::LocalDataSession session(instance,schemas,1.0/30,true);
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
            const auto& p=instance.source().function_plugins[i];if(p.name!="DataRotation") continue;
            ++total;std::string field;unsigned mode=2;bool incremental=false;
            float data_min=0,data_max=100,rot_min=0,rot_max=100;
            for(const auto& param:p.parameters) {
                if(param.name=="FieldName") field=std::get<std::string>(param.value);
                if(param.name=="Format") mode=std::get<std::uint32_t>(param.value);
                if(param.name=="incremental") incremental=std::get<bool>(param.value);
                if(param.name=="dataMin") data_min=std::get<float>(param.value);
                if(param.name=="dataMax") data_max=std::get<float>(param.value);
                if(param.name=="rotMin") rot_min=std::get<float>(param.value);
                if(param.name=="rotMax") rot_max=std::get<float>(param.value);
            }
            ++formats[mode];bool unsupported=false;
            for(auto id:session.unsupported_plugins()) if(id==i) unsupported=true;
            std::cout<<entry.path().generic_string()<<"\tplugin="<<i<<"\tfield="<<field<<"\tformat="<<mode<<"\tincremental="<<incremental;
            if(unsupported) {++rejected;std::cout<<"\tREJECTED\n";continue;}
            if(mode>2 || incremental || data_min==data_max) throw std::runtime_error("real probe needs additional golden case");
            // Endpoint inputs are insensitive to clamping and avoid duplicating
            // normalization math in this corpus check.
            auto* value=dynamic_cast<datapool::Value*>(session.scope(i).get_field(field));
            if(!value) throw std::runtime_error("missing DataRotation field");
            for(const auto [input,expected]:{std::pair{data_min,rot_min},std::pair{data_max,rot_max}}) {
                value->set(std::to_string(input));const auto pose=*instance.pose()[*p.container].rotation;
                const auto actual=mode==0?pose.x:mode==1?pose.y:pose.z;
                if(std::abs(actual-expected)>0.001f) throw std::runtime_error("real DataRotation endpoint mismatch");
            }
            std::cout<<"\tendpoints="<<rot_min<<','<<rot_max<<"\tPASS\n";++checked;
        }
    }
    for(const auto& [format,n]:formats) std::cout<<"FORMAT\t"<<format<<"\t"<<n<<'\n';
    std::cout<<"total="<<total<<" checked="<<checked<<" rejected="<<rejected<<'\n';
    if(!checked) return 1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
