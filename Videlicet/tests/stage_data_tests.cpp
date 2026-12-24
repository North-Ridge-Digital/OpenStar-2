// Stage data commands (src/scene_edit/stage_data.cpp): the strings of AN_STAGE::command 0045D8F0 GET_DIRECTOR_DATA / GET_OBJECT_DATA, built from synthetic scenes. Every expected text
// is derived by hand from the decompiled add_object_data_to_string / add_object_children_to_string functions named next to it (docs/ARTIST_ANIMATION.md "Stage data commands"),
// not copied from the editor's output. The stage numbers (`#n`) start at (next container number + 500000) and are handed out in the order the strings first print the objects.
#include "videlicet/scene_edit.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace videlicet;
using namespace videlicet::scene_edit;

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
void require_eq(const std::string& a, const std::string& b, const std::string& what) {
    if (a != b) throw std::runtime_error(what + ":\n  got      `" + a + "`\n  expected `" + b + "`");
}
void require_error(SceneEditor& ed, const std::string& line, const std::string& text, bool unreconstructed = false) {
    try {
        ed.execute(line);
    } catch (const Unreconstructed& e) {
        require(unreconstructed, "unexpected Unreconstructed for `" + line + "`: " + e.what());
        require(std::string(e.what()).find(text) != std::string::npos, "error text of `" + line + "` is `" + e.what() + "`");
        return;
    } catch (const CommandError& e) {
        require(!unreconstructed, "`" + line + "` should be Unreconstructed, got CommandError: " + e.what());
        require(std::string(e.what()).find(text) != std::string::npos, "error text of `" + line + "` is `" + e.what() + "`, expected to contain `" + text + "`");
        return;
    }
    throw std::runtime_error("`" + line + "` did not fail");
}
std::string read_text(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "cannot read " + path);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

const std::string kData = VIDELICET_SCENE_EDIT_DATA;
const std::string S = "SCENE*t/unit";

