#include "videlicet/local_data_session.hpp"
#include <iostream>
#include <source_location>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("DataClock assertion at "+std::to_string(at.line()));
}
scene::Scene source(bool all=true,bool mins=false) {
    scene::Scene s;scene::FunctionPlugin p;p.name="DataClock";p.stored_flag=1;
    p.parameters={{"LeadingZeroAll",3,all},{"LeadingZeroMinsSecs",3,mins}};
    s.function_plugins={p};return s;
}
std::string get(datapool::Structure& pool,const char* name) {
    auto* v=dynamic_cast<datapool::Value*>(pool.get_field(name));check(v);return v->get();
}
int main() {try {
    using namespace datapool;
    auto context=std::make_shared<DataTimeContext>();
    DataTimeCalendar now{2026,9,26,9,1,2,3};context->clock=[&]{return now;};
    runtime::Instance instance(source());Structure pool("pool");DataClockBinding clock(instance,0,pool,context);
    const char* keys[]{"HOURS","AMPM","HOURS_SHORT","MINS","SECS","MONTH","MONTH_NAME","YEAR","DAY","WEEKDAY","DAY_NAME","MILISECS","COUNTER","LOCAL_TIME"};
    std::vector<std::unique_ptr<HandlerBridge>> observers;std::vector<std::string> notices;
    for(auto key:keys) {
        auto h=std::make_unique<HandlerBridge>([&,key](auto,auto){notices.push_back(key);},HandlerBridge::ArrayCallback{},false);
        h->bind(pool,key);observers.push_back(std::move(h));
    }
    notices.clear();clock.per_frame();check(notices==std::vector<std::string>(std::begin(keys),std::end(keys)));
    const char* expected[]{"09","AM","09","01","02","9","September","2026","26","7","Saturday","3","32462.003"};
    for(unsigned i=0;i<13;++i) check(get(pool,keys[i])==expected[i]);
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>((std::chrono::sys_days{std::chrono::year{2026}/9/26}+
        std::chrono::hours(9)+std::chrono::minutes(1)+std::chrono::seconds(2)+std::chrono::milliseconds(3)).time_since_epoch()).count();
    check(get(pool,"LOCAL_TIME")==std::to_string(116444736000000000ULL+ms*10000));
    notices.clear();clock.per_frame();check(notices==std::vector<std::string>({"MILISECS","COUNTER","LOCAL_TIME"}));
    instance.set_function_bool(0,"LeadingZeroAll",false);clock.parameter_changed(0);
    clock.per_frame();check(get(pool,"HOURS")=="09" && get(pool,"MINS")=="01"); // No forced reformat.
    now.hour=8;now.minute=2;now.second=3;clock.per_frame();
    check(get(pool,"HOURS")=="8" && get(pool,"MINS")=="2" && get(pool,"SECS")=="3");
    instance.set_function_bool(0,"LeadingZeroMinsSecs",true);clock.parameter_changed(1);
    check(instance.function_bool(0,"LeadingZeroAll")==false);
    now.hour=7;now.minute=3;now.second=4;clock.per_frame();
    check(get(pool,"HOURS")=="7" && get(pool,"MINS")=="03" && get(pool,"SECS")=="04");
    instance.set_function_bool(0,"LeadingZeroAll",true);clock.parameter_changed(0);
    check(instance.function_bool(0,"LeadingZeroMinsSecs")==false);
    now={2026,12,31,23,59,59,999};clock.per_frame();check(get(pool,"AMPM")=="PM" && get(pool,"HOURS_SHORT")=="11");
    now={2027,1,1,0,0,0,0};clock.per_frame();
    check(get(pool,"HOURS")=="00" && get(pool,"HOURS_SHORT")=="12" && get(pool,"AMPM")=="AM");
    check(get(pool,"YEAR")=="2027" && get(pool,"MONTH_NAME")=="January" && get(pool,"DAY_NAME")=="Friday");
    now.hour=12;clock.per_frame();check(get(pool,"HOURS_SHORT")=="12" && get(pool,"AMPM")=="PM");
    now.year=2100;clock.per_frame();check(get(pool,"YEAR")=="2100");
    // Runtime boolean overrides are instance-local and diagnostic seeks restore authored values.
    runtime::Instance other(source(false,true));check(other.function_bool(0,"LeadingZeroAll")==false);
    instance.set_function_bool(0,"LeadingZeroAll",false);instance.seek_stage(0);check(instance.function_bool(0,"LeadingZeroAll")==true);
    auto retained=pool.retain_field(*pool.get_field("SECS"));observers.clear();
    check(!pool.get_field("SECS"));now.second=17;clock.per_frame();check(dynamic_cast<Value*>(retained.get())->get()=="17");
    // A scene-level producer drives another scene's existing rotation binding through the selected pool.
    auto registry=std::make_shared<PoolRegistry>();runtime::Instance producer(source());
    scene::Scene r;r.containers.resize(1);r.roots={0};scene::FunctionPlugin p;p.name="DataRotation";p.container=0;
    p.parameters={{"FieldName",8,std::string("MINS")},{"dataMax",1,60.f},{"rotMax",1,-360.f}};r.function_plugins={p};
    runtime::Instance consumer(r);
    const auto instant=std::chrono::sys_days{std::chrono::year{2026}/9/26}+std::chrono::hours(14)+std::chrono::minutes(37);
    // Initialization caches each current component minus one. Seed it from
    // the same injected clock, not the host minute (which can equal 38).
    registry->time_context()->clock=[instant]{return machine_calendar(instant);};
    LocalDataSession a(producer,{},1.0/30,false,{}, {},{registry,1}),b(consumer,{},1.0/30,false,{}, {},{registry,2});
    a.per_frame(instant);check(consumer.pose()[0].rotation->z==-6.f*machine_calendar(instant).minute);
    check(a.unsupported_plugins().empty() && !registry->time_context()->frame_calendar);
    std::cout<<"DataClock tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
