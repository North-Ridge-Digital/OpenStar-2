// Phase A4b tests: the container objects (shadow caster / receiver, projector, projection target, clipper target, extrusion, shader plugin), the scene objects (LIGHTn,
// CAMERAn, CLIPPERn) and the scene setup objects (Targa3200 / sound / CGP channels, S2V, AUTO_KEY_POS, CAMERA_ASPECT, FUNCTION GET). Every expectation is derived from the
// viz.exe function named at the group (docs/ARTIST_EDITORS.md section 7 has the address table) and written out by hand, not read back from the editor.
#include "videlicet/scene_edit.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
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
        s << what << ": got <" << a << ">, expected <" << b << ">";
        throw std::runtime_error(s.str());
    }
}
// the command must fail with a CommandError whose text contains `text`; `unreconstructed` additionally requires the Unreconstructed type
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
SceneConfig hd_config() {
    auto c = SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_hd.txt"));
    c.output_size_x = 1920;
    c.output_size_y = 1080;
    return c;
}
const std::string kLoc = "t/unit";
const std::string S = "SCENE*t/unit";
SceneEditor make() { return SceneEditor::new_scene(hd_config(), kLoc); }
// a scene with one container (path 1, object number 1) and one with a text geometry
SceneEditor with_container() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    return ed;
}
std::string pf(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%f", v);
    return b;
}
float f32(double v) { return static_cast<float>(v); }
const std::string C1 = S + "*TREE*1";

PluginCatalog shader_catalog() {
    return [](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        if (kind != "SHADER" || name != "SoftMask") return std::nullopt;
        PluginSchema s;
        s.name = "SoftMask";
        doc::PluginParameter w, m, r;
        w.name = "Width";
        w.type = 1;
        w.scalar = 0x41200000;  // 10.0f
        m.name = "Mode";
        m.type = 2;
        m.scalar = 3;
        r.name = "Reset";
        r.type = 6;  // a push button
        s.parameters = {w, m, r};
        return s;
    };
}

// ---- CShadowCaster::command 0065D870, constructor 0065D600 ----------------------------------------------------------------------------------

void test_shadow_caster() {
    auto ed = with_container();
    require_eq(ed.execute(C1 + "*SHADOW_CASTER GET"), std::string(" "), "no caster yet");
    ed.execute(C1 + "*SHADOW_CASTER SET");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER GET"), S + "*TREE*#1*SHADOW_CASTER", "global location of the caster (container number 1)");
    // the constructor: layer 255, lights 1, alpha 0.3, black, auto fading
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*LAYER GET"), std::string("1 2 3 4 5 6 7 8 "), "layer 255");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*LIGHTS GET"), std::string("1 "), "lights 1");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*ALPHA GET"), pf(static_cast<double>(0.30000001f) * 100.0), "alpha 30");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*COLOR GET"), std::string("0.000000 0.000000 0.000000"), "colour");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*AUTO_FADING GET"), std::string("1"), "auto fading");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*OBJECT_TYPE GET"), std::string("SHADOW_CASTER"), "ON[91]");
    // edits
    ed.execute(C1 + "*SHADOW_CASTER*LAYER SET 1 3");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*LAYER GET"), std::string("1 3 "), "layer 1 3");
    ed.execute(C1 + "*SHADOW_CASTER*LIGHTS SET 2 5 8");
    require_eq(ed.document().tree.roots[0].container.shadow_caster->object.lights, 0x92u, "lights bits 2 5 8");
    ed.execute(C1 + "*SHADOW_CASTER*ALPHA SET 12.5");
    require_eq(ed.document().tree.roots[0].container.shadow_caster->object.alpha, f32(12.5 / 100.0), "alpha / 100");
    ed.execute(C1 + "*SHADOW_CASTER*COLOR SET 0.25 0.5 0.75");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*COLOR GET"), std::string("0.250000 0.500000 0.750000"), "colour back");
    ed.execute(C1 + "*SHADOW_CASTER*AUTO_FADING SET 0");
    require_eq(ed.document().tree.roots[0].container.shadow_caster->object.auto_fading, 0u, "auto fading off");
    // the shift is not filtered: 40 is bit (39 & 31) = 7 of the x86 shift; 0 is bit 31, which the eight bit answer cannot show
    ed.execute(C1 + "*SHADOW_CASTER*LAYER SET 40");
    require_eq(ed.document().tree.roots[0].container.shadow_caster->object.layer, 0x80u, "1 << ((40 - 1) & 31)");
    ed.execute(C1 + "*SHADOW_CASTER*LAYER SET 0");
    require_eq(ed.document().tree.roots[0].container.shadow_caster->object.layer, 0x80000000u, "1 << ((0 - 1) & 31)");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*LAYER GET"), std::string(""), "a member without a low bit answers the empty text, not a blank");
    ed.execute(C1 + "*SHADOW_CASTER*LAYER SET");
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*LAYER GET"), std::string(" "), "no layer: a blank");
    // the engine's texts
    require_error(ed, C1 + "*SHADOW_CASTER*ALPHA SET", "ALPHA SET requires alpha value as a parameter");
    require_error(ed, C1 + "*SHADOW_CASTER*COLOR SET 1 2", "ALPHA SET requires RGB values value as parameters");
    require_error(ed, C1 + "*SHADOW_CASTER*AUTO_FADING SET", "AUTO_FADING SET requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*SHADOW_CASTER*LAYER DELETE", "Location LAYER needs command SET or GET");
    require_error(ed, C1 + "*SHADOW_CASTER*LIGHTS DELETE", "Location LIGHTS needs command SET or GET");
    require_error(ed, C1 + "*SHADOW_CASTER*NOTHING GET", "invalid command");
    require_error(ed, C1 + "*SHADOW_CASTER*ALPHA DELETE", "invalid command");
    // ACTIVE and DELETE (CONTAINER::command)
    require_eq(ed.execute(C1 + "*SHADOW_CASTER*ACTIVE GET"), std::string("1"), "SET marks it active");
    ed.execute(C1 + "*SHADOW_CASTER*ACTIVE SET 0");
    require_error(ed, C1 + "*SHADOW_CASTER*ACTIVE SET 2", "SHADOW_CASTER ACTIVE SET needs 0 or 1");
    ed.execute(C1 + "*SHADOW_CASTER DELETE");
    require(!ed.document().tree.roots[0].container.shadow_caster, "deleted");
    require_error(ed, C1 + "*SHADOW_CASTER*LAYER GET", "Container holds no SHADOW_CASTER reference");
    require_error(ed, C1 + "*SHADOW_CASTER BOGUS", "Location SHADOW_CASTER needs command DELETE, GET, SET or ACTIVE");
    // SET <location of another caster> copies every member (CShadowCaster::operator= 0065D5A0)
    ed.execute(S + "*TREE*1 ADD BOTTOM");
    ed.execute(C1 + "*SHADOW_CASTER SET");
    ed.execute(C1 + "*SHADOW_CASTER*LAYER SET 4");
    ed.execute(C1 + "*SHADOW_CASTER*ALPHA SET 55");
    ed.execute(C1 + "*SHADOW_CASTER*COLOR SET 1 0 0.5");
    ed.execute(S + "*TREE*2*SHADOW_CASTER SET " + C1 + "*SHADOW_CASTER");
    const auto copy = ed.document().tree.roots[1].container.shadow_caster->object;
    require(copy.layer == 8u && copy.lights == 1u && copy.alpha == f32(0.55) && copy.rgb.x == 1.0f && copy.rgb.z == 0.5f, "every member copied");
}

// ---- CShadowReceiver::command 0065E660, constructor 0065E410, CONTAINER::is_3d 00577130 -------------------------------------------------------------

void test_shadow_receiver() {
    auto ed = with_container();
    ed.execute(C1 + "*SHADOW_RECEIVER SET");
    // constructor: layer 1, alpha 1, clipping / culling / show on, no key, key alpha 1
    require_eq(ed.execute(C1 + "*SHADOW_RECEIVER*DATA GET"), std::string("{1 } 1 1 1 100.000000 0 100.000000"), "DATA GET");
    require_eq(ed.execute(C1 + "*SHADOW_RECEIVER*OBJECT_TYPE GET"), std::string("SHADOW_RECEIVER"), "ON[92]");
    ed.execute(C1 + "*SHADOW_RECEIVER*LAYER SET 1 2 7");
    ed.execute(C1 + "*SHADOW_RECEIVER*CLIPPING SET 0");
    ed.execute(C1 + "*SHADOW_RECEIVER*CULLING SET 0");
    ed.execute(C1 + "*SHADOW_RECEIVER*SHOW_RECEIVER SET 0");  // SHOW and SHOW_RECEIVER are the same member
    ed.execute(C1 + "*SHADOW_RECEIVER*ALPHA SET 25");
    ed.execute(C1 + "*SHADOW_RECEIVER*DRAW_KEY SET 1");
    ed.execute(C1 + "*SHADOW_RECEIVER*KEY_VALUE SET 40");
    require_eq(ed.execute(C1 + "*SHADOW_RECEIVER*DATA GET"), "{1 2 7 } 0 0 0 " + pf(static_cast<double>(f32(0.25)) * 100.0) + " 1 " + pf(static_cast<double>(f32(0.4)) * 100.0), "DATA GET after the edits");
    require_eq(ed.execute(C1 + "*SHADOW_RECEIVER*SHOW GET"), std::string("0"), "SHOW GET reads the same member");
    const auto r = ed.document().tree.roots[0].container.shadow_receiver->object;
    require(r.layer == 0x43u && r.clipping == 0 && r.culling == 0 && r.show == 0 && r.draw_key == 1 && r.alpha == f32(0.25) && r.key_alpha == f32(0.4), "document members");
    require_error(ed, C1 + "*SHADOW_RECEIVER*CLIPPING SET", "CLIPPING SET requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*SHADOW_RECEIVER*CULLING SET", "CULLING SET requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*SHADOW_RECEIVER*SHOW SET", "SHOW_RECEIVER SET requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*SHADOW_RECEIVER*DRAW_KEY SET", "DRAW_KEY SET requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*SHADOW_RECEIVER*KEY_VALUE SET", "KEY_VALUE SET requires alpha value as a parameter");
    require_error(ed, C1 + "*SHADOW_RECEIVER*DATA SET", "invalid command");
    // a container with a geometry: the receiver must be 2D (CONTAINER::is_3d needs the mesh bounds): not reconstructed, never guessed
    auto e2 = with_container();
    e2.execute(C1 + "*GEOM SET BUILT_IN*GEOM*TEXT");
    require_error(e2, C1 + "*SHADOW_RECEIVER SET", "is_3d", true);
    // a container that holds a texture has the flat picture geometry: allowed
    auto e3 = with_container();
    e3.execute(C1 + "*IMAGE SET IMAGE*x/picture");
    e3.execute(C1 + "*SHADOW_RECEIVER SET");
    require(e3.document().tree.roots[0].container.shadow_receiver.has_value(), "receiver on the picture container");
    // an existing receiver is not checked again
    e2.execute(S + "*TREE*1 ADD BOTTOM");
    e2.execute(S + "*TREE*2*SHADOW_RECEIVER SET");
    e2.execute(S + "*TREE*2*GEOM SET BUILT_IN*GEOM*TEXT");
    e2.execute(S + "*TREE*2*SHADOW_RECEIVER SET");
}

