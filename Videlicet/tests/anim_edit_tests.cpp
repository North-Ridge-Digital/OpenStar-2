// Phase A5 tests: animation channels and keys of the scene editor (src/scene_edit/anim_ops.cpp, pos_rebuild.cpp). Every expectation is derived from the viz.exe function
// named next to it (docs/ARTIST_ANIMATION.md), by hand, not from the editor's own output.
#include "videlicet/scene_edit.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <numbers>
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
template <class A, class B>
void require_eq(const A& a, const B& b, const std::string& what) {
    if (!(a == b)) {
        std::ostringstream s;
        s << what << ": got " << a << ", expected " << b;
        throw std::runtime_error(s.str());
    }
}
void require_near(double a, double b, double tolerance, const std::string& what) {
    if (!(std::fabs(a - b) <= tolerance)) {
        std::ostringstream s;
        s.precision(10);
        s << what << ": got " << a << ", expected " << b << " (+- " << tolerance << ")";
        throw std::runtime_error(s.str());
    }
}
void require_error(SceneEditor& ed, const std::string& line, const std::string& text, bool unreconstructed = false) {
    try {
        ed.execute(line);
    } catch (const Unreconstructed& e) {
        require(unreconstructed, "unexpected Unreconstructed for `" + line + "`: " + e.what());
        require(std::string(e.what()).find(text) != std::string::npos, "error text of `" + line + "` is `" + e.what() + "`, expected to contain `" + text + "`");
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
const std::string kLoc = "t/unit";
const std::string S = "SCENE*t/unit";

SceneConfig hd_config() { return SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_hd.txt")); }
SceneEditor make() { return SceneEditor::new_scene(hd_config(), kLoc); }
float f32(double v) { return static_cast<float>(v); }

PluginCatalog test_catalog() {
    return [](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        PluginSchema s;
        s.name = std::string(name);
        doc::PluginParameter width, label, run, count, flag, colour;
        width.name = "Width";
        width.type = 1;
        label.name = "Label";
        label.type = 8;
        run.name = "Run";
        run.type = 6;
        count.name = "Count";
        count.type = 2;
        flag.name = "Enabled";
        flag.type = 3;
        colour.name = "Tint";
        colour.type = 4;
        if (kind == "GEOM" && name == "Rectangle") {
            s.parameters = {width, label, run};
            return s;
        }
        if (kind == "FUNCTION" && name == "Probe") {
            s.parameters = {width, label, run, count, flag, colour};
            return s;
        }
        return std::nullopt;
    };
}

const doc::ContainerDoc& first_container(const doc::SceneDoc& d) { return d.tree.roots.at(0).container; }

struct Fixture {
    SceneEditor ed = make();
    std::string c = S + "*TREE*1";
    Fixture() {
        ed.set_plugin_catalog(test_catalog());
        ed.execute(S + "*TREE ADD");
    }
    const doc::ContainerDoc& container() { return doc_.emplace(ed.document()), first_container(*doc_); }
    std::optional<doc::SceneDoc> doc_;
};

// ---- Pos: the retiming of rebuild_frame_values 00426C10 -------------------------------------------------------------------------------------

void test_pos_keys() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string P = f.c + "*ANIMATION*TRANSFORMATION*POSITION*POSITION";
    // add_and_setup_keyframe 00423D50 after AN_KEY_POS::AN_KEY_POS 0044D280: value 0, `locked` = default_path_animation_speed (0 in the unit's VIZ.cfg), handle weights 0.5,
    // speed handle weights 0.3, all modes 0 (path_animation_path = 1 keeps SMOOTH)
    require_eq(ed.execute(P + " ADD 0"), std::string("#1"), "ADD answers #<key>");
    {
        const auto k = first_container(ed.document()).transformation.position.animation->channels[0].keys.at(0);
        require(!k.locked && !k.use_speed_handle, "new Pos key: unlocked, no speed handle");
        require(k.handle.left_weight == 0.5f && k.handle.right_weight == 0.5f && k.handle.left_mode == 0 && k.handle.right_mode == 0 && k.handle.lock_mode == 0, "AN_KEY_POS handle defaults");
        require(k.speed_handle.left_weight == f32(0.30000001) && k.speed_handle.right_weight == f32(0.30000001) && k.speed_handle.left_mode == 0, "speed handle defaults");
        require_eq(k.value[0], 0.0f, "value");
    }
    ed.execute(P + " ADD 0.3");
    ed.execute(P + " ADD 2");
    ed.execute(P + "*KEY*1*VALUE SET 0 0 0");
    ed.execute(P + "*KEY*2*VALUE SET 25 0 0");
    ed.execute(P + "*KEY*3*VALUE SET 100 0 0");
    // three collinear positions, one movement run [0, 2]: the interior key is unlocked and not near an end, so rebuild_frame_values puts it where the path length says: with
    // the linear speed handles of keys that are neither locked nor speed keys the time runs linearly with the distance, 25 of 100 -> 0.5 of 2.0 seconds
    const auto channel = [&] { return first_container(ed.document()).transformation.position.animation->channels[0]; };
    require_near(channel().keys[1].time, 0.5, 1e-5, "unlocked interior key retimed to its distance fraction");
    require_eq(channel().keys[0].time, 0.0f, "first key stays");
    require_eq(channel().keys[2].time, 2.0f, "last key stays");
    // a locked key keeps its time, and is a node of the speed curve; unlocking it retimes it again
    ed.execute(P + "*KEY*2*LOCK SET 1");
    ed.execute(P + "*KEY*2*TIME SET 0.3");
    require_near(channel().keys[1].time, 0.3, 1e-6, "locked key keeps the time it was given");
    require_eq(ed.execute(P + "*KEY*2*LOCK GET"), std::string("1"), "LOCK GET");
    ed.execute(P + "*KEY*2*LOCK SET 0");
    require_near(channel().keys[1].time, 0.5, 1e-5, "unlocked again: retimed");
    // key values and data answers (AN_KEY_POS::command 0044D5B0: "%f %f %f", "%f " for X / Y / Z, DATA GET)
    require_eq(ed.execute(P + "*KEY*2*VALUE GET"), std::string("25.000000 0.000000 0.000000"), "VALUE GET");
    ed.execute(P + "*KEY*2*NAME SET mid");
    require_eq(ed.execute(P + "*KEY*$mid*NAME GET"), std::string("mid"), "keys are found by $name");
    require_eq(ed.execute(P + "*KEY*2*DATA GET").substr(0, 38), std::string("KEYFRAME POSITION {mid} 0.500000 25.00"), "DATA GET starts with the name and the time");
    ed.execute(P + "*KEY*2*VALUE*Y SET 5");
    require_eq(ed.execute(P + "*KEY*2*VALUE*Y GET"), std::string("5.000000 "), "VALUE*Y GET has a trailing blank");
    require_error(ed, P + "*KEY*2*VALUE SET 1 2", "KEYFRAME POSITION needs x, y and z as parameters");
    ed.execute(P + "*KEY*2*VALUE*Y SET 0");  // back on the line: the retiming gives 0.5 again
    // the saved file keeps the retimed time (the Save of the keys writes the member the rebuild changed)
    const auto parsed = scene_save::parse_scene(ed.payload());
    require_near(first_container(parsed).transformation.position.animation->channels[0].keys[1].time, channel().keys[1].time, 0.0, "payload round trip");
    // CHANGE_INTERPOLATE AUTO_VELOCITY / MANUAL_VELOCITY lock or unlock every key (AN_CHANNEL_POS::command 00425BC0)
    ed.execute(P + " CHANGE_INTERPOLATE MANUAL_VELOCITY");
    require(static_cast<bool>(channel().keys[0].locked) && static_cast<bool>(channel().keys[1].locked) && static_cast<bool>(channel().keys[2].locked), "MANUAL_VELOCITY locks every key");
    ed.execute(P + " ADD 3");
    require(static_cast<bool>(channel().keys[3].locked), "the new default of the channel is locked");
    ed.execute(P + " CHANGE_INTERPOLATE AUTO_VELOCITY");
    require(!static_cast<bool>(channel().keys[3].locked), "AUTO_VELOCITY unlocks");
    ed.execute(P + " CHANGE_INTERPOLATE LINEAR");
    require(channel().keys[1].handle.left_mode == 1 && channel().keys[1].handle.right_mode == 1, "LINEAR sets both modes of every handle");
    ed.execute(P + " ADD 4");
    require(channel().keys[4].handle.left_mode == 1, "a new key takes the default interpolation of the channel");
    ed.execute(P + " CHANGE_INTERPOLATE F_L_LINEAR");
    require(channel().keys[0].handle.left_mode == 1 && channel().keys[0].handle.right_mode == 1 && channel().keys[4].handle.left_mode == 1 && channel().keys[2].handle.left_mode == 0,
            "F_L_LINEAR: the end keys linear, the others smooth");
    require_error(ed, P + " CHANGE_INTERPOLATE BOGUS", "needs SMOOTH, LINEAR, AUTO_VELOCITY or MANUAL_VELOCITY");
    // closing the path: the last key becomes a copy of the first (set_closed 004254B0 adds a key at the old last time)
    ed.execute(P + "*CLOSE_PATH SET 1");
    require_eq(ed.execute(P + "*CLOSE_PATH GET"), std::string("1"), "CLOSE_PATH GET");
    require(static_cast<bool>(channel().closed), "closed flag");
    // a locked key is a node of the run's speed curve: the keys in between are retimed along the curve through it. Four collinear keys over 3 s (x 0, 25, 50, 100), the
    // second locked at 0.3 s: the speed curve runs (0, 0) - (0.1, 0.25) - (1, 1) with linear segments, so the key at 50 (distance 0.5) goes to 0.1 + (0.25 / 0.75) * 0.9 = 0.4
    // of the run = 1.2 s (without the node it would stay on the straight line at 1.5 s)
    {
        Fixture g;
        g.ed.execute(g.c + "*ANIMATION CREATE");
        const std::string Q = g.c + "*ANIMATION*TRANSFORMATION*POSITION*POSITION";
        for (const char* t : {"0", "1", "2", "3"}) g.ed.execute(Q + " ADD " + t);
        const char* xs[] = {"0", "25", "50", "100"};
        for (int i = 0; i < 4; ++i) g.ed.execute(Q + "*KEY*" + std::to_string(i + 1) + "*VALUE SET " + xs[i] + " 0 0");
        g.ed.execute(Q + "*KEY*2*LOCK SET 1");
        g.ed.execute(Q + "*KEY*2*TIME SET 0.3");
        const auto keys = first_container(g.ed.document()).transformation.position.animation->channels[0].keys;
        require_near(keys[1].time, 0.3, 1e-6, "locked key keeps its time");
        require_near(keys[2].time, 1.2, 1e-4, "the key after a locked one is retimed along the speed curve through it");
    }
}

// ---- Bezier handles ----------------------------------------------------------------------------------------------------------------------

void test_bezier_handle() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string A = f.c + "*ANIMATION*ALPHA*ALPHA";
    ed.execute(A + " ADD 0");
    const std::string H = A + "*KEY*1*HANDLE*";
    const auto handle = [&] { return first_container(ed.document()).alpha->object.animation->channels[0].keys.at(0).handle; };
    // BEZIER_HANDLE::convert_data_to_string 0053DF60 of AN_KEY_FLOAT::AN_KEY_FLOAT 0041F9B0: weights 0.3f, "%f" of weight * 100.0 (a double) is 30.000001
    require_eq(ed.execute(H + "DATA GET"), std::string("SMOOTH 0.000000 30.000001 SMOOTH 0.000000 30.000001 LOCKED "), "DATA GET of a new handle");
    // LEFT_BIAS is typed in degrees: angle = float(atof * lfData[2]); a LOCKED handle (lock_mode 0) mirrors with the negated angle
    ed.execute(H + "LEFT_BIAS SET 90");
    require_eq(handle().left_angle, 1.57079637f, "90 degrees as a float");
    require_eq(handle().right_angle, -1.57079637f, "LOCKED: the right angle follows negated");
    require_eq(ed.execute(H + "LEFT_BIAS GET"), std::string("90.000000"), "LEFT_BIAS GET");
    // weights: percent, limited to 10.0 (set_left_weight 0044D130), mirrored while LOCKED
    ed.execute(H + "LEFT_WEIGHT SET 50");
    require(handle().left_weight == 0.5f && handle().right_weight == 0.5f, "LEFT_WEIGHT 50 percent");
    ed.execute(H + "LEFT_WEIGHT SET 5000");
    require(handle().left_weight == 10.0f && handle().right_weight == 10.0f, "weight limit 10.0");
    require_error(ed, H + "LEFT_WEIGHT SET -1", "LEFT_WEIGHT must be higher than 0.0");
    require_error(ed, H + "RIGHT_WEIGHT SET -1", "RIGHT_WEIGHT must be higher than 0.0");
    // modes
    ed.execute(H + "LEFT_MODE SET LINEAR");
    require(handle().left_mode == 1 && handle().right_mode == 1, "LOCKED: both modes");
    require_error(ed, H + "LEFT_MODE SET JUMP", "LEFT_MODE must be SMOOTH or LINEAR");
    // SINGLE: the sides are independent
    ed.execute(H + "LOCK_MODE SET SINGLE");
    ed.execute(H + "RIGHT_BIAS SET 30");
    require_eq(handle().right_angle, f32(30.0 * (std::numbers::pi / 180.0)), "RIGHT_BIAS");
    require_eq(handle().left_angle, 1.57079637f, "SINGLE: the left angle is untouched");
    ed.execute(H + "RIGHT_MODE SET SMOOTH");
    require(handle().right_mode == 0 && handle().left_mode == 1, "SINGLE: only the right mode");
    ed.execute(H + "LOCK_MODE SET LOCKED");
    ed.execute(H + "RIGHT_MODE SET JUMP");
    require(handle().right_mode == 2 && handle().lock_mode == 1, "JUMP is a right mode and makes the handle SINGLE");
    require_eq(ed.execute(H + "RIGHT_MODE GET"), std::string("JUMP"), "RIGHT_MODE GET");
    // MIRROR copies the left side onto the right one (same angle), LOCKED with the negated angle
    ed.execute(H + "LOCK_MODE SET MIRROR");
    require(handle().right_angle == handle().left_angle && handle().right_mode == handle().left_mode && handle().right_weight == handle().left_weight && handle().lock_mode == 2, "MIRROR");
    ed.execute(H + "LOCK_MODE SET LOCKED");
    require(handle().right_angle == -handle().left_angle && handle().lock_mode == 0, "LOCKED");
    require_error(ed, H + "LOCK_MODE SET FOO", "LOCK_MODE must be SMOOTH, LINEAR or SINGLE");
    // GET LOCK_MODE switches on right_mode (0053EAE4 `mov edi, [edi+14h]`): 1 -> SINGLE
    require_eq(ed.execute(H + "LOCK_MODE GET"), std::string("SINGLE"), "LOCK_MODE GET answers from right_mode");
    // an unknown handle location is silently ignored (BEZIER_HANDLE::command returns 0 without a message)
    ed.execute(H + "NOTHING SET 1");
}

// ---- the other channel kinds ------------------------------------------------------------------------------------------------------------

void test_other_kinds() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*MATERIAL SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const auto cont = [&]() { return ed.document().tree.roots.at(0).container; };
    // Rotate: AN_CHANNEL_ROTATE::command ADD 00429020: rotation = current_value (0), interpolation = default_key_rotate_interpolation (AXIS)
    const std::string R = f.c + "*ANIMATION*TRANSFORMATION*ROTATION*ROTATION";
    ed.execute(R + " ADD 0");
    ed.execute(R + " ADD 1");
    require_eq(cont().transformation.rotation.animation->channels[0].keys[0].interpolation, 0u, "AXIS by default");
    ed.execute(R + "*KEY*1*VALUE SET 10 20 30");
    ed.execute(R + "*KEY*1*VALUE*Y SET 25");
    require_eq(ed.execute(R + "*KEY*1*VALUE GET"), std::string("10.000000 25.000000 30.000000"), "rotation VALUE GET");
    ed.execute(R + "*KEY*1*SPIN SET 2");
    ed.execute(R + "*KEY*2*INTERPOLATION SET QUATERNION");
    require(cont().transformation.rotation.animation->channels[0].keys[0].extra_spins == 2 && cont().transformation.rotation.animation->channels[0].keys[1].interpolation == 1, "SPIN, INTERPOLATION");
    require_error(ed, R + "*KEY*2*INTERPOLATION SET BOGUS", "Command SET need AXIS or QUATERNION as parameter");
    require_error(ed, R + "*KEY*1*VALUE SET 1 2", "KEYFRAME ROTATION needs x, y and z as parameters");
    ed.execute(R + " CHANGE_INTERPOLATE QUATERNION");
    ed.execute(R + " ADD 2");
    require(cont().transformation.rotation.animation->channels[0].keys[0].interpolation == 1 && cont().transformation.rotation.animation->channels[0].keys[2].interpolation == 1,
            "CHANGE_INTERPOLATE sets every key and the default of the next ADD");
    require_error(ed, R + " CHANGE_INTERPOLATE SMOOTH", "needs QUATERNION or AXIS as parameter");
    // Scale: AN_KEY_SCALE::AN_KEY_SCALE 0042A8D0 scale 1 1 1; LOCK is a member of the key
    const std::string Sc = f.c + "*ANIMATION*TRANSFORMATION*SCALING*SCALING";
    ed.execute(Sc + " ADD 0");
    {
        const auto k = cont().transformation.scaling.animation->channels[0].keys[0];
        require(k.scale.x == 1.0f && k.scale.y == 1.0f && k.scale.z == 1.0f && k.scale.locking == 0, "new scale key");
    }
    ed.execute(Sc + "*KEY*1*VALUE SET 2 3 4");
    ed.execute(Sc + "*KEY*1*LOCK SET 1");
    require_eq(ed.execute(Sc + "*KEY*1*DATA GET"), std::string("KEYFRAME SCALING {} 0.000000 2.000000 3.000000 4.000000 1 "), "scale DATA GET");
    // Color (AN_MATERIAL ambient): Color::command SET with three fields keeps the alpha, with four sets it
    const std::string Co = f.c + "*ANIMATION*MATERIAL*AMBIENT";
    ed.execute(Co + " ADD 0");
    {
        const auto k = std::get<doc::MaterialDoc>(cont().material).animation->channels[0].keys[0];
        require(k.value[3] == 1.0f && k.value[0] == 0.0f, "new colour key is 0 0 0 1");
    }
    ed.execute(Co + "*KEY*1*VALUE SET 0.5 0.25 0.125");
    ed.execute(Co + "*KEY*1*VALUE SET 1 1 1 0.5");
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET"), std::string("1.000000 1.000000 1.000000 0.500000"), "colour VALUE GET");
    ed.execute(Co + "*KEY*1*VALUE SET 0.5 0.25 0.125");
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET"), std::string("0.500000 0.250000 0.125000 0.500000"), "three fields keep the alpha");
    require_error(ed, Co + "*KEY*1*VALUE SET 1 2", "SET/SET_RGB needs three floats");
    require_error(ed, Co + "*KEY*1*VALUE SET_HSV 1 1", "SET_HSV needs three floats");  // A5b: HSV is reconstructed (anim_update_tests)
    // Flag (the container's visibility channel) and the channel level KEY VALUE <time> <value> (AN_CHANNEL_FLAG::command 0041F2B0 -> Set_key_value 0041E870)
    const std::string V = f.c + "*ANIMATION*VISIBLE";
    ed.execute(V + " ADD 0");
    ed.execute(V + " ADD 1");
    ed.execute(V + "*KEY*1*VALUE SET 1");
    ed.execute(V + "*KEY VALUE 1 1");
    require_eq(ed.execute(V + "*KEY*2*VALUE GET"), std::string("1"), "KEY VALUE <time> <value>");
    require_error(ed, V + "*KEY VALUE 1", "KEY VALUE needs TIME and VALUE as arguments");
    require_error(ed, V + "*KEY UPDATE 1", "KEY UPDATE needs TIME and VALUE as arguments");  // A5b: KEY UPDATE is reconstructed (anim_update_tests)
    // Int / Flag / Colour plugin parameter channels follow the parameter types (AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 004422C0: 2 int, 3 flag, 4 colour)
    ed.execute(f.c + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string F = f.c + "*ANIMATION*FUNCTION*Probe";
    ed.execute(F + "*Enabled ADD 0");
    ed.execute(F + "*Tint ADD 0");
    ed.execute(F + "*Tint*KEY*1*VALUE SET 1 0 0");
    const auto container_copy = cont();
    const auto& channels = container_copy.function->plugins[0].animation->channels;
    require(channels.size() == 2 && channels[0].name == "Enabled" && channels[0].channel.kind == doc::ChannelKind::Flag && channels[1].name == "Tint" && channels[1].channel.kind == doc::ChannelKind::Color,
            "flag and colour parameter channels in parameter order");
    // the channel header and OBJECT_TYPE / DATA GET (AN_CHANNEL_*::command)
    require_eq(ed.execute(Sc + "*OBJECT_TYPE GET"), std::string("AN_CHANNEL_SCALE"), "OBJECT_TYPE GET of the channel");
    require_eq(ed.execute(Sc + "*KEY*1*OBJECT_TYPE GET"), std::string("AN_KEY_SCALE"), "OBJECT_TYPE GET of the key");
    ed.execute(Sc + "*SWING SET 1");
    ed.execute(Sc + "*LOOP_COUNTER SET 7");
    require_eq(ed.execute(Sc + "*DATA GET"), std::string("CHANNEL SCALING 1 0 7 "), "channel DATA GET");
}

// ---- key list behaviour -------------------------------------------------------------------------------------------------------------------

void test_key_list() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*WINDOW_MASK SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string X = f.c + "*ANIMATION*WINDOW_MASK*XPOS";
    const auto keys = [&] { return first_container(ed.document()).window_mask->object.animation->channels[0].keys; };
    ed.execute(X + " ADD 1");
    ed.execute(X + " ADD 2");
    ed.execute(X + "*KEY*1*VALUE SET 10");
    ed.execute(X + "*KEY*2*VALUE SET 20");
    // list_iter::sort with sort_channel_sort_function 00416CA0: the key that is set to a time is inserted in front of every key of that time (the walk back goes on while
    // the comparison result is >= 0), so two keys of equal time end up in reverse order
    ed.execute(X + "*KEY*2*TIME SET 1");
    require(keys().size() == 2 && keys()[0].value[0] == 20.0f && keys()[1].value[0] == 10.0f, "equal times: the moved key goes first");
    // Add_key merges a key within 0.0099999998 s (even an existing one)
    ed.execute(X + " ADD 1.005");
    require_eq(keys().size(), std::size_t(2), "ADD within 0.01 s reuses the key");
    // TIME MOVE / ADD: relative, clamped at 0
    ed.execute(X + "*KEY*1*TIME MOVE -5");
    require_eq(keys()[0].time, 0.0f, "TIME MOVE is clamped at zero");
    ed.execute(X + "*KEY*1*TIME ADD 0.5");
    require_eq(keys()[0].time, 0.5f, "TIME ADD");
    // KEY DELETE <time> and KEY*<n> DELETE
    ed.execute(X + " ADD 4");
    ed.execute(X + "*KEY DELETE 4");
    require_eq(keys().size(), std::size_t(2), "KEY DELETE <time>");
    require_error(ed, X + "*KEY DELETE", "KEY DELETE needs TIME as argument");
    require_error(ed, X + "*KEY*9 DELETE", "invalid location");
    require_error(ed, X + "*KEY*$none*VALUE GET", "Invalid KEY location");
    require_eq(ed.execute(X + "*KEY GET_ID 1"), std::string("#2"), "GET_ID");
    // Move_key of AN_CHANNEL_FLOAT 00420570: keys near the start, near the end or between them move by the offset, but never in front of the key before them
    ed.execute(X + "*KEY DELETE 0.5");
    ed.execute(X + "*KEY DELETE 1");
    for (const char* t : {"1", "2", "3"}) ed.execute(X + " ADD " + t);
    ed.execute(X + "*KEY MOVE 2 3 1");
    require(keys().size() == 3 && keys()[0].time == 1.0f && keys()[1].time == 3.0f && keys()[2].time == 4.0f, "Move_key");
    // Scale_key (Float): (t - origin) * factor + origin for the keys in [start, end]
    ed.execute(X + "*KEY SCALE 1 4 0 2");
    require(keys()[0].time == 2.0f && keys()[1].time == 6.0f && keys()[2].time == 8.0f, "Scale_key");
    require_error(ed, X + "*KEY SCALE 1 4 0 0.001", "Factor must be higher than 0.01");
    require_error(ed, X + "*KEY MOVE 1 2", "MOVE needs start, end and the offset as parameter");
    // three keys of one time: every pass of the insertion sort puts a key in front of all earlier keys of that time ([20,10,30@1] -> [10,20,30] -> [30,10,20])
    const std::string Y = f.c + "*ANIMATION*WINDOW_MASK*YPOS";
    const auto ykeys = [&] { return first_container(ed.document()).window_mask->object.animation->channels[1].keys; };
    ed.execute(Y + " ADD 1");
    ed.execute(Y + " ADD 2");
    ed.execute(Y + " ADD 3");
    ed.execute(Y + "*KEY*1*VALUE SET 10");
    ed.execute(Y + "*KEY*2*VALUE SET 20");
    ed.execute(Y + "*KEY*3*VALUE SET 30");
    ed.execute(Y + "*KEY*2*TIME SET 1");  // [20@1, 10@1, 30@3]
    ed.execute(Y + "*KEY*3*TIME SET 1");
    require(ykeys().size() == 3 && ykeys()[0].value[0] == 30.0f && ykeys()[1].value[0] == 10.0f && ykeys()[2].value[0] == 20.0f, "three keys of equal time: the insertion sort moves each in front of the equal ones before it");
}

