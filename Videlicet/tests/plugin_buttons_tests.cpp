#include "synthetic_scene.hpp"
#include "videlicet/plugin_buttons.hpp"
#include "videlicet/viz_engine.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;
namespace pb=runtime::plugin_buttons;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}
void expect(const std::optional<std::string>& actual,const std::optional<std::string>& expected,const std::string& what) {
    if(actual==expected) return;
    throw std::runtime_error(what+": got <"+actual.value_or("(none)")+"> expected <"+expected.value_or("(none)")+">");
}

// Plugin::command 00607C60 INVOKE branch and CVMoViz (MoViz.evp ExecAction 1000B390).
void test_classify() {
    // Not a push button: a silent no-op, whatever the plugin is.
    for(const auto type:{1u,2u,3u,5u,7u,8u,10u})
        require(pb::classify_invoke("MoViz","ButtonPlay",type).kind==pb::Invoke::no_effect,"non-button parameter must be a no-op");
    // A parameter the scene does not declare could still be registered by the newer plugin: not decided here.
    require(pb::classify_invoke("MoViz","ButtonPlay",0).kind==pb::Invoke::not_reconstructed,"undeclared parameter decided");
    // The MoViz buttons that only send graph commands.
    const std::pair<const char*,const char*> graph[]={
        {"ButtonEject","CmdEject"},{"ButtonLoad","CmdLoad(ClipURI)"},{"ButtonRewind","CmdSeek(PositionIn*10000)"},
        {"ButtonStop","CmdStop"},{"ButtonPlay","CmdPlay"},{"ButtonPause","CmdPause"},
        {"ButtonPlayFromStart","CmdSeek(PositionIn*10000);CmdPlay"}};
    for(const auto& [button,commands]:graph) {
        const auto d=pb::classify_invoke("MoViz",button,pb::push_button_type);
        require(d.kind==pb::Invoke::graph_command && d.graph_commands==commands,std::string("MoViz ")+button+" disposition");
    }
    // ButtonClear replaces the clip picture with a 2x2 texture: a visible effect that is not reproduced.
    require(pb::classify_invoke("MoViz","ButtonClear",pb::push_button_type).kind==pb::Invoke::not_reconstructed,"ButtonClear claimed");
    // Another plugin's button, or an unknown MoViz parameter, is not covered by this table.
    require(pb::classify_invoke("MoViz","ButtonNope",pb::push_button_type).kind==pb::Invoke::not_reconstructed,"unknown MoViz button");
    require(pb::classify_invoke("3DMapSetting","Rebuild",pb::push_button_type).kind==pb::Invoke::not_reconstructed,"other plugin button");
    // MoViz's table must not leak to a plugin that merely has a parameter of the same name.
    require(pb::classify_invoke("SomePlugin","ButtonPlay",pb::push_button_type).kind==pb::Invoke::not_reconstructed,"MoViz button name on another plugin");
    // changed_arg_clip_file_ 1000AF90.
    require(pb::moviz_clip_uri_changed("D:\\Movies\\a\\b.wmv")=="D:/Movies/a/b.wmv","backslashes replaced");
    require(pb::moviz_clip_uri_changed("already/slashes.wmv")=="already/slashes.wmv" && pb::moviz_clip_uri_changed("").empty(),"slashes kept");
}

