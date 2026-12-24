#include "videlicet/replay_scene.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
void check(bool value) {if(!value) throw std::runtime_error("replay assertion failed");}
template<class F> void rejects(F f) {
    try {f();}catch(const std::invalid_argument&){return;}
    throw std::runtime_error("invalid replay accepted");
}
int main() {
    try {
        datapool::Schemas schemas;schemas.load("Row={string value;string duration;};");
        scene::Scene source;source.containers.resize(2);source.roots={0};
        source.containers[0].children={1};source.containers[1].parent=0;
        source.containers[0].director_name="Tabs";
        source.containers[1].geometry_kind=2;source.containers[1].text_state.emplace();
        scene::Channel channel;channel.property=1;
        scene::Keyframe a,b;a.value={0,0,0};b.value={10,0,0};b.time=4;
        channel.keys={a,b};source.containers[0].channels={channel};
        source.timelines={{"Tabs",0,4,false,false,{{1,0,0,0,"Start"},{2,0,0,0,"End"}}}};
        scene::FunctionPlugin table;table.name="DataTable";table.container=0;
        table.parameters={{"TableName",8,std::string("rows")},{"TypeStr",8,std::string("Row")}};
        scene::FunctionPlugin object;object.name="DataObject";object.container=0;
        object.parameters={{"FieldName",8,std::string("object")},{"TypeStr",8,std::string("Row")}};
        scene::FunctionPlugin text;text.name="DataText";text.container=1;
        text.parameters={{"FieldName",8,std::string("value")}};
        scene::FunctionPlugin control;control.name="ControlDPObject";control.container=0;
        control.parameters={{"type",5,std::uint32_t(0)},{"isTable",3,true},{"tableName",8,std::string("rows")}};
        source.function_plugins={table,object,text,control};
        using presentation::ReplayOperation;
        presentation::ControllerReplay plan;
        plan.targets={{7,"test.peak",4,{"rows[first]={{value=Now;duration=30;}};","rows[second]={{value=Today;duration=60;}};"}}};
        plan.commands={{0,0,ReplayOperation::bind,"1","first"},
            {10,0,ReplayOperation::bind,"1","second"},
            {10,0,ReplayOperation::goto_trio,"Tabs","$Start $End"},
            {16,0,ReplayOperation::show,"Tabs","0"},
            {16,0,ReplayOperation::resume,"Tabs",""},
            {20,0,ReplayOperation::active,"1","0"}};
        runtime::Instance instance(source);
        presentation::ReplayScene replay(instance,schemas,plan,0,0.25);
        check(replay.scalar_writes()==4);
        replay.advance(3);check(!replay.started() && instance.text(1)=="Now");
        replay.advance(4);check(replay.started() && instance.playback(0).active());
        replay.advance(8);check(!instance.playback(0).active() && instance.playback(0).pose_time()==1);
        replay.advance(10);check(instance.text(1)=="Today" && instance.playback(0).active());
        replay.advance(14);check(!instance.playback(0).active() && instance.playback(0).pose_time()==2);
        replay.advance(17);check(instance.playback(0).active() && instance.playback(0).pose_time()==0.25);
        replay.advance(20);check(!instance.visible(0) && replay.commands_applied()==6);
        replay.advance(20);check(replay.commands_applied()==6); // idempotent checkpoint
        rejects([&]{replay.advance(19);});
        runtime::Instance jumped(source);
        presentation::ReplayScene jump(jumped,schemas,plan,0,0.25);jump.advance(20);
        check(jumped.text(1)==instance.text(1) && jumped.playback(0).pose_time()==instance.playback(0).pose_time());
        auto immediate=plan;immediate.targets[0].delay=0;
        runtime::Instance loaded(source);presentation::ReplayScene load(loaded,schemas,immediate,0,0.25);
        load.advance(0);check(loaded.text(1)=="Now" && loaded.playback(0).active());
        immediate.commands[0]={0,0,ReplayOperation::show,"Tabs","0"};
        rejects([&]{runtime::Instance other(source);presentation::ReplayScene bad(other,schemas,immediate,0,0.25);});
        for(unsigned variant=0;variant<5;++variant) {
            auto bad=plan;
            if(variant==0) bad.commands[2].address="missing";
            if(variant==1) bad.commands[2].value="$End $Missing"; // reverse sections are valid (43BEA0); a missing one is not
            if(variant==2) bad.commands[0].address="9";
            if(variant==3) bad.commands[3].value="0garbage";
            if(variant==4) bad.commands[5].value="maybe";
            rejects([&]{runtime::Instance other(source);presentation::ReplayScene invalid(other,schemas,bad,0,0.25);});
        }
        // A ControlDPObject copy notifies DataParameter -> DirectorTrigger at
        // the command's actual retrace before tick, without an explicit GOTO row.
        scene::FunctionPlugin trigger;trigger.name="DirectorTrigger";trigger.container=1;
        trigger.parameters={{"InputValue",8,std::string("saved")},{"DirectorName",8,std::string("Tabs")},
            {"DirectorPoints",11,std::string("Today Start End\nNow Start End\n")}};
        scene::FunctionPlugin trigger_data;trigger_data.name="DataParameter";trigger_data.container=1;
        trigger_data.parameters={{"FieldName",8,std::string("value")},{"paramType",5,std::uint32_t(1)},
            {"functionName",8,std::string("DirectorTrigger")},{"paramName",8,std::string("InputValue")}};
        source.function_plugins.push_back(trigger);source.function_plugins.push_back(trigger_data);
        auto triggered_plan=plan;triggered_plan.commands.erase(triggered_plan.commands.begin()+2);
        runtime::Instance triggered(source);
        presentation::ReplayScene triggered_replay(triggered,schemas,triggered_plan,0,0.25);
        triggered_replay.advance(10);
        check(triggered_replay.director_commands_applied()==2);
        check(triggered_replay.director_command_diagnostics().empty());
        check(triggered.playback(0).pose_time()==1);
        triggered_replay.advance(11);check(triggered.playback(0).pose_time()==1.25);
        triggered_replay.advance(14);check(triggered.playback(0).pose_time()==2 && !triggered.playback(0).active());
        // Root-scoped initial DATA also has a valid clock before replay's first tick.
        auto root_source=source;root_source.function_plugins={trigger,trigger_data};
        auto root_plan=plan;root_plan.commands.clear();root_plan.targets[0].data={"value=Today;"};
        runtime::Instance initial(root_source);
        presentation::ReplayScene initial_replay(initial,{},root_plan,0,0.25);
        check(initial_replay.director_commands_applied()==1 && initial.playback(0).pose_time()==1);
        check(initial_replay.director_command_diagnostics().empty());
        std::cout<<"Replay tests passed\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
