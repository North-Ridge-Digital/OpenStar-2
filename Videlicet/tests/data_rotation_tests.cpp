#include "videlicet/local_data_session.hpp"
#include <cmath>
#include <iostream>
#include <source_location>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("DataRotation assertion at "+std::to_string(at.line()));
}
void sample(unsigned mode,bool incremental,std::string input,scene::Vec3 expected) {
    scene::Scene source;source.containers.resize(1);source.roots={0};
    source.containers[0].transform.rotation=scene::Vec3{10,20,30};
    scene::FunctionPlugin p;p.name="DataRotation";p.container=0;
    p.parameters={{"FieldName",8,std::string("angle")},{"Format",5,std::uint32_t(mode)},
        {"incremental",3,incremental},{"rotMax",1,200.f}};
    source.function_plugins={p};runtime::Instance instance(source),other(source);
    datapool::LocalDataSession session(instance,{});
    instance.set_plugin_rotation(0,{10,20,30});
    const auto counter=instance.transform_vector_change_counter(0,2);
    dynamic_cast<datapool::Value*>(session.pool().get_field("angle"))->set(input);
    const auto v=*instance.pose()[0].rotation;
    check(std::abs(v.x-expected.x)<0.001f && std::abs(v.y-expected.y)<0.001f && std::abs(v.z-expected.z)<0.001f);
    check(instance.transform_vector_change_counter(0,2)==counter); // raw SDK setter, not command propagation
    check(other.pose()[0].rotation->z==30);
    instance.seek(1);check(instance.pose()[0].rotation->z==v.z); // updated local base retained without animation
}
int main() {try {
    sample(0,false,"7 tail",{14,20,30});sample(1,false,"7",{10,14,30});sample(2,false,"7",{10,20,14});
    sample(3,false,"3 4",{6,8,30});sample(4,false,"3 4",{6,20,8});sample(5,false,"3 4",{10,6,8});
    sample(6,false,"3 4 5",{6,8,10});
    sample(3,false,"7 tail",{14,14,30});sample(4,false,"7",{14,20,14});sample(5,false,"7",{10,14,14});
    sample(3,false,"bad",{20,40,30});sample(4,false,"",{20,20,60});sample(5,false,"bad",{10,40,60});
    sample(6,false,"bad",{20,20,30});sample(6,false,"7",{14,20,30});sample(6,false,"7 9",{14,18,30});
    sample(0,false,"bad",{0,20,30});sample(2,false,"",{10,20,0});
    sample(0,true,"7",{24,40,60});sample(3,true,"7",{24,34,60});
    sample(99,false,"7",{10,20,30});sample(99,true,"7",{20,40,60});
    scene::Scene source;source.containers.resize(1);source.roots={0};
    scene::FunctionPlugin p;p.name="DataRotation";p.container=0;
    p.parameters={{"FieldName",8,std::string("minute")},{"dataMax",1,60.f},{"rotMax",1,-360.f}};
    source.function_plugins={p};runtime::Instance instance(source);datapool::LocalDataSession session(instance,{});
    auto* field=dynamic_cast<datapool::Value*>(session.pool().get_field("minute"));
    field->set("30");check(instance.pose()[0].rotation->z==-180);
    field->set("120");check(instance.pose()[0].rotation->z==-720); // no degree wrapping
    source.function_plugins[0].parameters.push_back({"clamp",3,true});
    runtime::Instance clamped(source);datapool::LocalDataSession clamped_session(clamped,{});
    dynamic_cast<datapool::Value*>(clamped_session.pool().get_field("minute"))->set("120");
    check(clamped.pose()[0].rotation->z==-360);
    std::cout<<"DataRotation tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