SceneEditor make() {
    auto ed = SceneEditor::new_scene(SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_hd.txt")), "t/unit");
    ed.execute(S + "*ANIMATION_STYLE SET OLD");
    return ed;
}

// the stage number `i` positions after the first one; with one container in the scene the first one is 500002 (next container number 2 + 500000)
std::string n(unsigned i, unsigned first = 500002u) { return std::to_string(first + i); }

// a container with a Position channel x = 0 at 0 s, x = 10 at 1 s, animated by the first director
struct Rig {
    SceneEditor ed = make();
    const std::string C = S + "*TREE*1";
    const std::string P = C + "*ANIMATION*TRANSFORMATION*POSITION*POSITION";
    Rig() {
        ed.execute(S + "*TREE ADD");
        ed.execute(C + "*ANIMATION CREATE");
        ed.execute(P + " ADD 0");
        ed.execute(P + " ADD 1");
        ed.execute(P + "*KEY*1*VALUE SET 0 0 0");
        ed.execute(P + "*KEY*2*VALUE SET 10 0 0");
    }
    std::string data() { return ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"); }
};

// the string for the Rig: numbers in order of first print: director, AN_CONTAINER, channel, key 1, key 2
std::string rig_text(const std::string& director_open = "1", const std::string& container_open = "1", const std::string& span = "{0.000000 1.000000 }",
                     const std::string& times = "{500005 0.000000 500006 1.000000 }") {
    // AN_DIRECTOR::add_object_data_to_string 00436A30 (get_end != 0 so the open flag is printed, AN_STAGE::command 0045D8F0), AN_CONTAINER::add_object_data_to_string 004310B0,
    // AN_POSITION::add_object_data_to_string 004565E0 + AN_CHANNEL_BASE::add_object_data_to_string 00418AA0
    return "{ DIRECTOR 0 " + director_open + " Default #" + n(0) + " " + span + " {} {0.000000 0.000000 } } " + "{ CONTAINER 0/0 " + container_open + " noname #" + n(1) + " " + span +
           " {} {0.000000 0.000000 } #1 } " + "{ POSITION 0/0/0 -1 Position #" + n(2) + " " + span + " " + times + "  {0 0 2 }  } ";
}

void test_container_position() {
    Rig r;
    // the director's events are empty -> "{}"; the container's data: header 0/0, open flag 1, name, AN_CONTAINER number, span, " {} {director offset container offset } #<container> } "
    // the Position channel: segments {0 1} (the two keys differ), key times with the key numbers, " {swing loop loop_counter } "
    require_eq(r.data(), rig_text(), "container with a Position channel");
    require_eq(r.data(), rig_text(), "the numbers are stable");
}

void test_director_numbers() {
    Rig r;
    // AN_STAGE::command DIRECTOR_DATA GET: "{ #<system number> <name> } " per director
    require_eq(r.ed.execute(S + "*STAGE*DIRECTOR_DATA GET"), "{ #" + n(0) + " Default } ", "DIRECTOR_DATA GET");
    require_eq(r.data(), rig_text("1", "1", "{0.000000 1.000000 }", "{500005 0.000000 500006 1.000000 }"), "GET_DIRECTOR_DATA after DIRECTOR_DATA GET");
    // the director is addressed by its number (AN_STAGE::get_director_for_name 0045CAF0 "#n")
    require_eq(r.ed.execute("#" + n(0) + "*NAME GET"), "Default", "#n NAME GET");
    require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*#" + n(0) + "*NAME GET"), "Default", "STAGE*DIRECTOR*#n NAME GET");
    r.ed.execute("#" + n(0) + "*OFFSET SET 1.5");
    require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*Default*OFFSET GET"), "1.500000", "#n OFFSET SET");
    // DIRECTOR_NAME_EXISTS <name> <#object>: 1 when the director exists and is not the named object
    require_eq(r.ed.execute(S + "*STAGE DIRECTOR_NAME_EXISTS Default #" + n(0)), "0", "the director itself");
    require_eq(r.ed.execute(S + "*STAGE DIRECTOR_NAME_EXISTS Default #77"), "1", "another object");
    require_eq(r.ed.execute(S + "*STAGE DIRECTOR_NAME_EXISTS Nope #77"), "0", "no such director");
    require_error(r.ed, S + "*STAGE DIRECTOR_NAME_EXISTS Default", "DIRECTOR_NAME_EXISTS needs name and object as parameter");
}

void test_director_events() {
    auto ed = make();
    // ADD <time> <value>: the answer is the key's system number
    require_eq(ed.execute(S + "*STAGE*DIRECTOR*Default ADD 2 STOP"), "#500001", "first key number");  // no container: the numbers start at next container number 1 + 500000
    require_eq(ed.execute(S + "*STAGE*DIRECTOR*Default ADD 1 PAUSE"), "#500002", "second key number");
    // AN_CHANNEL_EVENT::Build_key_data 0041CFA0 (parent is the AN_DIRECTOR: "%d %f %d "), keys in time order; no member -> start 999999999999.99 >= end 0 -> " { } " and no open flag (-1)
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"), "{ DIRECTOR 0 -1 Default #500003 { } {500002 1.000000 3 500001 2.000000 0 } {0.000000 0.000000 } } ",
               "director events");
    // the key object keeps its number when its time changes (the Stage editor drags a key with a series of `#key*TIME MOVE`): moved in front of the other key, then behind it again
    ed.execute("#500001*TIME MOVE -1.5");
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"), "{ DIRECTOR 0 -1 Default #500003 { } {500001 0.500000 0 500002 1.000000 3 } {0.000000 0.000000 } } ", "the moved key keeps #500001");
    ed.execute("#500001*TIME MOVE 3");
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"), "{ DIRECTOR 0 -1 Default #500003 { } {500002 1.000000 3 500001 3.500000 0 } {0.000000 0.000000 } } ", "and keeps it past its neighbour");
    // the Stage editor remembers the keys it moves as an undo step (`UNDOREDO REMEMBER_START {#500001} &<Keyframe Time`: Tcl quotes a leading `#`); UNDO answers the AN_ type
    // that undo_functions.itk looks for (AN_KEY*: refresh the Stage and the keyframe editor) and puts the key back
    ed.execute("UNDOREDO REMEMBER_START {#500001} &<Keyframe Time");
    ed.execute("#500001*TIME MOVE 1");
    ed.execute("UNDOREDO REMEMBER_END");
    require_eq(ed.execute("UNDOREDO*STATE GET").substr(0, 3), "1 0", "one undo step");
    require_eq(ed.execute("UNDOREDO UNDO"), "{ AN_KEY_EVENT #500001 } ", "UNDO names the stage object");
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"), "{ DIRECTOR 0 -1 Default #500003 { } {500002 1.000000 3 500001 3.500000 0 } {0.000000 0.000000 } } ", "the key is back at 3.5");
}

void test_action_old_and_new_style() {
    auto ed = make();
    ed.execute(S + "*STAGE*DIRECTOR*Default*ACTION ADD act");
    // AN_ACTION::Get_animation_end 0040EC20 = director offset + 0.03 + event end, AN_DIRECTOR::get_end 00436530 takes it as it is in the old animation style (end != 0 -> open flag 1)
    // and subtracts 0.03 in the new style (AN_ACTION::offset_for_get_animation_end_old_style, scene member m_iAnimationStyleNew at +0x7D24) -> 0 -> -1
    const std::string action = "{ ACTION 0/0 -1 {act} #500002 {} {} {0.000000 } #500001 } ";
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"), "{ DIRECTOR 0 1 Default #500001 { } {} {0.000000 0.000000 } } " + action, "old style");
    ed.execute(S + "*ANIMATION_STYLE SET NEW");
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"), "{ DIRECTOR 0 -1 Default #500001 { } {} {0.000000 0.000000 } } " + action, "new style");
}

void test_camera() {
    auto ed = make();
    ed.execute(S + "*CAMERA1*ANIMATION CREATE");
    const std::string pan = S + "*CAMERA1*ANIMATION*PAN";
    ed.execute(pan + " ADD 0");
    ed.execute(pan + " ADD 2");
    ed.execute(pan + "*KEY*1*VALUE SET 0");
    ed.execute(pan + "*KEY*2*VALUE SET 30");
    // AN_CAMERA::add_object_data_to_string 00413BF0: "{ CAMERA <h> <open> Camera<number> #<AN_CAMERA> {s e} {} {director offset} #<camera> } "; children 00413E00: pan is "/2 -1 Pan "
    // (no container: the numbers start at 500001: director, AN_CAMERA, camera, channel, keys)
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"),
               "{ DIRECTOR 0 1 Default #500001 {0.000000 2.000000 } {} {0.000000 0.000000 } } { CAMERA 0/0 1 Camera1 #500002 {0.000000 2.000000 } {} {0.000000 } #500003 } "
               "{ FLOAT 0/0/2 -1 Pan  #500004 {0.000000 2.000000 } {500005 0.000000 500006 2.000000 }  {0 0 2 }  } ",
               "camera pan");
    // equal neighbouring values end a segment (AN_SEGMENT_LIST::Create_segment_from_channel 004581F0): values 0 0 30 -> only [1 2] ... here keys at 0 and 2 only
    ed.execute(pan + " ADD 3");
    ed.execute(pan + "*KEY*3*VALUE SET 30");
    const std::string again = ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA");
    require(again.find("{ FLOAT 0/0/2 -1 Pan  #500004 {0.000000 2.000000 } {500005 0.000000 500006 2.000000 500007 3.000000 }  {0 0 2 }  } ") != std::string::npos,
            "the third key (equal value) starts a zero length run that is dropped; the new key has the next number: " + again);
}

void test_object_data() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");  // container 2 below container 1
    const std::string C = S + "*TREE*1/1";
    ed.execute(C + "*ANIMATION CREATE");
    const std::string P = C + "*ANIMATION*TRANSFORMATION*POSITION*POSITION";
    ed.execute(P + " ADD 0");
    ed.execute(P + " ADD 1");
    ed.execute(P + "*KEY*1*VALUE SET 0 0 0");
    ed.execute(P + "*KEY*2*VALUE SET 10 0 0");
    // container 1 holds no animation, its child does: GET_OBJECT_DATA adds the group line (AN_STAGE::command 0045D8F0: SCENETREE::Get_animation_start / end of the tree below)
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_OBJECT_DATA #1"), "{ CONTAINER_GROUP 1 -1 \"Group noname\" #1 {0.000000 1.000000 } {} {} #1 } ", "group line of a container without animation");
    // the container with the animation: no group line, header = the argument position; numbers: AN_CONTAINER, channel, keys (first number = 3 + 500000)
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_OBJECT_DATA #2"),
               "{ CONTAINER 1 1 noname #500003 {0.000000 1.000000 } {} {0.000000 0.000000 } #2 } { POSITION 1/0 -1 Position #500004 {0.000000 1.000000 } "
               "{500005 0.000000 500006 1.000000 }  {0 0 2 }  } ",
               "GET_OBJECT_DATA of an animated container");
    // GET_OBJECT_CHILD_DATA #1: the group line, then the containers below with an animation, numbered /1 under the argument position (add_container_with_animation 00659A00)
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_OBJECT_CHILD_DATA #1"),
               "{ CONTAINER_GROUP 1 -1 \"Group noname\" #1 {0.000000 1.000000 } {} {} #1 } { CONTAINER 1/1 1 noname #500003 {0.000000 1.000000 } {} {0.000000 0.000000 } #2 } "
               "{ POSITION 1/1/0 -1 Position #500004 {0.000000 1.000000 } {500005 0.000000 500006 1.000000 }  {0 0 2 }  } ",
               "GET_OBJECT_CHILD_DATA");
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_OBJECT_DATA"), "", "no argument");
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_SPLINE_DATA"), "", "GET_SPLINE_DATA answers the empty text");
}

void test_numbers_route_back() {
    Rig r;
    r.data();
    const std::string chan = "#" + n(2), key1 = "#" + n(3), key2 = "#" + n(4);
    // AN_CHANNEL_BASE::_command 004178F0 NEXT / PREVIOUS <key>: the number of the neighbour
    require_eq(r.ed.execute(chan + " NEXT " + key1), key2, "NEXT");
    require_eq(r.ed.execute(chan + " PREVIOUS " + key2), key1, "PREVIOUS");
    require_eq(r.ed.execute(chan + " PREVIOUS " + key1), "", "no key before the first");
    require_eq(r.ed.execute(chan + " NEXT " + key2), "", "no key after the last");
    // a key by its number reaches the same key command as KEY*<n>
    require_eq(r.ed.execute(key2 + "*VALUE GET"), r.ed.execute(r.P + "*KEY*2*VALUE GET"), "#key*VALUE GET");
    require_eq(r.ed.execute(chan + "*KEY*" + key2 + "*TIME GET"), r.ed.execute(r.P + "*KEY*2*TIME GET"), "#chan*KEY*#key*TIME GET");
    // A5b: `#channel ADD <time>` answers the new key's system number ("#%d" of AN_KEY_BASE::system_number, AN_CHANNEL_FLOAT::command 0041FD80), which the Add button of the keyframe editor
    // hands to edit_element; the plain channel location answers the position in the list
    const std::string added = r.ed.execute(chan + " ADD 5");
    require(added.size() > 1 && added[0] == '#' && added != "#3" && std::stoul(added.substr(1)) >= 500000, "ADD by the channel's number answers a system number: " + added);
    require_eq(r.ed.execute(added + "*TIME GET"), "5.000000", "the new key is addressed by that number");
    r.ed.execute(chan + "*KEY*" + added + " DELETE");
    // AN_BASE::_command OPEN on the AN_CONTAINER (number n(1)): the flag shows in the data string
    require_eq(r.ed.execute("#" + n(1) + "*OPEN GET"), "1", "open by default");
    r.ed.execute("#" + n(1) + "*OPEN SET 0");
    require_eq(r.ed.execute("#" + n(1) + "*OPEN GET"), "0", "closed");
    require_error(r.ed, "#" + n(1) + "*OPEN SET 2", "OPEN SET needs 0 or 1");
    require_eq(r.data(), rig_text("1", "0"), "container closed in the data");
    // delete the second key by its number
    r.ed.execute(chan + "*KEY*" + key2 + " DELETE");
    const std::string after = r.data();
    require(after.find("500006") == std::string::npos, "the deleted key is gone: " + after);
    require_error(r.ed, "#" + n(2) + "*KEY*#99999 DELETE", "Invalid KEY location");
}

void test_open_tree() {
    Rig r;
    r.data();
    // AN_STAGE::open_tree 0045D200: every member and the director are closed / opened
    r.ed.execute(S + "*STAGE*ANIMATION CLOSE_TREE");
    require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*Default*OPEN GET"), "0", "director closed");
    require_eq(r.data(), rig_text("0", "0"), "CLOSE_TREE");
    r.ed.execute(S + "*STAGE*ANIMATION OPEN_ABOVE #1");  // AN_STAGE::find_director_and_open 0045C200: only the director
    require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*Default*OPEN GET"), "1", "OPEN_ABOVE opens the director");
    require_eq(r.data(), rig_text("1", "0"), "the container stays closed");
    r.ed.execute(S + "*STAGE*ANIMATION CLOSE_TREE");
    r.ed.execute(S + "*STAGE*ANIMATION OPEN_OBJECT_AND_ABOVE #1");  // AN_STAGE::find_object_and_open_above 0045C240: the director and the AN_CONTAINER
    require_eq(r.data(), rig_text("1", "1"), "OPEN_OBJECT_AND_ABOVE");
    r.ed.execute(S + "*STAGE*ANIMATION CLOSE_TREE");
    r.ed.execute(S + "*STAGE*ANIMATION OPEN_TREE");
    require_eq(r.data(), rig_text("1", "1"), "OPEN_TREE");
    require_error(r.ed, S + "*STAGE*ANIMATION BOGUS", "Location ANIMATION got wrong command");
}

void test_times_and_conversion() {
    Rig r;
    r.ed.execute(S + "*STAGE*DIRECTOR*Default*OFFSET SET 1.5");
    r.ed.execute(r.C + "*ANIMATION*OFFSET SET 0.5");
    // AN_CONTAINER::command 00431A50 DATA GET: "CONTAINER %f", the offset (the Stage editor's AN_OBJECT reads it); DATA with another verb is "invalid command"
    require_eq(r.ed.execute(r.C + "*ANIMATION*DATA GET"), "CONTAINER 0.500000", "the container's animation DATA");
    require_error(r.ed, r.C + "*ANIMATION*DATA SET 1", "invalid command");
    // AN_BASE::_command 004111C0: INFO at any location below the animation is handled and answers nothing (timeline_editor.itk show_info)
    require_eq(r.ed.execute(r.C + "*ANIMATION*KEY INFO"), "", "KEY INFO");
    require_eq(r.ed.execute(r.C + "*ANIMATION INFO"), "", "INFO");
    // AN_CONTAINER::Get_animation_start 00430310 / end 00430670 add the container's and the director's offset: [2, 3]
    require_eq(r.ed.execute(S + "*STAGE*START_TIME GET"), "2.000000", "START_TIME");
    require_eq(r.ed.execute(S + "*STAGE*END_TIME GET"), "3.000000", "END_TIME");
    require_eq(r.ed.execute(S + "*STAGE*LENGTH GET"), "3.00000", "LENGTH GET is %.5f of the end");
    require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*Default*START_TIME GET"), "2.000000", "director START_TIME");
    // AN_STAGE::calculate_object_time_to_global 0045C130: director offset + container offset + t
    require_eq(r.ed.execute(S + "*STAGE CONVERT_OBJECT_TO_GLOBAL 2 #1"), "4.000000", "object to global");
    // calculate_global_time_to_object 0045C190: the offsets off again, never below 0
    require_eq(r.ed.execute(S + "*STAGE CONVERT_GLOBAL_TO_OBJECT 4 #1"), "2.000000", "global to object");
    require_eq(r.ed.execute(S + "*STAGE CONVERT_GLOBAL_TO_OBJECT 0.25 #1"), "0.000000", "clamped at 0");
    require_error(r.ed, S + "*STAGE CONVERT_GLOBAL_TO_OBJECT 4", "need TIME and OBJECT as argument");
    require_error(r.ed, S + "*STAGE CONVERT_GLOBAL_TO_OBJECT 4 #99", "invalid OBJECT location in argument");
    // a director given by number: time -/+ its offset (no clamp)
    r.data();
    require_eq(r.ed.execute(S + "*STAGE CONVERT_GLOBAL_TO_OBJECT 1 #" + n(0)), "-0.500000", "director, no clamp");
}

void test_move_and_scale() {
    {
        Rig r;
        // AN_DIRECTOR::command MOVE <start> <end> <offset>: the key at 1 s (inside [0.5, 2]) moves by 1
        require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*Default MOVE 0.5 2 1"), "", "MOVE answers nothing");
        require_eq(r.ed.execute(r.P + "*KEY*2*TIME GET"), "2.000000", "the key at 1 s moved to 2 s");
        require(r.data().find("{0.000000 2.000000 }") != std::string::npos, "the end moved to 2");
        require_error(r.ed, S + "*STAGE*DIRECTOR*Default MOVE 1 2", "MOVE needs start, end and the offset as parameter");
    }
    {
        Rig r;
        // SCALE <start> <end> <origin> <factor>: key times t -> (t - origin) * factor + origin inside [start, end]
        require_eq(r.ed.execute(S + "*STAGE*DIRECTOR*Default SCALE 0 1 0 3"), "", "SCALE answers nothing");
        require(r.data().find("{0.000000 3.000000 }") != std::string::npos, "the end scaled to 3");
        require_error(r.ed, S + "*STAGE*DIRECTOR*Default SCALE 0 1 0 0.001", "Factor must be higher than 0.01 or lower than -0.01");
        require_error(r.ed, S + "*STAGE*DIRECTOR*Default SCALE 0 1 0", "SCALE needs start, end, origin and scale factor as parameter");
    }
    {
        Rig r;
        // STAGE LENGTH SET 2: AN_STAGE::Scale_anim(0, end, 0, 2 / 1, 0) -> end 2 ("%.5f" answer)
        require_eq(r.ed.execute(S + "*STAGE*LENGTH SET 2"), "2.00000", "LENGTH SET");
        require_eq(r.ed.execute(S + "*STAGE*LENGTH SCALE 2"), "4.00000", "LENGTH SCALE with one argument");
    }
}

void test_search() {
    Rig r;
    r.ed.execute(r.P + "*KEY*2*NAME SET mid");
    r.data();
    // AN_STAGE::command SEARCH_KEYFRAME FIRST|NEXT|PREVIOUS|LAST <name>: the keys of that name over the director's objects; select_found_keyframe 0045D260 sends
    // `EDITOR*1 EDIT_KEYFRAME { #<channel> #<key> OPEN_ABOVE} ` and remembers the key
    r.ed.execute(S + "*STAGE*ANIMATION SEARCH_KEYFRAME FIRST mid");
    require_eq(r.ed.execute(S + "*STAGE*ANIMATION GET_SEARCH_RESULT"), "1", "one key named mid");
    const auto sent = r.ed.take_engine_commands();
    require(sent.size() == 1, "one command to the interface");
    require_eq(sent.at(0), "EDITOR*1 EDIT_KEYFRAME { #" + n(2) + " #" + n(4) + " OPEN_ABOVE} ", "EDIT_KEYFRAME");
    r.ed.execute(S + "*STAGE*ANIMATION SEARCH_KEYFRAME NEXT mid");  // the pointer runs past the end and is clamped to the last key
    require_eq(r.ed.take_engine_commands().at(0), "EDITOR*1 EDIT_KEYFRAME { #" + n(2) + " #" + n(4) + " OPEN_ABOVE} ", "NEXT stays on the last key");
    r.ed.execute(S + "*STAGE*ANIMATION SEARCH_KEYFRAME FIRST nothing");
    require_eq(r.ed.execute(S + "*STAGE*ANIMATION GET_SEARCH_RESULT"), "0", "nothing found");
    require_error(r.ed, S + "*STAGE*ANIMATION SEARCH_KEYFRAME BOGUS mid", "Command SEARCH: Argument 1 should be 'FIRST', 'NEXT', 'PREVIOUS' or 'LAST'");
}

void test_expert_group() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1*EXPERT SET");
    ed.execute(S + "*TREE*1*ANIMATION CREATE");
    const std::string W = S + "*TREE*1*ANIMATION*EXPERT*WIREFRAME";
    ed.execute(W + " ADD 0");
    ed.execute(W + " ADD 1");
    ed.execute(W + "*KEY*2*VALUE SET 1");
    // AN_EXPERT::add_object_data_to_string 0043F9F0: "{ GROUP <h> <open> Expert #<n> {s e } {} 1 } "; children 0043FBE0: the engine tests the *wireframe* channel for both the
    // Wireframe line and the Wireframe Width line (and numbers both /1), so the width channel is listed, empty, because the wireframe channel has keys
    require_eq(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA"),
               "{ DIRECTOR 0 1 Default #500002 {0.000000 1.000000 } {} {0.000000 0.000000 } } { CONTAINER 0/0 1 noname #500003 {0.000000 1.000000 } {} {0.000000 0.000000 } #1 } "
               "{ GROUP 0/0/17 1 Expert #500004 {0.000000 1.000000 } {} 1 } "
               "{ FLAG 0/0/17/1 -1 Wireframe  #500005 {0.000000 1.000000 } {500006 0.000000 500007 1.000000 }  {0 0 2 }  } "
               "{ FLOAT 0/0/17/1 -1 {Wireframe Width}  #500008 {} {}  {0 0 2 }  } ",
               "expert group");
}

void test_light_types() {
    auto ed = make();
    ed.execute(S + "*LIGHT1*ANIMATION CREATE");
    const std::string E = S + "*LIGHT1*ANIMATION*EXPONENT";
    ed.execute(E + " ADD 0");
    ed.execute(E + " ADD 1");
    ed.execute(E + "*KEY*2*VALUE SET 5");
    // AN_LIGHT::add_object_children_to_string 004536B0 lists Exponent only for a spot light (type 2)
    ed.execute(S + "*LIGHT1*TYPE SET SPOT");
    const std::string spot = ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA");
    require(spot.find("{ EXPONENT 0/0/5 -1 Exponent  #") != std::string::npos, "spot light lists the exponent channel: " + spot);
    require(spot.find("{ LIGHT 0/0 1 Light1 #") != std::string::npos, "light line: " + spot);
    ed.execute(S + "*LIGHT1*TYPE SET LOCAL");
    require(ed.execute(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA").find("EXPONENT") == std::string::npos, "a local light does not");
}

}  // namespace

int main() {
    int failures = 0;
    const std::vector<std::pair<const char*, void (*)()>> tests = {
        {"container_position", test_container_position},   {"director_numbers", test_director_numbers}, {"director_events", test_director_events},
        {"action_old_and_new_style", test_action_old_and_new_style}, {"camera", test_camera},       {"object_data", test_object_data},
        {"numbers_route_back", test_numbers_route_back},   {"open_tree", test_open_tree},             {"times_and_conversion", test_times_and_conversion},
        {"move_and_scale", test_move_and_scale},           {"search", test_search},                             {"expert_group", test_expert_group},     {"light_types", test_light_types}};
    for (const auto& [name, fn] : tests) {
        try {
            fn();
            std::cout << "ok   " << name << "\n";
        } catch (const std::exception& e) {
            ++failures;
            std::cout << "FAIL " << name << ": " << e.what() << "\n";
        }
    }
    std::cout << (failures ? "stage_data_tests: FAILED\n" : "stage_data_tests: all passed\n");
    return failures ? 1 : 0;
}