// ---- stage actions ------------------------------------------------------------------------------------------------------------------------

void test_action_keys() {
    auto ed = make();
    const std::string D = S + "*STAGE*DIRECTOR*Default";
    ed.execute(D + "*ACTION ADD act1");
    const std::string A = D + "*ACTION*act1";
    require_eq(ed.execute(A + " ADD 1.5"), std::string("#1"), "AN_CHANNEL_ACTION::command ADD answers #<key>");
    ed.execute(A + "*KEY*1*VALUE SET go;stop");
    ed.execute(A + "*KEY*1*MODE SET TASK");
    ed.execute(A + "*KEY*1*DIRECTION SET REVERSE");
    ed.execute(A + "*KEY*1*USE_COUNTDOWN SET 1");
    ed.execute(A + "*KEY*1*COUNTDOWN SET 3");
    require_eq(ed.execute(A + "*KEY*1*DATA GET"), std::string("KEYFRAME ACTION {} 1.500000 {go;stop} TASK REVERSE 1 3"), "AN_KEY_ACTION::command DATA GET");
    const auto key = ed.document().stage.directors[0].actions.at(0).events.keys.at(0);
    require(key.text == "go;stop" && key.mode == 1 && key.direction == 2 && key.use_count_down && key.count_down_value == 3, "key members");
    require_error(ed, A + "*KEY*1*MODE SET BOGUS", "Command SET needs COMMAND or TASK as arguments");
    require_error(ed, A + "*KEY*1*DIRECTION SET SIDEWAYS", "Command SET needs BOTH, NORMAL or REVERSE as arguments");
    ed.execute(A + "*NAME SET renamed");
    require_eq(ed.document().stage.directors[0].actions.at(0).name, std::string("renamed"), "AN_ACTION NAME SET");
    require_eq(ed.execute(D + "*ACTION*renamed*OBJECT_TYPE GET"), std::string("AN_ACTION"), "OBJECT_TYPE GET");
    // the action's events survive the writer
    const auto parsed = scene_save::parse_scene(ed.payload());
    require(parsed.stage.directors[0].actions.at(0).events.keys.size() == 1, "payload keeps the action key");
}

