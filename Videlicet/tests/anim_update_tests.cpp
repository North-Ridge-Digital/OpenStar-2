// Phase A5b tests: KEY UPDATE (AN_CHANNEL_*::Update_key, the Update_keyframe fan out of AN_CONTAINER / AN_CAMERA), the live pose of the editors' playback, the container
// wide KEY commands and ANIMATION_KEYFRAME, Color HSV, frame / timecode time arguments (src/scene_edit/anim_update.cpp, live_pose.cpp, src/editor_live_pose.cpp).
// Every expectation is derived by hand from the decompiled function named next to it (docs/ARTIST_ANIMATION.md, "KEY UPDATE follows the engine").
#include "editor_live_pose.hpp"
#include "scene_edit/anim_update.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_edit.hpp"

#include <cmath>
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
template <class A, class B>
void require_eq(const A& a, const B& b, const std::string& what) {
    if (!(a == b)) {
        std::ostringstream s;
        s.precision(9);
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
float f32(double v) { return static_cast<float>(v); }

PluginCatalog test_catalog() {
    return [](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        if (kind == "FUNCTION" && name == "Tinted") {
            PluginSchema s;
            s.name = std::string(name);
            doc::PluginParameter tint;
            tint.name = "Tint";
            tint.type = 4;
            s.parameters = {tint};
            return s;
        }
        if (kind == "FUNCTION" && name == "Buttoned") {  // a float and a push button (evRegisterPushButton: type 6)
            PluginSchema s;
            s.name = std::string(name);
            doc::PluginParameter speed, fire;
            speed.name = "Speed";
            speed.type = 1;
            fire.name = "Fire";
            fire.type = 6;
            s.parameters = {speed, fire};
            return s;
        }
        if (kind != "FUNCTION" || name != "Probe") return std::nullopt;
        PluginSchema s;
        s.name = std::string(name);
        doc::PluginParameter width, count, flag;
        width.name = "Width";
        width.type = 1;
        count.name = "Count";
        count.type = 2;
        flag.name = "Enabled";
        flag.type = 3;
        s.parameters = {width, count, flag};
        return s;
    };
}

const doc::ContainerDoc& first_container(const doc::SceneDoc& d) { return d.tree.roots.at(0).container; }

struct Fixture {
    SceneEditor ed = SceneEditor::new_scene(hd_config(), kLoc);
    std::string c = S + "*TREE*1";
    Fixture() {
        ed.set_plugin_catalog(test_catalog());
        ed.execute(S + "*TREE ADD");
    }
    doc::ContainerDoc container() { return first_container(ed.document()); }
};

std::string times_of(const doc::AnimChannel& ch) {
    std::ostringstream s;
    s.precision(6);
    for (const auto& k : ch.keys) s << (s.str().empty() ? "" : " ") << k.time;
    return s.str();
}
std::string values_of(const doc::AnimChannel& ch) {
    std::ostringstream s;
    s.precision(6);
    for (const auto& k : ch.keys) s << (s.str().empty() ? "" : " ") << k.value[0];
    return s.str();
}

// ---- Float: AN_CHANNEL_FLOAT::Update_key 00420B70 through AN_ALPHA::Update_keyframe 00410160 (the alpha member * 100) ---------------------------------------------

void test_float_update() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const auto alpha_channel = [&] { return f.container().alpha->object.animation->channels.at(0); };
    const auto update = [&](double alpha_percent, const char* time) {
        ed.execute(f.c + "*ALPHA*ALPHA SET " + std::to_string(alpha_percent));
        ed.execute(f.c + "*ANIMATION*KEY UPDATE " + std::string(time));
    };
    // a) an empty channel: the key is created with the live value (AN_ALPHA passes alpha * 100.0), the handle modes of the channel's default interpolation (SMOOTH)
    update(50, "1.0");
    require_eq(times_of(alpha_channel()), std::string("1"), "a) one key at the time");
    require_eq(values_of(alpha_channel()), std::string("50"), "a) the live alpha in percent");
    require(alpha_channel().keys[0].handle.left_mode == 0 && alpha_channel().keys[0].handle.right_mode == 0, "a) SMOOTH handle modes");
    // the group command put a key on every channel of the container's objects: VISIBLE (CONTAINER::get_active 1), POSITION, ROTATION, SCALING (their members)
    {
        const auto c = f.container();
        require_eq(c.animation->active.keys.size(), std::size_t(1), "a) the VISIBLE flag channel got a key");
        require_eq(c.animation->active.keys[0].value[0], 1.0f, "a) active = 1");
        require_eq(c.transformation.position.animation->channels[0].keys.size(), std::size_t(1), "a) the position channel got a key");
        require_eq(c.transformation.scaling.animation->channels[0].keys[0].scale.x, 1.0f, "a) the scaling key holds the member (1)");
        require_eq(c.transformation.rotation.animation->channels[0].keys.size(), std::size_t(1), "a) the rotation channel got a key");
    }
    // b) one key of the same value: it moves to the new time (the no_elements == 1 branch comes before the time search)
    update(50, "2.0");
    require_eq(times_of(alpha_channel()), std::string("2"), "b) the single key moved");
    // c) a different value before the only key: `where` 0, no key before it: inserted before
    update(80, "1.0");
    require_eq(times_of(alpha_channel()), std::string("1 2"), "c) inserted before");
    require_eq(values_of(alpha_channel()), std::string("80 50"), "c) values");
    // d) behind the last key with the last key's value, the key before differs: appended
    update(50, "3.0");
    require_eq(times_of(alpha_channel()), std::string("1 2 3"), "d) appended");
    // e) between two keys of the value: the value is held across the time already, nothing is recorded
    update(50, "2.5");
    require_eq(times_of(alpha_channel()), std::string("1 2 3"), "e) dropped");
    // f) before the first key with its value, the key after it differs: inserted before
    update(80, "0.5");
    require_eq(times_of(alpha_channel()), std::string("0.5 1 2 3"), "f) inserted before the run");
    // g) `where` 0 on a key of the value whose successor has the value too: that key moves to the time (the run of equal values starts here now)
    update(50, "1.5");
    require_eq(times_of(alpha_channel()), std::string("0.5 1 1.5 3"), "g) the first key of the run moved");
    require_eq(values_of(alpha_channel()), std::string("80 80 50 50"), "g) values");
    // h) a different value with a key before it: the channel is evaluated at the time (AN_CHANNEL_BASE::Animate); with LINEAR interpolation 1.25 between 80 @ 1 and 50 @ 1.5 is 65:
    //    an update with 65 is dropped (|value - current_value| <= 0.00099), 66 is recorded
    ed.execute(f.c + "*ANIMATION*ALPHA*ALPHA CHANGE_INTERPOLATE LINEAR");
    update(65, "1.25");
    require_eq(times_of(alpha_channel()), std::string("0.5 1 1.5 3"), "h) the evaluated value equals the live value: dropped");
    update(66, "1.25");
    require_eq(times_of(alpha_channel()), std::string("0.5 1 1.25 1.5 3"), "h) 66 is recorded");
    require_eq(alpha_channel().keys[2].handle.left_mode, 1u, "h) the new key takes the channel's default interpolation (LINEAR after CHANGE_INTERPOLATE)");
    // i) within 0.01 s of a key: that key takes the value and the time
    update(70, "1.004");
    require_eq(times_of(alpha_channel()), std::string("0.5 1.004 1.25 1.5 3"), "i) the key within 0.01 s moved to the time");
    require_eq(values_of(alpha_channel()), std::string("80 70 66 50 50"), "i) and took the value");
    // j) behind the last key with a different value: appended (no key follows the last one, so the evaluation is not consulted)
    update(10, "4.0");
    require_eq(times_of(alpha_channel()), std::string("0.5 1.004 1.25 1.5 3 4"), "j) appended behind the last key");
    // k) the whole command is one undo step like every other command
    ed.begin_transaction("Update");
    update(5, "5.0");
    ed.end_transaction();
    require_eq(alpha_channel().keys.size(), std::size_t(7), "k) recorded");
    require(ed.undo(), "k) undo");
    require_eq(alpha_channel().keys.size(), std::size_t(6), "k) undone");
    require(ed.redo(), "k) redo");
    require_eq(alpha_channel().keys.size(), std::size_t(7), "k) redone");
}

// ---- Int / Flag: `KEY UPDATE <t> <v>` of AN_CHANNEL_FLAG::command (Update_key 0041EF70) and AN_CHANNEL_INT (004220C0) -------------------------------------------

void test_int_flag_update() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string V = f.c + "*ANIMATION*VISIBLE";
    const auto visible = [&] { return f.container().animation->active; };
    ed.execute(V + "*KEY UPDATE 1 1");
    require_eq(times_of(visible()), std::string("1"), "flag: created");
    ed.execute(V + "*KEY UPDATE 2 1");
    require_eq(times_of(visible()), std::string("2"), "flag: the single equal key moved");
    ed.execute(V + "*KEY UPDATE 1 0");
    require_eq(times_of(visible()), std::string("1 2"), "flag: inserted before");
    ed.execute(V + "*KEY UPDATE 1.5 0");
    // between 0 @ 1 and 1 @ 2: the value differs from the first key after the time (1 @ 2); the key before exists, so the channel is evaluated: AN_CHANNEL_FLAG's step holds 0
    // until the key at 2 is reached, so the update is dropped
    require_eq(times_of(visible()), std::string("1 2"), "flag: the evaluation already gives the value");
    ed.execute(V + "*KEY UPDATE 1.5 1");
    require_eq(times_of(visible()), std::string("1 1.5 2"), "flag: 1 is recorded (the step at 1.5 is still 0)");
    require_error(ed, V + "*KEY UPDATE 1", "KEY UPDATE needs TIME and VALUE as arguments");
    // Int: AN_CHANNEL_INT::DoAnimateCalculation 00421D10 interpolates linearly with the 0.49999999 rounding: 0 @ 0 and 10 @ 2 give 5 at 1.0
    const std::string C = f.c + "*ANIMATION*FUNCTION*Probe*Count";
    ed.execute(C + "*KEY UPDATE 0 0");
    ed.execute(C + "*KEY UPDATE 2 10");
    ed.execute(C + "*KEY UPDATE 1 5");
    const auto count = [&] {
        const auto c = f.container();
        for (const auto& nc : c.function->plugins.at(0).animation->channels)
            if (nc.name == "Count") return nc.channel;
        throw std::runtime_error("no Count channel");
    };
    require_eq(times_of(count()), std::string("0 2"), "int: the interpolated value is the live value, dropped");
    ed.execute(C + "*KEY UPDATE 1 6");
    require_eq(times_of(count()), std::string("0 1 2"), "int: 6 differs from 5, recorded");
    require_eq(count().keys[1].value[0], 6.0f, "int: value");
}