// ---- CVProjector::command 0061CFC0 / CVProjectionTarget::command 0061C520 / ClipperTarget::command 005423B0 ------------------------------------------

void test_projector_family() {
    auto ed = with_container();
    ed.execute(C1 + "*PROJECTOR SET");
    require_eq(ed.execute(C1 + "*PROJECTOR*FOVY GET"), std::string("45.000000"), "fovy 45");
    require_eq(ed.execute(C1 + "*PROJECTOR*SHOW GET"), std::string("1"), "shown");
    require_eq(ed.execute(C1 + "*PROJECTOR*LAYER GET"), std::string("1 2 3 4 5 6 7 8 "), "layer 255");
    require_eq(ed.execute(C1 + "*PROJECTOR*TEX_SCALE GET"), std::string("1.000000 1.000000 1.000000 1.000000"), "scale");
    require_eq(ed.execute(C1 + "*PROJECTOR*TEX_BIAS GET"), std::string("0.000000 0.000000 0.000000 0.000000"), "bias");
    require_eq(ed.execute(C1 + "*PROJECTOR*OBJECT_TYPE GET"), std::string("PROJECTOR"), "ON[93]");
    ed.execute(C1 + "*PROJECTOR*FOVY SET 30.5");
    ed.execute(C1 + "*PROJECTOR*SHOW SET 0");
    ed.execute(C1 + "*PROJECTOR*TEX_SCALE SET 2 3 4 5");
    ed.execute(C1 + "*PROJECTOR*TEX_BIAS SET 0.5 0.25 0.125 0.0625");
    ed.execute(C1 + "*PROJECTOR*LAYER SET 2");
    require_error(ed, C1 + "*PROJECTOR*FOVY SET", "FOVY SET requires float value as a parameter");
    require_error(ed, C1 + "*PROJECTOR*SHOW SET", "SHOW requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*PROJECTOR*TEX_SCALE SET 1 2 3", "TEX_SCALE SET requires four float value as parameters");
    require_error(ed, C1 + "*PROJECTOR*TEX_BIAS SET 1", "TEX_BIAS SET requires four float value as parameters");
    require_error(ed, C1 + "*PROJECTOR*FOVY DELETE", "invalid command");
    // operator= 0061CB90 copies layer, fovy and show only
    ed.execute(S + "*TREE*1 ADD BOTTOM");
    ed.execute(S + "*TREE*2*PROJECTOR SET " + C1 + "*PROJECTOR");
    const auto p = ed.document().tree.roots[1].container.projector->object;
    require(p.layer == 2u && p.fovy == 30.5f && p.show == 0u, "layer, fovy, show copied");
    require(p.tex_scale == std::array<float, 4>({1, 1, 1, 1}) && p.tex_bias == std::array<float, 4>({0, 0, 0, 0}), "the texture scale and bias are not copied");
    // projection target
    ed.execute(C1 + "*PROJECTION_TARGET SET");
    require_eq(ed.execute(C1 + "*PROJECTION_TARGET*LAYER GET"), std::string("1 "), "layer 1");
    require_eq(ed.execute(C1 + "*PROJECTION_TARGET*CULLING GET"), std::string("1"), "culling on");
    require_eq(ed.execute(C1 + "*PROJECTION_TARGET*ALPHA GET"), std::string("100.000000"), "alpha 100");
    require_eq(ed.execute(C1 + "*PROJECTION_TARGET*OBJECT_TYPE GET"), std::string("PROJECTION_TARGET"), "ON[94]");
    ed.execute(C1 + "*PROJECTION_TARGET*CULLING SET 0");
    ed.execute(C1 + "*PROJECTION_TARGET*ALPHA SET 40");
    ed.execute(C1 + "*PROJECTION_TARGET*LAYER SET 3 4");
    require_error(ed, C1 + "*PROJECTION_TARGET*CULLING SET", "CULLING SET requires 0 or 1 as a parameter");
    require_error(ed, C1 + "*PROJECTION_TARGET*ALPHA SET", "ALPHA SET requires alpha value as a parameter");
    require_error(ed, C1 + "*PROJECTION_TARGET*LAYER BOGUS", "Location LAYER needs command SET or GET");
    ed.execute(S + "*TREE*2*PROJECTION_TARGET SET " + C1 + "*PROJECTION_TARGET");
    const auto t = ed.document().tree.roots[1].container.projection_target->object;
    require(t.layer == 0xCu && t.culling == 1u && t.alpha == 1.0f, "only the layer is copied (operator= 0061C230)");
    // clipper target: six planes, numbers above 6 are ignored
    ed.execute(C1 + "*CLIPPER_TARGET SET");
    require_eq(ed.execute(C1 + "*CLIPPER_TARGET*PLANES GET"), std::string("1 "), "plane 1");
    ed.execute(C1 + "*CLIPPER_TARGET*PLANES SET 2 4 7 8");
    require_eq(ed.execute(C1 + "*CLIPPER_TARGET*PLANES GET"), std::string("2 4 "), "7 and 8 are ignored");
    require_eq(ed.document().tree.roots[0].container.clipper_target->object.layer, 0xAu, "and not stored (ClipperTarget: `if (atoi <= 6)`)");
    ed.execute(C1 + "*CLIPPER_TARGET*PLANES SET");
    require_eq(ed.execute(C1 + "*CLIPPER_TARGET*PLANES GET"), std::string(" "), "no plane: a blank");
    ed.execute(C1 + "*CLIPPER_TARGET*PLANES SET 0");  // atoi 0 <= 6: bit (0 - 1) & 31 = 31, which six planes cannot show
    require_eq(ed.document().tree.roots[0].container.clipper_target->object.layer, 0x80000000u, "1 << ((0 - 1) & 31)");
    require_eq(ed.execute(C1 + "*CLIPPER_TARGET*PLANES GET"), std::string(""), "empty text");
    require_eq(ed.execute(C1 + "*CLIPPER_TARGET*OBJECT_TYPE GET"), std::string("CLIPPER_TARGET"), "ON[96]");
    require_error(ed, C1 + "*CLIPPER_TARGET*PLANES DELETE", "Location PLANES needs command SET or GET");
    require_error(ed, C1 + "*CLIPPER_TARGET*LAYER GET", "invalid command");
    // the container's own properties list them (the Scene Tree icons)
    const std::string props = ed.execute(C1 + "*PROPERTIES GET");
    require(props.find("PROJECTOR PROJECTION_TARGET CLIPPER_TARGET") != std::string::npos, "PROPERTIES: " + props);
}

// ---- EXTRUSION::command 005079C0, C3dSpline::command 0052F820, BEZIER_HANDLE::command 0053E0D0 -------------------------------------------------------

