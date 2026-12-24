#include "videlicet/director_trigger.hpp"
#include "videlicet/local_data_session.hpp"
#include <iostream>
#include <stdexcept>
#include <source_location>
using videlicet::runtime::DirectorTriggerTable;
void check(bool ok,const std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("DirectorTrigger assertion at "+std::to_string(at.line()));
}
int main() {try {
    DirectorTriggerTable table("1 Begin End\n2 Other Finish\n1 New Last\n");
    check(table.size()==2 && table.lookup("1")==DirectorTriggerTable::Section{"New","Last"});
    check(!table.lookup("01") && !table.lookup(" 1") && !table.lookup("missing"));
    table.rebuild("1 A B\n2 C D");check(table.size()==1 && !table.lookup("2"));
    table.rebuild("1 A B\r\n");check(table.lookup("1")->second=="B\r");
    table.rebuild("bad\n\n1\tA\tB\n2  End words\n A B\n3 C \n");
    check(table.size()==3 && table.lookup("2")==DirectorTriggerTable::Section{"","End words"});
    check(table.lookup("")==DirectorTriggerTable::Section{"A","B"});
    check(table.lookup("3")->second.empty());
    const auto accepted=std::string("1 A ")+std::string(122,'b'); // 126 bytes
    table.rebuild(accepted+"\n2 C D\n");check(table.size()==2 && table.lookup("1")->second.size()==122);
    table.rebuild(accepted+"b\n2 C D\n");check(table.size()==0); // 127 stops entire table
    table.rebuild("0 X Y\n"+accepted+"b\n2 C D\n");check(table.size()==1 && table.lookup("0").has_value());
    const std::string nulled("1 A B\n\0" "2 C D\n",13);
    table.rebuild(nulled);check(table.size()==1);
    check(table.lookup(std::string("1\0ignored",9)).has_value());
    const auto copy=table;table.rebuild("");check(table.size()==0 && copy.size()==1);
    using namespace videlicet;
    scene::Scene source;source.containers.resize(1);source.roots={0};
    source.containers[0].director_name="Audio";
    scene::Channel channel;channel.property=1;
    scene::Keyframe a,b;a.value={0,0,0};b.time=10;b.value={10,0,0};channel.keys={a,b};
    source.containers[0].channels={channel};
    source.timelines={{"Audio",0,10,false,false,{{1,0,0,0,"Start"},{2,0,0,0,"End"},
        {3,0,0,0,"BadStart"},{3.5,0,0,0,"Inside"},{4,0,0,0,"BadEnd"}}}};
    scene::FunctionPlugin trigger;trigger.name="DirectorTrigger";trigger.container=0;
    trigger.parameters={{"InputValue",8,std::string("1")},{"DirectorName",8,std::string("Audio")},
        {"DirectorPoints",11,std::string("1 Start End\n13 BadStart BadEnd\n14 End Start\n")}};
    scene::FunctionPlugin driver;driver.name="DataParameter";driver.container=0;
    driver.parameters={{"FieldName",8,std::string("alert")},{"paramType",5,std::uint32_t(1)},
        {"functionName",8,std::string("DirectorTrigger")},{"paramName",8,std::string("InputValue")},
        {"dataMin",1,0.f},{"dataMax",1,1.f},{"valMax",1,999.f},{"clamp",3,true}};
    source.function_plugins={trigger,driver};
    runtime::Instance instance(source),independent(source);instance.configure_playback(0.25);
    runtime::DirectorCommandContext commands(instance);commands.set_retrace(100);
    datapool::LocalDataSession session(instance,{},0.25,false,[&](const auto& r){commands.dispatch(r);});
    check(commands.applied()==0); // saved InputValue does not trigger in the constructor
    auto* field=dynamic_cast<datapool::Value*>(session.pool().get_field("alert"));check(field!=nullptr);
    field->set("1");check(commands.applied()==1 && instance.playback(0).pose_time()==1);
    instance.tick(101);check(instance.playback(0).pose_time()==1.25);
    commands.set_retrace(101);field->set("1"); // no dedup unless ValChangeNotify requests it
    check(commands.applied()==2 && instance.playback(0).pose_time()==1);
    instance.tick(102);check(instance.playback(0).pose_time()==1.25);
    field->set("unknown");check(commands.applied()==2 && commands.diagnostics().empty());
    check(instance.function_string(0,"InputValue")=="unknown");
    check(independent.function_string(0,"InputValue")=="1");
    field->set("13");check(commands.diagnostics().size()==1 && instance.playback(0).pose_time()==1.25);
    check(instance.function_string(0,"InputValue")=="13");
    // End before Start: GOTO_TRIO plays the section backwards (43BEA0, to <= from).
    field->set("14");check(commands.diagnostics().size()==1 && commands.applied()==3);
    check(instance.playback(0).pose_time()==2 && instance.playback(0).reverse());
    instance.tick(102);check(instance.playback(0).pose_time()==1.5);
    check(!commands.dispatch({"Missing","Start","End"}) && commands.diagnostics().size()==2);
    check(!commands.dispatch({"Audio","Start","End\r"}) && commands.diagnostics().size()==3);
    // Failure is contained at the command boundary, so subsequent valid writes work.
    commands.set_retrace(200);field->set("1");instance.tick(201);
    check(commands.applied()==4 && instance.playback(0).pose_time()==1.25 && !instance.playback(0).reverse());
    instance.set_function_string(0,"DirectorName","Missing");
    field->set("1");check(commands.applied()==4 && commands.diagnostics().size()==4);
    instance.set_function_string(0,"DirectorName","Audio");
    commands.set_retrace(201);field->set("1");check(commands.applied()==5);
    check(std::get<std::string>(source.function_plugins[0].parameters[0].value)=="1");
    // Missing host context remains explicit, never silently accepted as a no-op.
    bool rejected=false;try {datapool::LocalDataSession bad(independent,{});}
    catch(const std::invalid_argument&){rejected=true;}check(rejected);
    runtime::DirectorCommandContext unconfigured(independent);
    check(!unconfigured.dispatch({"Audio","Start","End"}));
    source.function_plugins[1].parameters.push_back({"ValChangeNotify",3,true});
    runtime::Instance filtered(source);filtered.configure_playback(0.25);
    runtime::DirectorCommandContext filtered_commands(filtered);
    datapool::LocalDataSession filtered_session(filtered,{},0.25,false,[&](const auto& r){filtered_commands.dispatch(r);});
    auto* filtered_field=dynamic_cast<datapool::Value*>(filtered_session.pool().get_field("alert"));
    filtered_field->set("1");filtered_field->set("1");check(filtered_commands.applied()==1);
    {
        // viz_printf console lines (VizTwcPlugins DIRECTOR_TRIGGER.md): one per parsed
        // mapping, and "not found" for unmapped input (no command).
        DirectorTriggerTable printed("1 A B\n2 a b c\r\nbad\n");
        check(printed.printed()==std::vector<std::string>{"CDirectorTrigger: Value \"1\" mapped to \"A\", \"B\".\n",
                                                         "CDirectorTrigger: Value \"2\" mapped to \"a\", \"b c\r\".\n"});
        check(printed.lookup("2")==DirectorTriggerTable::Section{"a","b c\r"});
        runtime::Instance plain(source);
        std::vector<runtime::DirectorTriggerRequest> sent;
        runtime::DirectorTrigger direct(plain,0,[&](const auto& r){sent.push_back(r);});
        check(direct.console().size()==3 && sent.empty());
        check(!direct.input("nope") && direct.console().back()=="CDirectorTrigger: Value \"nope\" not found\n");
        check(direct.input("1") && sent.size()==1 && direct.console().size()==4);
    }
    std::cout<<"DirectorTrigger parser tests passed\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