// ---- cameras and lights ---------------------------------------------------------------------------------------------------------------

void test_camera_light_animation() {
    auto ed = make();
    // Rendercamera::command 00624EB0: `ANIMATION UPDATE|COPY|MOVE` calls Create_animation first (AN_CAMERA, and AN_STAGE::add_object gives the camera the first director), the
    // command itself then fails in AN_BASE::_command ("invalid location")
    const std::string C = S + "*CAMERA1";
    require_eq(ed.execute(C + "*ANIMATION*PAN GET"), std::string(" "), "no animation: a blank");
    ed.execute(C + "*ANIMATION UPDATE");  // the engine answers "invalid location" after creating the animation (AN_BASE::_command); here the creation is kept and nothing is answered
    {
        const auto cam = ed.document().cameras.at(0);
        require(cam.animation && cam.animation->channels.size() == 11 && cam.director && *cam.director == "Default", "animation and director created");
        require(cam.animation->channels[0].kind == doc::ChannelKind::Pos && cam.animation->channels[1].kind == doc::ChannelKind::Float, "AN_CAMERA channel kinds");
    }
    ed.execute(C + "*ANIMATION*PAN ADD 0");
    ed.execute(C + "*ANIMATION*PAN ADD 2");
    ed.execute(C + "*ANIMATION*PAN*KEY*2*VALUE SET 45");
    ed.execute(C + "*ANIMATION*POSITION ADD 0");
    ed.execute(C + "*ANIMATION*POSITION ADD 1");
    ed.execute(C + "*ANIMATION*POSITION*KEY*2*VALUE SET 100 0 0");
    {
        const auto cam = ed.document().cameras.at(0);
        require(cam.animation->channels[1].keys.size() == 2 && cam.animation->channels[1].keys[1].value[0] == 45.0f, "pan keys");
        require(cam.animation->channels[0].keys.size() == 2 && cam.animation->channels[0].keys[1].value[0] == 100.0f, "position keys");
    }
    // group wide key commands (AN_BASE::_command): MOVE moves the keys of every channel
    ed.execute(C + "*ANIMATION*KEY MOVE 2 2 1");
    require(ed.document().cameras.at(0).animation->channels[1].keys[1].time == 3.0f, "KEY MOVE on the group");
    // Cleanup of every channel (AN_BASE::_command KEY CLEANUP -> the Cleanup of each kind, Float 004207C0): the first key equal to the second goes, a middle key equal to both
    // neighbours goes, the last equal to its predecessor goes
    for (const char* t : {"3", "4", "5", "6", "7"}) ed.execute(C + "*ANIMATION*TILT ADD " + t);
    for (int i = 1; i <= 5; ++i) ed.execute(C + "*ANIMATION*TILT*KEY*" + std::to_string(i) + "*VALUE SET " + (i == 5 ? "9" : "5"));
    ed.execute(C + "*ANIMATION*KEY CLEANUP");
    {
        const auto tilt = ed.document().cameras.at(0).animation->channels[2].keys;
        // [5 5 5 5 9]: the first equals the second (removed), again (removed), again (removed) -> [5 9]
        require(tilt.size() == 2 && tilt[0].value[0] == 5.0f && tilt[1].value[0] == 9.0f && tilt[0].time == 6.0f, "Cleanup removes the leading duplicates: " + std::to_string(tilt.size()) + " keys, first " + std::to_string(tilt[0].value[0]) + " @ " + std::to_string(tilt[0].time) + ", second " + std::to_string(tilt.back().value[0]));
    }
    // lights: LIGHT::command 005D97F0, channel names of AN_LIGHT::command 00453CD0, Delete_animation 005D8640
    const std::string L = S + "*LIGHT1";
    ed.execute(L + "*ANIMATION CREATE");
    require(ed.document().lights.at(0).animation && ed.document().lights.at(0).animation->channels.size() == 8 && ed.document().lights.at(0).director, "light animation");
    ed.execute(L + "*ANIMATION*COLOR ADD 0");
    require(ed.document().lights.at(0).animation->channels[6].kind == doc::ChannelKind::Color && ed.document().lights.at(0).animation->channels[6].keys.size() == 1, "COLOR is channel 6");
    ed.execute(L + "*ANIMATION DELETE");
    require(!ed.document().lights.at(0).animation && !ed.document().lights.at(0).director, "ANIMATION DELETE removes the animation and the director");
    require_error(ed, C + "*ANIMATION*NOTHING ADD 0", "invalid loation");
    // container: ANIMATION DELETE is CONTAINER::Delete_animation 00577050
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1*ANIMATION CREATE");
    require(ed.document().tree.roots[0].container.animation && ed.document().tree.roots[0].container.director, "container animation");
    ed.execute(S + "*TREE*1*ANIMATION DELETE");
    const auto cont = first_container(ed.document());
    require(!cont.animation && !cont.director && !cont.transformation.position.animation && !cont.transformation.rotation.animation && !cont.transformation.scaling.animation, "everything removed");
}

