#include "videlicet/local_data_session.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <source_location>
using namespace videlicet;
void check(bool v,const std::source_location at=std::source_location::current()) {if(!v) throw std::runtime_error("data driver assertion failed at line "+std::to_string(at.line()));}
bool near(float a,float b) {return std::abs(a-b)<0.001f;}
int main() {try {
    check(datapool::ScalarRange(0.9f,2.9f,0,20,true).normalize_integer(-1)==-8);
    check(datapool::ScalarRange(0,100,0,100,false).normalize_integer(16777217)==16777217);
    scene::Scene source;source.stage_count=1;source.timelines={{"Default",0,2}};
    source.containers.resize(4);source.roots={0,1,2,3};
    source.containers[1].director_name="Default";
    source.containers[0].plugin_names={"Ring"};source.containers[0].geometry_parameters["Angle"]=308.571f;
    source.containers[2].transform.position=scene::Vec3{3,7,9};
    scene::FunctionPlugin anim;anim.name="DataAnim";anim.container=1;anim.stored_flag=1;
    anim.parameters={{"FieldName",8,std::string("dial")},{"AnimType",5,std::uint32_t(0)},{"IntValue",5,std::uint32_t(0)}};
    scene::Channel channel;scene::Keyframe a,b;a.time=0;a.value={-20};b.time=2;b.value={140};b.name="TEMP";channel.keys={a,b};
    anim.parameter_channels={{"IntValue",8,channel}};
    scene::FunctionPlugin parameter;parameter.name="DataParameter";parameter.container=0;
    parameter.parameters={{"FieldName",8,std::string("dial")},{"paramName",8,std::string("Angle")},
        {"dataMin",4,-20.0f},{"dataMax",4,120.0f},{"valMin",4,0.0f},{"valMax",4,270.0f}};
    scene::FunctionPlugin position;position.name="DataPosition";position.container=2;
    // Format registers with default 1 (Y; DataPosition::onInit 100011B0); saved
    // scenes always carry it, so the X lane is explicit here.
    position.parameters={{"FieldName",8,std::string("dial")},{"Format",5,std::uint32_t(0)},{"dataMin",4,-20.0f},{"dataMax",4,120.0f},
        {"posMin",4,0.0f},{"posMax",4,1756.0f},{"clamp",3,true}};
    scene::FunctionPlugin key;key.name="DataKeyFrame";key.container=1;
    key.parameters={{"FieldName",8,std::string("temp")},{"Keyframe",8,std::string("TEMP")},{"hasValue",3,true}};
    source.containers[3].geometry_kind=2;source.containers[3].text_state.emplace();
    scene::FunctionPlugin number;number.name="DataNumber";number.container=3;
    number.parameters={{"FieldName",8,std::string("dial")}};
    source.function_plugins={parameter,anim,position,key,number};
    runtime::Instance instance(source);datapool::LocalDataSession session(instance,{});
    unsigned publications=0;datapool::HandlerBridge observer([&](auto,auto){++publications;},{},false);
    observer.bind(session.pool(),"dial");publications=0;
    instance.seek_stage(0);session.per_frame();check(near(instance.geometry_parameters(0).at("Angle"),0));
    check(near(instance.pose()[2].position->x,0) && near(instance.pose()[2].position->y,7));
    check(publications==1);session.per_frame();check(publications==1);
    check(instance.text(3)=="-20");
    instance.seek_stage(1);session.per_frame();check(instance.function_integer(1,"IntValue")==60);
    check(near(instance.geometry_parameters(0).at("Angle"),270.0f*80/140));
    instance.seek_stage(2);session.per_frame();check(near(instance.geometry_parameters(0).at("Angle"),270.0f*160/140));
    check(near(instance.pose()[2].position->x,1756));
    dynamic_cast<datapool::Value*>(session.pool().get_field("temp"))->set("80");
    instance.seek_stage(1);session.per_frame();check(instance.function_integer(1,"IntValue")==30);
    instance.seek_stage(2);session.per_frame();check(instance.function_integer(1,"IntValue")==80);
    check(instance.text(3)=="80");
    check(near(instance.geometry_parameters(0).at("Angle"),270.0f*100/140));
    dynamic_cast<datapool::Value*>(session.pool().get_field("temp"))->set("not-a-number");
    instance.seek_stage(2);check(instance.function_integer(1,"IntValue")==80);
    auto* dial=dynamic_cast<datapool::Value*>(session.pool().get_field("dial"));
    dial->set("-0.49");check(instance.text(3)=="0");
    dial->set("-0.5");check(instance.text(3)=="-1");
    dial->set("1.5");check(instance.text(3)=="2");
    {
        auto formatted=source;
        auto& params=formatted.function_plugins[4].parameters;
        params.insert(params.end(),{{"negative",5,std::uint32_t(1)},
            {"decimal_places",5,std::uint32_t(2)},{"decimal_sep",5,std::uint32_t(1)},
            {"use_1000_separator",3,true},{"separator_1000",5,std::uint32_t(0)},
            {"Prefix",8,std::string("[")},{"Suffix",8,std::string("]")}});
        runtime::Instance output(formatted);datapool::LocalDataSession data(output,{});
        auto* field=dynamic_cast<datapool::Value*>(data.pool().get_field("dial"));
        field->set("-1234.125");check(output.text(3)=="[(1.234,13)]");
        field->set("-0.001");check(output.text(3)=="[0]");
        field->set("999.999");check(output.text(3)=="[1.000]");
        field->set("0.125");check(output.text(3)=="[0,13]");
        field->set("1.5");check(output.text(3)=="[1,50]");
        params.push_back({"force_fraction",3,true});
        params.push_back({"replace_zero",3,true});
        params.push_back({"replace_zero_string",8,std::string("NONE")});
        runtime::Instance forced(formatted);datapool::LocalDataSession forced_data(forced,{});
        auto* forced_field=dynamic_cast<datapool::Value*>(forced_data.pool().get_field("dial"));
        forced_field->set("2");check(forced.text(3)=="[2,00]");
        forced_field->set("0");check(forced.text(3)=="NONE");
        forced_field->set("-0.0000005");check(forced.text(3)=="NONE");
        forced_field->set("0.000002");check(forced.text(3)=="[0,00]");
        // Third negative mode omits the sign; defaults use comma grouping.
        params={{"FieldName",8,std::string("dial")},{"negative",5,std::uint32_t(2)},
            {"use_1000_separator",3,true}};
        runtime::Instance unsigned_output(formatted);datapool::LocalDataSession unsigned_data(unsigned_output,{});
        dynamic_cast<datapool::Value*>(unsigned_data.pool().get_field("dial"))->set("-1234567");
        check(unsigned_output.text(3)=="1,234,567");
        params.push_back({"decimal_places",5,std::uint32_t(7)});
        bool invalid=false;
        try {runtime::Instance bad(formatted);datapool::LocalDataSession rejected(bad,{});}
        catch(const std::invalid_argument&) {invalid=true;}
        check(invalid);
    }
    {
        auto floats=source;
        auto& producer=floats.function_plugins[1];
        producer.parameters={{"FieldName",8,std::string("dial")},{"AnimType",5,std::uint32_t(1)},{"FloatValue",1,0.0f}};
        auto lane=channel;lane.keys[0].value={-0.5f};lane.keys[1].value={1.0f};
        producer.parameter_channels={{"FloatValue",3,lane}};
        runtime::Instance floating(floats);datapool::LocalDataSession floating_session(floating,{});
        floating.seek_stage(0);floating_session.per_frame();
        auto* field=dynamic_cast<datapool::Value*>(floating_session.pool().get_field("dial"));
        check(field->get(0)=="-0.500000");
        floating.seek_stage(2);floating_session.per_frame();check(field->get(0)=="1.000000");
    }
    // A parent animation target does not move the requesting handler's DATA
    // scope. Exercise float keys with a child-local DataObject.
    {
        scene::Scene scoped;scoped.stage_count=1;scoped.timelines={{"Default",0,2}};
        scoped.containers.resize(2);scoped.roots={0};
        scoped.containers[0].children={1};scoped.containers[1].parent=0;
        scoped.containers[0].director_name="Default";
        auto producer=anim;producer.container=0;
        producer.parameters={{"FieldName",8,std::string("published")},{"AnimType",5,std::uint32_t(1)},{"FloatValue",1,0.0f}};
        auto lane=channel;lane.keys[0].value={-40};lane.keys[1].value={-40};lane.keys[1].name="pos1";
        producer.parameter_channels={{"FloatValue",3,lane}};
        auto consumer=key;consumer.container=1;
        consumer.parameters={{"FieldName",8,std::string("value")},{"Keyframe",8,std::string("pos1")},
            {"hasValue",3,true},{"IsOther",3,true},{"WhichOther",5,std::uint32_t(0)}};
        scene::FunctionPlugin object;object.name="DataObject";object.container=1;
        object.parameters={{"FieldName",8,std::string("local")},{"TypeStr",8,std::string("Row")}};
        scoped.function_plugins={producer,object,consumer};
        datapool::Schemas schemas;schemas.load("Row={string value;};");
        runtime::Instance output(scoped);datapool::LocalDataSession data(output,schemas);
        auto* local=dynamic_cast<datapool::Structure*>(data.pool().get_field("local"));check(local!=nullptr);
        auto* field=dynamic_cast<datapool::Value*>(local->get_field("value"));check(field!=nullptr);
        field->set("12.5");output.seek_stage(2);check(near(output.function_float(0,"FloatValue").value(),12.5f));
        check(scoped.function_plugins[0].parameter_channels[0].channel.keys[1].value[0]==-40);
        field->set("-7.25");output.seek_stage(2);check(near(output.function_float(0,"FloatValue").value(),-7.25f));
        field->set("invalid");output.seek_stage(2);check(near(output.function_float(0,"FloatValue").value(),-7.25f));
        scoped.containers[1].parent.reset();
        bool rejected=false;try {runtime::Instance bad(scoped);datapool::LocalDataSession session(bad,schemas);}
        catch(const std::invalid_argument&) {rejected=true;}
        check(rejected);
    }
    // Inactive producers must not publish. Strict sessions reject unknown modes;
    // diagnostics explicitly preserve and report unsupported bindings.
    source.function_plugins[1].stored_flag=0;
    runtime::Instance inactive(source);datapool::LocalDataSession inactive_session(inactive,{});
    inactive.seek_stage(2);auto before=inactive.geometry_parameters(0).at("Angle");inactive_session.per_frame();
    check(inactive.geometry_parameters(0).at("Angle")==before);
    // DataPosition geographic Format 9 (sphere/lat-lon) is not reconstructed.
    for(auto& p:source.function_plugins[2].parameters) if(p.name=="Format") p.value=std::uint32_t(9);
    bool rejected=false;try {runtime::Instance bad(source);datapool::LocalDataSession strict(bad,{});}catch(const std::invalid_argument&){rejected=true;}
    check(rejected);runtime::Instance partial(source);datapool::LocalDataSession diagnostic(partial,{},std::nullopt,true);
    check(diagnostic.binding_diagnostics().size()==1 && diagnostic.unsupported_plugins().size()==1);
    {
        // DataPosition onDataChange 10001820: XYZ with separate per-axis
        // ranges, a short parse leaving unparsed axes, and incremental adds.
        scene::Scene s;s.stage_count=1;s.timelines={{"Default",0,2}};
        s.containers.resize(1);s.roots={0};s.containers[0].transform.position=scene::Vec3{1,2,3};
        scene::FunctionPlugin p;p.name="DataPosition";p.container=0;
        p.parameters={{"FieldName",8,std::string("xyz")},{"Format",5,std::uint32_t(6)},{"separate",3,true},
            {"xMin",4,0.0f},{"xMax",4,10.0f},{"posXMin",4,0.0f},{"posXMax",4,100.0f},
            {"yMin",4,0.0f},{"yMax",4,10.0f},{"posYMin",4,0.0f},{"posYMax",4,-100.0f},
            {"zMin",4,0.0f},{"zMax",4,100.0f},{"posZMin",4,0.0f},{"posZMax",4,1.0f}};
        s.function_plugins={p};
        runtime::Instance xyz(s);datapool::LocalDataSession session(xyz,{});
        auto* field=dynamic_cast<datapool::Value*>(session.pool().get_field("xyz"));
        field->set("5 5 50");
        check(near(xyz.pose()[0].position->x,50) && near(xyz.pose()[0].position->y,-50) && near(xyz.pose()[0].position->z,0.5f));
        field->set("1");
        check(near(xyz.pose()[0].position->x,10) && near(xyz.pose()[0].position->y,-50) && near(xyz.pose()[0].position->z,0.5f));
        s.function_plugins[0].parameters.push_back({"incremental",3,true});
        s.function_plugins[0].parameters[1].value=std::uint32_t(0);
        runtime::Instance inc(s);datapool::LocalDataSession inc_session(inc,{});
        auto* f2=dynamic_cast<datapool::Value*>(inc_session.pool().get_field("xyz"));
        f2->set("1");f2->set("2");
        check(near(inc.pose()[0].position->x,1+10+20));
    }
    {
        // DataMultiParam.evp (docs/DATA_MULTI_PARAM.md): Format parsing, removeSpaces, separator splitting.
        using Kind=datapool::MultiParamItem::Kind;
        auto items=datapool::parse_multi_param_format("FUNCTION DataKeyFrame dataMax\n\nPOSITION XY IGNORE ACTIVE COMMAND GEOM SET");
        check(items.size()==5 && items[0].kind==Kind::function && items[0].plugin=="DataKeyFrame" && items[0].name=="dataMax");
        check(items[1].kind==Kind::position && items[1].format==3 && items[2].kind==Kind::ignored && items[3].kind==Kind::active);
        check(items[4].kind==Kind::command && items[4].plugin=="GEOM" && items[4].name=="SET");
        check(datapool::parse_multi_param_format("FUNCTION P q").size()==1);          // last word ends the text: eof but valid
        check(datapool::parse_multi_param_format("FUNCTION P").empty());              // missing operand: extraction fails
        check(datapool::parse_multi_param_format("POSITION").empty());
        check(datapool::parse_multi_param_format("ACTIVE").size()==1);
        check(datapool::parse_multi_param_format("  \n").empty());
        check(datapool::parse_multi_param_format("ROTATION weird").at(0).format==6);   // unknown axes fall through to XYZ
        check(datapool::multi_param_trim("  \t 5 \t ")=="5" && datapool::multi_param_trim("\n\r x  ")=="x" && datapool::multi_param_trim("")=="");
        check(datapool::multi_param_split("a|b|c",'|',2)==std::vector<std::string>({"a","b"}));
        check(datapool::multi_param_split("a|b",'|',3)==std::vector<std::string>({"a","b"}));
        check(datapool::multi_param_split("",'|',2)==std::vector<std::string>({""}));
        check(datapool::multi_param_split("a|",'|',3)==std::vector<std::string>({"a",""}));
        check(datapool::multi_param_split("a|b",'|',0).empty());
        {
            // Position lanes: XY takes two values from one piece, Z one more; a short piece keeps the rest.
            scene::Scene s;s.containers.resize(1);s.roots={0};s.containers[0].transform.position=scene::Vec3{1,2,3};
            scene::FunctionPlugin mp;mp.name="DataMultiParam";mp.container=0;
            mp.parameters={{"FieldName",8,std::string("v")},{"Format",8,std::string("POSITION XY POSITION Z")},{"Separator",8,std::string(";")}};
            s.function_plugins={mp};
            runtime::Instance instance(s);datapool::LocalDataSession session(instance,{});
            auto* field=dynamic_cast<datapool::Value*>(session.pool().get_field("v"));
            field->set(" 7 8 ; 9 ");
            check(near(instance.pose()[0].position->x,7) && near(instance.pose()[0].position->y,8) && near(instance.pose()[0].position->z,9));
            field->set("11 12");
            check(near(instance.pose()[0].position->x,11) && near(instance.pose()[0].position->y,12) && near(instance.pose()[0].position->z,9));
            s.function_plugins[0].parameters[1].value=std::string("GEOMETRY Ring Angle");
            bool refused=false;try {runtime::Instance bad(s);datapool::LocalDataSession strict(bad,{});}catch(const std::invalid_argument&){refused=true;}
            check(refused);
        }
        for(const char* key_name:{"DataKeyFrame","DataKeyFrame2"}) { // DataKeyFrame2.evp is the same class
            {
            // FUNCTION SET on a DataKeyFrame range: setRanges + refresh (onParamChange 10001340), so the key
            // is rewritten from the field's current data with the new dataMax. MoonSun's sunsetOffset lane.
            scene::Scene s;s.stage_count=1;s.timelines={{"Default",0,2}};
            s.containers.resize(2);s.roots={0,1};s.containers[1].director_name="Default";
            scene::FunctionPlugin anim;anim.name="DataAnim";anim.container=1;anim.stored_flag=1;
            anim.parameters={{"FieldName",8,std::string("dial")},{"AnimType",5,std::uint32_t(0)},{"IntValue",5,std::uint32_t(0)}};
            scene::Channel channel;scene::Keyframe a,b;a.time=0;a.value={0};b.time=2;b.value={0};b.name="TEMP";channel.keys={a,b};
            anim.parameter_channels={{"IntValue",8,channel}};
            scene::FunctionPlugin key;key.name=key_name;key.container=1;
            key.parameters={{"FieldName",8,std::string("temp")},{"Keyframe",8,std::string("TEMP")},{"hasValue",3,true},
                {"dataMin",1,0.0f},{"dataMax",1,100.0f},{"valMin",1,0.0f},{"valMax",1,100.0f},{"clampData",3,false}};
            scene::FunctionPlugin mp;mp.name="DataMultiParam";mp.container=1;
            mp.parameters={{"FieldName",8,std::string("range")},{"Format",8,std::string("FUNCTION ")+key_name+" dataMax\n\n"},{"Separator",8,std::string("|")}};
            s.function_plugins={anim,key,mp};
            runtime::Instance instance(s);datapool::LocalDataSession session(instance,{});
            auto* temp=dynamic_cast<datapool::Value*>(session.pool().get_field("temp"));
            auto* range=dynamic_cast<datapool::Value*>(session.pool().get_field("range"));
            temp->set("80");instance.seek_stage(2);check(instance.function_integer(0,"IntValue")==80);
            range->set(" 200 ");
            check(near(*instance.function_float(1,"dataMax"),200));
            instance.seek_stage(2);check(instance.function_integer(0,"IntValue")==40);
            range->set("50");instance.seek_stage(2);check(instance.function_integer(0,"IntValue")==160);
            check(session.unsupported_plugins().empty());
            }
        }
    }
    std::cout<<"Data driver tests passed\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