// Engine level, on a synthetic scene (no mounted unit needed): the MoViz command path the i2 controller uses
// (VizMoViz.ExecuteLoadCommands: ClipURI SET; VizMovie.SchedulePlayback: ButtonPlayFromStart INVOKE).
void test_engine() {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_plugin_buttons_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    using synthetic::Param;
    const auto bytes=synthetic::scene_with_plugins("Top",{
        {"MoViz",{
            {"ClipURI",7,std::string("C:/old.wmv")},{"AutoPlay",3,false},{"ClipRate",1,1.0f},{"Position",2,std::int32_t(9965)},{"Overlay",7,std::string("$DATA_ROOT/clip.wmv")},
            {"ButtonLoad",6,{}},{"ButtonPlay",6,{}},{"ButtonPlayFromStart",6,{}},{"ButtonClear",6,{}}}},
        {"I2Scroller",{{"ScrollTime",1,2.0f},{"OnScrollEvent",6,{}}}},
        {"Fader",{{"progress",1,25.0f},{"steady",1,7.0f}},{{"progress",{{0.0f,0.0f},{1.0f,100.0f}}}}},
        {"ImageLink",{{"container_1",16,std::string("T0/1")},{"container_2",16,std::string()},{"initalize",6,{}},{"doitnow",6,{}}}}});
    std::ofstream(root/"data"/"scene"/"mv.peak",std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
    viz::EngineOptions options;options.pool=root/"data";options.config_directory=root;
    viz::Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    const auto loaded=engine.execute("2 SCENE*mv LOAD");
    if(loaded!=std::optional<std::string>("2 1")) {
        for(const auto& line:engine.take_log()) std::cerr<<line<<"\n";
        expect(loaded,"2 1","load");
    }
    const std::string tree="SCENE*mv*TREE*$Top*FUNCTION*MoViz*";
    // The controller's timed ButtonPlayFromStart: accepted, empty answer (it only drives the graph).
    expect(engine.execute("3 "+tree+"ButtonPlayFromStart INVOKE"),"3 ","ButtonPlayFromStart");
    expect(engine.execute("4 "+tree+"ButtonPlay INVOKE"),"4 ","ButtonPlay");
    expect(engine.execute("5 "+tree+"ButtonLoad INVOKE"),"5 ","ButtonLoad");
    // A declared parameter that is not a push button: no-op, no error (Plugin::command returns 0).
    expect(engine.execute("6 "+tree+"AutoPlay INVOKE"),"6 ","INVOKE on a boolean parameter");
    expect(engine.execute("7 "+tree+"ClipURI INVOKE"),"7 ","INVOKE on a string parameter");
    expect(engine.execute("8 SCENE*mv*TREE*$Top*FUNCTION*I2Scroller*ScrollTime INVOKE"),"8 ","INVOKE on a float parameter of another plugin");
    // ButtonClear (2x2 texture) is not reproduced: the engine says so instead of answering success.
    const auto clear=engine.execute("9 "+tree+"ButtonClear INVOKE");
    require(clear && clear->find("not reconstructed")!=std::string::npos,"ButtonClear must stay an explicit gap");
    // A parameter the scene does not declare may still exist in the newer plugin: not decided.
    const auto unknown=engine.execute("10 "+tree+"ButtonEject INVOKE");
    require(unknown && unknown->find("not reconstructed")!=std::string::npos,"undeclared button must stay an explicit gap");
    // A plugin that is not on the container: the engine's own error.
    expect(engine.execute("11 SCENE*mv*TREE*$Top*FUNCTION*GeoPolygonManager*Rebuild INVOKE"),
           "11 ERROR <11 SCENE*mv*TREE*$Top*FUNCTION*GeoPolygonManager*Rebuild INVOKE > : Invalid Location","absent plugin");
    // ClipURI SET: changed_arg_clip_file_ rewrites the stored path's backslashes (the controller's Path.Combine).
    expect(engine.execute("12 "+tree+"ClipURI SET E:\\TWC\\I2\\Movies\\clip one.wmv"),"12 ","ClipURI SET");
    expect(engine.execute("13 "+tree+"ClipURI GET"),"13 E:/TWC/I2/Movies/clip one.wmv","ClipURI GET after SET");
    expect(engine.execute("14 "+tree+"Position SET 40"),"14 ","Position SET");
    expect(engine.execute("15 "+tree+"Position GET"),"15 40","Position GET");
    // GET formats (Plugin::command 607C60): float "%f", integer "%d", bool "%d" of (value != 0).
    // A type-7 path starting with $DATA_ROOT is expanded by the original at load: not answered from the saved text.
    const auto overlay=engine.execute("20 "+tree+"Overlay GET");
    require(overlay && overlay->find("not reconstructed")!=std::string::npos,"$DATA_ROOT path GET must stay an explicit gap");
    expect(engine.execute("16 "+tree+"ClipRate GET"),"16 1.000000","float GET");
    // An animated parameter holds what the animation last wrote; the saved value is not the answer.
    const std::string fader="SCENE*mv*TREE*$Top*FUNCTION*Fader*";
    expect(engine.execute("21 "+fader+"steady GET"),"21 7.000000","un-animated float GET beside an animated one");
    const auto animated=engine.execute("22 "+fader+"progress GET");
    require(animated && animated->find("not reconstructed")!=std::string::npos,"animated parameter GET must stay an explicit gap, got <"+animated.value_or("(none)")+">");
    expect(engine.execute("17 "+tree+"AutoPlay GET"),"17 0","bool GET");
    expect(engine.execute("18 "+tree+"AutoPlay SET 5"),"18 ","bool SET");
    expect(engine.execute("19 "+tree+"AutoPlay GET"),"19 1","bool GET after SET stores value != 0");
    // Container parameter (type 16) SET: Plugin::Set_Parameter 6078F0 stores the text (set_par_string); the
    // changed callback (ImageLink sub_10001119) resolves it. GET of type 16 is not answered by Plugin::command.
    const std::string link="SCENE*mv*TREE*$Top*FUNCTION*ImageLink*";
    expect(engine.execute("23 "+link+"container_1 SET nothing-here"),"23 ","type-16 SET by name");
    expect(engine.execute("24 "+link+"container_2 SET #0"),"24 ","type-16 SET by #id");
    const auto container_get=engine.execute("25 "+link+"container_1 GET");
    require(container_get && container_get->find("not reconstructed")!=std::string::npos,"type-16 GET stays unanswered, got <"+container_get.value_or("(none)")+">");
    // ImageLink's push buttons 10001119: initalize re-resolves the links, doitnow runs the per-field copy (src/image_link.cpp)
    expect(engine.execute("26 "+link+"initalize INVOKE"),"26 ","ImageLink initalize");
    expect(engine.execute("27 "+link+"doitnow INVOKE"),"27 ","ImageLink doitnow");
    std::filesystem::remove_all(root);
}

// ControlObject: which saved `entries` text makes entry tables (set_entry_map 100134E0) and when a ControlDPObject
// binds into the ControlObject (binding::bind 100034D0), through `in SET LIST` (redirector_base::list 1000D4E0).
void test_control_object_list() {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_control_object_list_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    const std::string editor_default="# Format:\n#   key:location:type:min:max:maxchar:description:aux field\n# E.g.:\n#   votes:$top$label*GEOM*TEXT:integer:0:100:8:Prosentage of votes\n\n";
    const auto control_object=[&](const std::string& entries) {
        return synthetic::Plugin{"ControlObject",{{"entries",11,entries},{"map",11,std::string()},{"remap",3,false},
                                                  {"in",8,std::string()},{"result",8,std::string()},{"error",8,std::string()},
                                                  {"pending_result_chunks",2,std::int32_t(0)},{"get_next_result_chunk",6,{}}}};
    };
    const synthetic::Plugin binder{"ControlDPObject",{{"input",8,std::string()},{"refresh",6,{}}}};
    const auto save=[&](const std::string& name,const std::vector<synthetic::Plugin>& plugins) {
        const auto bytes=synthetic::scene_with_plugins("Top",plugins);
        std::ofstream(root/"data"/"scene"/(name+".peak"),std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
    };
    save("plain",{control_object(editor_default)});
    save("bound",{control_object(editor_default),binder});
    save("entries",{control_object(editor_default+"a:loc:rest\n")});
    save("unterminated",{control_object("a:loc:rest")});
    viz::EngineOptions options;options.pool=root/"data";options.config_directory=root;
    viz::Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    int number=2;
    const auto run=[&](const std::string& scene,const std::string& command) {
        const auto n=std::to_string(number++);
        return engine.execute(n+" SCENE*"+scene+"*TREE*$Top*FUNCTION*ControlObject*"+command);
    };
    for(const char* scene:{"plain","bound","entries","unterminated"}) {
        const auto n=std::to_string(number++);
        expect(engine.execute(n+" SCENE*"+scene+" LOAD"),n+" 1",scene);
    }
    // The editor-default text and a last line without a newline make no entries: LIST is the empty listing.
    const auto empty_answer=[&](const std::string& scene,const std::string& command,const std::string& what) {
        const auto answer=run(scene,command);
        expect(answer,std::to_string(number-1)+" ",what);
    };
    empty_answer("plain","in SET LIST","plain LIST");
    empty_answer("plain","result GET","plain LIST result is empty");
    empty_answer("unterminated","in SET LIST","unterminated entry line is dropped");
    // A real entry line, or a bound ControlDPObject, makes the listing something we do not reconstruct.
    const auto with_entry=run("entries","in SET LIST");
    require(with_entry && with_entry->find("not reconstructed")!=std::string::npos,"LIST with an entry line must stay an explicit gap, got <"+with_entry.value_or("(none)")+">");
    const auto bound=run("bound","in SET LIST");
    require(bound && bound->find("not reconstructed")!=std::string::npos,"LIST with a bound ControlDPObject must stay an explicit gap");
    std::filesystem::remove_all(root);
}
}

// DataTime's Init / Reset push buttons: PLUGIN_EXEC_ACTION forwards to the helper's action 0 / 1 (DataTimeBinding::action), so INVOKE succeeds
// without an answer when the scene's data session holds the binding.
void test_data_time_buttons() {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_data_time_buttons_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    const auto bytes=synthetic::scene_with_plugins("Top",{
        {"DataTime",{{"FieldName",8,std::string()},{"VarPrefix",8,std::string("T1")},{"VarScope",5,std::int32_t(1)},{"inputIsLocalTime",3,true},
                     {"UpdateMode",5,std::int32_t(1)},{"Res",5,std::int32_t(1)},{"offsetField",5,std::int32_t(1)},{"offset",2,std::int32_t(0)},
                     {"LeadingZero",3,false},{"DayNames",8,std::string()},{"MonthNames",8,std::string()},{"HourNames",8,std::string()},
                     {"Init",6,{}},{"Reset",6,{}}}},
        {"Magnify",{{"scale",1,1.0f},{"effect_type",5,std::int32_t(0)},{"effect_value",1,0.0f},{"alpha",1,100.0f},{"rebuild",6,{}}}},
        {"Maxsize",{{"DEFAULT_SCALE_X",1,1.0f},{"DEFAULT_SCALE_Y",1,1.0f},{"WIDTH_X",1,1000.0f},{"SCALEY",3,false},{"INITIALIZE",6,{}}}}});
    std::ofstream(root/"data"/"scene"/"dt.peak",std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
    viz::EngineOptions options;options.pool=root/"data";options.config_directory=root;
    viz::Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    const auto loaded=engine.execute("2 SCENE*dt LOAD");
    if(loaded!=std::optional<std::string>("2 1")) {
        for(const auto& line:engine.take_log()) std::cerr<<line<<"\n";
        expect(loaded,"2 1","load");
    }
    expect(engine.execute("3 SCENE*dt*TREE*$Top*FUNCTION*DataTime*Init INVOKE"),"3 ","DataTime Init");
    expect(engine.execute("4 SCENE*dt*TREE*$Top*FUNCTION*DataTime*Reset INVOKE"),"4 ","DataTime Reset");
    // Magnify's push button 4 -> CHANGED_CALLBACK 1000113D: re-initialise and run the field (src/magnify.cpp); on a root container there is no parent texture
    expect(engine.execute("5 SCENE*dt*TREE*$Top*FUNCTION*Magnify*rebuild INVOKE"),"5 ","Magnify rebuild");
    // Maxsize INITIALIZE (10001243 case 1) refreshes working copies that the per-field step does not keep apart from the parameters
    expect(engine.execute("6 SCENE*dt*TREE*$Top*FUNCTION*Maxsize*INITIALIZE INVOKE"),"6 ","Maxsize INITIALIZE");
    std::filesystem::remove_all(root);
}

// LabelManager TakecurrentHeight (CLabelManager::OnCommand 10010800 case 3): nothing outside a navigator scene; with a Navigator plugin in the scene it is the
// navigator camera's height, which is not modelled
void test_label_manager_take_height() {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_label_manager_buttons_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    const auto write=[&](const char* file,bool navigator) {
        std::vector<synthetic::Plugin> plugins{{"LabelManager",{{"EnableAutoLabels",5,std::int32_t(0)},{"TakecurrentHeight",6,{}}}}};
        if(navigator) plugins.push_back({"Navigator",{{"radius",1,1.0f}}});
        const auto bytes=synthetic::scene_with_plugins("Top",plugins);
        std::ofstream(root/"data"/"scene"/file,std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
    };
    write("plain.peak",false);
    write("nav.peak",true);
    viz::EngineOptions options;options.pool=root/"data";options.config_directory=root;
    viz::Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    expect(engine.execute("2 SCENE*plain LOAD"),"2 1","load plain");
    expect(engine.execute("3 SCENE*plain*TREE*$Top*FUNCTION*LabelManager*TakecurrentHeight INVOKE"),"3 ","TakecurrentHeight outside a navigator scene");
    expect(engine.execute("4 SCENE*nav LOAD"),"4 1","load navigator scene");
    const auto nav=engine.execute("5 SCENE*nav*TREE*$Top*FUNCTION*LabelManager*TakecurrentHeight INVOKE").value_or("");
    if(nav.find("not reconstructed")==std::string::npos) throw std::runtime_error("TakecurrentHeight in a navigator scene: "+nav);
    std::filesystem::remove_all(root);
}

int main() {
    try {
        test_classify();
        test_engine();
        test_data_time_buttons();
        test_label_manager_take_height();
        test_control_object_list();
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
    std::cout<<"plugin button tests passed\n";
}