// ---- geometry plugin parameters and the groups' channel names ------------------------------------------------------------------------------

void test_geometry_and_groups() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*GEOM SET BUILT_IN*GEOM*Rectangle");
    ed.execute(f.c + "*EXPERT SET");
    ed.execute(f.c + "*KEY SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    // AN_CONTAINER::command GEOMETRY -> AN_GEOMETRY::command 00446350 -> AN_GEOM_PLUGIN::command 00443E10: the channel named like the parameter
    const std::string G = f.c + "*ANIMATION*GEOMETRY*Width";
    ed.execute(G + " ADD 0");
    ed.execute(G + " ADD 1");
    ed.execute(G + "*KEY*2*VALUE SET 3");
    {
        const auto geo = std::get<doc::GeometryDoc>(first_container(ed.document()).geometry->object);
        require(geo.animation.has_value(), "geometry animation exists");
        require(geo.animation->plugin.has_value(), "geometry plugin animation exists");
        require_eq(geo.animation->plugin->channels.size(), std::size_t(1), "geometry parameter channels");
        require_eq(geo.animation->plugin->channels[0].name, std::string("Width"), "geometry parameter name");
        require_eq(geo.animation->plugin->channels[0].channel.keys.size(), std::size_t(2), "geometry parameter keys");
    }
    const auto parsed = scene_save::parse_scene(ed.payload());
    require(std::get<doc::GeometryDoc>(first_container(parsed).geometry->object).animation.has_value(), "payload keeps the geometry animation (Get_animation_end != 0)");
    require_error(ed, f.c + "*ANIMATION*GEOMETRY*Label ADD 0", "Invalid location FUNCTION", false);  // a text parameter has no channel (the engine walks off the list; here an error)
    // channel names of the groups (get_channel_by_index order = Save order)
    ed.execute(f.c + "*ANIMATION*EXPERT*BACKSIDE ADD 0");
    ed.execute(f.c + "*ANIMATION*KEY*ALPHA ADD 0");
    const auto cont = first_container(ed.document());
    require(cont.expert->object.animation->channels[2].keys.size() == 1 && cont.key->object.animation->channels[3].keys.size() == 1, "EXPERT*BACKSIDE is channel 2, KEY*ALPHA channel 3");
    require(cont.expert->object.animation->channels[2].kind == doc::ChannelKind::Flag && cont.key->object.animation->channels[3].kind == doc::ChannelKind::Float, "kinds");
    require_error(ed, f.c + "*ANIMATION*TEXTURE*POSITION_X ADD 0", "Invalid location TEXTURE");
}

