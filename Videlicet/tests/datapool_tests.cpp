#include "videlicet/datapool.hpp"
#include <cstdlib>
#include "videlicet/datapool_schema.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/datapool_registry.hpp"
#include "videlicet/datapool_conversion.hpp"
#include "videlicet/datapool_range.hpp"
#include "videlicet/datakeytime.hpp"
#include "videlicet/control_dp_object.hpp"
#include "videlicet/datatable.hpp"
#include "videlicet/datapool_data.hpp"
#include "videlicet/datatext.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/scroller_data.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
using namespace videlicet::datapool;
#include <source_location>
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("DataPool assertion failed at line "+std::to_string(at.line()));
}
int main(int argc,char** argv) {
    try {
        {
            for(unsigned first:{0u,1u}) for(bool until:{false,true}) {
                videlicet::scene::Scene scene;scene.containers.resize(5);
                scene.containers[0].children={1,2,3};scene.containers[1].children={4};
                for(unsigned i=1;i<4;++i) scene.containers[i].parent=0;
                scene.containers[4].parent=1;
                videlicet::scene::FunctionPlugin p;p.name="DataSelector";p.container=0;
                p.parameters={{"FieldName",8,std::string("choice")},{"firstElement",5,first},
                    {"useScale",3,false},{"enableDissolve",3,false},{"selectUntil",3,until}};
                scene.function_plugins={p};videlicet::runtime::Instance instance(scene);
                LocalDataSession session(instance,Schemas{});
                check(session.selector_count()==1 && session.unsupported_plugins().empty());
                const auto select=[&](std::string_view value) {
                    execute_data(session.pool(),"choice="+std::string(value)+";");
                };
                select(first?"2":"1");
                check(instance.visible(1)==until && instance.visible(2) && !instance.visible(3));
                check(instance.visible(4)); // Never overwrite descendants' own activation.
                select("-1");check(instance.visible(1) && instance.visible(2) && instance.visible(3));
                select(first?"0":"-2");check(!instance.visible(1) && !instance.visible(2) && !instance.visible(3));
                select("junk");check(instance.visible(1)==(first==0) && !instance.visible(2));
                select(first?"+2suffix":"+1suffix");check(instance.visible(2));
                select("99");check(instance.visible(1)==until && instance.visible(3)==until);
                select("-2147483648");check(instance.visible(1)==(first==1 && until) && instance.visible(3)==(first==1 && until));
                bool rejected=false;
                try {select("2147483648");}catch(const std::out_of_range&){rejected=true;}
                check(rejected);
                {
                    // Value ReScaling (DataSelector.evp 100019A0): atof(data) over dataMin..dataMax picks the child index.
                    for(bool reversed:{false,true}) {
                        auto scaled=scene;
                        auto& params=scaled.function_plugins[0].parameters;
                        for(auto& param:params) if(param.name=="useScale") param.value=true;
                        params.push_back({"dataMin",1,reversed?30.0f:0.0f});params.push_back({"dataMax",1,reversed?0.0f:30.0f});
                        videlicet::runtime::Instance scaled_instance(scaled);LocalDataSession scaled_session(scaled_instance,Schemas{});
                        check(scaled_session.selector_count()==1 && scaled_session.unsupported_plugins().empty());
                        const auto pick=[&](const char* value,int expected) {
                            execute_data(scaled_session.pool(),"choice="+std::string(value)+";");
                            for(int i=0;i<3;++i)
                                check(scaled_instance.visible(std::size_t(i+1))==(i==expected || (until && i<expected)));
                        };
                        if(!reversed) {pick("15",1);pick("0",0);pick("30",2);pick("29.9",2);pick("-5",0);pick("junk",0);}
                        else {pick("15",1);pick("25",0);pick("0",2);pick("30",0);pick("-5",2);}
                    }
                }
                for(auto option:{"enableDissolve","IsRemote","IsOther","UseConvTable"}) {
                    auto unsupported=scene;
                    bool found=false;
                    for(auto& param:unsupported.function_plugins[0].parameters) if(param.name==option) {param.value=true;found=true;}
                    if(!found) unsupported.function_plugins[0].parameters.push_back({option,3,true});
                    videlicet::runtime::Instance bad(unsupported);Structure scope("test");rejected=false;
                    try {DataSelectorBinding binding(bad,0,scope);}catch(const std::invalid_argument&){rejected=true;}
                    check(rejected);
                }
            }
        }
        {
            videlicet::scene::Scene scene;scene.containers.resize(2);scene.containers[1].parent=0;
            auto& c=scene.containers[0];c.geometry_parameters={{"width",0}};
            scene.stage_count=1;scene.timelines={{"TimeBar",0,4.5f}};c.director_name="TimeBar";
            videlicet::scene::Channel lane;
            videlicet::scene::Keyframe start,end;start.value={0};end.value={278};end.time=4.5f;end.name="End";
            lane.keys={start,end};c.geometry_parameter_channels={{"width",3,lane}};
            videlicet::scene::FunctionPlugin p;p.name="DataKeyTime";p.container=1;
            p.parameters={{"FieldName",8,std::string("duration")},{"Keyframe",8,std::string("End")},{"IsOther",3,true}};
            scene.function_plugins={p};videlicet::runtime::Instance instance(scene);
            Structure scope("local");auto& duration=static_cast<Value&>(scope.add(std::make_unique<Value>("duration")));
            DataKeyTimeBinding binding(instance,0,scope,1.0/30);
            duration.set("510");instance.seek(8.5);
            check(std::abs(instance.geometry_parameters(0).at("width")-139)<0.01f);
            duration.set("junk");instance.seek(17);check(instance.geometry_parameters(0).at("width")==278);
            duration.set("300");instance.seek(5);
            check(std::abs(instance.geometry_parameters(0).at("width")-139)<0.01f);
            check(instance.source().containers[0].geometry_parameter_channels[0].channel.keys[1].time==4.5f);
            Schemas schemas;schemas.load("Timing={string duration;};");
            videlicet::scene::FunctionPlugin object;object.name="DataObject";object.container=0;
            object.parameters={{"FieldName",8,std::string("timing")},{"TypeStr",8,std::string("Timing")}};
            scene.function_plugins.push_back(object);
            videlicet::runtime::Instance integrated(scene);
            LocalDataSession session(integrated,schemas,1.0/30);
            check(session.key_time_count()==1 && session.unsupported_plugins().empty());
            execute_data(session.pool(),"timing/duration=510;");integrated.seek(8.5);
            check(std::abs(integrated.geometry_parameters(0).at("width")-139)<0.01f);
            integrated.configure_playback(1.0/30);integrated.start_director(0,0);integrated.tick(120);
            execute_data(session.pool(),"timing/duration=300;");
            check(integrated.playback(0).active() && integrated.playback(0).frames()==120);
            integrated.show_director(0,0);integrated.continue_director(0,120);integrated.tick(270);
            check(std::abs(integrated.geometry_parameters(0).at("width")-139)<0.01f);
        }
        {
            ScalarRange identity(0,3600,0,3600,false),scaled(0,100,10,20,false);
            check(identity.normalize(510)==510 && scaled.normalize(50)==15 && scaled.normalize(200)==30);
            ScalarRange clamped(0,100,10,20,true),degenerate(2,2,100,200,false);
            check(clamped.normalize(-10)==10 && clamped.normalize(110)==20 && degenerate.normalize(7)==7);
            ScalarRange tiny(0,1e-8f,10,20,false),reversed(100,0,0,10,true);
            check(tiny.normalize(4)==4 && reversed.normalize(50)==0 && reversed.normalize(150)==10);
            check(key_time_seconds("510",identity,false,1.0/30)==17.0);
            check(key_time_seconds(" 15.5suffix",identity,false,1.0/2)==7.75);
            check(key_time_seconds("15.5",identity,true,1.0/30)==15.5);
            check(!key_time_seconds("",identity,false,1.0/30) && !key_time_seconds("junk",identity,false,1.0/30));
            bool rejected=false;
            try {key_time_seconds("nan",identity,false,1.0/30);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
        }
        {
            check(condition_string_compare("Now\n","Now")==0);
            check(condition_string_compare("Now","Now\n")==0);
            check(condition_string_compare("Now\r\n","Now")!=0);
            check(condition_string_compare("Now\n\n","Now")!=0);
            check(condition_string_compare("now","Now")>0);
            check(condition_number_compare(" ","",-0.001f)==0);
            check(condition_number_compare("n/a","0",0.001f)==0);
            check(condition_number_compare("17mph","16",0.001f)>0);
            check(condition_number_compare("1.0005","1",-0.001f)==0);
            check(condition_number_compare("1.0005","1",0.001f)>0);
            check(condition_number_compare("1.002","1",-0.001f)>0);
            Schemas schemas;schemas.load("Row={string value;string #misc_1;};");
            videlicet::scene::Scene scene;scene.containers.resize(2);scene.containers[1].parent=0;
            videlicet::scene::FunctionPlugin object;object.name="DataObject";object.container=0;
            object.parameters={{"FieldName",8,std::string("slot")},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin condition;condition.name="DataCondition";condition.container=1;
            condition.parameters={{"FieldName",8,std::string("value")},{"Format",5,std::uint32_t(1)},
                {"Condition",5,std::uint32_t(3)},{"Arguments",8,std::string("!")},
                {"Action",8,std::string("$(PARENT)/#misc_1=1")},{"ElseEnable",3,true},
                {"ElseAction",8,std::string("$(PARENT)/#misc_1=0")},{"doOnce",3,true}};
            videlicet::scene::FunctionPlugin sw;sw.name="DataSwitch";sw.container=1;
            sw.parameters={{"FieldName",8,std::string("#misc_1")}};
            scene.function_plugins={object,condition,sw};
            videlicet::runtime::Instance instance(scene);
            LocalDataSession session(instance,schemas);
            check(session.condition_count()==1 && session.switch_count()==1);
            execute_data(session.pool(),"slot/value=Now;");check(instance.visible(1));
            execute_data(session.pool(),"slot/#misc_1=0;slot/value=Today;");
            check(!instance.visible(1)); // doOnce suppresses another true action.
            execute_data(session.pool(),R"(slot/value="""";slot/value=Tonight;)");check(instance.visible(1));
            execute_data(session.pool(),R"(Row:blank={value="""";#misc_1=1;};)");
            check(execute_object_copy(session.pool(),{"COPY","slot=blank;"}) && !instance.visible(1));
            // COPY excludes # fields; the condition, not the incoming # value,
            // drives activation during the value callback.
            for(unsigned mode:{0u,1u,2u,3u,4u,6u,7u}) {
                auto variant=scene;variant.function_plugins[1].parameters[2].value=mode;
                videlicet::runtime::Instance target(variant);LocalDataSession local(target,schemas);
                execute_data(local.pool(),"slot/value=!;");
                check(target.visible(1)==(mode==2 || mode==3 || mode==4 || mode==6));
            }
            auto numeric=scene;
            numeric.function_plugins[1].parameters[1].value=std::uint32_t(0);
            numeric.function_plugins[1].parameters[2].value=std::uint32_t(4);
            numeric.function_plugins[1].parameters[3].value=std::string("");
            numeric.function_plugins[1].parameters.push_back({"Precision",1,0.001f});
            videlicet::runtime::Instance numeric_target(numeric);LocalDataSession numeric_session(numeric_target,schemas);
            execute_data(numeric_session.pool(),"slot/value=17;");check(!numeric_target.visible(1));
            execute_data(numeric_session.pool(),R"(slot/value="" "";)");check(numeric_target.visible(1));
            execute_data(numeric_session.pool(),"slot/value=0.002;");check(!numeric_target.visible(1));
            execute_data(numeric_session.pool(),"slot/value=0.0005;");check(numeric_target.visible(1));
        }
        {
            videlicet::scene::Scene scene;scene.containers.resize(1);
            videlicet::scene::FunctionPlugin p;p.name="DataSwitch";p.container=0;
            p.parameters={{"FieldName",8,std::string("enabled")}};scene.function_plugins={p};
            videlicet::runtime::Instance instance(scene),peer(scene);
            Structure scope("local");auto& value=static_cast<Value&>(scope.add(std::make_unique<Value>("enabled")));
            DataSwitchBinding binding(instance,0,scope);
            check(instance.visible(0)); // Uninitialized data does not fire.
            for(const auto& [data,expected]:std::vector<std::pair<std::string,bool>>{
                {"0",false},{"1",true},{"-2suffix",true},{" +00more",false},{"junk",false},
                {"\t+12x",true},{"",false},{"-2147483648",true}}) {
                value.set(data);check(instance.visible(0)==expected);
            }
            bool overflow=false;
            try {value.set("2147483648");}catch(const std::out_of_range&){overflow=true;}
            check(overflow && instance.visible(0));
            value.set("0");instance.seek_stage(0.5);
            check(!instance.visible(0) && peer.visible(0) && instance.source().containers[0].visible);
        }
        {
            videlicet::scene::Scene scene;scene.containers.resize(1);
            scene.containers[0].texture_refs={"IMAGE*original"};scene.containers[0].texture_state.emplace();
            videlicet::scene::FunctionPlugin p;p.name="DataImage";p.container=0;
            p.parameters={{"FieldName",8,std::string("value")},{"Prefix",8,std::string("icons/")},{"Suffix",8,std::string(".pic")}};
            scene.function_plugins={p};videlicet::runtime::Instance instance(scene),peer(scene);
            Structure scope("scope");scope.add(std::make_unique<Value>("value"));
            DataImageBinding binding(instance,0,scope);
            execute_data(scope,R"(value=""   sun"";)");
            check(instance.texture_image(0)=="IMAGE*icons/sun.pic");
            execute_data(scope,R"(value="""";value=""   "";)");
            check(instance.texture_image(0)=="IMAGE*icons/sun.pic");
            auto value=dynamic_cast<Value*>(scope.get_field("value"));
            value->set("IMAGE*direct\n\n");check(instance.texture_image(0)=="IMAGE*direct");
            value->set("IMAGE*direct\r\n");check(instance.texture_image(0)=="IMAGE*direct\r");
            value->set("IMAGE*");check(instance.texture_image(0)=="IMAGE*icons/IMAGE*.pic");
            check(peer.texture_image(0)=="IMAGE*original" && instance.source().containers[0].texture_refs[0]=="IMAGE*original");
            bool builtin=false;
            try {value->set("BUILT_IN*IMAGE*test");}catch(const std::invalid_argument&){builtin=true;}
            check(builtin && instance.texture_image(0)=="IMAGE*icons/IMAGE*.pic");
        }
        {
            Schemas schemas;schemas.load("Row={string value;string duration;};");
            videlicet::scene::Scene scene;scene.containers.resize(2);scene.containers[1].parent=0;
            scene.containers[1].geometry_kind=2;scene.containers[1].text_state.emplace();
            videlicet::scene::FunctionPlugin table;table.name="DataTable";table.container=0;
            table.parameters={{"TableName",8,std::string("rows")},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin object;object.name="DataObject";object.container=0;
            object.parameters={{"FieldName",8,std::string("stale_saved_name")},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin text;text.name="DataText";text.container=1;
            text.parameters={{"FieldName",8,std::string("value")}};
            videlicet::scene::FunctionPlugin control;control.name="ControlDPObject";control.container=0;
            control.parameters={{"type",5,std::uint32_t(0)},{"isTable",3,true},{"tableName",8,std::string("rows")}};
            scene.function_plugins={table,object,text,control};
            videlicet::runtime::Instance instance(scene);
            LocalDataSession session(instance,schemas);
            check(session.control_field(3)=="DP_0_Row" && session.object(1).name()=="DP_0_Row");
            check(!session.pool().get_field("stale_saved_name"));
            execute_data(session.pool(),R"(rows[p_1]={{value=""Now"";duration=""510"";}};)" );
            check(session.control_input(3,"p_1") && instance.text(1)=="Now");
            check(dynamic_cast<Value*>(session.object(1).get_field("duration"))->get()=="510");
            check(session.control_input(3,"") && instance.text(1)=="Now");
            check(session.control_input(3,"missing") && instance.text(1)==" ");
            check(std::get<std::string>(instance.source().function_plugins[1].parameters[0].value)=="stale_saved_name");
            scene.function_plugins[3].parameters[0].value=std::uint32_t(2);
            videlicet::runtime::Instance literal_instance(scene);
            LocalDataSession literal(literal_instance,schemas);
            check(literal.control_input(3,R"(value=""Today"";duration=""300"";)") && literal_instance.text(1)=="Today");
        }
        {
            // A runtime COPY of a template (the controller's city labels): the copied
            // ControlDPObject is a new plugin instance with its own binding id
            // (binding::binding 100030D0), bound to the copy's own DataObject, and
            // its field is named from that DataObject's TypeStr at the first input.
            Schemas schemas;schemas.load("Row={string value;};Obs={string value;};");
            videlicet::scene::Scene scene;scene.containers.resize(3);
            scene.containers[1].parent=0;scene.containers[2].parent=1;
            scene.containers[0].children={1};scene.containers[1].children={2};
            scene.containers[2].geometry_kind=2;scene.containers[2].text_state.emplace();
            videlicet::scene::FunctionPlugin object;object.name="DataObject";object.container=1;
            object.parameters={{"FieldName",8,std::string("")},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin text;text.name="DataText";text.container=2;
            text.parameters={{"FieldName",8,std::string("value")}};
            videlicet::scene::FunctionPlugin control;control.name="ControlDPObject";control.container=1;
            control.parameters={{"type",5,std::uint32_t(2)},{"isTable",3,false},{"tableName",8,std::string("")}};
            scene.function_plugins={object,text,control};
            videlicet::runtime::Instance instance(scene);
            LocalDataSession session(instance,schemas);
            check(session.control_field(2)=="DP_0_Row");
            const auto copy=instance.copy_container(1,0,videlicet::runtime::TreePlace::last_child);
            session.register_new_plugins();
            std::optional<std::size_t> copied_object,copied_control,copied_text;
            for(std::size_t i=3;i<instance.source().function_plugins.size();++i) {
                const auto& p=instance.source().function_plugins[i];
                if(p.name=="DataObject" && p.container==copy) copied_object=i;
                if(p.name=="ControlDPObject" && p.container==copy) copied_control=i;
                if(p.name=="DataText") copied_text=*p.container;
            }
            check(copied_object && copied_control && copied_text);
            check(session.unsupported_plugins().empty());
            // The controller sets the copy's TypeStr before its input (VizDataObject).
            instance.set_function_string(*copied_object,"TypeStr","Obs");
            check(session.control_input(*copied_control,R"(value=""Pecos"";)"));
            check(session.control_field(*copied_control)=="DP_1_Obs");
            check(instance.text(*copied_text)=="Pecos" && instance.text(2)!="Pecos");
            check(session.control_input(2,R"(value=""Template"";)") && instance.text(2)=="Template" && instance.text(*copied_text)=="Pecos");
        }
        {
            // A ControlDPObject whose DataObject is nested under another DataObject (HD AchesPainsIndex_HD_2013 #9).
            // setFieldName 100012A0 binds DP_<id>_<type> below the parent object, but sendToDP 10001A20 sends the
            // generated COPY/DATA to the scene's root DataPool function: the input reaches a root field of that
            // name (when one exists), not the nested binding.
            Schemas schemas;schemas.load("Outer={string value;};Row={string value;};");
            videlicet::scene::Scene scene;scene.containers.resize(3);
            scene.containers[1].parent=0;scene.containers[2].parent=1;
            scene.containers[0].children={1};scene.containers[1].children={2};
            scene.containers[2].geometry_kind=2;scene.containers[2].text_state.emplace();
            videlicet::scene::FunctionPlugin outer;outer.name="DataObject";outer.container=0;
            outer.parameters={{"FieldName",8,std::string("outer")},{"TypeStr",8,std::string("Outer")}};
            videlicet::scene::FunctionPlugin inner;inner.name="DataObject";inner.container=1;
            inner.parameters={{"FieldName",8,std::string("")},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin text;text.name="DataText";text.container=2;
            text.parameters={{"FieldName",8,std::string("value")}};
            videlicet::scene::FunctionPlugin control;control.name="ControlDPObject";control.container=1;
            control.parameters={{"type",5,std::uint32_t(0)},{"isTable",3,false},{"tableName",8,std::string("")}};
            scene.function_plugins={outer,inner,text,control};
            videlicet::runtime::Instance instance(scene);
            LocalDataSession session(instance,schemas);
            execute_data(session.pool(),R"(Row:source={value=""Root input"";};)");
            const auto before=instance.text(2);
            // No root DP_0_Row: the COPY finds no destination (false), the nested text is untouched.
            check(!session.control_input(3,"source") && session.control_field(3)=="DP_0_Row");
            check(session.object(1).parent()==&session.object(0) && instance.text(2)==before);
            check(!session.pool().get_field("DP_0_Row"));
            // With a root DP_0_Row the same input fills that root field; the nested binding still does not change.
            execute_data(session.pool(),R"(Row:DP_0_Row={value="""";};)");
            check(session.control_input(3,"source"));
            check(dynamic_cast<Value*>(dynamic_cast<Structure*>(session.pool().get_field("DP_0_Row"))->get_field("value"))->get()=="Root input");
            check(instance.text(2)==before);
        }
        {
            Schemas schemas;schemas.load("Row={string value;};");
            videlicet::scene::Scene scene;scene.containers.resize(5);
            scene.containers[1].parent=0;scene.containers[2].parent=1;
            scene.containers[3].parent=0;scene.containers[4].parent=3;
            const auto object=[](std::size_t container,std::string field) {
                videlicet::scene::FunctionPlugin p;p.name="DataObject";p.container=container;
                p.parameters={{"FieldName",8,std::move(field)},{"TypeStr",8,std::string("Row")}};return p;
            };
            const auto text=[](std::size_t container) {
                videlicet::scene::FunctionPlugin p;p.name="DataText";p.container=container;
                p.parameters={{"FieldName",8,std::string("value")}};return p;
            };
            for(auto index:{1,2,4}) {scene.containers[index].geometry_kind=2;scene.containers[index].text_state.emplace();}
            // Deliberately serialize consumers before their scope owners.
            scene.function_plugins={text(2),text(1),text(4),object(1,"left"),object(3,"right")};
            videlicet::runtime::Instance instance(scene);
            LocalDataSession session(instance,schemas);
            check(session.object_count()==2 && session.text_count()==3);
            check(&session.scope(0)==&session.object(3) && &session.scope(1)==&session.object(3));
            check(&session.scope(2)==&session.object(4) && &session.scope(3)==&session.pool());
            execute_data(session.pool(),"left={value=Now;};right={value=Today;};");
            check(instance.text(1)=="Now" && instance.text(2)=="Now" && instance.text(4)=="Today");
            check(execute_object_copy(session.pool(),{"COPY","left=right;"}));
            check(instance.text(1)=="Today" && instance.text(2)=="Today");
            auto invalid=scene;invalid.function_plugins[3].name="DataArray";
            videlicet::runtime::Instance invalid_instance(invalid);
            bool rejected=false;
            try {LocalDataSession unsupported(invalid_instance,schemas);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
        }
        {
            Schemas schemas;schemas.load("Row={string value;};");
            Structure pool("scene");schemas.bind(pool);
            // Unbound parent objects suppress child registration; they must
            // not send those children to same-named root fields.
            videlicet::scene::Scene deferred;deferred.containers.resize(2);
            deferred.containers[1].parent=0;deferred.containers[0].children={1};
            deferred.containers[1].geometry_kind=2;deferred.containers[1].text_state.emplace();
            deferred.containers[1].text_state->text="authored";
            videlicet::scene::FunctionPlugin object;object.name="DataObject";object.container=0;
            object.parameters={{"FieldName",8,std::string{}},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin text;text.name="DataText";text.container=1;
            text.parameters={{"FieldName",8,std::string("value")}};
            deferred.function_plugins={object,text};
            videlicet::runtime::Instance waiting(deferred);LocalDataSession pending(waiting,schemas);
            check(pending.pending_plugins().size()==2 && pending.object_count()==0 && pending.text_count()==0);
            execute_data(pending.pool(),"value=wrong;Row:weather={value=ready;};");
            check(waiting.text(1)=="authored");
            pending.bind_object(0,"weather");
            check(pending.pending_plugins().empty() && pending.object_count()==1 && pending.text_count()==1);
            check(waiting.text(1)=="ready");
            execute_data(pending.pool(),"value=still_wrong;weather/value=updated;");
            check(waiting.text(1)=="updated");
            // An active object can now be pointed at another node (a new one here, created empty by the lookup):
            // nothing is published until that node has data, then the text follows it and not the old node.
            pending.bind_object(0,"another");check(waiting.text(1)=="updated");
            execute_data(pending.pool(),"another/value=moved;");check(waiting.text(1)=="moved");
            execute_data(pending.pool(),"weather/value=old;");check(waiting.text(1)=="moved");
            check(std::get<std::string>(waiting.source().function_plugins[0].parameters[0].value).empty());
        }
        {
            // A bound DataObject pointed at another node (scroller 'FIEL' rebind): the handlers below it
            // rebind, refresh from the new node, and stop following the old one.
            Schemas schemas;schemas.load("Row={string value;};");
            videlicet::scene::Scene s;s.containers.resize(2);
            s.containers[1].parent=0;s.containers[0].children={1};
            s.containers[1].geometry_kind=2;s.containers[1].text_state.emplace();
            videlicet::scene::FunctionPlugin object;object.name="DataObject";object.container=0;
            object.parameters={{"FieldName",8,std::string{}},{"TypeStr",8,std::string("Row")}};
            videlicet::scene::FunctionPlugin text;text.name="DataText";text.container=1;
            text.parameters={{"FieldName",8,std::string("value")}};
            s.function_plugins={object,text};
            videlicet::runtime::Instance instance(s);LocalDataSession session(instance,schemas);
            execute_data(session.pool(),"Row:a={value=one;};Row:b={value=two;};");
            session.bind_object(0,"a");check(instance.text(1)=="one");
            session.bind_object(0,"b");
            check(instance.text(1)=="two" && session.text_count()==1 && session.object_count()==1);
            execute_data(session.pool(),"b/value=three;");check(instance.text(1)=="three");
            execute_data(session.pool(),"a/value=four;");check(instance.text(1)=="three");
            session.bind_object(0,"b");check(instance.text(1)=="three" && session.text_count()==1);
        }
        {
            Schemas schemas;schemas.load("Row={string value;};");
            Structure pool("scene");schemas.bind(pool);
            execute_data(pool,"Row:slot={value=initial;};");
            auto slot=dynamic_cast<Object*>(pool.get_field("slot"));
            videlicet::scene::Scene scene;scene.containers.resize(1);
            scene.containers[0].geometry_kind=2;scene.containers[0].text_state.emplace();
            scene.containers[0].text_state->text="authored";
            videlicet::scene::FunctionPlugin plugin;plugin.name="DataText";plugin.container=0;
            plugin.parameters={{"FieldName",8,std::string("value")},{"Prefix",8,std::string("[")},
                {"Suffix",8,std::string("]")},{"ReplaceEOL",3,true},{"ConvertCase",5,std::uint32_t(2)}};
            scene.function_plugins={plugin};
            videlicet::runtime::Instance instance(scene),independent(scene);
            DataTextBinding binding(instance,0,*slot);
            check(instance.text(0)=="[INITIAL]");
            check(execute_data(pool,R"(slot={value=""Now\nToday"";};)")==1);
            check(instance.text(0)=="[NOW\r\nTODAY]");
            execute_data(pool,"Row:incoming={value=beyond;};");
            check(execute_object_copy(pool,{"COPY","slot=incoming;"}));
            check(instance.text(0)=="[BEYOND]");
            instance.seek_stage(1);
            check(instance.text(0)=="[BEYOND]" && independent.text(0)=="authored");
            check(instance.source().containers[0].text_state->text=="authored");
            for(unsigned mode=0;mode<=4;++mode) {
                auto variant=scene;variant.function_plugins[0].parameters={
                    {"FieldName",8,std::string("value")},{"ConvertCase",5,std::uint32_t(mode)}};
                videlicet::runtime::Instance target(variant);
                Structure scope("local");scope.add(std::make_unique<Value>("value"));
                DataTextBinding case_binding(target,0,scope);
                execute_data(scope,"value=hELLO. wORLD;");
                const std::vector<std::string> expected{"hELLO. wORLD","hello. world","HELLO. WORLD","Hello. World","Hello. World"};
                check(target.text(0)==expected[mode]);
            }
            const auto trim=[&](std::vector<videlicet::scene::PluginParameter> options,std::string input) {
                auto variant=scene;options.push_back({"FieldName",8,std::string("value")});
                options.push_back({"TrimOptions",3,true});variant.function_plugins[0].parameters=std::move(options);
                videlicet::runtime::Instance target(variant);Structure scope("trim");
                scope.add(std::make_unique<Value>("value"));DataTextBinding binding(target,0,scope);
                dynamic_cast<Value*>(scope.get_field("value"))->set(input);return target.text(0);
            };
            check(trim({{"RemoveUntil",3,true},{"RemoveFrom",3,true}},"before[inside]after")=="inside");
            check(trim({{"RemoveUntil",3,true},{"RemoveFrom",3,true}},"unmarked")=="unmarked");
            check(trim({{"RemoveUntil",3,true},{"Empty",3,true},{"Prefix",8,std::string("[")},
                {"Suffix",8,std::string("]")}},"unmarked")=="[]");
            check(trim({{"RemoveUntil",3,true},{"Until",8,std::string("")},{"Empty",3,true}},"keep")=="keep");
            for(unsigned entry=1;entry<=5;++entry) {
                const std::vector<std::string> expected{"a","","c","",""};
                check(trim({{"ChooseEntry",3,true},{"Number",5,entry}},"a::::c::")==expected[entry-1]);
            }
            check(trim({{"ChooseEntry",3,true},{"Number",5,std::uint32_t(2)}},"undelimited")=="undelimited");
            check(trim({{"ChooseEntry",3,true},{"Empty",3,true}},"undelimited").empty());
            check(trim({{"ChooseEntry",3,true},{"Delimiter",8,std::string("aa")},
                {"Number",5,std::uint32_t(2)}},"aaaZ")=="aZ");
            check(trim({{"ChooseBytes",3,true}},"abcdef")=="abcde");
            check(trim({{"ChooseBytes",3,true},{"Range",8,std::string("2-99")}},"abcdef")=="bcdef");
            for(const auto bad:{"0-3","4-2","99-100","3","-1-3"})
                check(trim({{"ChooseBytes",3,true},{"Range",8,std::string(bad)}},"abcdef").empty());
            check(trim({{"ChooseBytes",3,true},{"Range",8,std::string("")}},"abcdef")=="abcdef");
            check(trim({{"ChooseBytes",3,true},{"Range",8,std::string("2-4junk")}},"abcdef")=="bcd");
            // Order is until -> from -> entry -> bytes -> affixes -> EOL/case.
            check(trim({{"RemoveUntil",3,true},{"RemoveFrom",3,true},{"ChooseEntry",3,true},
                {"Number",5,std::uint32_t(2)},{"ChooseBytes",3,true},{"Range",8,std::string("2-4")},
                {"Prefix",8,std::string("x")},{"Suffix",8,std::string("y")},{"ConvertCase",5,std::uint32_t(2)}},
                "outside[zero::abcdef::last]ignored")=="XBCDY");
        }
        {
            Schemas schemas;schemas.load("Row={string value;string duration;};");
            Structure pool("scene");schemas.bind(pool);
            videlicet::scene::FunctionPlugin plugin;
            plugin.name="DataTable";
            plugin.parameters={{"TableName",8,std::string("rows")},{"TypeStr",8,std::string("Row")}};
            auto& table=initialize_data_table(pool,schemas,plugin);
            check(execute_data(pool,R"(rows[p_0]={{value="""";}};
rows[p_1]={{value=""Now"";duration=""510"";}};
rows[p_2]={{value=""Today"";duration=""300"";}};)" )==5);
            check(table.key_count()==3);
            auto value=dynamic_cast<Value*>(pool.get_field("rows[p_1]/value"));
            auto duration=dynamic_cast<Value*>(pool.get_field("rows[p_1]/duration"));
            check(value->get()=="Now" && duration->get()=="510");
            check(dynamic_cast<Value*>(pool.get_field("rows[p_0]/value"))->get().empty());
            check(!dynamic_cast<Value*>(pool.get_field("rows[p_0]/duration"))->initialized());
            std::vector<std::string> callbacks;
            HandlerBridge handler([&](auto,auto text){callbacks.emplace_back(text);},{},false);
            handler.bind(*value);callbacks.clear();
            check(execute_data(pool,R"(rows[p_1]={{value=""Tonight"";value=""Beyond"";}};)" )==2);
            check(callbacks==std::vector<std::string>({"Tonight","Beyond"}));
            check(duration->get()=="510"); // Omitted members are not reset.
            check(execute_data(pool,R"(rows[a,b]={{value=""a;{b},c=d"";},{value=""b"";}};)" )==2);
            check(dynamic_cast<Value*>(pool.get_field("rows[a]/value"))->get()=="a;{b},c=d");
            check(dynamic_cast<Value*>(pool.get_field("rows[b]/value"))->get()=="b");
            check(execute_data(pool,R"(Row:slot={value=""initial"";duration=""0"";};)" )==2);
            check(execute_object_copy(pool,control_object_commands("slot",0,true,"rows","p_1").at(0)));
            check(dynamic_cast<Value*>(pool.get_field("slot/value"))->get()=="Beyond");
            check(execute_data(pool,"unknown=ignored; missing-equals;")==0);
            check(execute_data(pool,"slot/value=unquoted  ,ignored;")==1);
            check(dynamic_cast<Value*>(pool.get_field("slot/value"))->get()=="unquoted  ");
            // 10016620 never rejects unbalanced input: the unclosed outer
            // object runs to the end of the text and its row still parses.
            check(execute_data(pool,"rows[bad]={{value=\"\"broken\"\";};")==1);
            check(table.object("bad") && dynamic_cast<Value*>(pool.get_field("rows[bad]/value"))->get()=="broken");
            check(execute_data(pool,"DP_unclosed={value=\"\"open\"\"")==0); // absent field: ignored, no throw
            check(execute_data(pool,"slot/value=x};slot/duration=y;")==1); // a stray '}' suppresses later splits
            auto plain=dynamic_cast<HashTable*>(pool.get_field("DataHashTable:plain:Row"));
            check(plain && execute_data(pool,R"(plain[absent]={{value=""skip"";}};)" )==0);
            check(plain->key_count()==0);
        }
        {
            Schemas schemas;schemas.load("LocalPlaylistScroller={string value;string duration;};");
            Structure pool("scene");schemas.bind(pool);
            videlicet::scene::FunctionPlugin plugin;
            plugin.name="DataTable";
            plugin.parameters={{"TableName",8,std::string("UpNextLOT8TextTable")},
                               {"TypeStr",8,std::string("LocalPlaylistScroller")},
                               {"Type",12,std::uint32_t(47)}};
            auto& table=initialize_data_table(pool,schemas,plugin);
            check(table.key_count()==0 && !table.object("p_1"));
            auto row=dynamic_cast<Object*>(pool.get_field("UpNextLOT8TextTable[p_1]"));
            check(row && table.key_count()==1 && table.object("p_1")==row);
            check(pool.get_field("UpNextLOT8TextTable[p_1]")==row && table.key_count()==1);
            auto value=dynamic_cast<Value*>(pool.get_field("UpNextLOT8TextTable[p_1]/value"));
            value->set("Now");
            auto slot=dynamic_cast<Object*>(pool.get_field("LocalPlaylistScroller:slot"));
            check(slot && execute_object_copy(pool,control_object_commands("slot",0,true,table.name(),"p_1").at(0)));
            check(dynamic_cast<Value*>(slot->get_field("value"))->get()=="Now");
            // The plugin's lookup override creates even for COPY of a new key.
            check(execute_object_copy(pool,{"COPY","slot=UpNextLOT8TextTable[p_0];"}));
            check(table.key_count()==2 && dynamic_cast<Value*>(slot->get_field("value"))->get()==" ");
            bool collision=false;
            try {initialize_data_table(pool,schemas,plugin);}catch(const std::invalid_argument&){collision=true;}
            check(collision && table.key_count()==2);
        }
        {
            Structure pool("scene");
            {
                Schemas schemas;
                schemas.load("PlaylistRow={string value;string duration;};");
                schemas.bind(pool);
            }
            auto table=dynamic_cast<HashTable*>(pool.get_field("DataHashTable:UpNextLOT8TextTable:PlaylistRow"));
            check(table && table->key_count()==0 && table->element_count()==0);
            check(!pool.get_field("UpNextLOT8TextTable[p_1]"));
            check(table->key_count()==0); // Missing lookup is not creation.
            auto& row=table->new_object("p_1");
            auto& zero=table->new_object("p_0");
            check(row.name()=="PlaylistRow-#0" && zero.name()=="PlaylistRow-#1");
            check(row.parent()==table && table->parent()==&pool);
            check(&table->new_object("p_1")==&row && table->element_count()==2);
            check(pool.get_field("UpNextLOT8TextTable[p_1]")==&row);
            check(pool.get_field("UpNextLOT8TextTable[ \r\np_1\t ]")==&row);
            check(!pool.get_field("UpNextLOT8TextTable[p_1\n]"));
            check(!pool.get_field("UpNextLOT8TextTable[P_1]"));
            auto value=dynamic_cast<Value*>(pool.get_field("UpNextLOT8TextTable[p_1]/value"));
            auto duration=dynamic_cast<Value*>(pool.get_field("UpNextLOT8TextTable[p_1]/duration"));
            check(value && duration && value==row.get_field("value"));
            std::string delivered;int callbacks=0;
            HandlerBridge handler([&](auto,auto text){delivered=text;++callbacks;},{},true);
            handler.bind(pool,"UpNextLOT8TextTable[p_1]/value");
            value->set("Now");check(delivered=="Now" && callbacks==1);
            value->set("Now");check(callbacks==1);
            value->set("Today");check(delivered=="Today" && callbacks==2);
            duration->set("510");check(duration->get()=="510" && callbacks==2);
            auto slot=dynamic_cast<Object*>(pool.get_field("PlaylistRow:slot"));
            check(slot);
            auto slot_value=dynamic_cast<Value*>(slot->get_field("value"));
            std::vector<std::string> updates;
            HandlerBridge slot_handler([&](auto,auto text){updates.emplace_back(text);},{},true);
            slot_handler.bind(*slot,"value");
            const auto command=control_object_commands("slot",0,true,"UpNextLOT8TextTable","p_1").at(0);
            check(execute_object_copy(pool,command));
            check(updates==std::vector<std::string>{"Today"});
            check(dynamic_cast<Value*>(slot->get_field("duration"))->get()=="510");
            check(execute_object_copy(pool,command) && updates.size()==1);
            value->set("Beyond"); // COPY is a snapshot, not a persistent link.
            check(slot_value->get()=="Today");
            check(execute_object_copy(pool,command));
            check(updates==std::vector<std::string>({"Today","Beyond"}));
            check(!execute_object_copy(pool,{"COPY","slot=UpNextLOT8TextTable[missing];"}));
            check(slot_value->get()=="Beyond");
            Schemas foreign_schema;foreign_schema.load("PlaylistRow={string value;string duration;};");
            auto foreign=foreign_schema.create("PlaylistRow","foreign");
            check(!slot->copy_from(*foreign)); // Same spelling is not shared type identity.
            check(table->key_count()==2 && pool.get_field("UpNextLOT8TextTable")==table);
            check(!pool.get_field("DataHashTable:missing:UnknownRow"));
            bool multi=false;
            try {pool.get_field("UpNextLOT8TextTable[p_0,p_1]/value");}
            catch(const std::invalid_argument&) {multi=true;}
            check(multi);
        }
        {
            Schemas schemas;schemas.load("Row={string #private;string value;};Other={string value;};");
            auto source=schemas.create("Row","source"),target=schemas.create("Row","target");
            auto wrong=schemas.create("Other","wrong");
            dynamic_cast<Value*>(source->get_field("#private"))->set("not copied");
            dynamic_cast<Value*>(source->get_field("value"))->set("copied");
            check(target->copy_from(*source));
            check(dynamic_cast<Value*>(target->get_field("#private"))->get()==" ");
            check(dynamic_cast<Value*>(target->get_field("value"))->get()=="copied");
            check(!target->copy_from(*wrong));
        }
        {
            Value source("source"),target("target"),linked("linked");
            source.set_size(3);target.set_size(4);
            const std::vector<std::string> data{"a","b","c"};source.set(data,0);
            target.add_target(linked);
            Notification last{};int calls=0;
            target.register_handler(std::make_shared<Handler>([&](const Value&,Notification n){last=n;++calls;},false));
            check(target.copy_from(source,1,2,2));
            check(target.get(2)=="b" && target.get(3)=="c" && linked.get()==" ");
            check(last.changed && !last.scalar && last.first==2 && last.last==3 && calls==1);
            check(target.copy_from(source,1,2,2) && !last.changed && calls==2);
            bool bounds=false;
            try {target.copy_from(source,1,2);}
            catch(const std::out_of_range&) {bounds=true;}
            check(bounds && calls==2);
        }
        {
            using Commands=std::vector<ObjectCommand>;
            check(control_object_commands("slot",0,true,"UpNextLOT8TextTable","playlist_1")
                ==Commands{{"COPY","slot=UpNextLOT8TextTable[playlist_1];"}});
            check(control_object_commands("slot",1,true,"TableUpNextIcons","playlist_0")
                ==Commands{{"LINK","slot=TableUpNextIcons[playlist_0];"}});
            check(control_object_commands("slot",0,false,"ignored","Row:source")
                ==Commands{{"DATA","Row:source=;"},{"COPY","slot=source;"}});
            check(control_object_commands("slot",1,true,"rows","Row:source")
                ==Commands{{"DATA","Row:source=;"},{"LINK","slot=rows[source];"}});
            check(control_object_commands("slot",2,true,"ignored","value=\"Now\";duration=\"510\"")
                ==Commands{{"DATA","slot={value=\"Now\";duration=\"510\"};"}});
            check(control_object_commands("slot",2,false,"","value=\"a:b\"")
                ==Commands{{"DATA","slot={value=\"a:b\"};"}});
            check(control_object_commands("slot",0,true,"rows","").empty());
            // Input updates are not deduplicated by this callback.
            auto first=control_object_commands("slot",0,true,"rows","p_1");
            check(first==control_object_commands("slot",0,true,"rows","p_1"));
            bool invalid=false;
            try {control_object_commands("slot",3,false,"","row");}
            catch(const std::invalid_argument&) {invalid=true;}
            check(invalid);
        }
        {
            auto tables=std::make_shared<ConversionTables>();
            tables->install("weather",{{"sun","Sunny"},{"rain","Rainy"},{"__DEFAULT__","Unknown"}});
            tables->install("exact",{{"sun","match"},{"sun\r","CR retained"}});
            check(tables->convert(" weather\n"," \tsun\t\n")=="Sunny");
            check(tables->convert("weather","SUN")=="Unknown");
            check(tables->convert("absent","sun").empty());
            check(tables->convert("exact","absent").empty());
            check(tables->convert("exact","sun\r")=="CR retained");
            check(tables->convert("exact","\nsun").empty());
            check(tables->convert("exact",std::string("sun\0suffix",10))=="match");
            bool overflow=false;
            try {tables->convert("exact",std::string(1024,'x'));}catch(const std::invalid_argument&){overflow=true;}
            check(overflow);
            Value value("conditions");
            std::string scalar;std::vector<std::string> array;int calls=0;
            HandlerBridge handler([&](auto,auto text){scalar=text;++calls;},
                [&](auto name,auto values,int first,int last){
                    check(name=="conditions" && first==0 && last==2);
                    array.assign(values.begin(),values.end());++calls;
                },true);
            handler.set_conversion_tables(tables);handler.set_conversion_table_name("weather");
            handler.set_use_conversion_table(true);handler.bind(value);
            value.set("sun");check(scalar=="Sunny" && value.get()=="sun" && calls==1);
            value.set("sun");check(calls==1); // filter before converting
            value.set_size(3);
            const std::vector<std::string> input{"sun","rain","snow"};
            value.set(input,0);check(array==std::vector<std::string>({"Sunny","Rainy","Unknown"}));
            check(value.get(1)=="rain" && value.get(2)=="snow");
            const auto before=calls;handler.set_use_conversion_table(false);check(calls==before);
            handler.refresh();check(array==input);
            handler.set_use_conversion_table(true);handler.set_conversion_table_name("absent");
            handler.refresh();check(array==std::vector<std::string>(3));
            handler.set_conversion_table_name("weather");
            overflow=false;
            try {handler.set_conversion_table_name(std::string(100,'x'));}catch(const std::invalid_argument&){overflow=true;}
            check(overflow);handler.refresh();check(array[0]=="Sunny");
        }
        {
            PoolRegistry pools;
            HandlerBridge binding({}, {},true);
            check(!binding.bind_expression(pools,4,"") && !binding.field());
            check(binding.bind_expression(pools,4," series[2-5] "));
            check(binding.offset()==2 && binding.field()->size()==5 && binding.field()->name()=="series");
            check(binding.bind_expression(pools,4,"series[8]"));
            check(binding.offset()==0 && binding.field()->size()==8);
            binding.bind_expression(pools,4,"series[3-3]");check(binding.offset()==0 && binding.field()->size()==8);
            binding.bind_expression(pools,4,"series[4-7,99]");check(binding.offset()==4);
            PoolRegistry multi(true);
            auto old=binding.field();
            check(!binding.bind_expression(multi,-1,"missing") && binding.field()==old);
            Structure local("local");
            check(binding.bind_expression(multi,-1,"local[2]",&local) && binding.field()->parent()==&local);
            binding.detach();
            binding.bind_expression(pools,1,std::string(120,'x'));
            check(binding.field()->name().size()==99);
            binding.detach();
            check(binding.bind_expression(pools,1,"\"\"weather label\"\"[\"\"2-5\"\"]"));
            check(binding.field()->name()=="weather label" && binding.offset()==2 && binding.field()->size()==5);
            auto quoted=binding.field();
            bool malformed=false;
            try {binding.bind_expression(pools,1,"\"\"unfinished");}catch(const std::invalid_argument&){malformed=true;}
            check(malformed && binding.field()==quoted);
            binding.detach();
        }
        {
            Structure pool("pool");int calls=0;
            HandlerBridge a([&](auto,auto){++calls;},{},false),b({}, {},false);
            a.bind(pool,"original");auto original=pool.get_field("original");
            dynamic_cast<Value*>(original)->set("preserved");check(calls==1);
            a.bind(pool,"original");check(calls==1); // same-path bind doesn't refresh
            a.bind(pool,"renamed");check(!pool.get_field("original") && pool.get_field("renamed")==original);
            check(a.field()->get()=="preserved" && calls==2);
            b.bind(pool,"renamed");
            a.bind(pool,"separate");
            check(pool.get_field("renamed")==original && a.field()!=original && a.field()->get()==" ");
            b.detach();check(!pool.get_field("renamed"));
            a.detach();check(!pool.get_field("separate"));
            auto retained=pool.get_field("string:declared");
            a.bind(pool,"declared");a.detach();check(pool.get_field("declared")==retained); // DUMMY retains it
            a.bind(pool,"transient");
            a.bind(pool,"declared");check(!pool.get_field("transient") && a.field()==retained);
            a.detach();
            a.bind(pool,"direct-rebind");
            auto direct=dynamic_cast<Value*>(pool.get_field("direct-rebind"));
            a.bind(*direct);a.detach();check(pool.get_field("direct-rebind")==direct);
        }
        {
            Schemas schemas;schemas.load("Child={string own;}; Parent={Child child;string shared;};");
            Structure pool("pool");schemas.bind(pool);
            auto* object=dynamic_cast<Object*>(pool.get_field("Parent:parent"));
            auto* child=dynamic_cast<Object*>(object->get_field("child"));
            HandlerBridge observer({}, {},false);
            auto* declared=child->get_field("own");
            observer.bind(*child,"own");observer.detach();check(child->get_field("own")==declared);
            observer.bind(*child,"shared");check(observer.field()==object->get_field("shared"));
            observer.detach();check(object->get_field("shared"));
            observer.bind(*child,"clock");check(observer.field()==pool.get_field("clock"));
            check(!child->get_field("clock") && !object->get_field("clock"));
            observer.detach();check(!pool.get_field("clock"));
            auto orphan=schemas.create("Child","orphan");observer.bind(*orphan,"missing");check(!observer.field());
        }
        {
            Structure pool("retention"),wrong("other");
            HandlerBridge observer({}, {},false);
            observer.bind(pool,"clock");
            auto* value=dynamic_cast<Value*>(pool.get_field("clock"));
            value->set("15");
            auto producer=pool.retain_field(*value);
            auto producer_copy=producer;
            std::weak_ptr<Field> lifetime=producer;
            bool rejected=false;
            try {wrong.retain_field(*value);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
            observer.detach();
            check(!pool.get_field("clock") && !value->parent() && value->handler_count()==0);
            check(!lifetime.expired() && value->get()=="15");
            // Retention is neither a name registration nor a dummy observer.
            // A later consumer creates a distinct field under the same name.
            observer.bind(pool,"clock");
            auto* replacement=dynamic_cast<Value*>(pool.get_field("clock"));
            check(replacement!=value && replacement->get()==" ");
            Value target("target");value->add_target(target);
            value->set("30");check(target.get()=="30" && replacement->get()==" ");
            producer.reset();check(!lifetime.expired());
            producer_copy.reset();check(lifetime.expired() && !target.link_source());
            observer.detach();check(!pool.get_field("clock"));
        }
        {
            Structure pool("retained-rebind");HandlerBridge observer({}, {},false);
            observer.bind(pool,"old");auto* value=dynamic_cast<Value*>(pool.get_field("old"));
            value->set("kept");auto producer=pool.retain_field(*value);
            Value target("target");value->add_target(target);
            observer.bind(pool,"new");
            check(!pool.get_field("old") && pool.get_field("new")==value);
            check(producer->name()=="new" && producer->parent()==&pool && value->get()=="kept");
            value->set("updated");check(target.get()=="updated");
            // Rebinding to an existing field detaches the old one instead of
            // renaming it; an explicit producer still owns that old identity.
            auto* existing=pool.get_field("string:existing");
            observer.bind(pool,"existing");
            check(observer.field()==existing && !pool.get_field("new"));
            check(!producer->parent() && value->get()=="updated");
            producer.reset();check(!target.link_source());
        }
        {
            std::shared_ptr<Field> retained;
            HandlerBridge observer({}, {},false);
            {
                Structure pool("destroyed-pool");
                observer.bind(pool,"clock");
                auto* value=dynamic_cast<Value*>(pool.get_field("clock"));
                retained=pool.retain_field(*value);value->set("42");
            }
            // A producer outlives the pool; the remaining observer can detach
            // without dereferencing a destroyed parent structure.
            auto* value=dynamic_cast<Value*>(retained.get());
            check(!value->parent() && observer.field()==value && value->get()=="42");
            observer.detach();check(value->handler_count()==0);
            std::weak_ptr<Field> lifetime=retained;retained.reset();check(lifetime.expired());
        }
        {
            Schemas schemas;schemas.load("Weather={string temp;};");
            PoolRegistry global(false,schemas);
            auto root=global.get(7,false);
            check(root && root->name()=="DataPool" && global.last_scene()==-1);
            check(global.get(8,true)==root && global.last_scene()==8);
            check(global.get(-1,true)==root && global.last_scene()==-1);
            auto value=dynamic_cast<Value*>(root->get_field("Weather:current/temp"));
            value->set("84");
            check(dynamic_cast<Value*>(global.get(999)->get_field("current/temp"))->get()=="84");
            PoolRegistry separate(true,schemas);
            check(!separate.get(-1,false) && !separate.get(-1,true));
            auto first=separate.get(1,false);
            check(first && first->name()=="Scene-#1" && separate.last_scene()==-1);
            auto second=separate.get(2,true);
            check(second!=first && separate.get(-1)==second && separate.last_scene()==2);
            separate.get(1,false);check(separate.get(-1)==second);
            dynamic_cast<Value*>(first->get_field("string:local"))->set("first");
            check(!second->get_field("local"));
            separate.set_last_scene(1);check(separate.get(-1)==first);
            separate.set_last_scene(-1);check(!separate.get(-1));
            check(separate.get(1)==first); // resetting the selector does not erase pools
        }
        {
            Value value("name"),other("other");
            int changes=0,always=0;
            HandlerBridge filtered([&](auto name,auto text){check(name=="name" && text=="same");++changes;},{},true);
            HandlerBridge every([&](auto,auto){++always;},{},false);
            filtered.bind(value);every.bind(value);filtered.refresh();
            check(changes==0 && always==0);
            value.set("same");value.set("same");check(changes==1 && always==2);
            every.refresh();check(changes==2 && always==3);
            filtered.set_notify_on_change(false);
            check(value.change_handler_count()==1); // setter itself does not recount
            filtered.refresh();check(value.change_handler_count()==0 && changes==3 && always==4);
            every.bind(other);check(every.field()==&other);
            other.set("new");check(always==5);
            value.set("same");check(changes==4 && always==5);
            {Value temporary("temp");every.bind(temporary);}
            check(!every.field());every.refresh();
        }
        {
            Value array("array");array.set_size(4);
            int calls=0;
            HandlerBridge bridge({},[&](auto name,std::span<const std::string> values,int first,int last) {
                check(name=="array" && values.size()==4 && first==2 && last==2);
                check(values[0]==" " && values[2]=="updated");++calls;
            },true);
            bridge.bind(array);array.set("updated",2);array.set("updated",2);
            check(calls==1);bridge.detach();array.set("detached",2);check(calls==1);
        }
        if(argc==2) {
            Schemas schemas;std::size_t files=0,fields=0;
            for(const auto& entry:std::filesystem::directory_iterator(argv[1])) {
                if(!is_type_file(entry.path())) continue;
                std::ifstream input(entry.path(),std::ios::binary);std::ostringstream buffer;buffer<<input.rdbuf();
                schemas.load(buffer.str());++files;
            }
            for(const auto& [type,declarations]:schemas.types()) {
                auto object=schemas.create(type,type);check(bool(object));fields+=object->size();
            }
            std::cout<<"schemas files="<<files<<" types="<<schemas.types().size()<<" fields="<<fields<<" diagnostics="<<schemas.diagnostics().size()<<'\n';
            if(std::getenv("DATAPOOL_SCHEMA_DUMP")) {
                for(const auto& [type,declarations]:schemas.types())
                    for(const auto& [name,field]:declarations) std::cout<<"["<<type<<"] ["<<name<<"] "<<field.type<<" "<<field.count<<" ["<<field.initial<<"]\n";
                for(const auto& d:schemas.diagnostics()) std::cout<<d<<'\n';
            }
            return 0;
        }
        {
            // the .dp grammar of DataPoolLib.dll (DataObject::readTypesTable 1000AB60, DataObjectTypesTable::parse 10008E80,
            // DataObjectType::parse 10008D00, DataObjectField::parse 100079B0 and the helpers 100163A0-10016620): nothing is rejected
            const auto fields=[](const Schemas& s,const std::string& type) {
                std::vector<std::string> names;
                for(const auto& [name,field]:s.types().at(type)) names.push_back(name);
                return names;
            };
            Schemas s;
            // `//` to the LF (kept); a command without `=` is skipped; a type without `{` still exists; an empty type name is a type
            s.load("A={string a;//x;string b;\nstring c;};garbage;C=nothing;={string e;};");
            check((fields(s,"A")==std::vector<std::string>{"a","c"}) && !s.types().contains("garbage"));
            check(s.types().contains("C") && s.types().at("C").empty() && s.types().contains(""));
            // the field name is not trimmed at its end; the default is the text after `=` with leading blanks skipped
            s.load("D={string a ;string b [2];string q = 5 ;};");
            check((fields(s,"D")==std::vector<std::string>{"a ","b ","q "}) && s.types().at("D").at("b ").count==2);
            check(s.types().at("D").at("q ").initial=="5 ");
            // size: atoi of the text after `[` (`]` not needed); a bare type word takes the name from the bytes after its NUL
            s.load("R={string a[3;string b[x];};S={string};T={string} x;");
            check(s.types().at("R").at("a").count==3 && s.types().at("R").at("b").count==0);
            check((fields(s,"S")==std::vector<std::string>{""}) && (fields(s,"T")==std::vector<std::string>{"x"}));
            const auto warned=s.diagnostics().size();
            check(warned==0);
            // a field's type must be "string" or a type added before (case sensitive): not the type being defined, not one defined later
            s.load("E={E self;string v;};F={G g;};G={string x;};H={String s;int i;};");
            check((fields(s,"E")==std::vector<std::string>{"v"}) && s.types().at("F").empty() && s.types().at("H").empty());
            check(s.diagnostics().size()==warned+4);
            // a redefinition extends the type, and now the type is defined, so it may hold itself
            s.load("E = {E again;string w;};");
            check((fields(s,"E")==std::vector<std::string>{"again","v","w"}) && s.types().at("E").at("again").type=="E");
            // duplicates: every declaration is kept by the original (pointer keyed hash_map); the first one is taken (INFERRED: heap order)
            s.load("I={string a[2];string a[5];};");
            check(s.types().at("I").at("a").count==2);
            // commands: a `}` too many leaves the depth negative, so M's `;` does not end L's command and M is text after L's `}`
            s.load("L={string a;}};M={string m;};");
            check((fields(s,"L")==std::vector<std::string>{"a"}) && !s.types().contains("M"));
            // `""` starts quoting (no `;` or brace counts until the next `""`), so O is inside N's command; a lone quote does nothing
            s.load("N={string q = \"\";};O={string o;};");
            check(s.types().at("N").at("q ").initial=="\"\"" && !s.types().contains("O"));
            s.load("Y={string q = \"a\";};Z={string z;};");
            check(s.types().contains("Y") && s.types().contains("Z"));
            // CR / LF stay at the end of a type name (removeSpaces cuts only spaces and tabs) and of a field name (the rest after the type word)
            s.load("U\r\n= {string a\r\n;};");
            check(s.types().contains("U\r\n") && (fields(s,"U\r\n")==std::vector<std::string>{"a\r\n"}));
            // an empty field text prints nothing; a blank one is reported only first in the body (the later ones start after skipSpaces)
            const auto before=s.diagnostics().size();
            s.load("V={ ;;string v; ;};");
            check((fields(s,"V")==std::vector<std::string>{"v"}) && s.diagnostics().size()==before+1);
            // the text ends at a NUL
            s.load(std::string_view("W={string w;};\0X={string x;};",29));
            check(s.types().contains("W") && !s.types().contains("X"));
            // strcpy_s into char[100]: 99 characters are a name, 100 end the original process
            s.load(std::string(99,'n')+"={string a;};");
            check(s.types().contains(std::string(99,'n')));
            bool ended=false;
            try{s.load(std::string(100,'n')+"={string a;};");}catch(const std::invalid_argument&){ended=true;}
            check(ended && !s.types().contains(std::string(100,'n')));
            // readConfigFilesDir 1000AD10: "*.dp" through FindFirstFileA
            check(is_type_file("a.dp") && is_type_file("B.DP") && !is_type_file("c.dpx") && !is_type_file("dp"));
        }
        {
            Schemas schema;
            schema.load("Weather = {string temps[3];string label;}; //comment\nWrapper={Weather current;};");
            schema.load("Weather={string label[7];string extra;};");
            auto object=schema.create("Wrapper","scene");
            check(object->type_name()=="Wrapper" && dynamic_cast<Object*>(object->get_field("current"))->type_name()=="Weather");
            auto temps=dynamic_cast<Value*>(object->get_field("current/temps"));
            check(temps && temps->size()==3 && temps->get()==" " && temps->get(1).empty());
            check(dynamic_cast<Value*>(object->get_field("current/label"))->size()==1);
            check(object->get_field("current/extra") && !schema.create("missing","x"));
            schema.load("Ignored={Unknown skipped;string kept;};");
            check(schema.diagnostics().size()==1 && schema.create("Ignored","x")->size()==1);
            // DataObjectField::parse 100079B0: the size is atoi, so -1 is accepted; the object cannot be made (negative size)
            schema.load("Broken={string x[-1];};");
            check(schema.types().at("Broken").at("x").count==-1);
            bool bad=false;
            try{schema.create("Broken","x");}catch(const std::invalid_argument&){bad=true;}
            check(bad);
            schema.load("Week={Weather days[7];};");
            auto week=schema.create("Week","week");
            auto days=dynamic_cast<ObjectArray*>(week->get_field("days"));
            check(days && days->element_count()==7 && days->element(2)->name()=="Weather-#2");
            check(days->element(2)->parent()==days);
            auto label=dynamic_cast<Value*>(week->get_field("days[2]/label"));
            check(label && label==days->element(2)->get_field("label"));
            check(week->get_field("days[2-4]/label")==label);
            check(week->get_field("days/label")==days->element(0)->get_field("label"));
            check(!week->get_field("days[99]/label") && !week->get_field("days[-1]/label"));
            days->set_size(2);check(days->element_count()==7);
            days->set_size(9);check(days->element(8)->name()=="Weather-#8");
            Structure pool("pool");schema.bind(pool);
            check(pool.get_field("node:regional/Weather:today/label"));
            check(pool.get_field("Weather[3]:days[2]/label"));
            check(!pool.get_field("MissingType:x") && !pool.get_field("x"));
            schema=Schemas{}; // factory owns its schema snapshot
            check(pool.get_field("Weather:tomorrow/temps"));
            check(week->get_field("days[8]/Weather:nested/label"));
        }
        Value value("temperature");
        check(value.size()==1 && value.get()==" " && !value.initialized());
        std::vector<Notification> a,b;
        auto h1=std::make_shared<Handler>([&](const Value&,Notification n){a.push_back(n);},true);
        auto h2=std::make_shared<Handler>([&](const Value&,Notification n){b.push_back(n);},false);
        value.register_handler(h1);
        check(a.empty() && h1->field==&value && value.change_handler_count()==1);
        value.set("72");value.set("72");
        check(a.size()==2 && a[0].changed && !a[1].changed && a[1].scalar);
        value.register_handler(h2);
        check(a.size()==3 && b.size()==1 && a.back().changed);
        value.register_handler(h2);
        check(a.size()==3 && b.size()==1);
        value.unregister_handler(h1);
        check(!h1->field && value.change_handler_count()==0);
        value.set("72");check(b.back().changed); // no comparisons without change watchers
        value.set_size(4);value.set_size(1);
        check(value.size()==4 && value.get(1).empty());
        std::vector<std::string> data{"a","b"};
        value.set(data,1,3);
        check(value.get(0)=="72" && value.get(1)=="a" && value.get(2)=="b" && value.get(3)=="b");
        check(!b.back().scalar && b.back().first==1 && b.back().last==3);
        auto count=b.size();value.set("ignored",4);check(b.size()==count);
        value.set(std::string(4096,'x'),0);check(value.get().size()==4096);
        value.unregister_handler(h2);check(!h2->field);
        {Value temporary("lifetime");temporary.register_handler(h2);}
        check(!h2->field);
        bool rejected=false;
        try {value.set("bad",-1);}catch(const std::invalid_argument&){rejected=true;}
        check(rejected);
        {
            Structure pool("root");
            auto node=dynamic_cast<Structure*>(pool.get_field("node:forecast"));
            auto temperature=dynamic_cast<Value*>(pool.get_field("forecast/string:temperature"));
            check(node && temperature && temperature->parent()==node && node->parent()==&pool);
            check(pool.get_field("forecast/temperature")==temperature);
            check(pool.get_field("forecast/temperature[3]")==temperature);
            check(pool.get_field("forecast/temperature/unused")==temperature);
            check(pool.get_field("forecast/../forecast/temperature")==temperature);
            check(!pool.get_field("forecast/missing") && !pool.get_field("Forecast"));
            check(pool.get_field("string:literal.dot")->name()=="literal.dot");
            check(!pool.get_field("literal/dot"));
            check(pool.by_index(0)==node && !pool.by_index(99));
            check(pool.add_link("forecast/temperature","string:display"));
            temperature->set("84");
            check(dynamic_cast<Value*>(pool.get_field("display"))->get()=="84");
            check(pool.remove_link("display") && pool.remove_link("display"));
            check(!pool.add_link("unknown","display"));
            bool unsupported=false;
            try {pool.get_field("UnknownType:custom");}catch(const std::invalid_argument&){unsupported=true;}
            check(unsupported && !pool.get_field("custom"));
            check(!pool.get_field("/forecast") && !pool.get_field("missing/string:no_create"));
            check(!pool.get_field("no_create"));
            bool wildcard=false;
            try {pool.get_field("forecast/*");}catch(const std::invalid_argument&){wildcard=true;}
            check(wildcard);
            bool too_long=false;
            try {pool.get_field(std::string(512,'x'));}catch(const std::invalid_argument&){too_long=true;}
            check(too_long);
        }
        {
            Value source("source"),first("first"),second("second"),leaf("leaf"),replacement("replacement");
            std::vector<std::string> order;
            for(auto field:{&source,&first,&second,&leaf}) {
                field->register_handler(std::make_shared<Handler>([&](const Value& v,Notification) {
                    order.push_back(v.name());
                    if(v.name()!="source") check(source.get()==" ");
                },false));
            }
            source.add_target(first);source.add_target(second);first.add_target(leaf);
            source.add_target(first);source.add_target(source);
            check(source.target_count()==2 && first.link_source()==&source);
            check(!first.initialized()); // linking does not copy current data
            source.set("linked");
            check(order==std::vector<std::string>({"leaf","first","second","source"}));
            check(leaf.get()=="linked" && second.get()=="linked");
            bool cycle=false;
            try {leaf.add_target(source);}catch(const std::invalid_argument&){cycle=true;}
            check(cycle && !source.link_source() && source.target_count()==2);
            replacement.add_target(first);
            check(first.link_source()==&replacement && source.target_count()==1);
            first.remove_source();check(!first.link_source() && replacement.target_count()==0);
            source.remove_all_targets();check(!second.link_source());
        }
        {
            Value source("short"),target("long");target.set_size(4);source.add_target(target);
            source.set("outside-source",3);
            check(source.get()==" " && target.get(3)=="outside-source");
            std::vector<std::string> pair{"one","two"};source.set(pair,0,3);
            check(source.get()=="one" && target.get(1)=="two" && target.get(3)=="two");
            {Value temporary("temporary");target.add_target(temporary);}
            check(target.target_count()==0);
            {Value temporary("temporary");temporary.add_target(target);}
            check(!target.link_source() && source.target_count()==0);
        }
        // DataObject::registerHandler 100117B0: a member absent from the
        // configured *.dp type falls through to the DataPool root, so two scopes
        // share one root field and miss object-scoped writes (the Azul
        // 36hrAnimatedForecast skyIconCode case under the current i2 .dp set);
        // the schema generation that declares the member binds per object.
        for(const bool declared:{false,true}) {
            Schemas schemas;
            schemas.load(declared?"Fcst={string tempHigh;string skyIconCode;};":"Fcst={string tempHigh;};");
            Structure pool("scene");schemas.bind(pool);
            execute_data(pool,R"(Fcst:DP_0={tempHigh=""63"";};Fcst:DP_1={tempHigh=""58"";};)");
            auto* first=dynamic_cast<Object*>(pool.get_field("DP_0"));
            auto* second=dynamic_cast<Object*>(pool.get_field("DP_1"));
            check(first && second && first!=second);
            std::vector<std::string> a,b;
            HandlerBridge ha([&](auto,auto t){a.emplace_back(t);},{},false);
            HandlerBridge hb([&](auto,auto t){b.emplace_back(t);},{},false);
            ha.bind(*first,"skyIconCode");hb.bind(*second,"skyIconCode");
            check((ha.field()==hb.field())!=declared);
            execute_data(pool,R"(DP_0={skyIconCode=""Mc"";};DP_1={skyIconCode=""NMc"";};)");
            if(declared) check(!a.empty() && a.back()=="Mc" && !b.empty() && b.back()=="NMc");
            else check(std::find(a.begin(),a.end(),"Mc")==a.end() && std::find(b.begin(),b.end(),"NMc")==b.end());
        }
        {
            // Scroller DPVariable COPY: a DataTable row created on demand carries only uninitialized defaults (" "); it must not
            // overwrite the design's authored text (the crawl's placeholder and red label). Explicit empty data still copies.
            Structure pool("scene");
            auto& row=static_cast<Object&>(pool.add(std::make_unique<Object>("row","Row")));
            row.add(std::make_unique<Value>("text"));row.add(std::make_unique<Value>("label"));
            check(videlicet::runtime::scroller::copy_source_is_unwritten_row(pool,"entry=row;"));
            check(!videlicet::runtime::scroller::copy_source_is_unwritten_row(pool,"row"));
            static_cast<Value*>(row.by_index(0))->set("");
            check(!videlicet::runtime::scroller::copy_source_is_unwritten_row(pool,"entry=row;"));
            Structure scalars("scene");scalars.add(std::make_unique<Value>("scalar"));
            check(!videlicet::runtime::scroller::copy_source_is_unwritten_row(scalars,"entry=scalar;"));
        }
        std::cout<<"DataPool IDA-derived value/notification tests passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
