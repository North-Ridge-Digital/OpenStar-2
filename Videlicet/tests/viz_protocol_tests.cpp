#include "videlicet/audio.hpp"
#include "videlicet/viz_protocol.hpp"
#include "videlicet/viz_engine.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet::viz;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}
void expect(const std::optional<std::string>& actual,const std::optional<std::string>& expected,const std::string& what) {
    if(actual==expected) return;
    throw std::runtime_error(what+": got <"+actual.value_or("(none)")+"> expected <"+expected.value_or("(none)")+">");
}

void test_framing() {
    Framer framer;
    auto first=framer.feed(std::string("1 MAIN CLEANUP\0002 SCE",20));
    require(first.size()==1 && first[0]=="1 MAIN CLEANUP","first command");
    require(framer.pending()=="2 SCE","partial command retained");
    auto second=framer.feed(std::string("NE INFO\0",8));
    require(second.size()==1 && second[0]=="2 SCENE INFO","fragment joined");
    require(framer.pending().empty(),"no leftover");
}

void test_lexing() {
    auto command=parse_command("12   SCENE*a/b*STAGE   START  REVERSE x");
    require(command && command->number=="12" && command->body=="SCENE*a/b*STAGE   START  REVERSE x","number and blank skipping");
    require(split_body(*command) && command->location=="SCENE*a/b*STAGE" && command->verb=="START" &&
            command->arguments=="REVERSE x","location/verb/arguments");
    auto gui=parse_command("3 X*GUI_TEXT SET   keep");
    require(gui && split_body(*gui) && gui->arguments=="  keep","GUI_TEXT keeps argument blanks");
    require(!parse_command("NOBLANK"),"need Command number");
    auto bare=parse_command("4 MAIN");
    require(bare && !split_body(*bare),"need Location");
    const auto record=Record::split("SCENE*x*STAGE",'*');
    require(record.fields()==3 && record[0]=="SCENE*x*STAGE" && record[1]=="SCENE" && record[3]=="STAGE" && record[4].empty(),"record");
    const auto words=Record::words("localhost  7100 NAME");
    require(words.fields()==3 && words[2]=="7100","argument words");
    require(s4l("MAIN")==0x4D41494E && s4l("SCENE")==0x5343454E && s4l("REND")==0x52454E44,"S4L");
}

void test_timecodes() {
    require(timecode_to_frames("14:03:22:17")==((14*60+3)*60+22)*30+17,"timecode to frames");
    require(frames_to_timecode(timecode_to_frames("14:03:22:17"))=="14:03:22:17","round trip");
    require(frames_to_timecode(timecode_to_frames("24:00:00:00")+30)=="24:00:01:00","hours are not wrapped");

    auto timed=parse_timed("T14:03:22:17 REND*2 SET_OBJECT_ONCE SCENE*x");
    require(timed && timed->kind==TimedKind::timecode && timed->when==timecode_to_frames("14:03:22:17") &&
            timed->stored=="-1 REND*2 SET_OBJECT_ONCE SCENE*x" && timed->timecode_answer,"T schedule");
    auto frame=parse_timed("F90 MAIN CLEANUP");
    require(frame && frame->kind==TimedKind::timecode && frame->when==90 && !frame->timecode_answer,"F schedule");
    auto video=parse_timed("V1200 MAIN CLEANUP");
    require(video && video->kind==TimedKind::video_frame && video->when==1200,"V schedule");
    require(!parse_timed("12 MAIN CLEANUP"),"ordinary command is not timed");
    require(!parse_timed("T MAIN CLEANUP"),"prefix alone is not timed");
    // 54EAE0 stores after(command, token-relative index) for the numbered form.
    auto numbered=parse_timed("12 T14:03:22:17 MAIN CLEANUP");
    require(numbered && numbered->stored=="-1 17 MAIN CLEANUP","numbered timed quirk reproduced");
}

void test_formats() {
    require(answer("7","OK")=="7 OK" && answer("7","")=="7 ","answer");
    require(error("8","8 FOO SET 1","unknown pool")=="8 ERROR <8 FOO SET 1 > : unknown pool","error");
    require(!answer_required("-1") && answer_required("5") && answer_required("T14:00:00:00"),"answer requirement");
}