void test_extrusion() {
    auto ed = with_container();
    ed.execute(C1 + "*EXTRUSION SET");
    require_eq(ed.execute(C1 + "*EXTRUSION GET"), S + "*TREE*#1*EXTRUSION", "global location");
    const auto e0 = ed.document().tree.roots[0].container.extrusion->object;
    require(e0.backface && !e0.follow_path && e0.shading_angle == 30.0f && e0.bevel_closeness == 2.0f && e0.bevel_back && !e0.mode && e0.bevel_size == 0.0f, "constructor 005076A0");
    require(e0.simple_spline.points.size() == 2 && e0.expert_spline.points.size() == 2 && e0.simple_spline.points[1].position.z == -10.0f, "C3dSpline::init: two points, the second at z = -10");
    require(!e0.simple_spline.interpolate && !e0.expert_spline.interpolate && e0.simple_spline.closeness == 0.5f, "interpolation off, closeness 0.5");
    require_eq(ed.execute(C1 + "*EXTRUSION*BACKFACE GET"), std::string("1"), "backface");
    require_eq(ed.execute(C1 + "*EXTRUSION*FOLLOW_PATH GET"), std::string("0"), "follow path");
    require_eq(ed.execute(C1 + "*EXTRUSION*SHADING_ANGLE GET"), std::string("30.000000"), "shading angle");
    require_eq(ed.execute(C1 + "*EXTRUSION*BTYPE GET"), std::string("TYPE1"), "bevel type");
    require_eq(ed.execute(C1 + "*EXTRUSION*BSIZE GET"), std::string("0.000000"), "bevel size");
    require_eq(ed.execute(C1 + "*EXTRUSION*BCLOSENESS GET"), std::string("2.000000"), "bevel closeness");
    require_eq(ed.execute(C1 + "*EXTRUSION*BBACK GET"), std::string("1"), "bevel back");
    require_eq(ed.execute(C1 + "*EXTRUSION*MODE GET"), std::string("0"), "mode");
    require_eq(ed.execute(C1 + "*EXTRUSION*EDITING_MODE GET"), std::string("0"), "editing mode (run time)");
    require_eq(ed.execute(C1 + "*EXTRUSION*OBJECT GET"), std::string("EXTRUSION"), "ON[64]");
    // the spline default: DATA GET of a point is " { x y z <handle> }" with the handle's degrees and percents
    require_eq(ed.execute(C1 + "*EXTRUSION*PATH*DATA GET"),
               std::string(" { 0.000000 0.000000 0.000000 SMOOTH 0.000000 30.000001 SMOOTH 0.000000 30.000001 LOCKED  } { 0.000000 0.000000 -10.000000 SMOOTH 0.000000 30.000001 SMOOTH 0.000000 30.000001 LOCKED  }"),
               "PATH DATA GET");
    require_eq(ed.execute(C1 + "*EXTRUSION*PATH*DEPTH GET"), std::string("10.000000"), "depth is the negated z of the second point of the simple spline");
    // names are matched by their first four letters (S4L)
    ed.execute(C1 + "*EXTRUSION*BACKFACE SET 0");
    require(!ed.document().tree.roots[0].container.extrusion->object.backface, "backface off");
    ed.execute(C1 + "*EXTRUSION*BACKWARDS SET 1");  // "BACK"
    require(static_cast<bool>(ed.document().tree.roots[0].container.extrusion->object.backface), "BACKWARDS is the same location as BACKFACE");
    ed.execute(C1 + "*EXTRUSION*FOLLOW_PATH SET 1");
    ed.execute(C1 + "*EXTRUSION*SHADING_ANGLE SET 45.5");
    ed.execute(C1 + "*EXTRUSION*BTYPE SET TYPE5");
    ed.execute(C1 + "*EXTRUSION*BSIZE SET 3.5");
    ed.execute(C1 + "*EXTRUSION*BCLOSENESS SET 4");
    ed.execute(C1 + "*EXTRUSION*BBACK SET 0");
    ed.execute(C1 + "*EXTRUSION*MODE SET 1");
    ed.execute(C1 + "*EXTRUSION*EDITING_MODE SET 1");
    const auto e1 = ed.document().tree.roots[0].container.extrusion->object;
    require(e1.follow_path && e1.shading_angle == 45.5f && e1.bevel_type == 4 && e1.bevel_size == 3.5f && e1.bevel_closeness == 4.0f && !e1.bevel_back && e1.mode, "members");
    require_eq(ed.execute(C1 + "*EXTRUSION*BTYPE GET"), std::string("TYPE5"), "TYPE5");
    require_eq(ed.execute(C1 + "*EXTRUSION*EDITING_MODE GET"), std::string("1"), "editing mode is run time state");
    require_error(ed, C1 + "*EXTRUSION*BTYPE SET TYPE10", "Command BTYPE SET needs TYPE1 to TYPE9 as argument");
    require_error(ed, C1 + "*EXTRUSION*BACKFACE DELETE", "Location BACKFACE needs command GET or SET");
    require_error(ed, C1 + "*EXTRUSION*OBJECT SET 1", "Location OBJECT needs command GET");
    require_error(ed, C1 + "*EXTRUSION*XYZ GET", "invalid location");
    require_error(ed, C1 + "*EXTRUSION*BBACK DELETE", "Location BBAC needs command GET or SET");
    // the path: the simple spline for DEPTH, the expert spline for everything else below PATH
    ed.execute(C1 + "*EXTRUSION*PATH*DEPTH SET 25");
    require_eq(ed.document().tree.roots[0].container.extrusion->object.simple_spline.points[1].position.z, -25.0f, "DEPTH SET: (0, 0, -value)");
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[1].position.z, -10.0f, "the expert spline is untouched");
    ed.execute(C1 + "*EXTRUSION*PATH*INTERPOLATE SET 1");
    ed.execute(C1 + "*EXTRUSION*PATH*CLOSENESS SET 0.75");
    ed.execute(C1 + "*EXTRUSION*PATH*CLOSE_PATH SET 1");
    const auto sp = ed.document().tree.roots[0].container.extrusion->object.expert_spline;
    require(sp.interpolate && sp.closeness == 0.75f && sp.closed, "expert spline flags");
    require_eq(ed.execute(C1 + "*EXTRUSION*PATH*CLOSENESS GET"), std::string("0.750000"), "closeness");
    require_error(ed, C1 + "*EXTRUSION*PATH*INTERPOLATE DELETE", "Location INTERPOLATE needs command SET or     GET");
    require_error(ed, C1 + "*EXTRUSION*PATH*XYZ GET", "invalid location");
    // SHAPE ADD <n>: a point after the n-th, halfway (x * 0.5, y / 2.001, z / 1.999 of the sums); past the end: ten further along z
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE ADD 1");
    const auto added = ed.document().tree.roots[0].container.extrusion->object.expert_spline.points;
    require_eq(added.size(), std::size_t(3), "one point added");
    require_eq(added[1].position.z, f32(static_cast<double>(-10.0f + 0.0f) / 1.998999953269958), "z of the middle point");
    require(added[1].position.x == 0.0f && added[1].position.y == 0.0f, "x y of the middle point");
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE ADD 0");  // 0 - 1 < 0: appended after the last point, z - 10
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[3].position.z, -20.0f, "appended");
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE*2*VALUE SET 1 2 3");
    require_eq(ed.execute(C1 + "*EXTRUSION*PATH*SHAPE*2*VALUE GET"), std::string("1.000000 2.000000 3.000000"), "VALUE");
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE*2 DELETE");
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points.size(), std::size_t(3), "one point deleted");
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE*9 DELETE");  // out of range: ignored by C3dSpline::Delete
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points.size(), std::size_t(3), "an index out of range is ignored");
    require_error(ed, C1 + "*EXTRUSION*PATH*SHAPE*0*VALUE GET", "Location needs command ADD or the number of the point as sublocation");
    require_error(ed, C1 + "*EXTRUSION*PATH*SHAPE*9*VALUE GET", "dereferences the missing list element", true);
    // handles: angles in degrees (stored in radians), weights in percent (at most 10.0 = 1000 %), locked handles mirror
    const std::string h = C1 + "*EXTRUSION*PATH*SHAPE*1*HANDLE*";
    ed.execute(h + "LEFT_BIAS SET 90");
    const auto hd = ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle;
    require_eq(hd.left_angle, f32(1.5707963267948966), "90 degrees in radians");
    require_eq(hd.right_angle, -f32(1.5707963267948966), "LOCKED: the right angle mirrors negated");
    require_eq(ed.execute(h + "LEFT_BIAS GET"), std::string("90.000000"), "back in degrees");
    ed.execute(h + "LEFT_WEIGHT SET 5000");
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle.left_weight, 10.0f, "weight limited to 10.0");
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle.right_weight, 10.0f, "and mirrored (locked)");
    require_error(ed, h + "LEFT_WEIGHT SET -1", "LEFT_WEIGHT must be higher than 0.0");
    require_error(ed, h + "RIGHT_WEIGHT SET -1", "RIGHT_WEIGHT must be higher than 0.0");
    ed.execute(h + "LOCK_MODE SET SINGLE");
    ed.execute(h + "RIGHT_BIAS SET 30");
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle.left_angle, f32(1.5707963267948966), "single: the left angle stays");
    ed.execute(h + "RIGHT_MODE SET LINEAR");
    const auto hs = ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle;
    require(hs.right_mode == 1 && hs.left_mode == 0 && hs.lock_mode == 1, "single: the left mode stays");
    ed.execute(h + "LOCK_MODE SET MIRROR");
    const auto hm = ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle;
    require(hm.lock_mode == 2 && hm.right_angle == hm.left_angle && hm.right_mode == hm.left_mode && hm.right_weight == hm.left_weight, "MIRROR copies left to right");
    ed.execute(h + "RIGHT_MODE SET JUMP");  // a jump unlocks the handle
    require_eq(ed.document().tree.roots[0].container.extrusion->object.expert_spline.points[0].handle.lock_mode, 1u, "JUMP sets lock mode SINGLE");
    require_eq(ed.execute(h + "RIGHT_MODE GET"), std::string("JUMP"), "right mode");
    require_error(ed, h + "LEFT_MODE SET JUMP", "LEFT_MODE must be SMOOTH or LINEAR");
    require_error(ed, h + "LOCK_MODE SET BOGUS", "LOCK_MODE must be SMOOTH, LINEAR or SINGLE");
    require_eq(ed.execute(h + "NOTHING GET"), std::string(), "an unknown handle location answers nothing");
    // EXTRUSION ACTIVE: a signed compare, a negative number is accepted (CONTAINER::command 0057B9D0)
    ed.execute(C1 + "*EXTRUSION*ACTIVE SET -1");
    require_eq(ed.execute(C1 + "*EXTRUSION*ACTIVE GET"), std::string("1"), "-1 < 2: set_extrusion_active(-1) = (value != 0)");
    ed.execute(C1 + "*EXTRUSION*ACTIVE SET 0");
    require_error(ed, C1 + "*EXTRUSION*ACTIVE SET 2", "EXTRUSION ACTIVE SET needs 0 or 1");
    // SET <location of another extrusion> copies every member (EXTRUSION::operator= 005070C0)
    ed.execute(S + "*TREE*1 ADD BOTTOM");
    ed.execute(S + "*TREE*2*EXTRUSION SET " + C1 + "*EXTRUSION");
    require(ed.document().tree.roots[1].container.extrusion->object == ed.document().tree.roots[0].container.extrusion->object, "copied");
    // undo restores the document
    ed.begin_transaction("e");
    ed.execute(C1 + "*EXTRUSION*BSIZE SET 99");
    ed.end_transaction();
    ed.undo();
    require_eq(ed.document().tree.roots[0].container.extrusion->object.bevel_size, 3.5f, "undone");
}

// ---- SHADER_PLUGIN SET / SHADER SET (CONTAINER::command 0057B9D0, SHADER::operator= 004786C0) --------------------------------------------------