// ---- Pos: AN_CHANNEL_POS::Update_key 00424330 through AN_POSITION::Update_keyframe 00456410 (the container's position member) -------------------------------------

void test_pos_update() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ANIMATION CREATE");
    const auto pos = [&] { return f.container().transformation.position.animation->channels.at(0); };
    ed.execute(f.c + "*TRANSFORMATION*POSITION SET 0 0 0");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 0");
    ed.execute(f.c + "*TRANSFORMATION*POSITION SET 100 0 0");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 2");
    require_eq(times_of(pos()), std::string("0 2"), "two position keys");
    require_eq(pos().keys[1].value[0], 100.0f, "the key took the position member");
    require(ed.take_engine_commands().empty(), "no ANIMATOR RECOMPUTE for new keys");
    // the movement is symmetric (the default speed handles ease in and out the same way), so the path is at x 50 at 1.0 s: an update with the evaluated position is dropped
    ed.execute(f.c + "*TRANSFORMATION*POSITION SET 50 0 0");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 1");
    require_eq(times_of(pos()), std::string("0 2"), "the position of the path at that time: dropped");
    ed.execute(f.c + "*TRANSFORMATION*POSITION SET 50 30 0");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 1");
    require_eq(pos().keys.size(), std::size_t(3), "off the path: recorded");
    require_eq(pos().keys[1].value[1], 30.0f, "the new key's y");
    // the retiming of rebuild_frame_values ran: the new key is interior and unlocked, so its time follows the path length (not necessarily 1.0)
    // a key within 0.01 s takes the value and the time, and the engine tells the GUI "ANIMATOR RECOMPUTE <time>" (command_cb)
    ed.execute(f.c + "*TRANSFORMATION*POSITION SET 100 10 0");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 2.005");
    require_eq(pos().keys.back().value[1], 10.0f, "the last key took the value");
    require_eq(pos().keys.back().time, f32(2.005), "and the time");
    const auto commands = ed.take_engine_commands();
    require(commands.size() == 1 && commands[0].rfind("ANIMATOR RECOMPUTE 2.00", 0) == 0, "ANIMATOR RECOMPUTE after a key took the value: " + (commands.empty() ? std::string("none") : commands[0]));
}

// ---- Rotate / Scale / Color through the groups; the material and texture stops; the camera; the light stop ----------------------------------------------------------