void test_engine() {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_viz_protocol_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    EngineOptions options;options.pool=root/"data";options.config_directory=root;
    Engine engine(options);

    // Check_Command: outside control mode everything but the switch/GLOBAL lanes is denied silently.
    expect(engine.execute("5 SCENE INFO"),std::nullopt,"denied outside control mode");
    // SendReset block from the i2 RenderController.
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","SWITCH_EXTERNAL");
    expect(engine.execute("2 MAIN CLEANUP"),"2 OK","CLEANUP");
    expect(engine.execute("3 MAIN ON_AIR ON"),"3 ","ON_AIR");
    // I2AudioControl Reset push button (PLUGIN_EXEC_ACTION 100010A0) answers nothing.
    expect(engine.execute("4 DEVICE*4*PARAMETER*Reset INVOKE"),"4 ","I2AudioControl Reset");
    // InitEngine block: numbered -1 commands never answer.
    expect(engine.execute("-1 PLAY INIT"),std::nullopt,"-1 suppresses answers");
    expect(engine.execute("-1 PLAY*MODE SET NEXT"),std::nullopt,"PLAY*MODE");
    expect(engine.execute("6 PLAY*MODE GET"),"6 NEXT","PLAY*MODE GET");
    expect(engine.execute("7 SCENE INFO"),"7 Pool: SCENE ","empty scene pool");
    expect(engine.execute("8 MAIN VERSION"),"8 Version 2.8 pl5 Hotfix 8.3411 TWC","VERSION");
    expect(engine.execute("9 FOO*BAR SET 1"),"9 ERROR <9 FOO*BAR SET 1 > : unknown pool","unknown pool");
    expect(engine.execute("10 MAIN"),"10 ERROR <10 MAIN > : need Location","need Location");
    expect(engine.execute("11 MAIN SWITCH_EXTERNAL"),"11 ERROR <11 MAIN SWITCH_EXTERNAL > : unknown command",
           "SWITCH_EXTERNAL inside control mode reaches processCommandNow");
    expect(engine.execute("12 REND*2 SET_OBJECT SCENE*missing"),"12 ERROR <12 REND*2 SET_OBJECT SCENE*missing > : unknown object","unknown object");
    expect(engine.execute("13 REND*2 GET_OBJECT"),"13 ","empty layer");
    expect(engine.execute("14 SCENE*missing CLOSE"),"14  ","CLOSE of an unloaded scene answers a blank");
    expect(engine.execute("15 SCENE*missing*STAGE START"),"15 ERROR <15 SCENE*missing*STAGE START > : unknown Scene","unknown Scene");
    // RENDERER START / STOP / CONTINUE: renderbase_command 6375E0 knows them only under RAMPLER; RENDER_EDITOR::command 00629F50 ends with its unknown-command error
    expect(engine.execute("15 RENDERER START"),"15 ERROR <15 RENDERER START > : RENDER_EDITOR: unknown command <START>","RENDERER START");
    expect(engine.execute("15 RENDERER STOP"),"15 ERROR <15 RENDERER STOP > : RENDER_EDITOR: unknown command <STOP>","RENDERER STOP");
    expect(engine.execute("15 RENDERER CONTINUE"),"15 ERROR <15 RENDERER CONTINUE > : RENDER_EDITOR: unknown command <CONTINUE>","RENDERER CONTINUE");
    // RENDER_EDITOR::command 00629F50 SET_CAMERA: FRONT_LAYER / BACK_LAYER else main layer; "No SCENE in RENDERER" when that layer is empty
    expect(engine.execute("15 RENDERER SET_CAMERA 1"),"15 ERROR <15 RENDERER SET_CAMERA 1 > : No SCENE in RENDERER","RENDERER SET_CAMERA without a scene");
    expect(engine.execute("15 RENDERER SET_CAMERA"),"15 ERROR <15 RENDERER SET_CAMERA > : need camera number as argument","RENDERER SET_CAMERA without an argument");
    // IME_EDITOR::command 006E4670: ACTIVE GET is "1" only when ./VizScribeIME.dll is loaded (none beside this temp pool); OPEN/CLOSE are accepted no-ops
    expect(engine.execute("15 IME*ACTIVE GET"),"15 0","IME ACTIVE GET without VizScribeIME.dll");
    expect(engine.execute("15 IME OPEN 0 10 10"),"15 ","IME OPEN");
    expect(engine.execute("15 IME CLOSE"),"15 ","IME CLOSE");
    // RENDERER*RAMPLER: no RAMpler memory unless VIZ.cfg rampler_active (WinMain 006980D0); no VIZ.cfg here, and the units have 0
    expect(engine.execute("15 RENDERER*RAMPLER START"),
           "15 ERROR <15 RENDERER*RAMPLER START > : RAMpling is not enabled in the configuration or not enough memory to RAMple","RAMPLER without memory");
    {
        std::ofstream(root/"VIZ.cfg")<<"rampler_active = 1\n";
        const auto active=engine.execute("15 RENDERER*RAMPLER STOP").value_or("");
        require(active.find("not reconstructed")!=std::string::npos,"RAMPLER with rampler_active 1 is the RAMpler itself: "+active);
        std::ofstream(root/"VIZ.cfg")<<"rampler_active = 0\n";
        expect(engine.execute("15 RENDERER*RAMPLER CONTINUE"),
               "15 ERROR <15 RENDERER*RAMPLER CONTINUE > : RAMpling is not enabled in the configuration or not enough memory to RAMple","rampler_active 0");
    }
    // SET_OBJECT of a pool object that is no scene: root_get_object_for_location resolves it and set_scene 62C940 takes it unchecked
    {
        std::filesystem::create_directories(root/"data"/"geom"/"Shapes");
        std::ofstream(root/"data"/"geom"/"Shapes"/"Box.peak")<<"x";
        expect(engine.execute("15 REND*2 SET_OBJECT GEOM*Shapes/Box"),"15 ","SET_OBJECT of a geometry");
        expect(engine.execute("15 REND*2 GET_OBJECT"),"15 GEOM*Shapes/Box","GET_OBJECT answers the object on the layer");
        expect(engine.execute("15 REND*2 SET_OBJECT GEOM*Shapes/Nope"),"15 ERROR <15 REND*2 SET_OBJECT GEOM*Shapes/Nope > : unknown object","a missing geometry");
        expect(engine.execute("15 REND*2 SET_OBJECT IMAGE*Shapes/Box"),"15 ERROR <15 REND*2 SET_OBJECT IMAGE*Shapes/Box > : unknown object","the image pool has no such image");
        expect(engine.execute("15 REND*2 GET_OBJECT"),"15 GEOM*Shapes/Box","a failed SET_OBJECT leaves the layer");
        expect(engine.execute("15 REND*2 SET_OBJECT"),"15 ","clearing the layer");
        expect(engine.execute("15 REND*2 GET_OBJECT"),"15 ","the layer is empty again");
    }

    // Timed commands: T answers with id and current/target/delta timecodes.
    const auto now=timecode_to_frames("00:00:05:00");
    expect(engine.execute("T00:00:10:00 MAIN*GLOBAL*TIMED_COMMAND CLEANUP",now),
           "T00:00:10:00 1  00:00:05:00 00:00:10:00 00:00:05:00","T schedule answer");
    expect(engine.execute("T00:00:02:00 MAIN CLEANUP",now),
           "T00:00:02:00 2  00:00:05:00 00:00:02:00 23:59:57:00","target behind clock wraps delta by 24h");
    expect(engine.execute("16 MAIN*GLOBAL*TIMED_COMMAND DELETE 1"),"16 Deleted command with UID: 1","delete");
    expect(engine.execute("17 MAIN*GLOBAL*TIMED_COMMAND DELETE 1"),"17 ","second delete finds nothing");
    expect(engine.execute("18 MAIN*GLOBAL*TIMED_COMMAND DELETE"),
           "18 ERROR <18 MAIN*GLOBAL*TIMED_COMMAND DELETE > : Command TIMED_COMMAND DELETE needs 1 parameter","delete arity");
    // Global::command 005C9680 virtual set members: Global::Global 006978D0 sets draw_cyctype 1 (answered + 1) and display_rgb 0
    // VIDEOOUT_MODE: Global::Global sets 0 (INACTIVE); SET takes INACTIVE / ACTIVE / FLIPPED
    expect(engine.execute("18 MAIN*GLOBAL*VIDEOOUT_MODE GET"),"18 INACTIVE","VIDEOOUT_MODE default");
    {
        const std::string local=engine.execute("18 MAIN*GLOBAL*LOCAL_TIME GET").value_or("");
        require(local.rfind("18 LOCAL_TIME ",0)==0 && std::atol(local.c_str()+14)>1700000000L,"LOCAL_TIME GET: "+local);
    }
    expect(engine.execute("18 MAIN*GLOBAL*NO_SUCH_MEMBER SET 1"),"18 ","Global::command ends without an answer for an unknown word");
    expect(engine.execute("18 MAIN*GLOBAL*VIDEOOUT_MODE SET FLIPPED"),"18 ","VIDEOOUT_MODE SET");
    expect(engine.execute("18 MAIN*GLOBAL*VIDEOOUT_MODE GET"),"18 FLIPPED","VIDEOOUT_MODE GET after SET");
    expect(engine.execute("18 MAIN*GLOBAL*VIDEOOUT_MODE SET ON"),
           "18 ERROR <18 MAIN*GLOBAL*VIDEOOUT_MODE SET ON > : Command SET needs INACTIVE, ACTIVE or FLIPPED as argument","VIDEOOUT_MODE argument");
    expect(engine.execute("18 MAIN*GLOBAL*VIDEOOUT_MODE PUT"),
           "18 ERROR <18 MAIN*GLOBAL*VIDEOOUT_MODE PUT > : Location VIDEOOUT_MODE needs command SET or GET","VIDEOOUT_MODE verb");
    expect(engine.execute("18 MAIN*GLOBAL*VBS_DRAW_MODE GET"),"18 2","VBS_DRAW_MODE default");
    expect(engine.execute("18 MAIN*GLOBAL*VBS_DISPLAY_MODE GET"),"18 0","VBS_DISPLAY_MODE default");
    expect(engine.execute("18 MAIN*GLOBAL*VBS_DRAW_MODE SET"),
           "18 ERROR <18 MAIN*GLOBAL*VBS_DRAW_MODE SET > : Command VBS_DRAW_MODE SET needs 1 parameter","VBS_DRAW_MODE arity");
    expect(engine.execute("18 MAIN*GLOBAL*VBS_DISPLAY_MODE PUT 1"),
           "18 ERROR <18 MAIN*GLOBAL*VBS_DISPLAY_MODE PUT 1 > : Location VBS_DISPLAY_MODE needs command GET or SET","VBS_DISPLAY_MODE verb");
    expect(engine.execute("18 MAIN*GLOBAL*VBS_GEOMETRY GET"),
           "18 ERROR <18 MAIN*GLOBAL*VBS_GEOMETRY GET > : Location VBS_GEOMETRY requires command SET","VBS_GEOMETRY verb");
    expect(engine.execute("18 MAIN*GLOBAL*VBS_GEOMETRY SET"),
           "18 ERROR <18 MAIN*GLOBAL*VBS_GEOMETRY SET > : Command VSDATA READ needs obj-data as parameter","VBS_GEOMETRY arity");
    {
        const auto one=engine.execute("18 MAIN*GLOBAL*VBS_DRAW_MODE SET 2");
        require(one && one->find("not reconstructed in Videlicet")!=std::string::npos,"VBS_DRAW_MODE SET of one argument is pending");
    }

    // One command per field; the late timed command (id 2) runs first and answers nothing.
    engine.queue(1,"19 SCENE INFO");
    engine.queue(1,"20 MAIN VERSION");
    engine.field(now,0);
    require(engine.take_replies().empty(),"due timed command consumes the field");
    engine.field(now,0);
    auto replies=engine.take_replies();
    require(replies.size()==1 && replies[0].payload==std::string("19 Pool: SCENE \0",16),"first queued command");
    engine.field(now,0);
    replies=engine.take_replies();
    require(replies.size()==1 && replies[0].payload.rfind("20 Version",0)==0,"second queued command");

    // Timed ON_AIR OFF leaves control mode; then commands are denied again.
    expect(engine.execute("T00:00:06:00 MAIN ON_AIR OFF",now),"T00:00:06:00 3  00:00:05:00 00:00:06:00 00:00:01:00","schedule OFF");
    engine.field(timecode_to_frames("00:00:06:00"),0);
    expect(engine.execute("21 SCENE INFO"),std::nullopt,"ON_AIR OFF left control mode");
    expect(engine.execute("22 MAIN SWITCH_EXTERNAL"),"22 ","re-enter control mode");

    // FEEDBACK registration and background-load datagrams.
    expect(engine.execute("23 FEEDBACK*CLIENT ADD localhost 7100"),"23 Client added","client add");
    expect(engine.execute("24 FEEDBACK*CLIENT ADD localhost 7100"),"24 ERROR <24 FEEDBACK*CLIENT ADD localhost 7100 > : Client already resisted","duplicate client");
    expect(engine.execute("25 FEEDBACK*COMMAND ADD localhost 7100 BACKGROUND_LOADING"),"25 Command added","command add");
    expect(engine.execute("26 BACKGROUND LOAD SCENE*missing"),"26 OK","background load accepted");
    auto datagrams=engine.take_datagrams();
    require(datagrams.size()==1 && datagrams[0].host=="localhost" && datagrams[0].port==7100 &&
            datagrams[0].payload==std::string("BACKGROUND BEGIN SCENE*missing\0",31),"BEGIN datagram");
    expect(engine.execute("27 BACKGROUND LOAD SCENE*missing"),"27 OK - already waiting in background loading queue!","queued");
    engine.complete_background_loads();
    datagrams=engine.take_datagrams();
    require(datagrams.size()==1 && datagrams[0].payload==std::string("BACKGROUND END SCENE*missing\0",29),"END datagram");
    const auto report=engine.execute("28 BACKGROUND*REPORT GET SCENE*missing REMOVE");
    require(report && report->rfind("28 #-1 <SCENE*missing> {  { ERROR ",0)==0 && report->ends_with(" } \n"),"report lists the load error");
    const auto gone=engine.execute("29 BACKGROUND*REPORT GET SCENE*missing REMOVE");
    require(gone && gone->find("ERROR <SCENE*missing> not loaded")!=std::string::npos,"REMOVE erased the report");

    // Pending features answer with the engine's error format, never success.
    const auto snapshot=engine.execute("30 RENDERER SNAPSHOT out.jpg RGB");
    require(snapshot && snapshot->find("not reconstructed in Videlicet")!=std::string::npos,"non-PNG snapshot pending");
    std::filesystem::remove_all(root);
}