void test_shader_plugin() {
    auto ed = with_container();
    ed.set_plugin_catalog(shader_catalog());
    ed.execute(C1 + "*SHADER_PLUGIN SET BUILT_IN*SHADER*SoftMask");
    require_eq(ed.execute(C1 + "*SHADER GET"), S + "*TREE*#1*SHADER", "the container holds a shader now");
    require_eq(ed.execute(C1 + "*SHADER*NAME GET"), std::string("SoftMask"), "plugin name");
    require_eq(ed.execute(C1 + "*SHADER*ACTIVE GET"), std::string("1"), "active");
    const auto shader = ed.document().tree.roots[0].container.shader->object;
    require(shader.plugin && shader.plugin->record && shader.plugin->record->parameters.size() == 3 && shader.plugin->record->parameters[0].scalar == 0x41200000u, "registered defaults: " + (shader.plugin && shader.plugin->record ? std::to_string(shader.plugin->record->parameters.size()) : std::string("no record")));
    require_eq(ed.execute(C1 + "*PROPERTIES GET").find("SHADER ") != std::string::npos, true, "PROPERTIES lists SHADER");
    ed.execute(C1 + "*SHADER*SHADER_PLUGIN*Width SET 2.5");
    require_eq(ed.execute(C1 + "*SHADER*SHADER_PLUGIN*Width GET"), std::string("2.500000"), "parameter");
    // SHADER::command 00478310: any other word is "invalid location"
    require_error(ed, C1 + "*SHADER*1 SET", "invalid location");
    require_error(ed, C1 + "*SHADER*POST*CONTINUE SET 0.0", "invalid location");
    // object types (SHADER::get_object_type 004778F0 ON[0x78], SHADER_PLUGIN::get_object_type 00479140 ON[0x46]); SHADER_PLUGIN with no field below is "need location"
    require_eq(ed.execute(C1 + "*SHADER*OBJECT_TYPE GET"), std::string("SHADER"), "SHADER object type");
    require_eq(ed.execute(C1 + "*SHADER*SHADER_PLUGIN*OBJECT_TYPE GET"), std::string("PLUGIN"), "SHADER_PLUGIN object type");
    require_error(ed, C1 + "*SHADER*SHADER_PLUGIN GET", "need location");
    // SHADER*ANIMATION without an animation: SHADER::command does nothing; ANIMATION*SHADER without one is AN_CONTAINER's "Invalid location SHADER" (after the container animation exists)
    require_eq(ed.execute(C1 + "*SHADER*ANIMATION*SHADER_PLUGIN*Width ADD 0"), std::string(), "no shader animation: nothing");
    require(!ed.document().tree.roots[0].container.animation, "nothing created");
    // the animation of the shader: CONTAINER::Create_animation makes AN_SHADER + AN_SHADER_PLUGIN; channels by parameter name (AN_SHADER 004590D0 -> AN_SHADER_PLUGIN 004597A0)
    ed.execute(C1 + "*ANIMATION CREATE");
    require_eq(ed.execute(C1 + "*SHADER*ANIMATION*OBJECT_TYPE GET"), std::string("AN_SHADER"), "AN_SHADER object type");
    require_eq(ed.execute(C1 + "*SHADER*ANIMATION*SHADER_PLUGIN*OBJECT_TYPE GET"), std::string("AN_SHADER_PLUGIN"), "AN_SHADER_PLUGIN object type");
    require_eq(ed.execute(C1 + "*ANIMATION*SHADER*OBJECT_TYPE GET"), std::string("AN_SHADER"), "through AN_CONTAINER");
    ed.execute(C1 + "*SHADER*ANIMATION*SHADER_PLUGIN*Width ADD 0");
    ed.execute(C1 + "*ANIMATION*SHADER*SHADER_PLUGIN*Width ADD 1");
    ed.execute(C1 + "*ANIMATION*SHADER*SHADER_PLUGIN*Mode ADD 0");
    {
        const auto anim = ed.document().tree.roots[0].container.shader->object.plugin->animation;
        require(anim && anim->channels.size() == 2, "two parameter channels");
        require(anim->channels[0].name == "Width" && anim->channels[0].channel.kind == doc::ChannelKind::Float && anim->channels[0].channel.keys.size() == 2, "Width: float, 2 keys");
        require(anim->channels[1].name == "Mode" && anim->channels[1].channel.kind == doc::ChannelKind::Int && anim->channels[1].channel.keys.size() == 1, "Mode: int, 1 key");
    }
    require_eq(ed.execute(C1 + "*SHADER*ANIMATION*SHADER_PLUGIN*Nothing ADD 0"), std::string(), "a name with no channel answers nothing");
    require_eq(ed.execute(C1 + "*SHADER*ANIMATION*SHADER_PLUGIN*Reset ADD 0"), std::string(), "a push button has no channel (AN_SHADER_PLUGIN 0045AB00 has no case 6)");
    require_eq(ed.document().tree.roots[0].container.shader->object.plugin->animation->channels.size(), std::size_t(2), "and creates none");
    require_error(ed, C1 + "*SHADER*ANIMATION*POSITION GET", "invalid location");
    require_error(ed, C1 + "*ANIMATION*SHADER*Width ADD 0", "invalid location");
    // SHADER SET <shader of another container> copies the plugin with its parameters (SHADER::operator=)
    ed.execute(S + "*TREE*1 ADD BOTTOM");
    ed.execute(S + "*TREE*2*SHADER SET " + C1 + "*SHADER");
    const auto copy = ed.document().tree.roots[1].container.shader;
    require(copy && copy->active == 1 && copy->object.plugin->record->parameters[0].scalar == ed.document().tree.roots[0].container.shader->object.plugin->record->parameters[0].scalar, "copied");
    ed.execute(S + "*TREE*2*SHADER SET");  // an empty argument does nothing
    ed.execute(S + "*TREE*2*SHADER SET nowhere*SHADER");  // a location that names nothing does nothing
    require_error(ed, S + "*TREE*2*SHADER SET BUILT_IN*SHADER*SoftMask", "SHADER_PLUGIN SET", true);
    ed.execute(S + "*TREE*2*SHADER DELETE");
    require(!ed.document().tree.roots[1].container.shader, "deleted");
    // the copied shader was animated, so the second container is animated (CONTAINER::Create_animation); without a shader AN_CONTAINER answers "Invalid location SHADER"
    require(ed.document().tree.roots[1].container.animation.has_value(), "copying an animated shader animates the container");
    require_error(ed, S + "*TREE*2*ANIMATION*SHADER*OBJECT_TYPE GET", "Invalid location SHADER");
    require_error(ed, C1 + "*SHADER_PLUGIN SET BUILT_IN*SHADER*Unknown", "plugin catalog", true);
    require_error(ed, C1 + "*SHADER_PLUGIN GET", "Location SHADER_PLUGIN needs command SET");
}

// ---- LIGHT::command 005D97F0 ------------------------------------------------------------------------------------------------------------------

void test_light() {
    auto ed = make();
    const std::string L1 = S + "*LIGHT1", L2 = S + "*LIGHT2";
    require_eq(ed.execute(L1 + "*OBJECT_TYPE GET"), std::string("LIGHT"), "ON[12]");
    // numbers: LIGHTX is number 0, LIGHT9 is out of range
    require_error(ed, S + "*LIGHT9*ACTIVE GET", "LIGHT needs number 1 to 8");
    require_error(ed, S + "*LIGHTX*ACTIVE GET", "LIGHT needs number 1 to 8");
    require_error(ed, S + "*LIGHT0*ACTIVE GET", "LIGHT needs number 1 to 8");
    // the new scene's lights (SCENE::SCENE): LIGHT1 active
    require_eq(ed.execute(L1 + "*ACTIVE GET"), std::string("1"), "LIGHT1 active");
    require_eq(ed.execute(L2 + "*ACTIVE GET"), std::string("0"), "LIGHT2 inactive");
    ed.execute(L2 + "*ACTIVE SET 1");
    require_eq(ed.document().lights[1].active, 1u, "active");
    ed.execute(L2 + "*ACTIVE SET -3");
    require_eq(ed.document().lights[1].active, static_cast<std::uint32_t>(-3), "ACTIVE SET compares signed: a negative number is stored");
    require_eq(ed.execute(L2 + "*ACTIVE GET"), std::string("1"), "any non zero is 1");
    require_error(ed, L2 + "*ACTIVE SET 2", "ACTIVE SET needs 0 or 1 as argument");
    ed.execute(L2 + "*TYPE SET SPOT");
    require_eq(ed.execute(L2 + "*TYPE GET"), std::string("SPOT"), "spot");
    ed.execute(L2 + "*TYPE SET LOCAL");
    require_eq(ed.document().lights[1].type, 1u, "local");
    ed.execute(L2 + "*TYPE SET INFINITE");
    require_eq(ed.document().lights[1].type, 3u, "infinite");
    require_error(ed, L2 + "*TYPE SET BOGUS", "Command SET needs LOCAL, SPOT or INFINITE as argument");
    require_error(ed, L2 + "*TYPE DELETE", "Location TYPE need command SET or GET");
    // type 0 (not a valid type) answers nothing
    // POSITION / ROTATION
    ed.execute(L2 + "*POSITION SET 1 2 3");
    require_eq(ed.execute(L2 + "*POSITION GET"), std::string("1.000000 2.000000 3.000000"), "position");
    ed.execute(L2 + "*POSITION*Y SET 7.5");
    require_eq(ed.document().lights[1].position.pos.y, 7.5f, "POSITION*Y");
    ed.execute(L2 + "*ROTATION SET 10 20 30");
    require_eq(ed.document().lights[1].rotation.rot.z, 30.0f, "rotation z");
    require_eq(ed.execute(L2 + "*ROTATION*X GET"), std::string("10.000000"), "ROTATION*X GET");
    require_error(ed, L2 + "*POSITION SET 1 2", "Command SET need position X, Y and Z as argument");
    require_error(ed, L2 + "*ROTATION SET 1 2", "Command SET need position X, Y and Z as argument");  // the engine's text says "position" for the rotation too
    require_error(ed, L2 + "*POSITION*W GET", "invalid command");
    require_error(ed, L2 + "*ROTATION*X DELETE", "Location X need command SET or GET");
    require_error(ed, L2 + "*POSITION*X DELETE", "Location X needs command SET or GET");
    // ROTATION::set_relative_y 0063D9C0 (expectation: a double precision evaluation of the same matrix product and get_rotation)
    ed.execute(L2 + "*ROTATION*Y SET_RELATIVE 15");
    {
        const auto r = ed.document().lights[1].rotation.rot;
        require(std::fabs(r.x - 1.1487f) < 2e-4f && std::fabs(r.y - 32.7512f) < 2e-4f && std::fabs(r.z - 33.963f) < 2e-4f, "light ROTATION*Y SET_RELATIVE");
    }
    ed.execute(L2 + "*ROTATION SET 10 20 30");
    require_eq(ed.execute(L2 + "*DATA GET"), std::string("1.000000 7.500000 3.000000 10.000000 20.000000 30.000000 ") + pf(static_cast<double>(ed.document().lights[1].exponent)), "DATA GET");
    // EXPONENT is limited to 0 .. 128 (LIGHT::set_exponent), the attenuations are not; CUTOFF is not a command of the engine
    ed.execute(L2 + "*EXPONENT SET 200");
    require_eq(ed.document().lights[1].exponent, 128.0f, "exponent limited");
    ed.execute(L2 + "*EXPONENT SET -5");
    require_eq(ed.document().lights[1].exponent, 0.0f, "exponent limited below");
    ed.execute(L2 + "*CONST_ATTENUATION SET 2.5");
    ed.execute(L2 + "*LINEAR_ATTENUATION SET 0.125");
    ed.execute(L2 + "*QUAD_ATTENUATION SET 7");
    require_eq(ed.execute(L2 + "*LINEAR_ATTENUATION GET"), std::string("0.125000"), "attenuation");
    require_error(ed, L2 + "*EXPONENT SET 1 2", "Command EXPONENT needs float as argument");
    require_error(ed, L2 + "*CUTOFF SET 10", "invalid command");
    require_error(ed, L2 + "*CUTOFF GET", "invalid command");
    // VISIBLE is the run time draw_handles flag: not in the document
    const auto before = ed.document();
    ed.execute(L2 + "*VISIBLE SET 1");
    require_eq(ed.execute(L2 + "*VISIBLE GET"), std::string("1"), "visible");
    require(ed.document() == before, "VISIBLE does not touch the document");
    require_error(ed, L2 + "*VISIBLE SET", "Command SET need value 0 or 1 as argument");
    ed.execute(L2 + "*NAME SET Key Light");
    require_eq(ed.execute(L2 + "*NAME GET"), std::string("Key Light"), "name");
    // COLOR is Material::command: SET r g b updates the diffuse / ambient from the colour
    ed.execute(L2 + "*COLOR SET 0.5 0.25 1");
    require_eq(ed.execute(L2 + "*COLOR GET"), std::string("0.500000 0.250000 1.000000 1.000000"), "colour");
    require_eq(ed.document().lights[1].color.diffuse.x, f32(0.5f * 0.800000011920929), "diffuse = colour * 0.8");
    require_eq(ed.document().lights[1].color.ambient.y, f32(0.25f * 0.2000000029802322), "ambient = colour * 0.2");
    // animation: an inactive animation answers a blank; creating one is not reconstructed
    require_eq(ed.execute(L2 + "*ANIMATION GET"), std::string(" "), "no animation");
    require_eq(ed.execute(L2 + "*DIRECTOR GET"), std::string(), "no director");
    ed.execute(L2 + "*ANIMATION UPDATE");  // A5: LIGHT::Create_animation 005D9640 (AN_LIGHT, first director); the engine then answers "invalid location", the editor keeps the creation
    require(ed.document().lights.at(1).animation && ed.document().lights.at(1).director, "LIGHT::Create_animation");
    require(ed.execute(L2 + "*DIRECTOR GET").rfind("#", 0) == 0, "the light is in the first director now");
    require_error(ed, L2 + "*DIRECTOR SET x", "Location DIRECTOR needs command SET");
    // tracking a container: the file keeps the tree path, GET answers "<global location> <name>"
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1*NAME SET Target");
    ed.execute(L2 + "*POSITION*TRACK*OBJECT SET " + S + "*TREE*#1");
    require(ed.document().lights[1].pos_tracking && ed.document().lights[1].pos_tracking->location == "1" && ed.document().lights[1].pos_tracking->active, "tracking record");
    require_eq(ed.execute(L2 + "*POSITION*TRACK*OBJECT GET"), S + "*TREE*#1 Target", "tracked container");
    require_eq(ed.execute(L2 + "*POSITION*TRACK*ACTIVE GET"), std::string("1"), "tracking active");
    ed.execute(L2 + "*POSITION*TRACK*ACTIVE SET 0");
    require(!ed.document().lights[1].pos_tracking->active, "tracking switched off");
    ed.execute(L2 + "*ROTATION*TRACK*OBJECT SET " + S + "*TREE*#1");
    require(ed.document().lights[1].rot_tracking.has_value(), "rotation tracking");
    ed.execute(L2 + "*POSITION*TRACK*OBJECT SET NONE");
    require(!ed.document().lights[1].pos_tracking, "NONE clears it");
    require_error(ed, L2 + "*POSITION*TRACK*OBJECT SET " + S + "*TREE*#9", "invalid location as parameter");
    require_error(ed, L2 + "*POSITION*TRACK*OBJECT SET " + S + "*TREE*#1*ALPHA", "need CONTAINER location as parameter");
    require_error(ed, L2 + "*POSITION*TRACK*OBJECT DELETE", "Location OBJECT needs commands SET or GET");
    require_error(ed, L2 + "*POSITION*TRACK*BOGUS GET", "Location TRACK needs sublocation OBJECT or ACTIVE");
    // the tracked container is deleted: GET answers nothing and the engine forgets the pointer (the record is not saved any more)
    ed.execute(S + "*TREE*1 DELETE");
    require_eq(ed.execute(L2 + "*ROTATION*TRACK*OBJECT GET"), std::string(), "gone");
    require(!ed.document().lights[1].rot_tracking, "forgotten");
    // an active flag without a container is run time state
    ed.execute(L2 + "*ROTATION*TRACK*ACTIVE SET 1");
    require_eq(ed.execute(L2 + "*ROTATION*TRACK*ACTIVE GET"), std::string("1"), "kept as run time state");
    require(!ed.document().lights[1].rot_tracking, "not in the document");
    // LIGHT2 SET <LIGHT1>: everything but the name, the attenuations and the director (LIGHT::operator= 005D96F0)
    ed.execute(L1 + "*POSITION SET 9 8 7");
    ed.execute(L1 + "*TYPE SET SPOT");
    ed.execute(L1 + "*NAME SET First");
    ed.execute(L1 + "*EXPONENT SET 17");
    ed.execute(L2 + " SET " + L1);
    require_eq(ed.document().lights[1].exponent, 17.0f, "the copy carries the exponent (LIGHT::operator=)");
    require(ed.document().lights[1].position.pos.x == 9.0f && ed.document().lights[1].type == 2u && ed.document().lights[1].name == "Key Light" && ed.document().lights[1].const_attenuation == 2.5f,
            "copied except name and attenuations");
    require_error(ed, L2 + " SET " + S + "*LIGHT12", "Invalid LIGHT location");
    require_error(ed, L2 + " SET NOWHERE", "Invalid LIGHT location");
}