void test_other_groups() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ANIMATION CREATE");
    ed.execute(f.c + "*TRANSFORMATION*ROTATION SET 10 20 30");
    ed.execute(f.c + "*TRANSFORMATION*SCALING SET 2 3 4");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 1");
    {
        const auto c = f.container();
        const auto& r = c.transformation.rotation.animation->channels[0].keys.at(0);
        require(r.rotation.x == c.transformation.rotation.rot.x && r.rotation.z == c.transformation.rotation.rot.z, "AN_ROTATION::Update_keyframe records the rotation member");
        require_eq(r.interpolation, 0u, "the new rotation key takes default_key_rotate_interpolation (AXIS)");
        const auto& s = c.transformation.scaling.animation->channels[0].keys.at(0);
        require(s.scale.x == 2.0f && s.scale.y == 3.0f && s.scale.z == 4.0f, "AN_SCALING::Update_keyframe records the scaling member");
    }
    // Scale: the same value at a second time moves the single key (value_is_equal of SCALING)
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 3");
    require_eq(f.container().transformation.scaling.animation->channels[0].keys.size(), std::size_t(1), "equal scaling: the single key moved");
    require_eq(f.container().transformation.scaling.animation->channels[0].keys[0].time, 3.0f, "to the new time");
    // Rotate: a key with QUATERNION interpolation before the time cannot be evaluated: explicit error
    {
        Fixture g;
        g.ed.execute(g.c + "*ANIMATION CREATE");
        const std::string R = g.c + "*ANIMATION*TRANSFORMATION*ROTATION*ROTATION";
        g.ed.execute(R + " ADD 0");
        g.ed.execute(R + " ADD 2");
        g.ed.execute(R + "*KEY*2*VALUE SET 90 0 0");
        g.ed.execute(R + " CHANGE_INTERPOLATE QUATERNION");
        g.ed.execute(g.c + "*TRANSFORMATION*ROTATION SET 10 0 0");
        // QUATERNION (AN_CHANNEL_ROTATE::DoAnimateCalculation 004296C0): half way between 0 0 0 and 90 0 0 the slerp gives 45 0 0; the member 10 0 0 differs: a key
        g.ed.execute(g.c + "*ANIMATION*KEY UPDATE 1");
        require_eq(g.container().transformation.rotation.animation->channels[0].keys.size(), std::size_t(3), "QUATERNION evaluated: 45 != 10, a key at 1");
        g.ed.execute(g.c + "*ANIMATION*KEY DELETE 1");
        require_eq(g.container().transformation.rotation.animation->channels[0].keys.size(), std::size_t(2), "the key at 1 deleted again");
        g.ed.execute(g.c + "*TRANSFORMATION*ROTATION SET 45 0 0");
        g.ed.execute(g.c + "*ANIMATION*KEY UPDATE 1");
        require_eq(g.container().transformation.rotation.animation->channels[0].keys.size(), std::size_t(2), "the slerp value 45 0 0 equals the member: dropped");
        {
            // playback evaluates the same QUATERNION segment: the saved scene's 0C35 = 1 key, read back by scene::read, slerps in RotationTrack (22.5 at a quarter;
            // the AXIS splines of these default handles give 15.03 there)
            peak::File file;
            file.header = scene_file_header(1, 0);
            file.payload = g.ed.payload();
            runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
            view.configure_playback(1001.0 / 60000.0);
            view.show_director(0, 0.5);
            require_near(view.pose()[0].rotation->x, 22.5, 1e-3, "playback: QUATERNION slerp at 0.5 s");
        }
        // with AXIS interpolation the per component splines evaluate: the rotation 45 0 0 half way between 0 and 90 with LINEAR handles is the live value: dropped
        g.ed.execute(R + " CHANGE_INTERPOLATE AXIS");
        g.ed.execute(R + "*KEY*1*HANDLE*LEFT_MODE SET LINEAR");
        g.ed.execute(R + "*KEY*2*HANDLE*LEFT_MODE SET LINEAR");
        g.ed.execute(g.c + "*TRANSFORMATION*ROTATION SET 45 0 0");
        g.ed.execute(g.c + "*ANIMATION*KEY UPDATE 1");
        require_eq(g.container().transformation.rotation.animation->channels[0].keys.size(), std::size_t(2), "the evaluated rotation equals the member: dropped");
    }
    // Material (AN_MATERIAL::Update_keyframe 00455FF0): the diffuse member with alpha 0, the alpha * 100, and while enlighted (the constructor's state) the ambient / specular /
    // emission members with the Color constructor's alpha 1.0 and the shininess * 0.0078125 * 100
    {
        Fixture g;
        g.ed.execute(g.c + "*MATERIAL SET");
        g.ed.execute(g.c + "*ANIMATION CREATE");
        g.ed.execute(g.c + "*MATERIAL*COLOR SET 0.5 0.25 0.125");  // Material::update_material: ambient = color * 0.2, diffuse = color * 0.8, specular = emission = 0
        g.ed.execute(g.c + "*ANIMATION*KEY UPDATE 1");
        const auto m = std::get<doc::MaterialDoc>(g.container().material);
        require(static_cast<bool>(m.enlighted), "the default material is enlighted");
        const auto& diffuse = m.animation->channels.at(1);
        require_eq(diffuse.keys.size(), std::size_t(1), "DIFFUSE got a key");
        require(diffuse.keys[0].value[0] == m.diffuse.x && diffuse.keys[0].value[1] == m.diffuse.y && diffuse.keys[0].value[2] == m.diffuse.z && diffuse.keys[0].value[3] == 0.0f,
                "the diffuse member with alpha 0 (tmp_color.alpha = 0.0)");
        require_eq(m.animation->channels.at(4).keys.at(0).value[0], 100.0f, "ALPHA * 100");
        const auto& ambient = m.animation->channels.at(0).keys.at(0);
        require(ambient.value[0] == m.ambient.x && ambient.value[3] == 1.0f, "AMBIENT with the constructor's alpha");
        require_eq(m.animation->channels.at(2).keys.at(0).value[0], m.specular.x, "SPECULAR");
        require_eq(m.animation->channels.at(3).keys.at(0).value[0], m.emission.x, "EMISSION");
        require_eq(m.animation->channels.at(5).keys.at(0).value[0], f32(static_cast<double>(f32(static_cast<double>(m.shininess) * 0.0078125)) * 100.0), "SHININESS / 128 * 100");
        g.ed.execute(g.c + "*MATERIAL*ENLIGHTED SET 0");
        g.ed.execute(g.c + "*MATERIAL*COLOR SET 0.1 0.2 0.3");
        g.ed.execute(g.c + "*ANIMATION*KEY UPDATE 2");
        const auto m2 = std::get<doc::MaterialDoc>(g.container().material);
        require_eq(m2.animation->channels.at(1).keys.size(), std::size_t(2), "not enlighted: DIFFUSE still records the diffuse member");
        require_eq(m2.animation->channels.at(0).keys.size(), std::size_t(1), "AMBIENT untouched while not enlighted");
    }
    // Camera: AN_CAMERA::Update_keyframe 00414C90, one key per channel from the camera's members
    {
        Fixture g;
        const std::string C = S + "*CAMERA1";
        g.ed.execute(C + "*ANIMATION UPDATE");
        g.ed.execute(C + "*PAN SET 45");
        g.ed.execute(C + "*ANIMATION*KEY UPDATE 1.5");
        const auto cam = g.ed.document().cameras.at(0);
        require_eq(cam.animation->channels.size(), std::size_t(11), "11 camera channels");
        for (std::size_t i = 0; i < 11; ++i) require_eq(cam.animation->channels[i].keys.size(), std::size_t(1), "camera channel " + std::to_string(i) + " got a key");
        require_eq(cam.animation->channels[1].keys[0].value[0], 45.0f, "PAN recorded");
        require_eq(cam.animation->channels[4].keys[0].value[0], cam.fovy, "ZOOM records fovy");
        require_eq(cam.animation->channels[0].keys[0].value[2], cam.pos.pos.z, "POSITION records the position member");
    }
    // Light: AN_LIGHT::Update_keyframe 00452630, one key per channel (slots of AN_LIGHT::get_channel_by_index 00453C20) from the LIGHT members: position, rotation, exponent,
    // the three attenuations, the light material's m_color (the saved colour, alpha 1.0 of Material::Material), active
    {
        Fixture g;
        const std::string L = S + "*LIGHT1";
        g.ed.execute(L + "*ANIMATION UPDATE");
        g.ed.execute(L + "*POSITION SET 10 20 30");
        g.ed.execute(L + "*ROTATION SET 5 6 7");
        g.ed.execute(L + "*EXPONENT SET 12");
        g.ed.execute(L + "*CONST_ATTENUATION SET 0.5");
        g.ed.execute(L + "*LINEAR_ATTENUATION SET 0.25");
        g.ed.execute(L + "*QUAD_ATTENUATION SET 0.125");
        g.ed.execute(L + "*COLOR SET 0.5 0.25 0.75");
        g.ed.execute(L + "*ACTIVE SET 0");
        g.ed.execute(L + "*ANIMATION*KEY UPDATE 1.5");
        const auto light = g.ed.document().lights.at(0);
        require_eq(light.animation->channels.size(), std::size_t(8), "8 light channels");
        for (std::size_t i = 0; i < 8; ++i) require_eq(light.animation->channels[i].keys.size(), std::size_t(1), "light channel " + std::to_string(i) + " got a key");
        const auto key = [&](std::size_t slot) -> const doc::AnimKey& {return light.animation->channels[slot].keys[0];};
        require(key(0).value[0] == 10.0f && key(0).value[1] == 20.0f && key(0).value[2] == 30.0f, "POSITION records the position member");
        require(key(1).rotation.x == light.rotation.rot.x && key(1).rotation.y == light.rotation.rot.y && key(1).rotation.z == light.rotation.rot.z && light.rotation.rot.x == 5.0f,
                "ROTATION records the rotation member");
        require_eq(key(2).value[0], 12.0f, "EXPONENT");
        require_eq(key(3).value[0], 0.5f, "CONST_ATTENUATION");
        require_eq(key(4).value[0], 0.25f, "LINEAR_ATTENUATION");
        require_eq(key(5).value[0], 0.125f, "QUAD_ATTENUATION");
        require(key(6).value[0] == light.color.color.x && key(6).value[1] == light.color.color.y && key(6).value[2] == light.color.color.z && key(6).value[3] == 1.0f,
                "COLOR records m_color of the light's material with the constructor's alpha 1.0");
        require(light.color.color.x == 0.5f && light.color.color.y == 0.25f && light.color.color.z == 0.75f, "the colour set is m_color");
        require_eq(key(7).value[0], 0.0f, "ACTIVE records the active member");
        require_eq(key(0).time, 1.5f, "at the time given");
    }
}