// SCENETREE::command tree verbs, #n objects and Scroller GEOM control, on a
// real corpus scene when the reference corpus is mounted.
void test_tree_commands() {
    const std::filesystem::path scene="G:/VizPeak_Azul_RE/scenes_all/domesticSD/PiP/LAS_Crawl/LAS_crawl.peak";
    if(!std::filesystem::exists(scene)) {std::cout<<"tree command test skipped (corpus not mounted)\n";return;}
    const auto root=std::filesystem::temp_directory_path()/"videlicet_viz_tree_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    std::filesystem::copy_file(scene,root/"data"/"scene"/"las.peak");
    EngineOptions options;options.pool=root/"data";options.config_directory=root;
    Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    expect(engine.execute("2 SCENE*las LOAD"),"2 1","load");
    const auto geom=engine.execute("3 SCENE*las*TREE*$Scroller*GEOM GET");
    require(geom && geom->rfind("3 GEOM*#",0)==0,"GEOM GET answers GEOM*#n");
    const auto node=geom->substr(8);
    expect(engine.execute("4 GEOM*#"+node+"*speed SET 3"),"4 ","GEOM parameter SET");
    expect(engine.execute("5 GEOM*#"+node+"*speed GET"),"5 3.000000","GEOM parameter GET");
    expect(engine.execute("6 GEOM*#"+node+"*reinitialize INVOKE"),"6 ","Scroller reinitialize");
    const auto copy=engine.execute("7 SCENE*las*TREE*$design1 COPY SCENE*las*TREE*$ScrollingDesigns RIGHT_BOTTOM");
    require(copy && copy->rfind("7 #",0)==0,"COPY answers #n");
    const auto id=copy->substr(2);
    expect(engine.execute("8 SCENE*las*TREE*"+id+"*NAME SET copied"),"8 ","NAME SET through #n path");
    expect(engine.execute("9 "+id+"*NAME GET"),"9 copied","NAME GET through global #n");
    expect(engine.execute("10 SCENE*las*TREE*$ScrollingDesigns ADD RIGHT"),"10 1/1/1","ADD answers the level path (get_string_from_node drops the leading /)");
    expect(engine.execute("11 SCENE*las*TREE*$ScrollingDesigns ADD"),
           "11 ERROR <11 SCENE*las*TREE*$ScrollingDesigns ADD > : need position to add container","ADD needs a position");
    expect(engine.execute("12 SCENE*las*TREE*1/1/1*NAME GET"),"12 noname","added container");
    expect(engine.execute("13 SCENE*las*TREE*1/1/1 DELETE"),"13  ","DELETE");
    expect(engine.execute("14 SCENE*las*TREE*9/9 DELETE"),"14  ","DELETE of a missing node answers a blank");
    expect(engine.execute("15 SCENE*las*TREE*$design1 COPY nowhere BOTTOM"),
           "15 ERROR <15 SCENE*las*TREE*$design1 COPY nowhere BOTTOM > : need valid target location as paramter for COPY","COPY target");
    for(int field=0;field<30;++field) engine.field(0,0);
    std::filesystem::remove_all(root);
}
// Stage SOUND track driven the way TWC.RenderController VizAudio does it
// (docs/AUDIO_EVIDENCE.md), on the corpus 7-day scene's "Audio" director.
void test_audio_commands() {
    const std::filesystem::path scene="G:/VizPeak_Azul_RE/scenes_all/domesticSD/Azul/Main/7DayForecastHigh.peak";
    if(!std::filesystem::exists(scene)) {std::cout<<"audio command test skipped (corpus not mounted)\n";return;}
    const auto root=std::filesystem::temp_directory_path()/"videlicet_viz_audio_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    std::filesystem::copy_file(scene,root/"data"/"scene"/"seven.peak");
    const auto clip=(root/"clip.wav").string();
    videlicet::audio::write_wav(clip,std::vector<float>(48000*2,0.25f),48000); // 1 s constant
    std::vector<float> captured;
    EngineOptions options;options.pool=root/"data";options.config_directory=root;
    options.audio_sink=[&](const float* s,std::size_t frames){captured.insert(captured.end(),s,s+frames*2);};
    Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    expect(engine.execute("2 SCENE*seven LOAD"),"2 1","load");
    const auto data=engine.execute("3 SCENE*seven*STAGE*ANIMATION GET_DIRECTOR_DATA");
    require(data && data->rfind("3 { DIRECTOR 0 ",0)==0,"GET_DIRECTOR_DATA starts with the first director");
    const auto sound=data->find("{ SOUND ");
    require(sound!=std::string::npos && data->find("{ Track 1 } ",sound)!=std::string::npos,"SOUND track 1 listed: "+data->substr(0,600));
    const auto director=data->rfind("{ DIRECTOR ",sound);
    require(data->substr(director,40).find(" Audio #")!=std::string::npos,"the SOUND track follows its Audio director");
    const auto clip_at=data->find("{Clipname} #",sound);
    require(clip_at!=std::string::npos,"clip channel id");
    const auto clip_channel=data->substr(clip_at+11,data->find(' ',clip_at+12)-clip_at-11);
    // 45B910 + 418AA0: "{Volume} " followed by " #%d " -- the client's
    // IndexOf("{Volume} #") never matches, so it never keys volume.
    require(data->find("{Volume} #")==std::string::npos && data->find("{Volume}  #")!=std::string::npos,"volume double space");
    const auto start_stop=engine.execute("4 SCENE*seven*STAGE*DIRECTOR*Audio ADD 0 STOP");
    require(start_stop && start_stop->rfind("4 #",0)==0,"director ADD STOP answers a key");
    expect(engine.execute("5 "+start_stop->substr(2)+"*NAME SET 0_S"),"5 ","event NAME SET");
    const auto key=engine.execute("6 "+clip_channel+" ADD 0");
    require(key && key->rfind("6 #",0)==0,"clip channel ADD answers a key");
    const auto end_stop=engine.execute("7 SCENE*seven*STAGE*DIRECTOR*Audio ADD 1.1 STOP");
    expect(engine.execute("8 "+end_stop->substr(2)+"*NAME SET 0_E"),"8 ","end event NAME SET");
    const auto k=key->substr(2);
    expect(engine.execute("9 "+k+"*CLIPNAME SET "+clip),"9 ","CLIPNAME SET");
    expect(engine.execute("10 "+k+"*DURATION GET"),"10 1.000000","CLIPNAME SET spans the file");
    expect(engine.execute("11 "+k+"*START SET 0"),"11 ","START SET");
    expect(engine.execute("12 "+k+"*END SET 1"),"12 ","END SET");
    expect(engine.execute("13 "+k+"*CLIPNAME GET"),"13 "+clip,"CLIPNAME GET");
    expect(engine.execute("14 "+k+"*DEVICE_ID GET"),"14 98","DEVICE_ID");
    expect(engine.execute("15 REND*2 SET_OBJECT SCENE*seven"),"15 ","on air");
    expect(engine.execute("16 SCENE*seven*STAGE*DIRECTOR*Audio GOTO_TRIO $0_S $0_E"),"16 ","GOTO_TRIO over the audio section");
    expect(engine.execute("17 DEVICE*4*PARAMETER*PlayUntil SET 42-12:00:05:00*20"),"17 ","PlayUntil");
    const std::uint32_t noon=108000*12;
    for(int field=0;field<30;++field) engine.field(noon+std::uint32_t(field)/2,0);
    require(engine.input_level()==20.0f,"I2AudioControl slewed the input level to 20");
    bool heard=false;
    for(const float v:captured) if(std::fabs(v-0.25f)<1e-3f) heard=true;
    require(heard,"clip heard at unit gain after GOTO_TRIO");
    // 43BEA0: a section whose target precedes its source plays backwards (was a "pending" error).
    expect(engine.execute("41 SCENE*seven*STAGE*DIRECTOR*Audio GOTO_TRIO $0_E $0_S"),"41 ","reverse GOTO_TRIO");
    expect(engine.execute("42 SCENE*seven*STAGE*DIRECTOR*Audio*DIRECTION GET"),"42 REVERSE","DIRECTION while playing backwards");
    for(int field=0;field<160;++field) engine.field(noon+30+std::uint32_t(field)/2,0);
    expect(engine.execute("43 SCENE*seven*STAGE*DIRECTOR*Audio*DIRECTION GET"),"43 NORMAL","reverse flag cleared at the start stop");
    expect(engine.execute("18 REND*2 SET_OBJECT"),"18 ","layer cleared");
    captured.clear();
    for(int field=0;field<3;++field) engine.field(noon+30,0);
    bool silent=true;
    for(const float v:captured) if(v!=0.0f) silent=false;
    require(silent,"Sound::StopAllTracks when the scene leaves the layer");
    std::filesystem::remove_all(root);
}
} // namespace