// ---- Rendercamera::command 00624EB0 with the CP_* helpers ---------------------------------------------------------------------------------------

void test_camera() {
    auto ed = make();
    const std::string K1 = S + "*CAMERA1", K2 = S + "*CAMERA2";
    require_eq(ed.execute(K1 + "*OBJECT_TYPE GET"), std::string("RENDERCAMERA"), "ON[62]");
    ed.execute(K2 + "*POSITION SET 10 -20 30.5");
    require_eq(ed.document().cameras[1].pos.pos.z, 30.5f, "position");
    require_eq(ed.execute(K2 + "*POSITION GET"), std::string("10.000000 -20.000000 30.500000"), "CP_VALUE_TRIPLEFLOAT GET");
    require_error(ed, K2 + "*POSITION SET 1 2", "Command SET needs three floats as arguments");
    require_error(ed, K2 + "*POSITION DELETE", "Location POSITION needs command SET or GET");
    // the CP helpers need exactly one field
    require_error(ed, K2 + "*ZOOM SET 20 30", "Command SET needs one float as argument");
    require_error(ed, K2 + "*ZOOM SET", "Command SET needs one float as argument");
    require_error(ed, K2 + "*ZOOM DELETE", "Location ZOOM needs command SET or GET");
    require_error(ed, K2 + "*LOCK SET maybe", "Command SET needs 1/TRUE/YES/ON or 0/FALSE/NO/OFF as argument");
    require_error(ed, K2 + "*LOCK SET 1 0", "Command SET needs 1/TRUE/YES/ON or 0/FALSE/NO/OFF as argument");
    // ZOOM is the field of view, limited by Set_Fovy to 0.0001 .. 100
    ed.execute(K2 + "*ZOOM SET 60");
    require_eq(ed.document().cameras[1].fovy, 60.0f, "fovy");
    ed.execute(K2 + "*ZOOM SET 150");
    require_eq(ed.document().cameras[1].fovy, 100.0f, "limited above");
    ed.execute(K2 + "*ZOOM SET 0");
    require_eq(ed.document().cameras[1].fovy, 0.000099999997f, "limited below");
    // PAN and TILT turn the saved direction vector (Update_Direction: the length is kept, the vector (0, 0, -length) is turned by the pan about y, then by the tilt about x)
    ed.execute(K2 + "*POSITION SET 0 0 100");
    const doc::Vec3 d0 = ed.document().cameras[1].direction.pos;
    const double len = std::sqrt(static_cast<double>(d0.x * d0.x + d0.y * d0.y + d0.z * d0.z));
    ed.execute(K2 + "*PAN SET 30");
    const auto cam = ed.document().cameras[1];
    const double a = 30.0 * 3.14159265358979323846 / 180.0;
    require(cam.pan == 30.0f && std::fabs(cam.direction.pos.x - f32(-len * std::sin(a))) < 1e-3 && std::fabs(cam.direction.pos.y) < 1e-3 && std::fabs(cam.direction.pos.z - f32(-len * std::cos(a))) < 1e-3,
            "PAN SET turns the direction vector: " + pf(cam.direction.pos.x) + " " + pf(cam.direction.pos.y) + " " + pf(cam.direction.pos.z));
    {  // pan 30 and tilt 10 together: (-L cos t sin p, L sin t, -L cos t cos p), the shape of the corpus cameras (tilt 16.3: y = +L sin t; pan 20: x = -L sin p)
        ed.execute(K2 + "*TILT SET 10");
        const double t = 10.0 * 3.14159265358979323846 / 180.0;
        const auto both = ed.document().cameras[1].direction.pos;
        require(std::fabs(both.x - (-len * std::cos(t) * std::sin(a))) < 1e-3 && std::fabs(both.y - len * std::sin(t)) < 1e-3 && std::fabs(both.z - (-len * std::cos(t) * std::cos(a))) < 1e-3,
                "pan 30 and tilt 10 turn the direction: " + pf(both.x) + " " + pf(both.y) + " " + pf(both.z));
    }
    ed.execute(K2 + "*TILT SET 0");
    require_eq(ed.execute(K2 + "*PAN GET"), std::string("30.000000"), "PAN GET");
    ed.execute(K2 + "*TWIST SET 12");
    require_eq(ed.document().cameras[1].twist, 12.0f, "twist");
    ed.execute(K2 + "*ROTATION SET 1 2 3");  // rot = (tilt, pan, twist) = (x, y, z); no direction update
    require(ed.document().cameras[1].tilt == 1.0f && ed.document().cameras[1].pan == 2.0f && ed.document().cameras[1].twist == 3.0f, "ROTATION SET x y z");
    require_eq(ed.execute(K2 + "*ROTATION GET"), std::string("1.000000 2.000000 3.000000"), "ROTATION GET");
    ed.execute(K2 + "*ROTATION*Y SET 45");
    require_eq(ed.document().cameras[1].pan, 45.0f, "ROTATION*Y is the pan");
    // the focus values
    struct Focus {
        const char* name;
        float doc::CameraDoc::*member;
    };
    const Focus focus[] = {{"FOCAL_PLANE_NEAR", &doc::CameraDoc::focal_plane_near}, {"FOCUS_DISTANCE_OFFSET", &doc::CameraDoc::focus_distance_offset}, {"FOCAL_RANGE_NEAR", &doc::CameraDoc::focal_range_near},
                           {"FOCAL_VALUE_NEAR", &doc::CameraDoc::focal_value_near}, {"FOCAL_PLANE_FAR", &doc::CameraDoc::focal_plane_far}, {"FOCAL_RANGE_FAR", &doc::CameraDoc::focal_range_far},
                           {"FOCAL_VALUE_FAR", &doc::CameraDoc::focal_value_far}, {"FOCAL_F_STOP", &doc::CameraDoc::focal_f_stop}, {"FOCAL_PLANE_INTERNAL", &doc::CameraDoc::focal_plane_internal},
                           {"FOCUS_PLANE", &doc::CameraDoc::focal_plane}, {"FOCUS_BLANK", &doc::CameraDoc::focal_blank}, {"FOCUS_FALLOFF_NEAR", &doc::CameraDoc::focal_falloff_near},
                           {"FOCUS_FALLOFF_FAR", &doc::CameraDoc::focal_falloff_far}, {"FOCUS_MAGNITUDE", &doc::CameraDoc::focal_magnitude}};
    float value = 1.25f;
    for (const auto& f : focus) {
        ed.execute(K2 + "*" + f.name + " SET " + pf(value));
        require_eq(ed.document().cameras[1].*f.member, value, std::string(f.name) + " set");
        require_eq(ed.execute(K2 + "*" + f.name + " GET"), pf(value), std::string(f.name) + " get");
        value += 1.0f;
    }
    // the centre shift: pixels in the commands (output size 1920 x 1080), percent in the file; Rendercamera::Load / Save round trip cx = size / 2 * v / 100
    ed.execute(K2 + "*CENTER_SHIFT_X SET 10");
    ed.execute(K2 + "*CENTER_SHIFT_Y SET -25");
    require(ed.document().cameras[1].cx_percent == 10.0f && ed.document().cameras[1].cy_percent == -25.0f, "centre shift percent");
    require_eq(ed.execute(K2 + "*CENTER_SHIFT_X GET"), std::string("10.000000"), "centre shift x");
    {
        auto c = hd_config();
        c.output_size_x = 0;
        c.output_size_y = 0;
        auto e2 = SceneEditor::new_scene(c, kLoc);
        require_error(e2, K2 + "*CENTER_SHIFT_X SET 10", "output size", true);
    }
    // flags through CP_STATE_BOOL: 1/TRUE/YES/ON and 0/FALSE/NO/OFF
    ed.execute(K2 + "*LOCK SET TRUE");
    ed.execute(K2 + "*EXTERNAL SET ON");
    ed.execute(K2 + "*REMOTE_PLANE SET YES");
    ed.execute(K2 + "*LINK_FOV_BLUR SET 1");
    ed.execute(K2 + "*LINK_FRONT_LENS_OFFSET SET 1");
    const auto c2 = ed.document().cameras[1];
    require(c2.locked && c2.use_external && c2.tracking_remote_focus_active && c2.link_fov_to_focus_blur && c2.use_front_lens_offset, "flags");
    ed.execute(K2 + "*LOCK SET OFF");
    require_eq(ed.execute(K2 + "*LOCK GET"), std::string("0"), "lock off");
    // VIEW: perspective only; the orthogonal frustum is not reconstructed
    require_eq(ed.execute(K2 + "*VIEW GET"), std::string("PERSPECTIVE"), "view");
    ed.execute(K2 + "*VIEW SET PERSPECTIVE");
    require_error(ed, K2 + "*VIEW SET ORTHOGONAL", "frustum", true);
    require_error(ed, K2 + "*VIEW SET SIDEWAYS", "Command SET need PERSPECTIVE or ORTHOGONAL as argument");
    ed.execute(K2 + "*FRUSTUM SET -1 2 -3 4");
    require_eq(ed.execute(K2 + "*FRUSTUM GET"), std::string("-1.0000 2.0000 -3.0000 4.0000"), "FRUSTUM GET (%.4f)");
    ed.execute(K2 + "*FRUSTUM SCROLL 1 2");
    require_eq(ed.execute(K2 + "*FRUSTUM GET"), std::string("0.0000 3.0000 -1.0000 6.0000"), "FRUSTUM SCROLL");
    require_error(ed, K2 + "*FRUSTUM SET 1 2 3", "Command FRUSTUM SET needs arguments left right bottom top");
    // run time state: VISIBLE, VERBOSE, INFINITE_HANDLE (editing_state), 2D tracking: never in the document
    const auto before = ed.document();
    ed.execute(K2 + "*VISIBLE SET 1");
    ed.execute(K2 + "*VERBOSE SET 1");
    ed.execute(K2 + "*INFINITE_HANDLE SET 1");
    ed.execute(K2 + "*2D_TRACKING SET 1");
    ed.execute(K2 + "*2D_PAN_FACTOR SET 3");
    require(ed.document() == before, "run time members stay out of the document");
    require_eq(ed.execute(K2 + "*VERBOSE GET"), std::string("1"), "verbose");
    require_eq(ed.execute(S + "*CAMERA*DATA GET").substr(0, 24), std::string("{ {} {0} {0} {0} {0}  } "), "CAMERA*DATA GET: camera 1");
    {
        const std::string all = ed.execute(S + "*CAMERA*DATA GET");
        // camera 2 has VISIBLE (bit 0 -> 1), INFINITE_HANDLE (bit 1 -> 1) and use_external; lock is off again
        require(all.find("{ {} {1} {1} {1} {0}  } ") != std::string::npos, "camera 2 entry: " + all);
    }
    // DATA GET: 25 values (position, pan, tilt, fovy, the six focal values, verbose, twist, centre shift percent, focus offsets, the defocus flag, ...)
    require_eq(ed.execute(K2 + "*DATA GET"),
               pf(0) + " " + pf(0) + " " + pf(100) + " " + pf(45) + " " + pf(1) + " " + pf(0.000099999997f) + " " + pf(1.25) + " " + pf(3.25) + " " + pf(4.25) + " " + pf(5.25) + " " + pf(6.25) + " " + pf(7.25) + " 1 " +
                   pf(3) + " " + pf(10) + " " + pf(-25) + " " + pf(2.25) + " " + pf(9.25) + " " + pf(8.25) + " 0 " + pf(10.25) + " " + pf(11.25) + " " + pf(12.25) + " " + pf(13.25) + " " + pf(14.25),
               "DATA GET");
    // POSITION SET_RELATIVE turns the offset by the camera's rotation: pan 90 turns +x onto -z of the position
    ed.execute(K2 + "*ROTATION SET 0 90 0");
    ed.execute(K2 + "*POSITION SET 0 0 0");
    ed.execute(K2 + "*POSITION*X SET_RELATIVE 10");
    require(std::fabs(ed.document().cameras[1].pos.pos.x) < 1e-4 && std::fabs(ed.document().cameras[1].pos.pos.z - (-10.0f)) < 1e-4, "set_position_relative");
    // camera 3 takes the values of camera 2 (Rendercamera::operator=): everything but the director
    ed.execute(S + "*CAMERA3 SET " + K2);
    require(ed.document().cameras[2].fovy == ed.document().cameras[1].fovy && ed.document().cameras[2].pos.pos.z == -10.0f && ed.document().cameras[2].cx_percent == 10.0f, "copied");
    require_error(ed, S + "*CAMERA3 SET " + S + "*CAMERA40", "Invalid CAMERA location");
    // the other numbers of CAMERA...: CAMERA_NEAR is a scene setting, not a camera
    ed.execute(S + "*CAMERA_NEAR SET 33");
    require_eq(ed.document().camera_near, 33.0f, "CAMERA_NEAR");
    // tracking, as for the light, plus TRACK_FOCUS_ACTIVE for the rotation
    ed.execute(S + "*TREE ADD");
    ed.execute(K2 + "*ROTATION*TRACK*OBJECT SET " + S + "*TREE*#1");
    require(ed.document().cameras[1].rot_tracking && ed.document().cameras[1].rot_tracking->location == "1", "rotation tracking");
    ed.execute(K2 + "*ROTATION*TRACK*TRACK_FOCUS_ACTIVE SET 1");
    require(static_cast<bool>(ed.document().cameras[1].rot_tracking->track_focus_active), "focus tracking");
    require_error(ed, K2 + "*ROTATION*TRACK*BOGUS GET", "Location TRACK_FOCUS_ACTIVE needs sublocation OBJECT or ACTIVE");
    require_error(ed, K2 + "*NOTHING GET", "unknown location");
    require_eq(ed.execute(K2 + "*TYPE GET"), std::string(), "TYPE answers its (empty) value");
}