// ---- the generator reproduces what the commands built ---------------------------------------------------------------------------------------

void test_generator_round_trip() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*MATERIAL SET");
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string P = f.c + "*ANIMATION*TRANSFORMATION*POSITION*POSITION";
    for (const char* t : {"0", "0.5", "0.9", "1.5", "3"}) ed.execute(P + " ADD " + t);
    ed.execute(P + "*KEY*3*LOCK SET 1");
    ed.execute(P + "*KEY*3*TIME SET 0.505");  // a pair closer than 0.01 s (Add_key would merge it)
    ed.execute(P + "*KEY*1*VALUE SET 0 0 0");
    ed.execute(P + "*KEY*2*VALUE SET 10 5 0");
    ed.execute(P + "*KEY*3*VALUE SET 10 5 0");
    ed.execute(P + "*KEY*4*VALUE SET 30 -5 2");
    ed.execute(P + "*KEY*5*VALUE SET 60 0 0");
    ed.execute(P + "*KEY*2*NAME SET corner");
    ed.execute(P + "*KEY*4*HANDLE*LEFT_BIAS SET 20");
    ed.execute(P + "*KEY*4*HANDLE*LOCK_MODE SET SINGLE");
    ed.execute(P + "*KEY*4*HANDLE*RIGHT_WEIGHT SET 80");
    ed.execute(P + "*KEY*5*USE_SPEED_HANDLE SET 1");
    ed.execute(P + "*KEY*5*SPEED_HANDLE*LEFT_BIAS SET 10");
    ed.execute(P + "*KEY*5*LOCK SET 1");
    const std::string R = f.c + "*ANIMATION*TRANSFORMATION*ROTATION*ROTATION";
    ed.execute(R + " ADD 0");
    ed.execute(R + " ADD 2");
    ed.execute(R + "*KEY*2*VALUE SET 0 90 0");
    ed.execute(R + "*KEY*2*SPIN SET 1");
    ed.execute(R + "*KEY*2*INTERPOLATION SET QUATERNION");
    ed.execute(R + "*KEY*2*HANDLE*RIGHT_MODE SET LINEAR");
    const std::string Sc = f.c + "*ANIMATION*TRANSFORMATION*SCALING*SCALING";
    ed.execute(Sc + " ADD 0");
    ed.execute(Sc + " ADD 1");
    ed.execute(Sc + "*KEY*2*VALUE SET 2 2 2");
    ed.execute(Sc + "*KEY*2*LOCK SET 3");
    const std::string Co = f.c + "*ANIMATION*MATERIAL*DIFFUSE";
    ed.execute(Co + " ADD 0");
    ed.execute(Co + " ADD 1");
    ed.execute(Co + "*KEY*2*VALUE SET 0.25 0.5 0.75 0.5");
    ed.execute(f.c + "*ANIMATION*ALPHA*ALPHA ADD 0");
    ed.execute(f.c + "*ANIMATION*ALPHA*ALPHA ADD 1");
    ed.execute(f.c + "*ANIMATION*ALPHA*ALPHA*KEY*2*VALUE SET 100");
    ed.execute(f.c + "*ANIMATION*ALPHA*ALPHA*KEY*2*HANDLE*LEFT_MODE SET LINEAR");
    ed.execute(f.c + "*ANIMATION*VISIBLE ADD 0");
    ed.execute(f.c + "*ANIMATION*VISIBLE ADD 1");
    ed.execute(f.c + "*ANIMATION*VISIBLE*KEY*2*VALUE SET 1");
    ed.execute(f.c + "*ANIMATION*FUNCTION*Probe*Count ADD 0");
    ed.execute(f.c + "*ANIMATION*FUNCTION*Probe*Count ADD 1");
    ed.execute(f.c + "*ANIMATION*FUNCTION*Probe*Count*KEY*2*VALUE SET 9");
    ed.execute(f.c + "*ANIMATION*FUNCTION*Probe*Tint ADD 0");
    ed.execute(f.c + "*ANIMATION*FUNCTION*Probe*Tint ADD 1");
    ed.execute(f.c + "*ANIMATION*FUNCTION*Probe*Tint*KEY*2*VALUE SET 1 0 0 1");
    ed.execute(S + "*STAGE*DIRECTOR*Default*ACTION ADD act");
    ed.execute(S + "*STAGE*DIRECTOR*Default*ACTION*act ADD 1");
    ed.execute(S + "*STAGE*DIRECTOR*Default*ACTION*act*KEY*1*VALUE SET hello");
    ed.execute(S + "*STAGE*DIRECTOR*Default*ACTION*act ADD 2");
    ed.execute(S + "*STAGE*DIRECTOR*Default*ACTION*act*KEY*2*DIRECTION SET NORMAL");
    ed.execute(f.c + "*NAME SET anim");
    const auto cfg = hd_config();
    const auto generated = generate_script(ed.document(), cfg, kLoc, test_catalog());
    for (const auto& note : generated.unreproduced) std::cout << "  unreproduced: " << note << "\n";
    require(generated.unreproduced.empty(), "the generator reproduces the animated container");
    auto replay = SceneEditor::new_scene(cfg, kLoc);
    replay.set_plugin_catalog(test_catalog());
    for (const auto& line : generated.commands) replay.execute(line);
    require(diff_documents(ed.document(), replay.document(), 8).empty(), "replay equals the original document");
    require(replay.payload() == ed.payload(), "same payload bytes");
}

}  // namespace

int main() {
    struct Group {
        const char* name;
        std::function<void()> fn;
    };
    const std::vector<Group> groups = {{"Pos keys and the retiming of rebuild_frame_values", test_pos_keys},
                                       {"Bezier handle commands", test_bezier_handle},
                                       {"Rotate / Scale / Color / Flag / Int keys", test_other_kinds},
                                       {"key list: sort, merge, delete, move, scale", test_key_list},
                                       {"action keys", test_action_keys},
                                       {"camera, light and container animation", test_camera_light_animation},
                                       {"geometry plugin channels and group channel names", test_geometry_and_groups},
                                       {"generator round trip of every channel kind", test_generator_round_trip}};
    int failed = 0, passed = 0;
    for (const auto& g : groups) {
        try {
            g.fn();
            ++passed;
            std::cout << "PASS " << g.name << "\n";
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "FAIL " << g.name << ": " << e.what() << "\n";
        }
    }
    std::cout << passed << "/" << (passed + failed) << " test groups passed\n";
    return failed == 0 ? 0 : 1;
}