// ---- the container wide KEY commands and ANIMATION_KEYFRAME (global times less the container's and its director's offsets) --------------------------------------

void test_group_commands() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    ed.execute(f.c + "*ANIMATION*OFFSET SET 0.5");
    const std::string A = f.c + "*ANIMATION*ALPHA*ALPHA";
    ed.execute(A + " ADD 1");
    ed.execute(A + " ADD 2");
    ed.execute(A + "*KEY*2*VALUE SET 100");
    const auto alpha = [&] { return f.container().alpha->object.animation->channels.at(0); };
    // AN_CONTAINER::Move_keyframe 0042FA30: start / end are global (1.5 .. 2.5 covers the keys at 1 and 2 of a container with offset 0.5), the delta is applied as it is
    ed.execute(f.c + "*ANIMATION*KEY MOVE 1.5 2.5 1");
    require_eq(times_of(alpha()), std::string("2 3"), "MOVE through the container: offsets taken off the range");
    ed.execute(f.c + "*ANIMATION*KEY MOVE 1 1.2 1");  // the range misses the keys in channel time (0.5 .. 0.7)
    require_eq(times_of(alpha()), std::string("2 3"), "MOVE outside the range");
    // Scale_keyframe 0042FD80: origin is global too
    ed.execute(f.c + "*ANIMATION*KEY SCALE 2.5 3.5 2.5 2");
    require_eq(times_of(alpha()), std::string("2 4"), "SCALE about the global origin 2.5 (channel 2.0)");
    require_error(ed, f.c + "*ANIMATION*KEY SCALE 1 2 0 0.001", "Factor must be higher than 0.01");
    require_error(ed, f.c + "*ANIMATION*KEY MOVE 1 2", "MOVE needs start, end and the offset as parameter");
    // DELETE <t> takes the time as it is (Delete_key of every channel), CLEANUP drops equal neighbours
    ed.execute(f.c + "*ANIMATION*KEY DELETE 4");
    require_eq(times_of(alpha()), std::string("2"), "DELETE");
    ed.execute(A + " ADD 3");
    ed.execute(A + " ADD 5");
    ed.execute(A + "*KEY*3*VALUE SET 50");
    require_eq(times_of(alpha()), std::string("2 3 5"), "three keys again (0 0 50)");
    ed.execute(f.c + "*ANIMATION*KEY CLEANUP");
    require_eq(times_of(alpha()), std::string("3 5"), "CLEANUP removed the first key, which equals the second");
    require_error(ed, f.c + "*ANIMATION*KEY GET", "Location KEY need command UPDATE, DELETE, MOVE, SCALE or GET");
    // ANIMATION_KEYFRAME MOVE: SCENETREE::Move_keyframe over the container and its subtree (Move_keyframe_loop 006585D0)
    ed.execute(f.c + " ADD RIGHT");
    const std::string child = f.c + "/1";
    ed.execute(child + "*ALPHA SET");
    ed.execute(child + "*ANIMATION CREATE");
    ed.execute(child + "*ANIMATION*ALPHA*ALPHA ADD 2");
    ed.execute(child + "*ANIMATION*ALPHA*ALPHA ADD 5");
    ed.execute(f.c + "*ANIMATION_KEYFRAME MOVE 2 6 1");  // the parent's keys sit at 3.5 .. 5.5 globally (offset 0.5), the child's at 2 .. 5
    require_eq(times_of(alpha()), std::string("4 6"), "ANIMATION_KEYFRAME MOVE moved the parent's keys");
    require_eq(times_of(ed.document().tree.roots.at(0).children.at(0).container.alpha->object.animation->channels.at(0)), std::string("3 6"), "and the child's");
    ed.execute(f.c + "*ANIMATION_KEYFRAME SCALE 3 7 3 0.5");
    require_eq(times_of(alpha()), std::string("3.25 4.25"), "ANIMATION_KEYFRAME SCALE on the parent (origin 3 global = 2.5 in the channel: 2.5 + (4 - 2.5) * 0.5, 2.5 + (6 - 2.5) * 0.5)");
    require_error(ed, f.c + "*ANIMATION_KEYFRAME COPY 1 2 3", "ANIMATION_KEYFRAME needs command MOVE or SCALE");
}

// ---- the live pose: SceneEditor::write_live_pose and the engine bridge from runtime::Instance -------------------------------------------------------------------