// ---- Clipper::command 00541060 ---------------------------------------------------------------------------------------------------------------

void test_clipper() {
    auto ed = make();
    const std::string P1 = S + "*CLIPPER1";
    require_eq(ed.execute(P1 + "*OBJECT_TYPE GET"), std::string("CLIPPER"), "ON[95]");
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1*NAME SET Clip");
    ed.execute(P1 + "*TRACK*OBJECT SET " + S + "*TREE*#1");
    require(ed.document().clippers[0].container && *ed.document().clippers[0].container == "1" && ed.document().clippers[0].track_container_active, "tracking record");
    require_eq(ed.execute(P1 + "*TRACK*OBJECT GET"), S + "*TREE*#1 Clip", "tracked container");
    require_error(ed, P1 + "*TRACK*OBJECT SET nowhere", "invalid location as parameter");
    require_error(ed, P1 + "*TRACK*OBJECT SET " + S + "*TREE*#1*ALPHA", "need CONTAINER location as parameter");
    ed.execute(P1 + "*TRACK*OBJECT SET NONE");
    require(!ed.document().clippers[0].container && !ed.document().clippers[0].track_container_active, "NONE");
    ed.execute(P1 + "*POSITION SET 1 2 3");
    ed.execute(P1 + "*ACTIVE SET 1");
    ed.execute(P1 + "*REVERSE SET 1");
    ed.execute(S + "*CLIPPER2 SET " + P1);
    require(ed.document().clippers[1].active && ed.document().clippers[1].position.pos.z == 3.0f, "copied");
    require(static_cast<bool>(ed.document().clippers[1].reverse_plane), "the reverse flag is copied too");
    require_error(ed, S + "*CLIPPER2 SET " + S + "*CLIPPER9", "Invalid CLIPPER location");
    require_error(ed, S + "*CLIPPER7*ACTIVE GET", "CLIPPER needs number 1 to 6");
}

// ---- CVTarga3200Channel::command 00735550, Targa3200::command 00733AE0 -----------------------------------------------------------------------

