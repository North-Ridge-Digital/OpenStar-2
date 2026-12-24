#include "videlicet/replay_scene.hpp"
#include <iostream>
#include <source_location>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("shared data session assertion at "+std::to_string(at.line()));
}
scene::Scene clock_consumer() {
    scene::Scene source;source.containers.resize(1);source.roots={0};
    scene::FunctionPlugin p;p.name="DataRotation";p.container=0;
    p.parameters={{"FieldName",8,std::string("T1_MIN")},{"dataMax",1,60.f},{"rotMax",1,-360.f}};
    source.function_plugins={p};return source;
}
std::unique_ptr<datapool::LocalDataSession> attach(runtime::Instance& instance,
        std::shared_ptr<datapool::PoolRegistry> registry,int scene_id,datapool::Schemas schemas={}) {
    return std::make_unique<datapool::LocalDataSession>(instance,std::move(schemas),std::nullopt,false,
        runtime::DirectorTriggerDispatch{},std::shared_ptr<runtime::ConvertCaseContext>{},
        datapool::PoolSelection{std::move(registry),scene_id});
}
void publish(datapool::Structure& pool,const char* value) {
    auto* field=dynamic_cast<datapool::Value*>(pool.get_field("T1_MIN"));check(field!=nullptr);field->set(value);
}
int main() {try {
    auto source=clock_consumer();
    runtime::Instance first(source),second(source),isolated(source);
    auto registry=std::make_shared<datapool::PoolRegistry>();
    auto a=attach(first,registry,1),b=attach(second,registry,2);
    datapool::LocalDataSession private_session(isolated,{});
    check(&a->pool()==&b->pool() && &a->pool()!=&private_session.pool());
    publish(a->pool(),"30");check(first.pose()[0].rotation->z==-180 && second.pose()[0].rotation->z==-180);
    check(!isolated.pose()[0].rotation || isolated.pose()[0].rotation->z!=-180);
    a.reset();publish(b->pool(),"15");check(second.pose()[0].rotation->z==-90);
    check(first.pose()[0].rotation->z==-180); // unloaded observer no longer called
    a=attach(first,registry,3);check(first.pose()[0].rotation->z==-90); // current value on load
    std::weak_ptr<datapool::PoolRegistry> lifetime=registry;registry.reset();
    check(!lifetime.expired());publish(a->pool(),"45");check(second.pose()[0].rotation->z==-270);
    a.reset();b.reset();check(lifetime.expired()); // session releases handlers before pool owner

    auto separate=std::make_shared<datapool::PoolRegistry>(true);
    auto c=attach(first,separate,4),d=attach(second,separate,5);
    check(&c->pool()!=&d->pool());publish(c->pool(),"20");publish(d->pool(),"40");
    check(first.pose()[0].rotation->z==-120 && second.pose()[0].rotation->z==-240);
    bool rejected=false;try {auto bad=attach(isolated,separate,-1);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected && separate->last_scene()==-1);
    separate->set_last_scene(4);auto selected=attach(isolated,separate,-1);
    check(&selected->pool()==&c->pool() && isolated.pose()[0].rotation->z==-120);

    // Controller replay DATA uses the same explicit engine-pool selection.
    presentation::ControllerReplay plan;plan.targets={{1,"a",0,{}},{2,"b",0,{"T1_MIN=10;"}}};
    auto replay_registry=std::make_shared<datapool::PoolRegistry>();
    runtime::Instance r1(source),r2(source);
    presentation::ReplayScene replay1(r1,{},plan,0,1.0/30,false,{}, {replay_registry,1});
    presentation::ReplayScene replay2(r2,{},plan,1,1.0/30,false,{}, {replay_registry,2});
    check(r1.pose()[0].rotation->z==-60 && r2.pose()[0].rotation->z==-60);

    // ControlDPObject identifiers must not collide when two scenes share a pool.
    datapool::Schemas schemas;schemas.load("Row={string value;};");
    scene::Scene controlled;controlled.containers.resize(1);controlled.roots={0};
    scene::FunctionPlugin object;object.name="DataObject";object.container=0;
    object.parameters={{"FieldName",8,std::string("saved")},{"TypeStr",8,std::string("Row")}};
    scene::FunctionPlugin control;control.name="ControlDPObject";control.container=0;
    controlled.function_plugins={object,control};
    auto controls=std::make_shared<datapool::PoolRegistry>(false,schemas);
    runtime::Instance ctl1(controlled),ctl2(controlled);
    auto ca=attach(ctl1,controls,1),cb=attach(ctl2,controls,2);
    check(ca->control_field(1)=="DP_0_Row" && cb->control_field(1)=="DP_1_Row");
    check(&ca->object(0)!=&cb->object(0));
    // The allocator spans scene-specific pools too, like the plugin module.
    auto counter=std::make_shared<datapool::PoolRegistry>(true,schemas);
    auto cc=attach(ctl1,counter,1,schemas),cd=attach(ctl2,counter,2,schemas);
    check(cc->control_field(1)=="DP_0_Row" && cd->control_field(1)=="DP_1_Row");
    datapool::PoolRegistry wrap;
    for(unsigned i=0;i<=999998;++i) check(wrap.allocate_control_id()==i);
    check(wrap.allocate_control_id()==0);
    std::cout<<"Shared data session tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