// MAGIC_STUFF::command 005DB6F0 and Suggestion::command 006643C0 (Init 00663F80, send 00663FD0).
void test_magic_and_suggestion() {
    const auto root=std::filesystem::temp_directory_path()/"videlicet_viz_magic_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root/"data"/"scene");
    {std::ofstream cfg(root/"VIZ.cfg");cfg<<"SECTION SUGGESTION\nname = Ada\ncompany = 3D Crew\nemail = ada@example.org\n\n";}
    EngineOptions options;options.pool=root/"data";options.config_directory=root;options.save_root=root/"save";
    Engine engine(options);
    expect(engine.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    expect(engine.execute("2 MAGIC*IA GET"),"2 0","IA starts at 0");
    expect(engine.execute("3 MAGIC*FB GET"),"3 0.000000","FB starts at 0.0, %f");
    expect(engine.execute("4 MAGIC*SC GET"),"4 ","SC starts empty");
    expect(engine.execute("5 MAGIC*IA SET 42abc"),"5 ","IA SET");
    expect(engine.execute("6 MAGIC*IA GET"),"6 42","IA atoi");
    expect(engine.execute("7 MAGIC*FD SET 2.5"),"7 ","FD SET");
    expect(engine.execute("8 MAGIC*FD GET"),"8 2.500000","FD %f");
    expect(engine.execute("9 MAGIC*BH SET 7"),"9 ","BH SET");
    expect(engine.execute("10 MAGIC*BH GET"),"10 1","BH is atoi != 0");
    expect(engine.execute("11 MAGIC*BA GET"),"11 0","BA untouched");
    expect(engine.execute("12 MAGIC*SA SET two words"),"12 ","SA SET");
    expect(engine.execute("13 MAGIC*SA GET"),"13 two words","SA keeps the whole argument text");
    expect(engine.execute("14 MAGIC*IE GET"),"14 ","unknown name: no answer");
    expect(engine.execute("15 MAGIC*IE SET 3"),"15 ","unknown name SET: nothing");
    expect(engine.execute("16 MAGIC*IA INVOKE"),"16 ","other verb: console line only");
    expect(engine.execute("17 MAGIC*IB GET"),"17 0","IB independent of IA");

    expect(engine.execute("40 MAIN*DEBUG_CONTROL GET"),"40 ERROR <40 MAIN*DEBUG_CONTROL GET > : invalid location","DEBUG_CONTROL needs a sublocation");
    expect(engine.execute("41 MAIN*DEBUG_CONTROL*FRAMES GET"),"41 ERROR <41 MAIN*DEBUG_CONTROL*FRAMES GET > : Location DEBUG_CONTROL needs sublocation RENDERINFO","RENDERINFO only");
    expect(engine.execute("42 MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE GET"),"42 0","performance starts off");
    expect(engine.execute("43 MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE SET 5"),"43 ","PERFORMANCE SET");
    expect(engine.execute("44 MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE GET"),"44 1","GET answers 1 for any non-zero value");
    expect(engine.execute("45 MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE INVOKE"),"45 ERROR <45 MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE INVOKE > : Location PERFORMANCE needs GET or SET as commands","PERFORMANCE verbs");
    expect(engine.execute("46 MAIN*DEBUG_CONTROL*RENDERINFO*X GET"),"46 ERROR <46 MAIN*DEBUG_CONTROL*RENDERINFO*X GET > : Location RENDERINFO needs sublocation PERFORMANCE","RENDERINFO sublocation");
    expect(engine.execute("47 MAIN*DEBUG_CONTROL*RENDERINFO STAT_START"),"47 ","STAT_START");
    expect(engine.execute("48 MAIN*DEBUG_CONTROL*RENDERINFO STAT_STOP"),"48 ","STAT_STOP with VIZ.cfg loaded: store_commands writes nothing");
    expect(engine.execute("49 MAIN*DEBUG_CONTROL*RENDERINFO STORE_COMMANDS"),"49 ","STORE_COMMANDS");
    expect(engine.execute("50 MAIN*DEBUG_CONTROL*RENDERINFO GET"),"50 ERROR <50 MAIN*DEBUG_CONTROL*RENDERINFO GET > : Location RENDERINFO needs STAT_START, STAT_STOP or STORE_COMMANDS as commands","RENDERINFO verbs");
    require(!std::filesystem::exists(root/"Logs"),"no render log while m_bValid");

    expect(engine.execute("60 RENDERER GET_SAFE_AREA"),"60 0","safe area off at start");
    expect(engine.execute("61 RENDERER SET_SAFE_AREA 1"),"61 ","SET_SAFE_AREA");
    expect(engine.execute("62 RENDERER GET_SAFE_AREA"),"62 1","GET_SAFE_AREA");
    expect(engine.execute("63 RENDERER SET_TITLE_AREA 1 2"),"63 ERROR <63 RENDERER SET_TITLE_AREA 1 2 > : SET_TITLE_AREA needs one argument","one argument");
    expect(engine.execute("64 RENDERER GET_TITLE_AREA"),"64 0","title area unchanged");
    expect(engine.execute("65 RENDERER*HUD SET CAMERA"),"65 ","HUD SET CAMERA");
    expect(engine.execute("66 RENDERER*HUD GET"),"66 CAMERA ","HUD GET");
    expect(engine.execute("67 RENDERER*HUD SET"),"67 ","HUD SET clears");
    expect(engine.execute("68 RENDERER*HUD GET"),"68 ","HUD GET after clearing");
    expect(engine.execute("69 RENDERER*CSC SHOW"),"69 ","CSC SHOW");
    expect(engine.execute("70 RENDERER*CSC GET"),"70 1","CSC GET");
    expect(engine.execute("71 RENDERER*CSC HIDE"),"71 ","CSC HIDE");
    expect(engine.execute("72 RENDERER*CSC GET"),"72 0","CSC GET after HIDE");
    expect(engine.execute("73 RENDERER*HUD INVOKE"),"73 ERROR <73 RENDERER*HUD INVOKE > : Location HUD needs command GET or SET","HUD verbs");

    expect(engine.execute("20 SUGGESTION*NAME GET"),"20 Ada","NAME from VIZ.cfg (Suggestion::Init)");
    expect(engine.execute("21 SUGGESTION*COMPANY GET"),"21 3D Crew","COMPANY from VIZ.cfg");
    expect(engine.execute("22 SUGGESTION*EMAIL GET"),"22 ada@example.org","EMAIL from VIZ.cfg");
    expect(engine.execute("23 SUGGESTION*OBJECT_TYPE GET"),"23 SUGGESTION","ON[76]");
    expect(engine.execute("24 SUGGESTION*NAME SET Grace"),"24 ","NAME SET");
    expect(engine.execute("25 SUGGESTION*NAME GET"),"25 Grace","NAME after SET");
    expect(engine.execute("26 SUGGESTION*SHORT_TEXT SET crash on load"),"26 ","SHORT_TEXT SET");
    expect(engine.execute("27 SUGGESTION*SHORT_TEXT GET"),"27 ERROR <27 SUGGESTION*SHORT_TEXT GET > : Location SUGGESTION needs command SET, GET or SEND","GET answers NAME/COMPANY/EMAIL only");
    expect(engine.execute("28 SUGGESTION*COLOR SET x"),"28 ERROR <28 SUGGESTION*COLOR SET x > : Location SUGGESTION: didn't get correct sublocation !","unknown field");
    expect(engine.execute("29 SUGGESTION GET"),"29 ERROR <29 SUGGESTION GET > : Suggestion: need location","need location");
    expect(engine.execute("30 SUGGESTION*FULL_TEXT SET it fails"),"30 ","FULL_TEXT SET");
    expect(engine.execute("31 SUGGESTION SEND"),"31 ","SEND writes the report");
    std::stringstream text;
    {std::ifstream mail(root/"save"/".suggestion_mail",std::ios::binary);text<<mail.rdbuf();}
    const std::string expected=
        "Subject: crash on load\nFrom: \"Grace\" <ada@example.org>\nReply-To: ada@example.org\n\n"
        "============================================================\n crash on load\n============================================================\n\n"
        "NAME    : Grace\nCOMPANY : 3D Crew\nEMAIL   : ada@example.org\n\nCATEGORY: \nPRIORITY: \n\nMODULE  : \n"
        "DESCRIPTION:\n------------\nit fails\n\nHOW TO REPEAT:\n--------------\nNot known\n\n\nWORKARROUND:\n------------\nNot known\n\n\n"
        "SYSTEM INFORMATION\n------------------\ninternal version number: \n";
    require(text.str()==expected,"suggestion mail layout:\n"+text.str());
    EngineOptions no_save;no_save.pool=root/"data";no_save.config_directory=root;
    Engine readonly(no_save);
    expect(readonly.execute("1 MAIN SWITCH_EXTERNAL"),"1 ","control mode");
    expect(readonly.execute("2 SUGGESTION SEND"),"2 ERROR <2 SUGGESTION SEND > : Mail not deliverable - \n mail has been saved in file '.suggestion_mail'","no writable place: fopen failure path");
    std::filesystem::remove_all(root);
}

// The TSii VITC (VitcFromTod, drop frame) and WaitForNextField 725B10's naive count of it, frame by frame at 29.97 Hz.
void test_drop_frame_vitc() {
    const auto at_frame=[](int hour,long long k) {  // the k-th NTSC frame after hour:00:00, half a millisecond in
        const long long ms=k*1001/30+1;
        return vitc_from_time_of_day(hour,int(ms/60000),int(ms/1000%60),int(ms%1000));
    };
    const auto text=[](const Vitc& v) {char b[32];std::snprintf(b,sizeof b,"%02d:%02d:%02d:%02d",v.hour,v.minute,v.second,v.frame);return std::string(b);};
    // a minute boundary that drops frames 00 and 01: 00:00:59:29 -> 00:01:00:02, the counter moves by 3
    require(text(at_frame(0,1799))=="00:00:59:29" && text(at_frame(0,1800))=="00:01:00:02","drop-frame minute boundary");
    require(vitc_retrace_counter(at_frame(0,1800))-vitc_retrace_counter(at_frame(0,1799))==3,"the counter jumps 3 across a dropped minute");
    // a 10-minute boundary keeps 00 and 01: 00:09:59:29 -> 00:10:00:00, the counter moves by 1 (17982 frames per 10 minutes)
    require(text(at_frame(0,17981))=="00:09:59:29" && text(at_frame(0,17982))=="00:10:00:00","10-minute boundary keeps its frames");
    require(vitc_retrace_counter(at_frame(0,17982))-vitc_retrace_counter(at_frame(0,17981))==1,"no jump at a 10-minute boundary");
    // over a 10-minute block the counter advances 18000 for 17982 frames: 9 jumps of 3, every other step 1
    int jumps=0;
    for(long long k=1;k<=17982;++k) {
        const auto d=vitc_retrace_counter(at_frame(3,k))-vitc_retrace_counter(at_frame(3,k-1));
        require(d==1 || d==3,"counter steps by 1, or 3 at a dropped minute");
        jumps+=d==3;
    }
    require(jumps==9,"nine dropped minutes in ten");
    require(vitc_retrace_counter(at_frame(3,17982))-vitc_retrace_counter(at_frame(3,0))==18000,"18000 counts per 10 minutes");
}

int main() {
    try {
        test_drop_frame_vitc();
        test_framing();
        test_lexing();
        test_timecodes();
        test_formats();
        test_engine();
        test_tree_commands();
        test_audio_commands();
        test_magic_and_suggestion();
    } catch(const std::exception& error) {
        std::cerr<<"viz protocol test failed: "<<error.what()<<'\n';
        return 1;
    }
    std::cout<<"viz protocol tests passed\n";
    return 0;
}