void test_targa() {
    auto ed = make();
    const std::string T = S + "*TARGA3200*CHANNEL*1*";
    ed.execute(T + "TARGET SET TARGA3200");
    require_eq(ed.execute(T + "TARGET GET"), std::string("TARGA3200"), "target");
    ed.execute(T + "TARGET SET LIVE_VIDEO");
    require_eq(ed.document().targa->channels[0].target, 2u, "live video");
    require_error(ed, T + "TARGET SET BOGUS", "Location TARGET SET needs INACTIVE, TARGA3200 or LIVE_VIDEO as argument");
    ed.execute(T + "FORMAT SET RGBA");
    require_eq(ed.document().targa->channels[0].format, 1u, "rgba");
    require_error(ed, T + "FORMAT SET BOGUS", "Location FORMAT SET needs RGB or RGBA as argument");
    // percent members: SET stores atof / 100, GET answers value * 100
    ed.execute(T + "POS_X SET 12.5");
    ed.execute(T + "POS_Y SET -5");
    ed.execute(T + "SIZE_X SET 150");
    ed.execute(T + "SIZE_Y SET 50");
    ed.execute(T + "CROP_LEFT SET 1");
    ed.execute(T + "CROP_RIGHT SET 2");
    ed.execute(T + "CROP_TOP SET 3");
    ed.execute(T + "CROP_BOTTOM SET 4");
    const auto c = ed.document().targa->channels[0];
    require(c.pos_x == f32(0.125) && c.pos_y == f32(-0.05) && c.size_x == f32(1.5) && c.size_y == f32(0.5) && c.crop_left == f32(0.01) && c.crop_bottom == f32(0.04), "percent members");
    require_eq(ed.execute(T + "POS_X GET"), pf(static_cast<double>(f32(0.125)) * 100.0), "POS_X GET");
    // limits: audio volume 0 .. 1.33, alpha 0 .. 1, priority 0 .. 100
    ed.execute(T + "AUDIO_VOLUME SET 200");
    require_eq(ed.document().targa->channels[0].audio_volume, f32(1.33), "audio volume limited to 1.33");
    ed.execute(T + "AUDIO_VOLUME SET -4");
    require_eq(ed.document().targa->channels[0].audio_volume, 0.0f, "and to 0");
    ed.execute(T + "ALPHA SET 250");
    require_eq(ed.document().targa->channels[0].alpha, 1.0f, "alpha limited");
    ed.execute(T + "ALPHA SET 40");
    require_eq(ed.document().targa->channels[0].alpha, f32(0.4), "alpha");
    ed.execute(T + "PRIORITY SET 150");
    require_eq(ed.document().targa->channels[0].priority, 100u, "priority limited");
    ed.execute(T + "PRIORITY SET -2");
    require_eq(ed.document().targa->channels[0].priority, 0u, "priority limited below");
    require_error(ed, T + "POS_X DELETE", "Location POS_X needs command SET or GET");
    require_error(ed, T + "NOTHING GET", "Location invalid in TARGA3200*CHANNEL*[1-4]");
    require_eq(ed.execute(T + "HAS_CLIP GET"), std::string("0"), "channels 1 and 2 have no clip");
    require_eq(ed.execute(S + "*TARGA3200*CHANNEL*3*HAS_CLIP GET"), std::string("1"), "channels 3 and 4 do");
    // clip range through timecodes (field period 1001 / 60000): IN <= OUT, the cue follows
    const std::string C3 = S + "*TARGA3200*CHANNEL*3*";
    ed.execute(C3 + "CLIP_OUT SET 00:00:10:00");
    require_eq(ed.execute(C3 + "CLIP_OUT GET"), std::string("00:00:10:00"), "out");
    ed.execute(C3 + "CLIP_IN SET 00:00:04:00");
    require_eq(ed.document().targa->channels[2].clip_in, 4.0f, "in");
    ed.execute(C3 + "CLIP_IN SET 00:00:30:00");
    require_eq(ed.document().targa->channels[2].clip_in, 10.0f, "in is limited by out");
    require_eq(ed.execute(C3 + "CLIP_CUE GET"), std::string("00:00:10:00"), "the cue follows the in point");
    ed.execute(C3 + "CLIP_CUE SET 00:00:02:00");
    require_eq(ed.execute(C3 + "CLIP_CUE GET"), std::string("00:00:10:00"), "the cue is limited to [in, out]");
    ed.execute(C3 + "CLIP_OUT SET 00:00:05:00");
    require_eq(ed.document().targa->channels[2].clip_out, 10.0f, "out is limited by in");
    {  // channel 4 with room between the points: the cue is limited to [in, out] from both sides and follows a moved out point
        const std::string C4 = S + "*TARGA3200*CHANNEL*4*";
        ed.execute(C4 + "CLIP_OUT SET 00:00:10:00");
        ed.execute(C4 + "CLIP_IN SET 00:00:02:00");
        ed.execute(C4 + "CLIP_CUE SET 00:00:30:00");
        require_eq(ed.execute(C4 + "CLIP_CUE GET"), std::string("00:00:10:00"), "the cue is limited by the out point");
        ed.execute(C4 + "CLIP_CUE SET 00:00:08:00");
        require_eq(ed.execute(C4 + "CLIP_CUE GET"), std::string("00:00:08:00"), "a cue inside the range");
        ed.execute(C4 + "CLIP_OUT SET 00:00:05:00");
        require_eq(ed.execute(C4 + "CLIP_CUE GET"), std::string("00:00:05:00"), "the cue follows a moved out point");
        // DATA GET field 13 (has_clip): channels 1 and 2 have none, 3 and 4 have one
        const auto has_clip = [&](int n) {
            std::istringstream in(ed.execute(S + "*TARGA3200*CHANNEL*" + std::to_string(n) + "*DATA GET"));
            std::string word;
            for (int i = 0; i < 13; ++i) in >> word;
            return word;
        };
        require(has_clip(1) == "0" && has_clip(2) == "0" && has_clip(3) == "1" && has_clip(4) == "1", "has_clip in DATA GET");
    }
    ed.execute(C3 + "CLIP_CONTROL PLAY");  // device only
    ed.execute(C3 + "CLIP_AUTORUN SET 1");
    require_eq(ed.execute(C3 + "CLIP_AUTORUN GET"), std::string("1"), "autorun");
    require_error(ed, C3 + "CLIP_CONTROL BOGUS", "Location CLIP_CONTROL needs command DEC_FRAME, STOP, PLAY, INC_FRAME, PAUSE or CUE");
    {
        // CVTarga3200Channel::command 00735550 CLIP_NAME: the name is kept as given; a <clip_root> name is the clip data directory's (VerifyRelativePath 007335C0);
        // clip_in 0, clip_out the video output's clip length - 1 frames (no output: 0)
        auto config = hd_config();
        config.targa_clip_directory = "D:\\Clips";
        auto t = SceneEditor::new_scene(config, kLoc);
        t.execute(C3 + "CLIP_IN SET 00:00:01:00");
        t.execute(C3 + "CLIP_NAME SET <clip_root>\\news\\a.mov");
        require_eq(t.execute(C3 + "CLIP_NAME GET"), std::string("D:/Clips/news/a.mov"), "a <clip_root> clip under the clip data directory");
        require_eq(t.execute(C3 + "CLIP_NAME_RELATIVE GET"), std::string("<clip_root>\\news\\a.mov"), "the relative name as given");
        require_eq(t.document().targa->channels[2].clip_in, 0.0f, "clip_in 0");
        require_eq(t.document().targa->channels[2].clip_out, 0.0f, "no video output: clip_out 0");
        t.execute(C3 + "CLIP_NAME SET <clip_root>a.mov");
        require_eq(t.execute(C3 + "CLIP_NAME GET"), std::string("D:/Clips/a.mov"), "one '/' between directory and name");
        t.execute(C3 + "CLIP_NAME SET x\\y.mov");
        require_eq(t.execute(C3 + "CLIP_NAME GET"), std::string("x/y.mov"), "another name as given, slashes replaced");
        std::string asked;
        config.targa_clip_frames = [&](const std::string& clip) { asked = clip; return 61; };
        auto u = SceneEditor::new_scene(config, kLoc);
        u.execute(C3 + "CLIP_NAME SET <clip_root>b.mov");
        require_eq(asked, std::string("D:/Clips/b.mov"), "GetClipLength is asked for the full name");
        require_eq(u.document().targa->channels[2].clip_out, static_cast<float>(60 * 2 * config.field_period), "clip_out: the length - 1 frames");
    }
    require_error(ed, S + "*TARGA3200*CHANNEL*1 TRIM", "video output", true);
    require_error(ed, S + "*TARGA3200*CHANNEL*1*MASK_IMAGE SET IMAGE*x", "rebuild_alpha_mask_image_for_targa", true);
    ed.execute(S + "*TARGA3200*CHANNEL*1*MASK_IMAGE RESET");
    require_eq(ed.execute(S + "*TARGA3200*CHANNEL*1*ANIMATION GET"), std::string(" "), "no animation");
    // DATA GET of channel 1: id, target, five position / size / crop percents ... as the decompiled format
    require_eq(ed.execute(T + "DATA GET"),
               "0 LIVE_VIDEO " + pf(static_cast<double>(f32(0.125)) * 100.0) + " " + pf(static_cast<double>(f32(-0.05)) * 100.0) + " " + pf(150) + " " + pf(50) + " " + pf(static_cast<double>(f32(0.01)) * 100.0) + " " +
                   pf(static_cast<double>(f32(0.02)) * 100.0) + " " + pf(static_cast<double>(f32(0.03)) * 100.0) + " " + pf(static_cast<double>(f32(0.04)) * 100.0) + " " + pf(static_cast<double>(f32(0.4)) * 100.0) +
                   " 0 0 0 {} 00:00:00:00 00:00:00:00 00:00:00:00 RGBA 0.000000 {} {} {}",
               "DATA GET");
    // the channel numbers and the scene wide members
    require_error(ed, S + "*TARGA3200*CHANNEL*5*TARGET GET", "Location CHANNEL needs number 1 to 4 as sublocation");
    require_eq(ed.execute(S + "*TARGA3200*OBJECT_TYPE GET"), std::string("TARGA3200"), "ON[98]");
}

// ---- SoundChannel::command 0052BB20, CgpClipChannel::command 0071BF00 ----------------------------------------------------------------------

void test_sound_and_cgp() {
    auto ed = make();
    const std::string A = S + "*AUDIO*CHANNEL*2*";
    require_eq(ed.execute(S + "*AUDIO*OBJECT_TYPE GET"), std::string("SOUND"), "ON[107]");
    ed.execute(A + "ACTIVE SET 1");
    require_eq(ed.execute(A + "ACTIVE GET"), std::string("1"), "active");
    ed.execute(A + "AUDIO_VOLUME SET 150");
    require_eq(ed.document().sound.channels[1].volume, 1.0f, "volume limited to 1");
    ed.execute(A + "AUDIO_VOLUME SET 25");
    require_eq(ed.execute(A + "AUDIO_VOLUME GET"), pf(static_cast<double>(f32(0.25)) * 100.0), "volume percent");
    ed.execute(A + "AUDIO_BALANCE SET -250");
    require_eq(ed.document().sound.channels[1].balance, -1.0f, "balance limited to -1");
    ed.execute(A + "3D_ATTENUATION SET 12.5");
    ed.execute(A + "3D_GAIN SET 7");
    ed.execute(A + "DOPPLER*EFFECT SET 3");
    ed.execute(A + "DOPPLER*ACTIVE SET 1");
    const auto ch = ed.document().sound.channels[1];
    require(ch.d3_attenuation == 12.5f && ch.d3_gain == 7.0f && ch.doppler_effect == 3.0f && ch.doppler_active, "3D members");
    require_eq(ed.execute(A + "DATA GET"), "1 1 0 {} 0.000000 0.000000 0.000000 25.000000 -100.000000 12.500000 7.000000 1 3.000000\n", "DATA GET (the engine's line feed stays)");
    // clip range (plain seconds), the cue is run time state
    ed.execute(A + "CLIP_OUT SET 8");
    ed.execute(A + "CLIP_IN SET 2");
    ed.execute(A + "CLIP_CUE SET 5");
    require_eq(ed.execute(A + "CLIP_CUE GET"), std::string("5.000000"), "cue");
    ed.execute(A + "CLIP_CONTROL INC_FRAME");
    require_eq(ed.execute(A + "CLIP_CUE GET"), std::string("6.000000"), "INC_FRAME: the cue + 1 second, inside [in, out]");
    ed.execute(A + "CLIP_IN SET 20");
    require_eq(ed.document().sound.channels[1].clip_in, 8.0f, "in limited by out");
    require_eq(ed.execute(A + "CLIP_CUE GET"), std::string("8.000000"), "the cue follows");
    {
        // SoundChannel::command 0052BB20 CLIP_NAME SET: clip_in = min(clip_out, 0), the cue at least clip_in; without an initialised track clip_out is kept, with one
        // it is the opened sound's play time (VIZSoundGetPlayTime), at least clip_in, and the cue at most clip_out
        ed.execute(A + "CLIP_NAME SET a.wav");
        require_eq(ed.execute(A + "CLIP_NAME GET"), std::string("a.wav"), "the name");
        require_eq(ed.document().sound.channels[1].clip_in, 0.0f, "clip_in 0");
        require_eq(ed.document().sound.channels[1].clip_out, 8.0f, "no track: clip_out kept");
        auto config = hd_config();
        std::pair<int, std::string> opened;
        config.sound_clip_seconds = [&](int channel, const std::string& clip) -> std::optional<double> { opened = {channel, clip}; return 3.5; };
        auto s = SceneEditor::new_scene(config, kLoc);
        s.execute(A + "CLIP_OUT SET 8");
        s.execute(A + "CLIP_CUE SET 6");
        s.execute(A + "CLIP_NAME SET b.wav");
        require(opened.first == 1 && opened.second == "b.wav", "the channel's track opens the clip");
        require_eq(s.document().sound.channels[1].clip_out, 3.5f, "clip_out: the play time");
        require_eq(s.execute(A + "CLIP_CUE GET"), std::string("3.500000"), "the cue at most clip_out");
    }
    require_error(ed, A + "BOGUS GET", "Location invalid in SOUND*CHANNEL*[1-16]");
    require_error(ed, A + "DOPPLER*BOGUS GET", "Location DOPPLER needs ACTIVE or EFFECT as sublocation");
    require_error(ed, S + "*AUDIO*CHANNEL*17*ACTIVE GET", "Location CHANNEL needs number 1 to 16 as sublocation");
    // the 3D object: a container of the scene; the flag without a container is run time state
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1*NAME SET Speaker");
    ed.execute(A + "3D_SOUND*ACTIVE SET 1");
    require(!ed.document().sound.channels[1].d3, "no container, no record");
    require_eq(ed.execute(A + "3D_SOUND*ACTIVE GET"), std::string("1"), "run time flag");
    ed.execute(A + "3D_SOUND*OBJECT SET " + S + "*TREE*#1");
    require(ed.document().sound.channels[1].d3 && ed.document().sound.channels[1].d3->container == "1" && ed.document().sound.channels[1].d3->active, "container record");
    require_eq(ed.execute(A + "3D_SOUND*OBJECT GET"), S + "*TREE*#1 Speaker", "object");
    require_eq(ed.execute(S + "*AUDIO*DATA GET").substr(0, 22), std::string("{ 0 0 0 } { 1 1 1 } { "), "AUDIO DATA GET");
    ed.execute(A + "3D_SOUND*OBJECT SET NONE");
    require(!ed.document().sound.channels[1].d3, "cleared");
    require_error(ed, A + "3D_SOUND*OBJECT SET nowhere", "invalid location as parameter");
    // CGP clip channels
    const std::string G = S + "*CGP_CLIP*CHANNEL*3*";
    require_error(ed, G + "CLIP_NAME SET abc", "Invalid clip name");
    ed.execute(G + "CLIP_NAME SET clip.mov");
    require(ed.document().cgp->channels[2].clip_name == "clip.mov" && ed.document().cgp->channels[2].clip_in == 0.0f && ed.document().cgp->channels[2].clip_out == 3.0f, "a new clip: in 0, out max(3, in)");
    require_eq(ed.execute(G + "DATA GET"), std::string("2 0 {clip.mov} 00:00:00:00 00:00:03:00 00:00:00:00\n"), "DATA GET (the engine's line feed stays)");
    ed.execute(G + "CLIP_OUT SET 00:00:02:00");
    require_eq(ed.execute(G + "CLIP_OUT GET"), std::string("00:00:02:00"), "out");
    require_error(ed, S + "*CGP_CLIP*CHANNEL*8*DATA GET", "Location CHANNEL needs number 1 to 7 as sublocation");
    require_error(ed, S + "*CGP_CLIP*BOGUS GET", "Location CGP_CLIP needs CHANNEL*[1-7] as sublocation");
}