void test_live_pose() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*WINDOW_MASK SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string A = f.c + "*ANIMATION*ALPHA*ALPHA";
    ed.execute(A + " ADD 0");
    ed.execute(A + " ADD 2");
    ed.execute(A + "*KEY*2*VALUE SET 100");
    ed.execute(A + " CHANGE_INTERPOLATE LINEAR");
    const std::string P = f.c + "*ANIMATION*TRANSFORMATION*POSITION*POSITION";
    ed.execute(P + " ADD 0");
    ed.execute(P + " ADD 2");
    ed.execute(P + "*KEY*2*VALUE SET 100 0 0");
    // the document API: members are written only where the channel has two or more keys; nothing is logged, nothing is undoable
    SceneEditor::LivePose pose;
    pose.alpha = 0.25f;
    pose.position = doc::Vec3{37.0f, 0.0f, 0.0f};
    pose.rotation = doc::Vec3{1.0f, 2.0f, 3.0f};  // no rotation keys: not written
    pose.window_mask = std::array<float, 4>{1, 2, 3, 4};  // no window mask keys: not written
    const auto log_size = ed.log().size();
    require_eq(ed.write_live_pose({pose}), std::size_t(2), "alpha and position written");
    require_eq(ed.log().size(), log_size, "no command logged");
    {
        const auto c = f.container();
        require_eq(c.alpha->object.alpha, 0.25f, "the alpha member is the pose");
        require_eq(c.transformation.position.pos.x, 37.0f, "the position member is the pose");
        require_eq(c.transformation.rotation.rot.x, 0.0f, "rotation untouched");
        require_eq(c.window_mask->object.x, 0.0f, "window mask untouched");
    }
    require(!ed.undo(), "the pose is no undo step");
    // KEY UPDATE after the pose: the alpha at 0.5 s of the LINEAR channel is 25 = the live value: dropped; the position 37 is not the path's position at 0.5: recorded
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 0.5");
    require_eq(f.container().alpha->object.animation->channels[0].keys.size(), std::size_t(2), "the live alpha equals the animation: no key");
    require_eq(f.container().transformation.position.animation->channels[0].keys.size(), std::size_t(3), "the live position differs from the path: a key");
    // the engine bridge: the runtime's instance of the document, posed by SHOW 1.0 (director 0), writes alpha 50 % and the path position at 1.0 s
    peak::File file;
    file.header = scene_file_header(1, 0);
    file.payload = ed.payload();
    runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
    view.configure_playback(1001.0 / 60000.0);
    require(view.directors().size() >= 1, "the document has its Default director");
    view.show_director(0, 1.0);
    require(write_editor_live_pose(ed, view) >= 2, "the bridge wrote alpha and position");
    require_near(f.container().alpha->object.alpha, 0.5, 1e-6, "alpha at 1.0 s of 0 -> 100 over 2 s");
    require_eq(f.container().transformation.position.pos.x, view.pose()[0].position->x, "the position member is the view's pose");
    // and now KEY UPDATE at 1.0 records nothing on the alpha channel (its evaluation is the pose) but the position channel's key at 0.5 changed the path, so it may record
    const auto before = f.container().alpha->object.animation->channels[0].keys.size();
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 1.0");
    require_eq(f.container().alpha->object.animation->channels[0].keys.size(), before, "SHOW then KEY UPDATE at the shown time: the alpha animation already gives the pose");
}

// SHOW through the runtime's view, the bridge writes the pose, KEY UPDATE at the shown time must find every animated channel already giving the member (position, rotation, scaling,
// alpha, window mask): the document's pose is what AN_*::Animate would have written, evaluated by the same functions KEY UPDATE uses
void test_live_pose_all_kinds() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*WINDOW_MASK SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string G = f.c + "*ANIMATION*";
    const auto two_keys = [&](const std::string& channel, const std::string& v1, const std::string& v2) {
        ed.execute(channel + " ADD 0");
        ed.execute(channel + " ADD 2");
        ed.execute(channel + "*KEY*1*VALUE SET " + v1);
        ed.execute(channel + "*KEY*2*VALUE SET " + v2);
        ed.execute(channel + (channel.find("ROTATION") != std::string::npos ? " CHANGE_INTERPOLATE AXIS" : " CHANGE_INTERPOLATE LINEAR"));
    };
    two_keys(G + "TRANSFORMATION*POSITION*POSITION", "0 0 0", "100 40 -20");
    two_keys(G + "TRANSFORMATION*ROTATION*ROTATION", "0 0 0", "90 40 20");
    two_keys(G + "TRANSFORMATION*SCALING*SCALING", "1 1 1", "3 2 1");
    two_keys(G + "ALPHA*ALPHA", "0", "100");
    two_keys(G + "WINDOW_MASK*XPOS", "0", "50");
    two_keys(G + "WINDOW_MASK*WIDTH", "10", "30");
    const auto count_keys = [&] {
        const auto c = f.container();
        std::size_t n = c.animation->active.keys.size();
        for (const auto* g : {&c.transformation.position.animation, &c.transformation.rotation.animation, &c.transformation.scaling.animation, &c.alpha->object.animation, &c.window_mask->object.animation})
            for (const auto& ch : (*g)->channels) n += ch.keys.size();
        return n;
    };
    peak::File file;
    file.header = scene_file_header(1, 0);
    file.payload = ed.payload();
    runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
    view.configure_playback(1001.0 / 60000.0);
    view.show_director(0, 1.0);
    require(write_editor_live_pose(ed, view) >= 5, "the bridge wrote the animated members");
    const auto c = f.container();
    const auto near = [&](float a, double b, const std::string& what) { require_near(a, b, 2e-4, what); };
    near(c.transformation.position.pos.x, 50, "position x at 1.0 s");
    near(c.transformation.position.pos.y, 20, "position y");
    near(c.transformation.scaling.scale.x, 2, "scaling x");
    near(c.alpha->object.alpha, 0.5, "alpha");
    near(c.window_mask->object.x, 25, "window mask x");
    near(c.window_mask->object.width, 20, "window mask width");
    const auto before = count_keys();
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 1.0");
    // every animated channel gives the member at 1.0 s: nothing is recorded (rotation and scaling included; a mismatch of the bridge's pose and the Update_key evaluation shows here)
    const auto after = f.container();
    std::string grown;
    const auto check = [&](const char* what, const doc::AnimChannel& ch, std::size_t expect) {
        if (ch.keys.size() != expect) grown += std::string(what) + " ";
    };
    check("position", after.transformation.position.animation->channels[0], 2);
    check("rotation", after.transformation.rotation.animation->channels[0], 2);
    check("scaling", after.transformation.scaling.animation->channels[0], 2);
    check("alpha", after.alpha->object.animation->channels[0], 2);
    check("window_mask.x", after.window_mask->object.animation->channels[0], 2);
    check("window_mask.width", after.window_mask->object.animation->channels[2], 2);
    require(grown.empty(), "KEY UPDATE after the SHOW recorded keys on: " + grown + "(the live pose and the Update_key evaluation disagree)");
    (void)before;
}
// ---- KEY EXECUTE: AN_KEY_ACTION::execute 00448060 -------------------------------------------------------------------------------------------------------------

