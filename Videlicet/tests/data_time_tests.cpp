#include "videlicet/local_data_session.hpp"
#include "videlicet/replay_scene.hpp"
#include <iostream>
#include <source_location>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("DataTime assertion at "+std::to_string(at.line()));
}
scene::Scene source(bool machine=true,bool zero=false,unsigned scope=1) {
    scene::Scene s;s.containers.resize(1);s.roots={0};
    scene::FunctionPlugin p;p.name="DataTime";p.container=0;p.stored_flag=1;
    p.parameters={{"FieldName",8,std::string("input")},{"VarPrefix",8,std::string("T1")},
        {"VarScope",5,std::uint32_t(scope)},{"inputIsLocalTime",3,machine},{"UpdateMode",5,std::uint32_t(1)},
        {"Res",5,std::uint32_t(1)},{"offsetField",5,std::uint32_t(1)},{"offset",2,std::uint32_t(0)},
        {"LeadingZero",3,zero},{"DayNames",8,std::string{}},{"MonthNames",8,std::string{}},
        {"HourNames",8,std::string{}}};s.function_plugins={p};return s;
}
std::string get(datapool::Structure& pool,const char* suffix) {
    auto* value=dynamic_cast<datapool::Value*>(pool.get_field(std::string("T1_")+suffix));check(value);return value->get();
}
void input(datapool::Structure& pool,std::string text) {
    auto* value=dynamic_cast<datapool::Value*>(pool.get_field("input"));check(value);value->set(std::move(text));
}
int main() {try {
    using namespace datapool;
    auto context=std::make_shared<DataTimeContext>();
    DataTimeCalendar now{2026,9,25,9,59,59,123};context->clock=[&]{return now;};
    runtime::Instance instance(source());Structure pool("pool");DataTimeBinding binding(instance,0,pool,pool,context);
    binding.per_frame();
    const char* keys[]{"DAY","HOUR","HOUR_SHORT","AMPM","HOURNAME","MIN","SEC","MSEC","FHOUR","WEEKDAY","DAYNAME","MONTH","MONTHNAME","YEAR","RELDAY","RELDAYNAME"};
    const char* expected[]{"25","9","9","AM","9","59","59","123","9.999722","6","Friday","9","September","2026","0","Today"};
    for(unsigned i=0;i<16;++i) check(get(pool,keys[i])==expected[i]);
    std::vector<std::unique_ptr<HandlerBridge>> observers;std::vector<std::string> notices;
    for(auto key:keys) {
        auto h=std::make_unique<HandlerBridge>([&,key](auto,auto){notices.push_back(key);},HandlerBridge::ArrayCallback{},false);
        h->bind(*dynamic_cast<Value*>(pool.get_field(std::string("T1_")+key)));observers.push_back(std::move(h));
    }
    notices.clear();binding.per_frame();check(notices==std::vector<std::string>({"RELDAY","RELDAYNAME"}));
    now.millisecond=124;notices.clear();binding.per_frame();
    check(notices==std::vector<std::string>({"MSEC","FHOUR","RELDAY","RELDAYNAME"}));check(get(pool,"FHOUR")=="9.999722");
    now.hour=10;now.minute=now.second=now.millisecond=0;binding.per_frame();check(get(pool,"HOUR")=="10" && get(pool,"MIN")=="0");
    binding.action(1);notices.clear();binding.per_frame();check(notices.size()==16);
    instance.set_function_integer(0,"UpdateMode",0);now.hour=11;binding.per_frame();check(get(pool,"HOUR")=="10");
    binding.action(1);binding.per_frame();check(get(pool,"HOUR")=="11");
    instance.set_function_integer(0,"UpdateMode",1);now.hour=0;binding.per_frame();check(get(pool,"HOUR_SHORT")=="12" && get(pool,"AMPM")=="AM");
    now.hour=12;binding.per_frame();check(get(pool,"HOUR_SHORT")=="12" && get(pool,"AMPM")=="PM");
    instance.set_function_string(0,"HourNames","a,b,c,d,e,f,g,h,i,j,k,l,NOON,n,o,p,q,r,s,t,u,v,w,x");
    binding.parameter_changed(10);check(get(pool,"HOURNAME")=="12"); // Param callback does not reparse names.
    binding.action(0);binding.per_frame();check(get(pool,"HOURNAME")=="NOON");
    instance.set_function_string(0,"HourNames","incomplete");binding.action(0);binding.per_frame();check(get(pool,"HOURNAME")=="12");
    instance.set_function_string(0,"DayNames"," Sunday| Monday; Tuesday, Wednesday, Thursday, Friday, Saturday");
    binding.action(0);binding.per_frame();check(get(pool,"DAYNAME")==" Friday");
    instance.set_function_integer(0,"offsetField",2);instance.set_function_integer(0,"offset",-1);
    binding.parameter_changed(6);check(get(pool,"HOUR")=="11" && get(pool,"MIN")=="59");
    instance.set_function_integer(0,"offset",0);now.year=2100;binding.parameter_changed(6);check(get(pool,"YEAR")=="2000");
    now={2026,9,25,0,1,2,3};
    runtime::Instance padded(source(true,true));Structure padded_pool("padded");DataTimeBinding padded_binding(padded,0,padded_pool,padded_pool,context);
    padded_binding.per_frame();check(get(padded_pool,"HOUR")=="00" && get(padded_pool,"HOUR_SHORT")=="12");
    check(get(padded_pool,"HOURNAME")=="00" && get(padded_pool,"MIN")=="01" && get(padded_pool,"SEC")=="02" && get(padded_pool,"MSEC")=="003");
    const char* offset_keys[]{"DAY","HOUR","MIN","SEC","MSEC"};
    const char* offset_values[]{"26","01","02","03","004"};
    padded.set_function_integer(0,"offset",1);
    for(int unit=0;unit<5;++unit) {
        padded.set_function_integer(0,"offsetField",unit);padded_binding.parameter_changed(6);
        check(get(padded_pool,offset_keys[unit])==offset_values[unit]);
    }

    runtime::Instance supplied(source(false));Structure data("data");DataTimeBinding supplied_binding(supplied,0,data,data,context);
    const auto midnight=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::sys_days{std::chrono::year{2026}/9/25}.time_since_epoch()).count();
    input(data,std::to_string(midnight-86400));check(get(data,"RELDAY")=="-2" && get(data,"RELDAYNAME")=="Thursday");
    input(data,std::to_string(midnight-1)+" trailing");check(get(data,"RELDAY")=="-1" && get(data,"RELDAYNAME")=="Yesterday");
    input(data,std::to_string(midnight+86400));check(get(data,"RELDAY")=="1" && get(data,"RELDAYNAME")=="Tomorrow");
    supplied.set_function_integer(0,"Res",0);input(data,std::to_string(midnight/60+61));check(get(data,"HOUR")=="1" && get(data,"MIN")=="1");
    supplied.set_function_integer(0,"Res",2);input(data,std::to_string(midnight*1000+1234));check(get(data,"SEC")=="1" && get(data,"MSEC")=="234");
    supplied_binding.per_frame();check(get(data,"MSEC")=="234"); // Continuous mode never advances input timestamps.
    runtime::Instance other(source(false));Structure other_pool("other");DataTimeBinding other_binding(other,0,other_pool,other_pool,context);
    other.set_function_integer(0,"Res",2);other_binding.parameter_changed(2);check(get(other_pool,"MSEC")=="234"); // module-shared previous input
    supplied.set_function_integer(0,"Res",1);input(data,"bad");check(get(data,"YEAR")=="1970");
    bool rejected=false;try {input(data,"9999999999999999999999");}catch(const std::out_of_range&){rejected=true;}check(rejected);

    // Local outputs are resolved beside the actual input field and not created.
    runtime::Instance local(source(false,false,0));Structure local_pool("root");
    local.set_function_string(0,"FieldName","node:weather/input");
    auto* child=dynamic_cast<Structure*>(local_pool.get_field("node:weather"));
    child->get_field("string:input");child->get_field("string:T1_SEC");
    DataTimeBinding local_binding(local,0,local_pool,local_pool,context);
    input(*child,std::to_string(midnight+7));check(get(*child,"SEC")=="7");
    check(!child->get_field("T1_MIN") && !local_pool.get_field("T1_SEC"));

    // Cross-scene time producer -> existing DataRotation consumer, same pool.
    auto registry=std::make_shared<PoolRegistry>();
    scene::Scene rotation;rotation.containers.resize(1);rotation.roots={0};
    scene::FunctionPlugin r;r.name="DataRotation";r.container=0;
    r.parameters={{"FieldName",8,std::string("T1_MIN")},{"dataMax",1,60.f},{"rotMax",1,-360.f}};rotation.function_plugins={r};
    runtime::Instance producer(source()),consumer(rotation);
    LocalDataSession producer_session(producer,{},1.0/30,false,{}, {},{registry,1});
    LocalDataSession consumer_session(consumer,{},1.0/30,false,{}, {},{registry,2});
    const auto instant=std::chrono::sys_days{std::chrono::year{2026}/9/25}+std::chrono::hours(14)+std::chrono::minutes(37);
    const auto minute=machine_calendar(instant).minute;
    producer_session.per_frame(instant);check(consumer.pose()[0].rotation->z==-6.f*minute);
    check(!registry->time_context()->frame_calendar); // override scope restored
    presentation::ControllerReplay replay;replay.targets={{0,"time",0,{}}};
    runtime::Instance replay_instance(source());presentation::ReplayScene playback(replay_instance,{},replay,0,1.0/30);
    playback.advance(0,true);playback.evaluate_data_frame(instant);
    check(dynamic_cast<Value*>(const_cast<LocalDataSession&>(playback.data_session()).pool().get_field("T1_MIN"))->get()==std::to_string(minute));
    std::cout<<"DataTime tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