// ---- SCENE::command: S2V, AUTO_KEY_POS, CAMERA_ASPECT, VIDEO*n*MODE, FUNCTION GET -----------------------------------------------------------

void test_scene_setup_commands() {
    auto ed = make();
    ed.execute(S + "*S2V*3 SET Studio 1 2 3 45");
    require_eq(ed.execute(S + "*S2V*3 GET"), std::string("Studio 1.000000 2.000000 3.000000 45.000000"), "S2V entry");
    require_eq(ed.document().s2v[3].rot, 45.0f, "rotation");
    require_error(ed, S + "*S2V*3 SET Studio 1 2 3", "Location S2V and command SET needs 5 parameter");
    require_error(ed, S + "*S2V*11 GET", "Location S2V*number is not correct!");
    require_error(ed, S + "*S2V*3 DELETE", "Location S2V needs sublocation DEFAULT or number of set");
    ed.execute(S + "*S2V*INDEX SET 4");
    require_eq(ed.execute(S + "*S2V*INDEX GET"), std::string("4"), "index");
    require_error(ed, S + "*S2V*INDEX SET 11", "S2V*INDEX out of range");
    require_error(ed, S + "*S2V*10 GET", "one past the ten stored presets", true);
    ed.execute(S + "*AUTO_KEY_POS SET 5 6 7");
    require_eq(ed.execute(S + "*AUTO_KEY_POS GET"), std::string("5.000000 6.000000 7.000000"), "auto key position");
    ed.execute(S + "*AUTO_KEY_POS*Z SET 9");
    require_eq(ed.document().auto_key_pos.pos.z, 9.0f, "AUTO_KEY_POS*Z");
    require_error(ed, S + "*AUTO_KEY_POS SET 1", "Command SET need position X, Y and Z as argument");
    require_eq(ed.execute(S + "*CAMERA_ASPECT GET"), std::string("ASPECT_CONFIG"), "default aspect");
    ed.execute(S + "*CAMERA_ASPECT SET ASPECT_16X9_VERTICAL");
    require_eq(ed.document().camera_aspect, 3u, "vertical");
    ed.execute(S + "*CAMERA_ASPECT SET ASPECT_USER");
    require_eq(ed.execute(S + "*CAMERA_ASPECT GET"), std::string("ASPECT_USER"), "user aspect");
    require_error(ed, S + "*CAMERA_ASPECT SET BOGUS", "location CAMERA_ASPECT SET needs ASPECT_CONFIG, ASPECT_4X3, ASPECT_16X9_HORIZONTAL ASPECT_USER or ASPECT_16X9_VERTICAL as arguments");
    require_eq(ed.execute(S + "*VIDEO*2*MODE GET"), std::string("DEINTERLACED"), "constant");
    ed.execute(S + "*VIDEO*2*MODE SET FIELD");
    require_eq(ed.execute(S + "*VIDEO*2*MODE GET"), std::string("DEINTERLACED"), "SET has no effect");
    // FUNCTION GET of the scene's function list
    require_eq(ed.execute(S + "*FUNCTION GET"), std::string(), "empty list");
    ed.set_plugin_catalog([](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        if (kind != "FUNCTION" || name != "Probe") return std::nullopt;
        PluginSchema s;
        s.name = "Probe";
        return s;
    });
    ed.execute(S + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    require_eq(ed.execute(S + "*FUNCTION GET"), std::string("FUNCTION*Probe "), "FUNCTION GET lists the list's plugins");
}

// ---- the undo list: the objects REMEMBER_START names (undo_update_editor) -----------------------------------------------------------------------

void test_undo_answers() {
    auto ed = make();
    ed.execute("MAIN*UNDOREDO REMEMBER_START " + S + "*LIGHT2 &<Type");
    ed.execute(S + "*LIGHT2*TYPE SET SPOT");
    ed.execute("MAIN*UNDOREDO REMEMBER_END");
    require_eq(ed.execute("MAIN*UNDOREDO UNDO"), "{ LIGHT " + S + "*LIGHT2 } ", "UNDO answers the type and global location of the light");
    require_eq(ed.document().lights[1].type, 3u, "undone");
    require_eq(ed.execute("MAIN*UNDOREDO REDO"), "{ LIGHT " + S + "*LIGHT2 } ", "REDO");
    ed.execute("MAIN*UNDOREDO REMEMBER_START " + S + "*CAMERA1 &<Camera");
    ed.execute(S + "*CAMERA1*ZOOM SET 30");
    ed.execute("MAIN*UNDOREDO REMEMBER_END");
    require_eq(ed.execute("MAIN*UNDOREDO UNDO"), "{ RENDERCAMERA " + S + "*CAMERA1 } ", "the camera's type name is RENDERCAMERA");
    ed.execute(S + "*TREE ADD");
    ed.execute("MAIN*UNDOREDO REMEMBER_START " + S + "*TREE*1*SHADOW_CASTER &<Create");
    ed.execute(S + "*TREE*1*SHADOW_CASTER SET");
    ed.execute("MAIN*UNDOREDO REMEMBER_END");
    require_eq(ed.execute("MAIN*UNDOREDO UNDO"), "{ SHADOW_CASTER " + S + "*TREE*#1*SHADOW_CASTER } ", "container objects");
    require(!ed.document().tree.roots[0].container.shadow_caster, "undone");
}

// ---- saved files: every edit survives the A1 writer and parser ------------------------------------------------------------------------------

void test_payload_round_trip() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(C1 + "*SHADOW_CASTER SET");
    ed.execute(C1 + "*SHADOW_CASTER*LAYER SET 2 4");
    ed.execute(C1 + "*EXTRUSION SET");
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE ADD 1");
    ed.execute(C1 + "*EXTRUSION*PATH*SHAPE*1*HANDLE*LEFT_BIAS SET 33");
    ed.execute(S + "*LIGHT3*COLOR SET 0.1 0.2 0.3");
    ed.execute(S + "*LIGHT3*POSITION*TRACK*OBJECT SET " + S + "*TREE*#1");
    ed.execute(S + "*CAMERA2*PAN SET 12");
    ed.execute(S + "*CAMERA2*CENTER_SHIFT_X SET 7.5");
    ed.execute(S + "*TARGA3200*CHANNEL*2*POS_X SET 33");
    ed.execute(S + "*AUDIO*CHANNEL*1*3D_SOUND*OBJECT SET " + S + "*TREE*#1");
    ed.execute(S + "*CLIPPER1*TRACK*OBJECT SET " + S + "*TREE*#1");
    ed.execute(S + "*S2V*2 SET Name 1 2 3 4");
    const auto bytes = ed.payload();
    const auto parsed = scene_save::parse_scene(bytes);
    require(parsed == ed.document(), "the A1 parser reads back the edited document");
    require(scene_save::write_scene(parsed, {}) == bytes, "and writes the same bytes");
    require(parsed.lights[2].pos_tracking && parsed.lights[2].pos_tracking->location == "1", "tracked container path in the file");
    require(parsed.sound.channels[0].d3 && parsed.sound.channels[0].d3->container == "1", "3D container path in the file");
}

}  // namespace

int main() {
    struct Group {
        const char* name;
        void (*fn)();
    };
    const Group groups[] = {{"shadow caster", test_shadow_caster},
                            {"shadow receiver", test_shadow_receiver},
                            {"projector, projection target, clipper target", test_projector_family},
                            {"extrusion, spline, bezier handle", test_extrusion},
                            {"shader plugin", test_shader_plugin},
                            {"LIGHTn", test_light},
                            {"CAMERAn", test_camera},
                            {"CLIPPERn", test_clipper},
                            {"Targa3200 channels", test_targa},
                            {"sound and CGP channels", test_sound_and_cgp},
                            {"scene setup commands", test_scene_setup_commands},
                            {"undo answers", test_undo_answers},
                            {"payload round trip", test_payload_round_trip}};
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