void test_action_execute() {
    auto ed = SceneEditor::new_scene(hd_config(), kLoc);
    const std::string D = S + "*STAGE*DIRECTOR*Default";
    ed.execute(D + "*ACTION ADD act1");
    const std::string A = D + "*ACTION*act1";
    ed.execute(A + " ADD 1.5");
    const auto run = [&](const std::string& line) {
        try {
            ed.execute(line);
        } catch (const std::exception& e) {
            throw std::runtime_error(line + ": " + e.what());
        }
    };
    const auto texts = [&] {
        std::string s;
        for (const auto& c : ed.take_action_commands()) s += (s.empty() ? "" : " | ") + c.text + (c.task ? " [task]" : "");
        return s;
    };
    run(A + "*KEY*1 EXECUTE");  // an empty text queues nothing
    require_eq(texts(), std::string(), "empty text");
    // split at ';', a field ending in a backslash takes the next one (the backslash becomes ';'), trimmed, THIS_SCENE / THIS_EDITOR replaced
    run(A + "*KEY*1*VALUE SET go x; THIS_SCENE*STAGE START ;edit\\;two ;THIS_EDITOR GET");
    run(A + "*KEY*1 EXECUTE");
    require_eq(texts(), std::string("go x | SCENE*t/unit*STAGE START | edit;two | EDITOR*1 GET"), "COMMAND mode");
    run(A + "*KEY*1*MODE SET TASK");
    run(A + "*KEY*1 EXECUTE");
    require_eq(texts(), std::string("go x [task] | THIS_SCENE*STAGE START [task] | edit;two [task] | THIS_EDITOR GET [task]"), "TASK mode: the raw text in a thread of its own");
    // countdown N: the command runs N times (m_iCountDownCurrent - 1 < 0 stops it); COUNTDOWN SET starts the counter again
    run(A + "*KEY*1*MODE SET COMMAND");
    run(A + "*KEY*1*VALUE SET one");
    run(A + "*KEY*1*USE_COUNTDOWN SET 1");
    run(A + "*KEY*1*COUNTDOWN SET 2");
    run(A + "*KEY*1 EXECUTE");
    run(A + "*KEY*1 EXECUTE");
    run(A + "*KEY*1 EXECUTE");
    require_eq(texts(), std::string("one | one"), "countdown 2: twice");
    run(A + "*KEY*1*COUNTDOWN SET 1");
    run(A + "*KEY*1 EXECUTE");
    run(A + "*KEY*1 EXECUTE");
    require_eq(texts(), std::string("one"), "COUNTDOWN SET restarts the counter");
}
// ---- SCENE EDITED_KEYFRAME / EDITED_PATH_HANDLE (SCENE::command 006411B0) and the event key's DATA GET (AN_KEY_EVENT::command 0044B420) ----------------------------------

void test_stage_scene_commands() {
    auto ed = SceneEditor::new_scene(hd_config(), kLoc);
    // EDITED_PATH_HANDLE SET n stores n - 1, GET answers n (sprintf "%d", edited_path_handle + 1); the constructor's -1 reads 0
    require_eq(ed.execute(S + "*EDITED_PATH_HANDLE GET"), std::string("0"), "no edited path handle");
    ed.execute(S + "*EDITED_PATH_HANDLE SET 3");
    require_eq(ed.execute(S + "*EDITED_PATH_HANDLE GET"), std::string("3"), "EDITED_PATH_HANDLE");
    // EDITED_KEYFRAME SET <location of an object>: the engine keeps the object's system number; an unknown location clears it; GET answers the global location or nothing
    require_eq(ed.execute(S + "*EDITED_KEYFRAME GET"), std::string(), "no edited keyframe");
    const std::string D = S + "*STAGE*DIRECTOR*Default";
    ed.execute(D + " ADD 1.0 TAG");
    const std::string list = ed.execute(S + "*STAGE*DIRECTOR_DATA GET");  // "{ #<n> Default } "
    const std::string number = list.substr(2, list.find(' ', 2) - 2);
    ed.execute(S + "*EDITED_KEYFRAME SET " + number);
    require(!ed.execute(S + "*EDITED_KEYFRAME GET").empty(), "EDITED_KEYFRAME SET of a stage object");
    ed.execute(S + "*EDITED_KEYFRAME SET #99999999");
    require_eq(ed.execute(S + "*EDITED_KEYFRAME GET"), std::string(), "an unknown object clears it");
    // the event key's DATA GET: "KEYFRAME EVENT {name} %f <type> <direction> %f"
    ed.execute(D + "*KEY*1*NAME SET t1");
    require_eq(ed.execute(D + "*KEY*1*DATA GET"), std::string("KEYFRAME EVENT {t1} 1.000000 TAG BOTH 0.000000"), "event key DATA GET");
    ed.execute(D + "*KEY*1*VALUE SET PAUSE");
    ed.execute(D + "*KEY*1*DIRECTION SET REVERSE");
    ed.execute(D + "*KEY*1*PAUSE_LENGTH SET 0.5");
    require_eq(ed.execute(D + "*KEY*1*DATA GET"), std::string("KEYFRAME EVENT {t1} 1.000000 PAUSE REVERSE 0.500000"), "event key DATA GET after the edits");
}
// AN_CONTAINER::Animate 004322E0 evaluates the container's groups at `time - offset`; the render model ignores the offset, the document's pose does not
void test_live_pose_offset() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    ed.execute(f.c + "*ANIMATION*OFFSET SET 0.5");
    const std::string A = f.c + "*ANIMATION*ALPHA*ALPHA";
    ed.execute(A + " ADD 0");
    ed.execute(A + " ADD 2");
    ed.execute(A + "*KEY*2*VALUE SET 100");
    ed.execute(A + " CHANGE_INTERPOLATE LINEAR");
    peak::File file;
    file.header = scene_file_header(1, 0);
    file.payload = ed.payload();
    runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
    view.configure_playback(1001.0 / 60000.0);
    view.show_director(0, 1.0);
    require(write_editor_live_pose(ed, view) >= 1, "the bridge wrote the alpha");
    require_near(f.container().alpha->object.alpha, 0.25, 1e-4, "alpha at 1.0 s with an offset of 0.5 s: the channel at 0.5 s of 0 -> 100 over 2 s");
}
// ---- Color HSV (Color::set_hsv 005B0710 / get_hsv 005B0F90) and the frame / timecode time arguments (convert_frame_to_second 005CBBF0 / 005CAB90) ---------------------

