#include "videlicet/local_data_session.hpp"
#include "videlicet/control_dp_object.hpp"
#include <cmath>
#include <iostream>
#include <source_location>
#include <stdexcept>
using namespace videlicet;
void check(bool v,const std::source_location at=std::source_location::current()) {
    if(!v) throw std::runtime_error("data tracker assertion failed at line "+std::to_string(at.line()));
}
int main() {try {
    // DataMath::calculation 10001540.
    check(datapool::data_math_calculate(2,3,"12.5","-0.10")=="-1.250");
    check(datapool::data_math_calculate(1,2,"5","7")=="-2.00");
    check(datapool::data_math_calculate(3,1,"5","0")=="0.0");
    check(datapool::data_math_calculate(5,0,"17","5")=="2");
    check(datapool::data_math_calculate(5,0,"17","0")=="0");
    check(datapool::data_math_calculate(16,1,"2","3")=="3.0");
    check(datapool::data_3d_object_name("icons/","Cld\n\n","")=="icons/Cld");
    {
        // Scene: 0 root (DataObject "obj", type T with #w), 1 child with a
        // DataObjectTracker writing size X to #w via 'VALS', 2 a Noggi with a
        // DataParamTracker on "h", plus DataMath h*2 -> res, and Data3DObject.
        datapool::Schemas schemas;schemas.load("T={string #w;};");
        scene::Scene s;s.stage_count=1;s.timelines={{"Default",0,2}};
        // Container 2 is a separate root so its plugins bind in the scene pool.
        s.containers.resize(3);s.roots={0,2};
        s.containers[1].parent=0;s.containers[0].children={1};
        s.containers[2].geometry_kind=4;s.containers[2].plugin_names={"Noggi"};
        s.containers[2].geometry_parameters["height"]=10;
        scene::FunctionPlugin object;object.name="DataObject";object.container=0;
        object.parameters={{"FieldName",8,std::string("obj")},{"TypeStr",8,std::string("T")}};
        scene::FunctionPlugin tracker;tracker.name="DataObjectTracker";tracker.container=1;
        tracker.parameters={{"DestField",8,std::string("#w")},{"useObjContainer",3,true},{"whichObjContainer",5,std::uint32_t(0)},
            {"type",5,std::uint32_t(3)},{"Format",5,std::uint32_t(0)},{"scaleX",4,2.0f},{"offX",4,1.0f}};
        scene::FunctionPlugin param;param.name="DataParamTracker";param.container=2;
        param.parameters={{"FieldName",8,std::string("h")},{"paramName",8,std::string("height")},{"alwaysUpdate",3,false}};
        scene::FunctionPlugin math;math.name="DataMath";math.container=2;
        math.parameters={{"arg1",8,std::string("h")},{"arg2",8,std::string("2")},{"result",8,std::string("res")},
            {"operation",5,std::uint32_t(2)},{"NOFDigits",5,std::uint32_t(1)}};
        scene::FunctionPlugin object3d;object3d.name="Data3DObject";object3d.container=2;
        object3d.parameters={{"FieldName",8,std::string("icon")},{"Prefix",8,std::string("p/")}};
        s.function_plugins={object,tracker,param,math,object3d};
        runtime::Instance instance(s);
        datapool::LocalDataSession session(instance,schemas);
        check(datapool::execute_data(session.pool(),"T:obj={#w=0;};")==1);
        std::vector<std::pair<std::size_t,std::string>> commands;
        session.set_container_command([&](std::size_t c,const std::string& text){commands.emplace_back(c,text);});
        // Each tracker measures at its own place in the per-field walk (runtime::per_field_order): the object
        // tracker of container 1, then the param tracker of container 2.
        std::vector<std::vector<std::size_t>> measured;
        session.set_measure([&](const std::vector<std::size_t>& containers) {
            measured.push_back(containers);
            datapool::FieldMeasurements m;
            m.bounds[1]={-3,0,0,4,1,0};
            m.parameters[2]={{"height",42.0f}};
            return m;
        });
        session.per_frame();
        check(measured==std::vector<std::vector<std::size_t>>{{1},{2}});
        auto* w=dynamic_cast<datapool::Value*>(session.pool().get_field("obj/#w"));
        check(w && w->get()=="15.00"); // (4-(-3))*2+1
        auto* h=dynamic_cast<datapool::Value*>(session.pool().get_field("h"));
        check(h && h->get()=="42.000000");
        auto* res=dynamic_cast<datapool::Value*>(session.pool().get_field("res"));
        check(res && res->get()=="84.0");
        dynamic_cast<datapool::Value*>(session.pool().get_field("icon"))->set("Cld");
        dynamic_cast<datapool::Value*>(session.pool().get_field("icon"))->set("Cld");
        check(commands.size()==1 && commands[0].first==2 && commands[0].second=="GEOM SET GEOM*p/Cld");
    }
    {
        // parseCopyCommand 100092F0: several ';' statements; a missing
        // source makes the result false without stopping later statements.
        datapool::Schemas schemas;schemas.load("T={string v;};");
        datapool::Structure pool("DataPool");schemas.bind(pool);
        check(datapool::execute_data(pool,"T:a={v=1;};T:b={v=2;};T:c={v=0;};T:d={v=0;};")==4);
        check(datapool::execute_object_copy(pool,{"COPY","c=a;d=b;"}));
        check(dynamic_cast<datapool::Value*>(pool.get_field("d/v"))->get()=="2");
        check(!datapool::execute_object_copy(pool,{"COPY","c=missing;d=a;"}));
        check(dynamic_cast<datapool::Value*>(pool.get_field("d/v"))->get()=="1");
    }
    std::cout<<"Data tracker tests passed\n";
    return 0;
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
