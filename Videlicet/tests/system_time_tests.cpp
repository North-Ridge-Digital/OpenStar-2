#include "videlicet/system_time.hpp"
#include "videlicet/replay_scene.hpp"
#include <iostream>
#include <source_location>
#include <cstdlib>
using namespace videlicet;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("System_time assertion at "+std::to_string(at.line()));
}
int main() {try {
    using namespace std::chrono;
    const runtime::WallTime day=sys_days{year{2026}/September/25};
    runtime::SystemTimeOptions options;options.zone="UTC0";options.format="i:M";options.language=1;
    const auto before=day+hours(9)+minutes(59)+seconds(59);
    const std::string original_zone=std::getenv("TZ")?std::getenv("TZ"):"";
    check(runtime::format_system_time(options,before)=="9:59");
    check(runtime::format_system_time(options,before+seconds(1))=="10:00");
    check(runtime::format_system_time(options,day)=="12:00");
    check(runtime::format_system_time(options,day+hours(12))=="12:00");
    check(runtime::format_system_time(options,day+hours(23)+minutes(59))=="11:59");
    check(runtime::format_system_time(options,day+hours(24))=="12:00");
    check(runtime::format_system_time(options,before+milliseconds(999))=="9:59");
    options.format="D/l/Y H:M:S I p";
    check(runtime::format_system_time(options,day+hours(13)+minutes(4)+seconds(5))=="25/9/2026 13:04:05 01 PM");
    check(runtime::format_system_time(options,day+hours(24))=="26/9/2026 00:00:00 12 AM");
    options.lowercase=true;options.format="p";
    check(runtime::format_system_time(options,day+hours(13))=="pm");
    options.lowercase=false;options.format="";check(runtime::format_system_time(options,day)=="####");
    options.format="i:M";options.seconds_offset=10;options.hours_offset=2;options.system_zone="PST8PDT";
    check(runtime::format_system_time(options,before)=="9:59"); // Explicit zone ignores offsets.
    options.zone="EST5";check(runtime::format_system_time(options,before)=="4:59");
    options.zone="EST5EDT";check(runtime::format_system_time(options,before)=="5:59");
    check(runtime::format_system_time(options,sys_days{year{2026}/January/25}+hours(9)+minutes(59))=="4:59");
    check((std::getenv("TZ")?std::getenv("TZ"):"")==original_zone);
    options.zone="";options.format="Y/m/d H:M:S";
    auto no_offsets=options;no_offsets.seconds_offset=no_offsets.hours_offset=0;
    check(runtime::format_system_time(options,before)==runtime::format_system_time(no_offsets,before+hours(2)+seconds(10)));
    options.seconds_offset=-60;options.hours_offset=-2;
    check(runtime::format_system_time(options,before)==runtime::format_system_time(no_offsets,before-hours(2)-minutes(1)));
    scene::Scene source;source.containers.resize(1);source.roots={0};source.containers[0].geometry_kind=2;
    source.containers[0].text_state.emplace();source.containers[0].text_state->text="saved";
    scene::FunctionPlugin plugin;plugin.name="System_time";plugin.container=0;plugin.stored_flag=1;
    plugin.parameters={{"FORMAT",8,std::string("i:M")},{"tz",8,std::string("UTC0")}};source.function_plugins={plugin};
    runtime::Instance instance(source);
    check(runtime::update_system_time(instance,before).empty() && instance.text(0)=="9:59");
    instance.seek_stage(0);check(runtime::update_system_time(instance,before+seconds(1)).empty() && instance.text(0)=="10:00");
    check(instance.source().containers[0].text_state->text=="saved");
    // Per-field formatting must consume current instance parameters, not the
    // saved scene strings; another instance must retain the authored settings.
    instance.set_function_string(0,"FORMAT","H:M:S");
    instance.set_function_string(0,"tz","EST5");
    check(runtime::update_system_time(instance,before).empty() && instance.text(0)=="04:59:59");
    runtime::Instance independent(source);
    check(runtime::update_system_time(independent,before).empty() && independent.text(0)=="9:59");
    check(instance.function_string(0,"FORMAT")=="H:M:S");
    check(std::get<std::string>(instance.source().function_plugins[0].parameters[0].value)=="i:M");
    instance.set_function_string(0,"FORMAT","%");
    check(runtime::update_system_time(instance,before).size()==1 && instance.text(0)=="04:59:59");
    instance.set_function_string(0,"FORMAT","i:M");
    instance.set_function_string(0,"tz","UTC0");
    check(runtime::update_system_time(instance,before+seconds(1)).empty() && instance.text(0)=="10:00");
    presentation::ControllerReplay plan;plan.targets={{0,"clock.peak",0,{}}};
    runtime::Instance replay_instance(source);presentation::ReplayScene replay(replay_instance,{},plan,0,1.0/30);
    replay.advance(0,true);replay.evaluate_data_frame(before);check(replay_instance.text(0)=="9:59");
    replay.evaluate_data_frame(before+seconds(1));check(replay_instance.text(0)=="10:00" && replay.clock_diagnostics().empty());
    // Live Boolean changes use instance state, like the format and time zone.
    auto casing_source=source;
    casing_source.function_plugins[0].parameters[0].value=std::string("p");
    casing_source.function_plugins[0].parameters.push_back({"lowercase",3,false});
    runtime::Instance casing(casing_source),other_casing(casing_source);
    check(runtime::update_system_time(casing,before).empty() && casing.text(0)=="AM");
    casing.set_function_bool(0,"lowercase",true);
    check(runtime::update_system_time(casing,before).empty() && casing.text(0)=="am");
    check(runtime::update_system_time(other_casing,before).empty() && other_casing.text(0)=="AM");
    check(!std::get<bool>(casing.source().function_plugins[0].parameters.back().value));
    casing.set_function_bool(0,"lowercase",false);
    check(runtime::update_system_time(casing,before).empty() && casing.text(0)=="AM");
    casing.set_function_bool(0,"lowercase",true);
    casing.seek_stage(0);
    check(runtime::update_system_time(casing,before).empty() && casing.text(0)=="AM");
    source.function_plugins[0].stored_flag=0;runtime::Instance disabled(source);
    check(runtime::update_system_time(disabled,before).empty() && disabled.text(0)=="saved");
    source.function_plugins[0].stored_flag=1;source.function_plugins[0].parameters[0].value=std::string("%");
    runtime::Instance invalid(source);check(runtime::update_system_time(invalid,before).size()==1 && invalid.text(0)=="saved");
    {
        // ShowTimeCode 100010D0: own Text container only, stored instances only.
        scene::Scene st;st.containers.resize(3);st.roots={0,1,2};
        for(std::size_t i:{0u,1u}) {st.containers[i].geometry_kind=2;st.containers[i].text_state.emplace();st.containers[i].text_state->text="saved";}
        st.containers[2].geometry_kind=4; // not a Text geometry
        for(std::size_t c:{0u,1u,2u}) {scene::FunctionPlugin p;p.name="ShowTimeCode";p.container=c;p.stored_flag=c!=1;st.function_plugins.push_back(p);}
        runtime::Instance tc(st);
        check(runtime::update_show_time_code(tc,"12:34:56:07")==1);
        check(tc.text(0)=="12:34:56:07" && tc.text(1)=="saved");
    }
    std::cout<<"System_time tests passed\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