void test_hsv_and_times() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*MATERIAL SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string Co = f.c + "*ANIMATION*MATERIAL*DIFFUSE";
    ed.execute(Co + " ADD 0");
    ed.execute(Co + "*KEY*1*VALUE SET 0.5 0.25 0.125 1");
    // get_hsv: max 0.5 (red), min 0.125, s = 0.375 / 0.5, h = float(bc - gc) * 60 = float(1 - 0.666666687) * 60.0 = 0.333333313 * 60 = 19.999998 (the floats of 005B0F90)
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET_HSV"), std::string("19.999998 0.750000 0.500000 1.000000"), "GET_HSV");
    // set_hsv: h 120 (sector 2, fraction 0): r = p = (1 - s) * v, g = v, b = t = (1 - (1 - f) * s) * v
    ed.execute(Co + "*KEY*1*VALUE SET_HSV 120 1 1");
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET"), std::string("0.000000 1.000000 0.000000 1.000000"), "SET_HSV 120 1 1 = green");
    ed.execute(Co + "*KEY*1*VALUE SET_HSV 0 0.5 0.8 0.25");
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET"), std::string("0.800000 0.400000 0.400000 0.250000"), "SET_HSV 0 0.5 0.8 with the alpha");
    ed.execute(Co + "*KEY*1*VALUE SET_HSV 360 1 1");
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET"), std::string("1.000000 0.000000 0.000000 0.250000"), "h 360 is sector 0");
    ed.execute(Co + "*KEY*1*VALUE SET_HSV 200 0 0.3");
    require_eq(ed.execute(Co + "*KEY*1*VALUE GET"), std::string("0.300000 0.300000 0.300000 0.250000"), "s 0: grey of v");
    require_error(ed, Co + "*KEY*1*VALUE SET_HSV 1 2", "SET_HSV needs three floats");
    // times: `F<n>` = n * VID_refresh_rate (1001 / 60000 of the unit: the text form does not double the count), `T<hh:mm:ss:ff>` = h m s + 2 * ff * rate (+ rate with a '.')
    ed.execute(f.c + "*ALPHA SET");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string A = f.c + "*ANIMATION*ALPHA*ALPHA";
    const double rate = 1001.0 / 60000.0;
    ed.execute(A + " ADD 0");
    const auto key_time = [&] { return f.container().alpha->object.animation->channels.at(0).keys.at(0).time; };
    ed.execute(A + "*KEY*1*TIME SET F30");
    require_eq(key_time(), f32(30 * rate), "F30");
    ed.execute(A + "*KEY*1*TIME SET T00:00:01:15");
    require_eq(key_time(), f32(1.0 + 30 * rate), "T00:00:01:15");
    ed.execute(A + "*KEY*1*TIME SET T00:01:02.03");
    require_eq(key_time(), f32(62.0 + 6 * rate + static_cast<double>(f32(rate))), "T00:01:02.03: one field more");
    ed.execute(A + "*KEY*1*TIME SET Tx");
    require_eq(key_time(), 0.0f, "`Tx`: no digit first, 0");
    ed.execute(A + "*KEY*1*TIME SET 1.5");
    require_eq(key_time(), 1.5f, "plain seconds");
}

}  // namespace

// QUATERNION::set / interpolate / get (00428B80, 00428430, 00428C40) as AN_CHANNEL_ROTATE::DoAnimateCalculation uses them. Expected values: the slerp of a rotation about x
// only is a rotation about x by the interpolated angle (the extra spins add 360 degrees per spin to the swept angle); at t = 0 and t = 1 the keys come back (the conversions of
// QUATERNION::set(float, float, float) and QUATERNION::get(float &, float &, float &) are inverse for angles inside (-90, 90) about y).
void test_quaternion() {
    const auto key = [](float time, float x, float y, float z, std::uint32_t spins = 0) {
        doc::AnimKey k;
        k.time = time;
        k.rotation = {x, y, z};
        k.extra_spins = spins;
        k.interpolation = 1;
        return k;
    };
    const auto near_vec = [](const doc::Vec3& v, double x, double y, double z, const std::string& what) {
        const double e = 1e-3;
        if (std::fabs(v.x - x) > e || std::fabs(v.y - y) > e || std::fabs(v.z - z) > e)
            throw std::runtime_error(what + ": " + std::to_string(v.x) + " " + std::to_string(v.y) + " " + std::to_string(v.z));
    };
    near_vec(quaternion_rotation_between(key(0, 0, 0, 0), key(2, 90, 0, 0), 1.0), 45, 0, 0, "half way about x");
    near_vec(quaternion_rotation_between(key(0, 0, 0, 0), key(2, 90, 0, 0), 0.5), 22.5, 0, 0, "a quarter about x");
    near_vec(quaternion_rotation_between(key(0, 0, 0, 0), key(2, 0, 0, 60), 1.5), 0, 0, 45, "three quarters about z");
    near_vec(quaternion_rotation_between(key(0, 0, 0, 0, 1), key(2, 90, 0, 0), 1.0), -135, 0, 0, "one extra spin: half of 450 degrees = 225 = -135");
    const auto a = key(1, 10, 20, 30), b = key(3, 40, -50, 60);
    near_vec(quaternion_rotation_between(a, b, 1.0), 10, 20, 30, "t = 0 gives the first key");
    near_vec(quaternion_rotation_between(a, b, 3.0), 40, -50, 60, "t = 1 gives the second key");
    // the shorter way: from 170 to -170 about z goes through 180, not through 0
    const auto m = quaternion_rotation_between(key(0, 0, 0, 170), key(1, 0, 0, -170), 0.5);
    require(std::fabs(std::fabs(m.z) - 180.0) < 1e-3, "the slerp takes the shorter arc through 180: " + std::to_string(m.z));
}

// ---- a function plugin's colour parameter: AN_FUNC_PLUGIN::Update_keyframe 00441340 case 4, Color::set_long 00440350 of the stored long --------------------------------

void test_plugin_colour_update() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*FUNCTION SET BUILT_IN*FUNCTION*Tinted");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string T = f.c + "*ANIMATION*FUNCTION*Tinted*Tint";
    ed.execute(T + " ADD 0");
    const auto tint = [&] {
        const auto c = f.container();
        for (const auto& nc : c.function->plugins.at(0).animation->channels)
            if (nc.name == "Tint") return nc.channel;
        throw std::runtime_error("no Tint channel");
    };
    require_eq(tint().keys.size(), std::size_t(1), "the colour channel has its first key");
    // Plugin::Set_Parameter 006078F0: (int64)(x * 255) per field, r | g << 8 | b << 16 | a << 24 = 0xFF3F7FFF
    ed.execute(f.c + "*FUNCTION*Tinted*Tint SET 1 0.5 0.25 1");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 2");
    require_eq(tint().keys.size(), std::size_t(2), "KEY UPDATE keyed the colour parameter");
    const auto& k = tint().keys[1];
    require_eq(k.time, 2.0f, "at the update time");
    // set_long: red = byte 3 (the alpha 255), green = byte 2 (the blue 63), blue = byte 1 (the green 127), alpha = byte 0 (the red 255)
    require_eq(k.value[0], f32(255 / 255.0), "red from the high byte");
    require_eq(k.value[1], f32(63 / 255.0), "green from byte 2 (the stored blue)");
    require_eq(k.value[2], f32(127 / 255.0), "blue from byte 1 (the stored green)");
    require_eq(k.value[3], f32(255 / 255.0), "alpha from the low byte (the stored red)");
    ed.execute(f.c + "*FUNCTION*Tinted*Tint SET 0 0 0.2 0.6");
    ed.execute(f.c + "*ANIMATION*KEY UPDATE 3");
    const auto& k2 = tint().keys.at(2);
    require_eq(k2.value[0], f32(153 / 255.0), "0.6 * 255 = 153 in the high byte");
    require_eq(k2.value[1], f32(51 / 255.0), "0.2 * 255 = 51");
    require_eq(k2.value[2], 0.0f, "green 0");
    require_eq(k2.value[3], 0.0f, "red 0");
}

// ---- a function plugin's push button channel: AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 004422C0 case 6 (AN_CHANNEL_EVENT), AN_CHANNEL_EVENT::command 0041CBE0,
// AN_KEY_EVENT::command 0044B420 (the PUSH_BUTTON form), Save 0041CE70 / 0044BC20, and the playback (AN_FUNC_PLUGIN::Animate 00440F70 case 6) ----------------------

void test_push_button_channel() {
    Fixture f;
    auto& ed = f.ed;
    ed.execute(f.c + "*FUNCTION SET BUILT_IN*FUNCTION*Buttoned");
    ed.execute(f.c + "*ANIMATION CREATE");
    const std::string B = f.c + "*ANIMATION*FUNCTION*Buttoned*Fire";
    require_eq(ed.execute(B + " ADD 1.5"), std::string("#1"), "ADD answers the key");
    const auto fire = [&] {
        const auto c = f.container();
        for (const auto& nc : c.function->plugins.at(0).animation->channels)
            if (nc.name == "Fire") return nc.channel;
        throw std::runtime_error("no Fire channel");
    };
    require(fire().kind == doc::ChannelKind::Event, "the push button's channel is an event channel");
    require_eq(ed.execute(B + "*DATA GET"), std::string("CHANNEL EVENT"), "AN_CHANNEL_EVENT DATA GET");
    require_eq(ed.execute(B + "*OBJECT_TYPE GET"), std::string("AN_CHANNEL_EVENT"), "OBJECT_TYPE");
    // ADD <t> <type>: AN_KEY_EVENT::set_value of the second field
    ed.execute(B + " ADD 3 TAG");
    require_eq(ed.execute(B + "*KEY*2*VALUE GET"), std::string("TAG"), "ADD with a type");
    require_eq(ed.execute(B + "*KEY*1*VALUE GET"), std::string("STOP"), "a new key is a STOP (AN_KEY_EVENT 0041CA70)");
    // the push button form of DATA GET: a container is above the key
    require_eq(ed.execute(B + "*KEY*1*DATA GET"), std::string("KEYFRAME PUSH_BUTTON {} 1.500000 BOTH 0.000000"), "KEYFRAME PUSH_BUTTON");
    ed.execute(B + "*KEY*1*DIRECTION SET NORMAL");
    require_eq(ed.execute(B + "*KEY*1*DATA GET"), std::string("KEYFRAME PUSH_BUTTON {} 1.500000 NORMAL 0.000000"), "the direction in the push button form");
    ed.execute(B + "*KEY*1*DIRECTION SET BOTH");
    ed.execute(B + " ADD 1.505");  // Add_key 00417110: within 0.01 s of key 1, the key is reused
    require_eq(fire().keys.size(), std::size_t(2), "a key within 0.01 s is reused");
    // Save / load: the channel is written under its parameter name (AN_FUNC_PLUGIN::Save 00440D90, the C1A block)
    peak::File file;
    file.header = scene_file_header(1, 0);
    file.payload = ed.payload();
    const auto scene = scene::read(file, peak::parse_tags(file.payload));
    require_eq(scene.function_plugins.size(), std::size_t(1), "one plugin");
    require_eq(scene.function_plugins[0].push_button_channels.size(), std::size_t(1), "the push button lane is read back");
    const auto& lane = scene.function_plugins[0].push_button_channels[0];
    require(lane.name == "Fire" && lane.keys.size() == 2 && std::fabs(lane.keys[0].time - 1.5) < 1e-6 && lane.keys[1].value == 1, "the lane's keys");
    // the playback: START does not fire, the running director meets the STOP key at 1.5 s and the plugin's button runs; the TAG key does not
    runtime::Instance view(scene);
    view.configure_playback(0.25);
    view.start_director(0, 0);
    require(view.take_push_button_events().empty(), "START fires nothing");
    view.tick(4);  // 1.0 s
    require(view.take_push_button_events().empty(), "not yet at 1.0 s");
    view.tick(6);  // 1.5 s
    auto fired = view.take_push_button_events();
    require(fired.size() == 1 && fired[0].parameter == "Fire" && fired[0].plugin == 0 && std::fabs(fired[0].time - 1.5) < 1e-6, "the key at 1.5 s fired the button");
    view.tick(14);  // 3.5 s: past the TAG key
    require(view.take_push_button_events().empty(), "a passed key and a TAG key fire nothing");
    // SHOW (the director does not run) resets the lane: a later START from 0 meets the key again
    view.show_director(0, 0.5);
    view.start_director(0, 20);
    view.tick(26);
    require_eq(view.take_push_button_events().size(), std::size_t(1), "after a new START the key fires again");
    // a key at the start time does not fire: Start poses the director before it runs (AN_CHANNEL_EVENT::Reset 0041D530)
    ed.execute(B + " ADD 0");
    file.payload = ed.payload();
    runtime::Instance zero(scene::read(file, peak::parse_tags(file.payload)));
    zero.configure_playback(0.25);
    zero.start_director(0, 0);
    zero.tick(1);
    require(zero.take_push_button_events().empty(), "the key at 0 is passed by the START pose");
    // reverse: the stop keys are met from above (START REVERSE poses the director's end, 3 s, where the TAG key is)
    zero.start_director(0, 100, true);
    zero.tick(101);  // pose 2.75
    require(zero.take_push_button_events().empty(), "reverse: nothing between 3 and 2.75");
    zero.tick(107);  // pose 1.25: the key at 1.5 met from above
    fired = zero.take_push_button_events();
    require(fired.size() == 1 && std::fabs(fired[0].time - 1.5) < 1e-6, "reverse play meets the key at 1.5 from above");
    zero.tick(113);  // pose -0.25: the key at 0, then the reverse play ends
    fired = zero.take_push_button_events();
    require(fired.size() == 1 && std::fabs(fired[0].time) < 1e-6, "reverse play meets the key at 0");
}

int main() {
    struct Group {
        const char* name;
        std::function<void()> fn;
    };
    const std::vector<Group> groups = {{"Float Update_key through the ALPHA group", test_float_update},
                                       {"Int / Flag KEY UPDATE <t> <v>", test_int_flag_update},
                                       {"Pos Update_key through the position group", test_pos_update},
                                       {"Rotate / Scale / Color / material / camera / light groups", test_other_groups},
                                       {"container wide KEY commands and ANIMATION_KEYFRAME", test_group_commands},
                                       {"the live pose of the playback", test_live_pose},
                                       {"live pose of every kind against the Update_key evaluation", test_live_pose_all_kinds},
                                       {"live pose with an animation offset", test_live_pose_offset},
                                       {"KEY EXECUTE of an action key", test_action_execute},
                                       {"EDITED_KEYFRAME, EDITED_PATH_HANDLE and the event key's DATA GET", test_stage_scene_commands},
                                       {"Color HSV and frame / timecode times", test_hsv_and_times},
                                       {"QUATERNION interpolation of rotation keys", test_quaternion},
                                       {"a function plugin's colour parameter in KEY UPDATE", test_plugin_colour_update},
                                       {"a function plugin's push button channel", test_push_button_channel}};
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
