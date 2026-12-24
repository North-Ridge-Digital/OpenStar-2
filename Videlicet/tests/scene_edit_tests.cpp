// Phase A2 tests: the scene editor (src/scene_edit). Every group checks the effect of native commands against values derived from the viz.exe functions named in the
// comments (docs/SCENE_EDIT_EVIDENCE.md has the full table), not against the editor's own output. The proof section replays the generated scripts of
// tests/scene_edit/ and compares the SHA-256 of the built payload with the golden value of tests/scene_edit/proofs.tsv; the property section runs random edit /
// undo / redo sequences with fixed seeds and requires that undo-all restores the starting bytes exactly.
#include "scene_edit_property.hpp"
#include "sha256.hpp"
#include "videlicet/scene_edit.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace videlicet;
using namespace videlicet::scene_edit;
using Bytes = std::vector<std::uint8_t>;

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

SceneConfig hd_config() { return SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_hd.txt")); }

const std::string kLoc = "t/unit";
const std::string S = "SCENE*t/unit";

SceneEditor make() { return SceneEditor::new_scene(hd_config(), kLoc); }

// a catalog with one function plugin, one geometry plugin and one shader-less set of parameters
PluginCatalog test_catalog() {
    return [](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        PluginSchema s;
        s.name = std::string(name);
        doc::PluginParameter a, b, c, d;
        d.name = "Count";
        d.type = 2;  // int
        a.name = "Width";
        a.type = 1;  // float
        a.scalar = 0x41200000;  // 10.0f
        b.name = "Label";
        b.type = 8;  // text
        b.text = "x";
        c.name = "Run";
        c.type = 6;  // command
        if (kind == "GEOM" && name == "Rectangle") {
            s.parameters = {a, b, c};
            return s;
        }
        if (kind == "FUNCTION" && name == "Probe") {
            s.parameters = {a, b, c, d};
            return s;
        }
        if (kind == "FUNCTION" && name == "DataTime") {  // its two push buttons
            doc::PluginParameter init = c, reset = c;
            init.name = "Init";
            reset.name = "Reset";
            s.parameters = {b, init, reset};
            return s;
        }
        if (kind == "FUNCTION" && name == "ControlObject") {  // the stops text and the three stop-point buttons (PLUGIN_INIT 10009C80)
            doc::PluginParameter stops = b, store = c, restore = c, remove = c;
            stops.name = "stops";
            stops.text = "";
            store.name = "store_stops";
            restore.name = "restore_stops";
            remove.name = "remove_stops";
            s.parameters = {stops, store, restore, remove};
            return s;
        }
        if (kind == "FUNCTION" && name == "LabelManager") {  // its two push buttons (Register 10002000)
            doc::PluginParameter recalc = c, take = c;
            recalc.name = "Recalculate";
            take.name = "TakecurrentHeight";
            s.parameters = {a, recalc, take};
            return s;
        }
        if (kind == "FUNCTION" && name == "Navigator") {
            s.parameters = {a};
            return s;
        }
        if (kind == "FUNCTION" && name == "Infoed") {  // an info line whose text the plugin builds at run time (catalog PARAM field 17)
            doc::PluginParameter info;
            info.name = "info";
            info.type = 10;
            s.parameters = {a, info};
            s.hidden = {false, false};
            s.info_text = {"", ""};
            s.info_unknown = {false, true};
            return s;
        }
        return std::nullopt;
    };
}

doc::SceneDoc doc_of(SceneEditor& ed) { return ed.document(); }
const doc::ContainerDoc& node(const doc::SceneDoc& d, std::initializer_list<int> path) {
    const std::vector<doc::ContainerNode>* list = &d.tree.roots;
    const doc::ContainerNode* n = nullptr;
    for (int i : path) {
        require(static_cast<std::size_t>(i) < list->size(), "no such container");
        n = &(*list)[static_cast<std::size_t>(i)];
        list = &n->children;
    }
    require(n != nullptr, "empty path");
    return n->container;
}
float f32(double v) { return static_cast<float>(v); }
std::string pf(double v) {  // the engine's "%f" answers
    char buf[64];
    std::snprintf(buf, sizeof buf, "%f", v);
    return buf;
}

// ---- groups -------------------------------------------------------------------------------------------------------------------------------

void test_new_scene() {
    auto ed = make();
    const auto d = ed.document();
    require(d == default_scene(hd_config()), "new scene is default_scene(config)");  // SCENE::SCENE 00646910
    require(d.tree.roots.empty(), "no containers in a new scene");
    require_eq(d.stage.directors.size(), std::size_t(1), "one director");
    require_eq(d.stage.directors[0].name, std::string("Default"), "director name");
    require_eq(d.stage.duration, 10.0, "stage duration");
    const Bytes payload = ed.payload();
    require(!payload.empty(), "payload");
    // the payload is what the A1 writer makes of the document: parsing it back and writing again gives the same bytes
    require(scene_save::write_scene(scene_save::parse_scene(payload), {}) == payload, "payload round trip");
    require_eq(ed.undo_state().undo_steps, 0, "no undo steps");
}

void test_tree() {
    auto ed = make();
    require_eq(ed.execute(S + "*TREE ADD"), std::string("1"), "first node path");  // SCENETREE::add_node(null)
    require_error(ed, S + "*TREE ADD", "need container location");
    require_error(ed, S + "*TREE*1 ADD", "need position to add container");
    require_eq(ed.execute(S + "*TREE*1 ADD RIGHT"), std::string("1/1"), "child path");
    require_eq(ed.execute(S + "*TREE*1/1 ADD BOTTOM"), std::string("1/2"), "sibling path");
    require_eq(ed.execute(S + "*TREE*1/1 ADD TOP"), std::string("1/1"), "TOP inserts before");
    auto d = ed.document();
    require_eq(d.tree.roots.size(), std::size_t(1), "one root");
    require_eq(d.tree.roots[0].children.size(), std::size_t(3), "three children");
    // names, `$` paths
    ed.execute(S + "*TREE*1*NAME SET Top");
    ed.execute(S + "*TREE*1/2*NAME SET Mid");
    ed.execute(S + "*TREE*1/3*NAME SET Last");
    require_eq(ed.execute(S + "*TREE*1/2*NAME GET"), std::string("Mid"), "NAME GET");
    require(ed.object_number("$Top$Mid").has_value(), "$ path finds the node");
    require(!ed.object_number("$Top$Nope").has_value(), "$ path of a missing name");
    ed.execute(S + "*TREE*1/2*NAME SET");  // an empty name becomes "noname" (CONTAINER::set_name)
    require_eq(ed.execute(S + "*TREE*1/2*NAME GET"), std::string("noname"), "empty name");
    // object numbers are stable ids: `#n` addresses the same node after the tree changes
    const auto id = ed.object_number("1/3");
    require(id.has_value(), "id of 1/3");
    ed.execute(S + "*TREE*1/1 ADD TOP");
    require_eq(ed.execute(S + "*TREE*#" + std::to_string(*id) + "*NAME GET"), std::string("Last"), "#n after an insert");
    // copy: answers #<new id>, the copy carries the content and has its own number
    const std::string answer = ed.execute(S + "*TREE*1/4 COPY 1/1 BOTTOM");
    require(answer.size() > 1 && answer[0] == '#', "COPY answers #id");
    d = ed.document();
    require_eq(d.tree.roots[0].children.size(), std::size_t(5), "copy added a sibling");
    require_eq(d.tree.roots[0].children[1].container.name, std::string("Last"), "copy has the source name");
    // move: the node leaves its place; moving into its own subtree does nothing
    ed.execute(S + "*TREE*1/2 MOVE 1/1 TOP");
    d = ed.document();
    require_eq(d.tree.roots[0].children[0].container.name, std::string("Last"), "moved to the top");
    ed.execute(S + "*TREE*1 MOVE 1/1 RIGHT");  // into its own subtree
    require_eq(ed.document().tree.roots[0].children.size(), std::size_t(5), "move into itself is a no-op");
    // delete without a mode promotes the children, ALL removes the subtree
    ed.execute(S + "*TREE*1/1 ADD RIGHT");
    ed.execute(S + "*TREE*1/1 DELETE");
    require_eq(ed.document().tree.roots[0].children.size(), std::size_t(5), "children took the place of the deleted node");
    ed.execute(S + "*TREE*1 DELETE ALL");
    require(ed.document().tree.roots.empty(), "DELETE ALL empties the tree");
    require_error(ed, S + "*TREE*1*NAME SET x", "Valid container location needed");
}

// SCENETREE::command 0065BE50: OPEN_FOLDER (open on the node, collapse_loop 006586E0 below it), SEARCH_RESET, and "invalid command" for the rest
void test_tree_open_folder() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    ed.execute(S + "*TREE*1/1 ADD RIGHT");
    ed.execute(S + "*TREE*1 ADD BOTTOM");
    ed.execute(S + "*TREE OPEN");
    ed.execute(S + "*TREE*1 OPEN_FOLDER 0");
    auto d = ed.document();
    require(d.tree.roots[0].container.open == 0 && d.tree.roots[0].children[0].container.open == 0 && d.tree.roots[0].children[0].children[0].container.open == 0,
            "OPEN_FOLDER 0 closes the node and everything below it");
    require_eq(d.tree.roots[1].container.open, 1u, "the sibling stays open");
    ed.execute(S + "*TREE*1/1 OPEN_FOLDER 5");
    d = ed.document();
    require(d.tree.roots[0].children[0].container.open == 1 && d.tree.roots[0].children[0].children[0].container.open == 1 && d.tree.roots[0].container.open == 0,
            "OPEN_FOLDER <non-zero> opens the node and its subtree only");
    require_error(ed, S + "*TREE OPEN_FOLDER 1", "need container location");
    require_eq(ed.execute(S + "*TREE SEARCH_RESET"), std::string(), "SEARCH_RESET");
    require_error(ed, S + "*TREE*1 SET_OBJECT x", "invalid command");
    require_error(ed, S + "*TREE*1 DROP 1 1", "invalid command");
    // SCENE::command 006411B0: names of other objects sent to a scene end its chain with "unknown location"
    require_error(ed, S + "*VALUE SET 1", "unknown location");
    require_error(ed, S + "*SCREEN_POSITION SET 1 1", "unknown location");
    require_error(ed, S + "*1 GET", "unknown location");
    require_error(ed, S + "*LIGHT9 GET", "LIGHT needs number 1 to 8");
}

void test_container_flags() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    require_eq(ed.execute(c + "*ACTIVE GET"), std::string("1"), "ACTIVE default");
    ed.execute(c + "*ACTIVE SET 0");
    require_eq(ed.document().tree.roots[0].container.active, 0u, "ACTIVE SET 0");
    require_error(ed, c + "*ACTIVE SET 2", "ACTIVE SET needs 0 or 1");
    ed.execute(c + "*OPEN SET 0");
    ed.execute(c + "*LOCK SET 1");
    require_error(ed, c + "*LOCK SET 5", "LOCK SET needs 0 or 1");
    ed.execute(c + "*ROTATION_ORDER SET zyx");
    const auto k = ed.document().tree.roots[0].container;
    require(k.open == 0 && k.locked == 1 && k.rotation_order == 1, "OPEN / LOCK / ROTATION_ORDER");
    require_error(ed, c + "*ROTATION_ORDER SET YXZ", "ROTATION_ORDER SET needs XYZ or ZYX");
    ed.execute(S + "*TREE LOCK_ALL");
    ed.execute(S + "*TREE HIDE_ALL");
    require(ed.document().tree.roots[0].container.locked == 1 && ed.document().tree.roots[0].container.active == 0, "LOCK_ALL / HIDE_ALL");
    require_error(ed, c + "*NO_SUCH_PART SET 1", "invalid sublocation for CONTAINER");  // CONTAINER::command 0057B9D0, end of the chain
    require_error(ed, c + "*LIGHT1 SET 1*1", "invalid sublocation for CONTAINER");
    require_error(ed, c + "*CLOCK GET", "Location CLOCK needs command SET");
    require_error(ed, c + "*CLOCK*DEPEND SET 1", "invalid clock location");
}

// Built-in CLOCK geometry: Create_built_in_object("CLOCK") / GEOMETRY::set_type case 5 / GEOM_CLOCK 0049AB70, GEOM_CLOCK::_command 0049AE10,
// CONTAINER::command CLOCK SET (0057B9D0)
// a container's reference to a pool geometry (0309): its own copy answers GEOMETRY::command; POOL_LOCATION GET / DEACTIVATE / ACTIVATE (004B1810), TYPE REFERENCE (004B0B10)
void test_geometry_reference() {
    auto cfg = hd_config();
    int loads = 0;
    cfg.pool_geometry = [&](const std::string& location) -> std::optional<doc::GeometryDoc> {
        if (location != "GEOM*pool/Cube" && location != "GEOM*pool/Other") return std::nullopt;
        ++loads;
        doc::GeometryDoc g;
        g.type = 1;
        g.name = location.substr(10);
        return g;
    };
    auto ed = SceneEditor::new_scene(cfg, kLoc);
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*GEOM SET GEOM*pool/Cube");
    require_eq(ed.execute(c + "*GEOM*TYPE GET"), std::string("REFERENCE"), "an active reference is REFERENCE");
    require_eq(ed.execute(c + "*GEOM*POOL_LOCATION GET"), std::string("1 GEOM*pool/Cube"), "POOL_LOCATION GET of an active reference");
    require_eq(ed.execute(c + "*GEOM*SHADING GET"), std::string("FLAT"), "the copy answers SHADING");
    ed.execute(c + "*GEOM*SHADING SET SMOOTH");
    require_eq(ed.execute(c + "*GEOM*SHADING GET"), std::string("SMOOTH"), "the copy keeps its changes");
    require(loads == 1, "the copy is loaded once");
    // an imported mesh (GEOM_IMPORTED::_command 0049C800 knows only OBJECT_TYPE GET): GEOMETRY::command 004B1810 answers any other word with "unknown command <verb>"
    require_error(ed, c + "*GEOM*ArrowWidth1 SET 1", "unknown command SET");
    require(ed.execute(c + "*GEOM GET").rfind("GEOM*#", 0) == 0, "GEOM GET names the container's copy (Pool::Create: \"#<n>\")");
    require(std::holds_alternative<std::string>(ed.document().tree.roots[0].container.geometry->object), "the document keeps the 0309 reference");
    require_error(ed, c + "*GEOM*POOL_LOCATION NOPE", "Location POOL_LOCATION needs command GET, DEACTIVATE or ACTIVATE");
    ed.execute(c + "*GEOM*POOL_LOCATION DEACTIVATE");
    require(std::holds_alternative<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object), "DEACTIVATE makes the geometry the container's own");
    require_eq(ed.execute(c + "*GEOM*TYPE GET"), std::string("REFERENCE"), "a deactivated reference is still REFERENCE");
    require_eq(ed.execute(c + "*GEOM*POOL_LOCATION GET"), std::string("0 GEOM*pool/Cube"), "POOL_LOCATION GET names the stored location");
    ed.execute(c + "*GEOM*POOL_LOCATION ACTIVATE");
    require_eq(ed.execute(c + "*GEOM*POOL_LOCATION GET"), std::string("1 GEOM*pool/Cube"), "ACTIVATE without an argument takes the stored location");
    require_eq(ed.execute(c + "*GEOM*SHADING GET"), std::string("FLAT"), "ACTIVATE reloads the pool geometry");
    ed.execute(c + "*GEOM*POOL_LOCATION ACTIVATE GEOM*pool/Other");
    require_eq(ed.execute(c + "*GEOM*POOL_LOCATION GET"), std::string("1 GEOM*pool/Other"), "ACTIVATE <location>");
    ed.execute(c + "*GEOM SET BUILT_IN*GEOM*POLYGON");
    require_eq(ed.execute(c + "*GEOM*POOL_LOCATION GET"), std::string("0 "), "a local geometry");
    require_error(ed, c + "*GEOM*POOL_LOCATION ACTIVATE", "No location to Update Referenced GEOMETRY stored in container");
}

void test_polygon_geometry() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*GEOM SET BUILT_IN*GEOM*POLYGON");
    const auto geo = [&] { return std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object); };
    require(geo().type == 6 && geo().name == "Polygon" && std::get<doc::EPolygon>(geo().data).max_splines == 1u, "polygon geometry type 6, name Polygon, max 1 spline");
    require_eq(ed.execute(c + "*GEOM*TYPE GET"), std::string("POLYGON"), "TYPE GET");
    require_eq(ed.execute(c + "*GEOM*OBJECT_TYPE GET"), std::string("SCENE"), "OBJECT_TYPE GET is ON[EPolygon::get_object_type = 0]");
    require_eq(ed.execute(c + "*GEOM*SPLINE GET_SPLINE_COUNT"), std::string("0"), "no splines");
    require_eq(ed.execute(c + "*GEOM*IMAGE SET IMAGE*x"), std::string(), "IMAGE SET does nothing");
    require_error(ed, c + "*GEOM*SPLINE*1 GET", "the requested SPLINE*1 is not available.");
    require_error(ed, c + "*GEOM*SPLINE IMPORT", "no illustrator file specified");
    require_error(ed, c + "*GEOM*SPLINE DELETE", "delete spline needs valid spline location.");
    require_error(ed, c + "*GEOM*SPLINE COPY SPLINE*1", "error: \"invalid parameter.\"");
    require_error(ed, c + "*GEOM*NO_SUCH GET", "unknown command GET");
    require_error(ed, c + "*GEOM*CLOSED GET", "the requested current spline for CLOSED is not available (no spline editor holds the polygon; the original dereferences a null editor)");
    ed.execute(c + "*GEOM*SPLINE CLEAR_ALL");
    // a spline editor takes the polygon (POLYGON_EDITOR::set_object): no spline, so none is current and RECOMPUTE is sent; the maximum becomes 1000
    using A = SceneEditor::PolygonAttach;
    require(ed.attach_polygon_editor(S + "*TREE*9*GEOM", 5) == A::Unknown, "no container 9");
    require(ed.attach_polygon_editor(c + "*GEOM", 5) == A::AttachedRecompute, "attach to an empty polygon recomputes");
    require(std::get<doc::EPolygon>(geo().data).max_splines == 1000u, "max splines raised to 1000");
    require(ed.attach_polygon_editor(c + "*GEOM", 5) == A::Attached, "the same polygon again changes nothing");
    require_error(ed, c + "*GEOM*CLOSED GET", "the requested current spline for CLOSED is not available");
    require_eq(ed.execute(c + "*GEOM*CLOSED SET 1"), std::string(), "CLOSED SET without a selected spline does nothing");

    // a polygon with splines (as a scene file holds them): two splines, the second without points, styles 0x483 / 0
    auto d = ed.document();
    auto& poly = std::get<doc::EPolygon>(std::get<doc::GeometryDoc>(d.tree.roots[0].container.geometry->object).data);
    poly.max_splines = 4;
    doc::Spline2d s1;
    s1.style = 0x483;
    s1.state = 1;
    doc::SplinePoint p;
    p.handles[0].weight = 0.25f;
    p.handles[0].position = {3, 4};
    s1.points = {p, p};
    doc::Spline2d s2;
    poly.splines = {s1, s2};
    auto ed2 = SceneEditor::from_document(d, hd_config(), kLoc);
    require_eq(ed2.execute(c + "*GEOM*SPLINE GET_SPLINE_COUNT"), std::string("2"), "two splines");
    require(ed2.attach_polygon_editor(c + "*GEOM", 7) == A::AttachedRecompute, "attach selects the first spline");
    const auto poly2 = [&] { return std::get<doc::EPolygon>(std::get<doc::GeometryDoc>(ed2.document().tree.roots[0].container.geometry->object).data); };
    require(poly2().splines[0].state == 0x801 && poly2().splines[1].state == 0, "the first spline is current (0x801), the other unselected");
    require_eq(ed2.execute(c + "*GEOM*CLOSED GET"), std::string("1"), "the current spline is closed (0x80)");
    require_eq(ed2.execute(c + "*GEOM*SMOOTH GET"), std::string("1"), "the current spline is smooth (1)");
    require_error(ed2, c + "*GEOM*CLOSED SET 0", "CLOSED SET of a spline with points", true);
    // SMOOTH SET switches smoothness off (the argument is not read): the handles of every point are cleared
    ed2.execute(c + "*GEOM*SMOOTH SET 1");
    require(poly2().splines[0].style == 0x482 && poly2().splines[0].points[0].handles[0].weight == 0.5f && poly2().splines[0].points[0].handles[0].position[0] == 0.0f,
            "SMOOTH SET toggled the bit off and cleared the handles");
    require_eq(ed2.execute(c + "*GEOM*SMOOTH GET"), std::string("0"), "SMOOTH GET after the toggle");
    require_error(ed2, c + "*GEOM*SMOOTH SET 0", "SMOOTH SET of a spline with points", true);
    require_error(ed2, c + "*GEOM*SPLINE*2 GET", "CSpline::command", true);
    require_error(ed2, c + "*GEOM*SPLINE COPY SPLINE*1 SPLINE*1 SPLINE*1", "error: \"error: can not copy the spline onto itselfe!\"");
    // DELETE: the location word after the head must be ALL; after SPLINE that word is taken as the spline number first
    require_error(ed2, c + "*GEOM*SPLINE*ALL DELETE", "the requested SPLINE*ALL is not available.");
    require_error(ed2, c + "*GEOM*X*Y DELETE", "delete spline needs valid spline location.");
    ed2.execute(c + "*GEOM*X*ALL DELETE");
    require_eq(ed2.execute(c + "*GEOM*SPLINE GET_SPLINE_COUNT"), std::string("0"), "DELETE ALL removed every spline");
    require_error(ed2, c + "*GEOM*CLOSED GET", "the requested current spline for CLOSED is not available");
    // the editor lets go: the polygon has no editor again
    ed2.detach_polygon_editor(7);
    require_error(ed2, c + "*GEOM*SMOOTH GET", "no spline editor holds the polygon");
}

void test_clock_geometry() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*GEOM SET BUILT_IN*GEOM*CLOCK");
    const auto geo = [&] { return std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object); };
    require(geo().type == 5 && geo().name == "Clock", "clock geometry type 5, name Clock");
    require_eq(ed.execute(c + "*GEOM*TYPE GET"), std::string("CLOCK"), "TYPE GET");
    require_eq(ed.execute(c + "*GEOM*OBJECT_TYPE GET"), std::string("CLOCK"), "OBJECT_TYPE GET is ON[61]");
    require_eq(ed.execute(c + "*GEOM*FORMAT GET"), std::string("h:m:s:t"), "constructor format");
    require_eq(ed.execute(c + "*GEOM*ORIENTATION GET"), std::string("LEFT"), "constructor orientation");
    require_eq(ed.execute(c + "*GEOM*KERNING GET"), std::string("0.000000"), "constructor kerning");
    require_eq(ed.execute(c + "*GEOM*FONT GET"), std::string(), "no font");
    require_eq(ed.execute(c + "*GEOM*CLOCK GET"), std::string(), "no clock");
    ed.execute(c + "*GEOM*FORMAT SET m:s");
    ed.execute(c + "*GEOM*ORIENTATION SET CENTER");
    ed.execute(c + "*GEOM*KERNING SET 1.5");
    ed.execute(c + "*GEOM*FONT SET FONT*domestic/02200");
    ed.execute(c + "*GEOM*CLOCK SET CLOCK3");
    require_eq(ed.execute(c + "*GEOM*FORMAT GET"), std::string("m:s"), "FORMAT SET");
    require_eq(ed.execute(c + "*GEOM*ORIENTATION GET"), std::string("CENTER"), "ORIENTATION SET");
    require_eq(ed.execute(c + "*GEOM*KERNING GET"), std::string("1.500000"), "KERNING SET");
    require_eq(ed.execute(c + "*GEOM*FONT GET"), std::string("FONT*domestic/02200"), "FONT SET");
    require_eq(ed.execute(c + "*GEOM*CLOCK GET"), std::string("CLOCK3"), "CLOCK SET");
    // CLOCKPOOL::get_object_for_location 00543500: five characters, atoi of the rest, 0..9
    ed.execute(c + "*GEOM*CLOCK SET CLOCK");
    require_eq(ed.execute(c + "*GEOM*CLOCK GET"), std::string("CLOCK0"), "CLOCK is clock 0");
    require_error(ed, c + "*GEOM*CLOCK SET CLOCK12", "invalid clock location");
    require_error(ed, c + "*GEOM*CLOCK SET CLOC", "invalid clock location");
    require_error(ed, c + "*GEOM*CLOCK SET nothing", "invalid clock location");
    require_error(ed, c + "*GEOM*ORIENTATION SET UP", "ORIENTATION SET need LEFT, CENTER or RIGHT as parameter");
    require_error(ed, c + "*GEOM*FORMAT DELETE", "Location FORMAT needs command SET or GET");
    require_error(ed, c + "*GEOM*FONT SET nothing", "invalid font location");
    require_error(ed, c + "*GEOM*NO_SUCH GET", "unknown command GET");
    // CONTAINER*CLOCK SET: a container without a clock geometry gets one; one that has it keeps its settings
    ed.execute(c + "*CLOCK SET CLOCK5");
    require(geo().type == 5 && std::get<doc::GeomClock>(geo().data).clock == std::optional<std::string>("CLOCK5") &&
                std::get<doc::GeomClock>(geo().data).format == "m:s", "CONTAINER CLOCK SET keeps the clock geometry");
    ed.execute(S + "*TREE*1 ADD BOTTOM");
    ed.execute(S + "*TREE*2*GEOM SET BUILT_IN*GEOM*TEXT");
    ed.execute(S + "*TREE*2*CLOCK SET CLOCK7");
    const auto g2 = std::get<doc::GeometryDoc>(ed.document().tree.roots[1].container.geometry->object);
    require(g2.type == 5 && std::get<doc::GeomClock>(g2.data).clock == std::optional<std::string>("CLOCK7") && std::get<doc::GeomClock>(g2.data).format == "h:m:s:t",
            "CONTAINER CLOCK SET replaces another geometry with a new clock");
    // the generator rebuilds it
    const auto gen = generate_script(ed.document(), hd_config(), kLoc, {}, "IMAGE*pool/scratch");
    require(gen.unreproduced.empty(), "clock geometry generated: " + (gen.unreproduced.empty() ? std::string() : gen.unreproduced.front()));
    auto ed2 = SceneEditor::new_scene(hd_config(), kLoc);
    for (const auto& line : gen.commands) ed2.execute(line);
    require(ed2.payload() == ed.payload(), "generated clock scene replays to the same payload");
}

void test_transformation() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string t = S + "*TREE*1*TRANSFORMATION";
    ed.execute(t + "*POSITION SET 1 2 3");
    ed.execute(t + "*ROTATION SET 10 20 30");
    ed.execute(t + "*SCALING SET 2 3 4");
    auto d = ed.document();
    const auto& tr = node(d, {0}).transformation;
    require(tr.position.pos.x == 1.0f && tr.position.pos.y == 2.0f && tr.position.pos.z == 3.0f, "POSITION SET");
    require(tr.rotation.rot.x == 10.0f && tr.rotation.rot.y == 20.0f && tr.rotation.rot.z == 30.0f, "ROTATION SET");
    require(tr.scaling.scale.x == 2.0f && tr.scaling.scale.y == 3.0f && tr.scaling.scale.z == 4.0f, "SCALING SET");
    require_eq(ed.execute(t + "*POSITION GET"), std::string("1.000000 2.000000 3.000000"), "POSITION GET prints %f");
    {
        // ROTATION*<axis> SET_RELATIVE (ROTATION::set_relative_y 0063D9C0): the turn about the object's own axis, read back as Euler angles. The expectations come from a
        // double precision evaluation of the same matrix product (rotate_x, _y, _z, the axis) and Matrix::get_rotation's formulas.
        auto e = make();
        e.execute(S + "*TREE ADD");
        e.execute(t + "*ROTATION SET 10 20 30");
        e.execute(t + "*ROTATION*Y SET_RELATIVE 15");
        const auto r = node(e.document(), {0}).transformation.rotation.rot;
        require(std::fabs(r.x - 1.1487f) < 2e-4f && std::fabs(r.y - 32.7512f) < 2e-4f && std::fabs(r.z - 33.963f) < 2e-4f, "ROTATION*Y SET_RELATIVE");
        e.execute(t + "*ROTATION SET 0 0 90");
        e.execute(t + "*ROTATION*X SET_RELATIVE 45");
        const auto q = node(e.document(), {0}).transformation.rotation.rot;
        require(std::fabs(q.x) < 1e-4f && std::fabs(q.y - 45.0f) < 1e-4f && std::fabs(q.z - 90.0f) < 1e-4f, "ROTATION*X SET_RELATIVE of a turned object");
        e.execute(t + "*ROTATION SET 0 0 0");
        e.execute(t + "*ROTATION*Z SET_RELATIVE 30");
        require(std::fabs(node(e.document(), {0}).transformation.rotation.rot.z - 30.0f) < 1e-4f, "ROTATION*Z SET_RELATIVE from zero");
    }
    require_error(ed, t + "*POSITION SET 1 2", "", false);  // exactly three fields
    ed.execute(t + "*POSITION*X SET 7.5");
    require_eq(ed.execute(t + "*POSITION*X GET"), std::string("7.500000"), "POSITION*X");
    ed.execute(t + "*SCALING*LOCK SET 2");
    require_eq(ed.document().tree.roots[0].container.transformation.scaling.locking, 2u, "SCALING*LOCK");
    // TRANSFORMATION::command 006767B0: unknown words, the screen data checks
    require_error(ed, t + "*VALUE SET 1", "invalid location");
    require_error(ed, t + "*LOCK GET", "invalid location");
    require_error(ed, t + "*SCREEN_POSITION SET 1", "Command SET need position X, Y as argument");
    require_error(ed, t + "*SCREEN_POSITION RESET", "Location SCREEN_POSITION need command SET or GET");
    require_error(ed, t + "*SCREEN_SIZE ADD", "Location SCREEN_SIZE need command SET or GET");
    require_error(ed, t + "*FULL_2D_SCREEN_DATA SET", "Location SCREEN_POSITION need command  GET");
    require_error(ed, t + "*SCREEN_POSITION SET 1 1", "", true);  // the projection is not reconstructed
    // the centre
    auto ed2 = make();
    ed2.execute(S + "*TREE ADD");
    ed2.execute(S + "*TREE*1*TRANSFORMATION*POSITION SET 5 6 7");
    ed2.execute(S + "*TREE*1*TRANSFORMATION*CENTER SET 10 0 0");
    const auto t2 = ed2.document().tree.roots[0].container.transformation;
    // TRANSFORMATION::set_center 006755F0: the centre is stored negated and the position moves by (new centre - old centre): 5 - (-10 - 0) = 15
    require(t2.center.x == -10.0f && t2.position.pos.x == 15.0f && t2.position.pos.y == 6.0f && t2.position.pos.z == 7.0f, "CENTER SET negates the centre and shifts the position");
}

void test_slots() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    require_eq(ed.execute(c + "*ALPHA GET"), std::string(" "), "no alpha: a blank");
    ed.execute(c + "*ALPHA SET");
    ed.execute(c + "*ALPHA*ALPHA SET 25");
    require_eq(ed.document().tree.roots[0].container.alpha->object.alpha, f32(25.0 / 100.0), "alpha = percent / 100");
    require_error(ed, c + "*ALPHA*ALPHA SET 101", "ALPHA GET needs value between 0.0 and 100.0");
    ed.execute(c + "*ALPHA*ACTIVE SET 0");
    require_eq(ed.document().tree.roots[0].container.alpha->active, 0u, "ACTIVE SET");
    ed.execute(c + "*ALPHA DELETE");
    require(!ed.document().tree.roots[0].container.alpha, "DELETE removes the slot");
    // KEY: render mode words; unknown words give BLEND (KEY::get_int_render_mode 005AF350)
    ed.execute(c + "*KEY SET");
    ed.execute(c + "*KEY*RENDER_MODE SET ADD");
    require_eq(ed.document().tree.roots[0].container.key->object.render_mode, 0u, "KEY ADD = 0");
    ed.execute(c + "*KEY*RENDER_MODE SET bogus");
    require_eq(ed.document().tree.roots[0].container.key->object.render_mode, 1u, "unknown render mode = BLEND");
    // WINDOW_MASK: constructor values (WindowMask::WindowMask 00695080)
    ed.execute(c + "*WINDOW_MASK SET");
    const auto w = *ed.document().tree.roots[0].container.window_mask;
    require(w.object.width == 10.0f && w.object.height == 10.0f && w.object.inherit == 1, "window mask defaults");
    ed.execute(c + "*WINDOW_MASK*POSITION SET 1.5 2.5");
    require(ed.document().tree.roots[0].container.window_mask->object.x == 1.5f, "window mask position");
    require_error(ed, c + "*WINDOW_MASK*POSITION SET 1", "Command POSITION SET need position X and Y as argument");
    // EXPERT: EXPERT::EXPERT 005C2740 defaults, words for the render mode, MIRROR selects 0 for an unknown word
    ed.execute(c + "*EXPERT SET");
    ed.execute(c + "*EXPERT*RENDER_MODE SET MULTIPLY");
    ed.execute(c + "*EXPERT*MIRROR SET MIRROR_Y");
    ed.execute(c + "*EXPERT*BACKSIDE SET 1");
    ed.execute(c + "*EXPERT*SHADE_MODEL SET FLAT");
    ed.execute(c + "*EXPERT*TRANSPARENCY_MODE SET HIGH_QUALITY");
    ed.execute(c + "*EXPERT*WIREFRAME_WIDTH SET 2.5");
    const auto e = ed.document().tree.roots[0].container.expert->object;
    require(e.render_mode == 4 && e.mirror == 2 && e.backside && e.shade_model == 7424 && e.transparency_mode == 3 && e.wireframe_width == 2.5f && e.zbuffer_draw && e.line_antialias,
            "expert members");
    ed.execute(c + "*EXPERT*MIRROR SET whatever");
    require_eq(ed.document().tree.roots[0].container.expert->object.mirror, 0u, "MIRROR with an unknown word");
    require_eq(ed.execute(c + "*EXPERT*RENDER_MODE GET"), std::string("MULTIPLY"), "RENDER_MODE GET");
}

// The words each native command function compares its first location field with: a word it does not know gets its own error (CommandError), a word it knows
// that has no reconstructed op stays an explicit stop (Unreconstructed). One of each per object.
void test_native_unknown_words() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    for (const char* slot : {"ALPHA", "KEY", "WINDOW_MASK", "EXPERT", "MASK_SOURCE", "MASK_TARGET", "MATERIAL"}) ed.execute(c + "*" + slot + " SET");
    // ALPHA::command 00536580, KEY::command 005AF6D0, WindowMask::command 00695300, EXPERT::command 005C15A0, CACHE_SOURCE / CACHE_TARGET 0053F340 / 0053F960, Material::command 005B1C40
    for (const char* slot : {"ALPHA", "KEY", "WINDOW_MASK", "EXPERT", "MASK_SOURCE", "MASK_TARGET", "MATERIAL"}) {
        require_error(ed, c + "*" + slot + "*1 SET 1", "invalid command");
        require_error(ed, c + "*" + slot + "*SHOW SET 1", "invalid command");
        require_error(ed, c + "*" + slot + "*OBJECT_TYPE SET 1", "not reconstructed", true);  // OBJECT_TYPE is one of the words: no native error claimed
    }
    // a known first word with a location below it that no op covers stays a stop
    require_error(ed, c + "*EXPERT*MIRROR*X SET 1", "not reconstructed", true);
    // CONTAINER::command 0057B9D0 GEOM: a verb that is none of its words is its error; GROUP / UNGROUP stay stops
    require_error(ed, c + "*GEOM GET_BUILT_IN", "Location GEOM needs command DELETE, GET, SET, ACTIVE, GROUP, UNGROUP or GET_GROUP");
    require_error(ed, c + "*GEOM GET_GROUPS_DETAIL", "Location GEOM needs command DELETE, GET, SET, ACTIVE, GROUP, UNGROUP or GET_GROUP");
    require_error(ed, c + "*GEOM UNGROUP", "not reconstructed", true);
    require_error(ed, c + "*WINDOW_MASK*TRACK*BOGUS SET 1", "not reconstructed", true);
    require_error(ed, c + "*MATERIAL*SHININESS*X SET 1", "not reconstructed", true);
    // AN_DIRECTOR::command 0043BEA0 -> the director's AN_CHANNEL_EVENT 0041CBE0: an unknown word is "invalid command", except ADD (an event key: a stop)
    const std::string d = S + "*STAGE*DIRECTOR*Default";
    require_error(ed, d + "*1 SET 1", "invalid command");
    require_error(ed, d + "*FOVY SET 1", "invalid command");
    require_error(ed, d + "*END ADD 1", "not reconstructed", true);
    require_error(ed, d + "*SWING SET 1", "not reconstructed", true);  // AN_CHANNEL_BASE::_command SWING of the event channel
    // GEOM_TEXT::_command 004A23E0 returns 0 for a word none of its S4L keys match, and GEOMETRY::command 004B1810 answers "unknown command <verb>"
    ed.execute(c + "*GEOM SET BUILT_IN*GEOM*TEXT");
    require_error(ed, c + "*GEOM*1 SET 1", "unknown command SET");
    require_error(ed, c + "*GEOM*PLANES SET 1", "unknown command SET");
    require_error(ed, c + "*GEOM*SHOW SET 1", "not reconstructed", true);  // S4L SHOW is a key of GEOM_TEXT
    // AN_CONTAINER::command 00431A50: an unknown word is "invalid command"; a group word whose channel is not reconstructed stays a stop
    ed.execute(c + "*ANIMATION CREATE");
    require_error(ed, c + "*ANIMATION*1 SET 1", "invalid command");
    require_error(ed, c + "*ANIMATION*LIGHT1*POSITION*TRACK*OBJECT GET", "invalid command");
    require_error(ed, c + "*ANIMATION*TRANSFORMATION*POSITION*X SET 1", "not reconstructed", true);
    require_error(ed, c + "*ANIMATION*SHADER*X SET 1", "Invalid location SHADER");  // no shader: AN_CONTAINER::command's own error
}

void test_material() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string m = S + "*TREE*1*MATERIAL";
    ed.execute(m + " SET");
    // Material::update_material 005B1640: COLOR SET sets ambient = 0.2 c and diffuse = 0.8 c (clamped at 1), specular and emission 0
    ed.execute(m + "*COLOR SET 0.5 1 0.25");
    auto mat = std::get<doc::MaterialDoc>(ed.document().tree.roots[0].container.material);
    require(mat.ambient.x == f32(0.5 * 0.2000000029802322) && mat.diffuse.y == f32(1.0 * 0.800000011920929) && mat.diffuse.z == f32(0.25 * 0.800000011920929), "COLOR SET derives ambient / diffuse");
    require(mat.specular.x == 0 && mat.emission.x == 0, "COLOR SET clears specular / emission");
    // Material::update_color 005B1820: color = max(diffuse, emission, ambient * 0.2); a bright emission wins
    ed.execute(m + "*EMISSION SET 0.9 0 0");
    mat = std::get<doc::MaterialDoc>(ed.document().tree.roots[0].container.material);
    require(mat.color.x == 0.9f, "EMISSION raises the colour");
    ed.execute(m + "*ALPHA SET 40");
    ed.execute(m + "*SHININESS SET 10");
    mat = std::get<doc::MaterialDoc>(ed.document().tree.roots[0].container.material);
    require(mat.alpha == f32(40.0 / 100.0) && mat.shininess == f32(10.0 * 1.28), "ALPHA percent, SHININESS * 1.28");
    require_eq(ed.execute(m + "*SHININESS GET"), pf(static_cast<double>(mat.shininess) / 1.28), "SHININESS GET");
    require_error(ed, m + "*COLOR SET 1 2", "SET/SET_RGB needs three floats");
    // CONTAINER::command 0057B9D0 MATERIAL GET: "MATERIAL*" + the location of the container's material, a pool element "#<n>" (Pool::Create)
    require_eq(ed.execute(m + " GET"), "MATERIAL*#" + std::to_string(*ed.object_number("1")), "MATERIAL GET names the container's material element");
    ed.execute(m + " SET MATERIAL*pool/mat");  // a pool material is kept as a reference (0308)
    require(std::holds_alternative<std::string>(ed.document().tree.roots[0].container.material), "pool material reference");
    require_eq(ed.execute(m + " GET"), "MATERIAL*#" + std::to_string(*ed.object_number("1")), "MATERIAL GET of a pool material: the container's copy (Has_Location, Pool::Create, operator=)");
    ed.execute(m + " DELETE");
    require(std::holds_alternative<std::monostate>(ed.document().tree.roots[0].container.material), "MATERIAL DELETE");
}

// A4a: the handlers the container-family editors of the Artist UI read their widgets from. Expected texts follow the decompiled formats (addresses in the comments).
void test_editor_handlers() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    ed.execute(S + "*TREE*1/1 ADD BOTTOM");
    const std::string c = S + "*TREE*1";
    // Material::command DATA GET 005B1C40: twelve "%f" (ambient, diffuse, specular, emission), shininess / 1.28, alpha * 100, enlighted "%d"
    ed.execute(c + "*MATERIAL SET");
    ed.execute(c + "*MATERIAL*COLOR SET 0.5 1 0.25");
    ed.execute(c + "*MATERIAL*ALPHA SET 40");
    ed.execute(c + "*MATERIAL*SHININESS SET 10");
    const auto mat = std::get<doc::MaterialDoc>(ed.document().tree.roots[0].container.material);
    std::istringstream data(ed.execute(c + "*MATERIAL*DATA GET"));
    std::vector<std::string> tokens;
    for (std::string t; data >> t;) tokens.push_back(t);
    require_eq(tokens.size(), std::size_t(15), "Material DATA GET has 15 items");
    const double ambient_factor = 0.2000000029802322, diffuse_factor = 0.800000011920929;
    require_eq(tokens[0], pf(f32(0.5 * ambient_factor)), "ambient r");
    require_eq(tokens[4], pf(f32(1.0 * diffuse_factor)), "diffuse g");
    require_eq(tokens[6], pf(0), "specular r");
    require_eq(tokens[9], pf(0), "emission r");
    require_eq(tokens[12], pf(static_cast<double>(mat.shininess) / 1.28), "shininess / 1.28");
    require_eq(tokens[13], pf(static_cast<double>(f32(40.0 / 100.0)) * 100.0), "alpha * 100");
    require_eq(tokens[14], std::string(mat.enlighted ? "1" : "0"), "enlighted");
    // a texture with an image (TEXTURE::command 00669C60): DATA GET names the image by the last part of its pool location, the buttons are all enabled, the picture-dependent
    // answers (INFO, COMPRESSION_LOCK) are explicit errors, a second image disables the quality buttons and forces optimize to MEMORY
    const std::string k = S + "*TREE*1/1";
    ed.execute(k + "*IMAGE SET IMAGE*pool/pic");
    std::istringstream tex(ed.execute(k + "*TEXTURE*DATA GET"));
    tokens.clear();
    for (std::string t; tex >> t;) tokens.push_back(t);
    require_eq(tokens[9], pf(static_cast<double>(ed.document().tree.roots[0].children[0].container.texture->object.resolution_value) * 100.0), "effect value * 100");
    require_eq(tokens[10], std::string("BLUR"), "effect type");
    require_eq(tokens[12], std::string("100.000000"), "blend value without a second image");
    require(ed.execute(k + "*TEXTURE*DATA GET").find("IMAGE*pool/pic pic {} {}") != std::string::npos, "image location and name, no second image");
    require_eq(ed.execute(k + "*TEXTURE*INVALID_BUTTONS GET"), std::string(), "no disabled buttons with one image");
    require_error(ed, k + "*TEXTURE*INFO GET", "TEXTURE INFO GET", true);
    require_error(ed, k + "*TEXTURE*COMPRESSION_LOCK GET", "COMPRESSION_LOCK", true);
    // REFERENCE (dyna_texture_editor.itk): without SceneConfig::pool_image_dynamic whether a pool picture is dynamic is unknown; a texture whose image is no dynamic
    // picture answers the original's error
    require_error(ed, k + "*TEXTURE*REFERENCE SET NO", "TEXTURE REFERENCE of a pool image", true);
    {
        // with the pool's answer: a subscene picture is "DYNAMIC YES" in DATA GET (fields 24 / 25: is_db) and REFERENCE GET answers YES; a still picture is "{} {}" and
        // REFERENCE answers the original's error
        auto dyn_cfg = hd_config();
        dyn_cfg.pool_image_dynamic = [](const std::string& location) -> std::optional<std::uint32_t> {
            if (location == "IMAGE*pool/dyn") return 2u;
            if (location == "IMAGE*pool/still") return 0u;
            return std::nullopt;
        };
        auto d = SceneEditor::new_scene(dyn_cfg, kLoc);
        d.execute(S + "*TREE ADD");
        const std::string t = S + "*TREE*1";
        d.execute(t + "*IMAGE SET IMAGE*pool/dyn");
        const std::string data = d.execute(t + "*TEXTURE*DATA GET");
        require(data.size() >= 18 && data.compare(data.size() - 18, 18, "DYNAMIC YES {} {} ") == 0, "DATA GET of a dynamic pool picture: " + data);
        require_eq(d.execute(t + "*TEXTURE*REFERENCE GET"), std::string("YES"), "REFERENCE GET of a pool picture");
        require_error(d, t + "*TEXTURE*REFERENCE SET NO", "SET NO of a pool picture", true);
        d.execute(t + "*IMAGE SET IMAGE*pool/still");
        const std::string still = d.execute(t + "*TEXTURE*DATA GET");
        require(still.compare(still.size() - 12, 12, "{} {} {} {} ") == 0, "DATA GET of a still pool picture: " + still);
        require_error(d, t + "*TEXTURE*REFERENCE GET", "No image or image is not dynmaic");
    }
    ed.execute(k + "*TEXTURE*IMAGE RESET");
    require_error(ed, k + "*TEXTURE*REFERENCE GET", "No image or image is not dynmaic");
    ed.execute(k + "*IMAGE SET IMAGE*pool/pic");
    // a word TEXTURE::command 00669C60 does not have (the Texture editor's anisotropic filter)
    require_error(ed, k + "*TEXTURE*ANISOTROPY SET 4", "invalid command");
    require_error(ed, k + "*TEXTURE*BLEND_VALUE SET 50", "BLEND_VALUE SET", true);
    ed.execute(k + "*TEXTURE*IMAGE2 SET IMAGE*pool/second");
    require_eq(ed.execute(k + "*TEXTURE*IMAGE2 GET"), std::string("IMAGE*pool/second"), "IMAGE2 GET");
    require_eq(ed.execute(k + "*TEXTURE*INVALID_BUTTONS GET"), std::string("MEMORY QUALITY "), "a second image disables MEMORY / QUALITY (TEXTURE::set_optimize forces MEMORY)");
    ed.execute(k + "*TEXTURE*IMAGE2 RESET");
    require_eq(ed.execute(k + "*TEXTURE*IMAGE2 GET"), std::string(), "IMAGE2 RESET");
    // GEOM TYPE GET (GEOMETRY::get_type_name 004B0B10) and the pool location of an unpooled geometry
    ed.execute(S + "*TREE*1/2*GEOM SET BUILT_IN*GEOM*TEXT");
    require_eq(ed.execute(S + "*TREE*1/2*GEOM*TYPE GET"), std::string("TEXT"), "GEOM TYPE GET of a text");
    require_eq(ed.execute(S + "*TREE*1/2*GEOM*POOL_LOCATION GET"), std::string("0 "), "POOL_LOCATION GET of a geometry that is not from the pool");
    // GEOMETRY::command 004B1810 LOD: sublocations by their first four characters; the level numbers the geometry reference editor sends are errors of the original
    {
        const std::string g = S + "*TREE*1/2*GEOM*LOD";
        require_error(ed, g + "*1*PERCENT SET 50", "Location LOD needs sublocation 1 to 6, sublocation REBUILD or Command REBUILD");
        require_error(ed, g + "*DATA GET", "Location LOD needs sublocation 1 to 6, sublocation REBUILD or Command REBUILD");
        require_eq(ed.execute(g + " REBUILD"), std::string(), "LOD REBUILD");
        require_error(ed, g + " GET", "Location LOD needs REBUILD as command");
        require_eq(ed.execute(g + "*REBUILD GET"), std::string("1"), "LOD*REBUILD GET");
        require_error(ed, g + "*REBUILD SET 1", "Location REBUILD needs GET as command");
        ed.execute(g + "*ACTI SET 3");
        require_eq(ed.execute(g + "*ACTIVE GET"), std::string("3"), "LOD*ACTI is ACTIVE (S4L)");
        require_error(ed, g + "*ACTIVE SET 7", "Command SET needs 0 to 6 as parameter");
        require_error(ed, g + "*SCALE BOGUS", "Location SCALE needs GET or SET as command");
    }
    // GUI_TEXT (the text editor's edit buffer, GEOM_TEXT 0049E...): SET stores the text with a line feed; TBOX*SHOW is run time state
    ed.execute(S + "*TREE*1/2*GEOM*TEXT SET Hello");
    require_eq(ed.execute(S + "*TREE*1/2*GEOM*TBOX*SHOW GET"), std::string("0"), "TBOX SHOW is off by default");
    ed.execute(S + "*TREE*1/2*GEOM*TBOX*SHOW SET 1");
    require_eq(ed.execute(S + "*TREE*1/2*GEOM*TBOX*SHOW GET"), std::string("1"), "TBOX SHOW SET");
    // window mask tracking (WindowMask::command 00695300): OBJECT GET answers "<global location> <name>"
    ed.execute(c + "*WINDOW_MASK SET");
    ed.execute(S + "*TREE*1/2*NAME SET Side");
    ed.execute(c + "*WINDOW_MASK*TRACK*OBJECT SET " + S + "*TREE*1/2");
    require_eq(ed.execute(c + "*WINDOW_MASK*TRACK*ACTIVE GET"), std::string("1"), "tracking switches itself on");
    const auto tracked = ed.execute(c + "*WINDOW_MASK*TRACK*OBJECT GET");
    require(tracked.rfind(S + "*TREE*#", 0) == 0 && tracked.size() > 5 && tracked.substr(tracked.size() - 5) == " Side", "TRACK OBJECT GET: global location and name: " + tracked);
    ed.execute(c + "*WINDOW_MASK*TRACK*OBJECT SET NONE");
    require_eq(ed.execute(c + "*WINDOW_MASK*TRACK*ACTIVE GET"), std::string("0"), "NONE clears the flag");
    require_eq(ed.execute(c + "*WINDOW_MASK*TRACK*OBJECT GET"), std::string(), "NONE clears the object");
    require_error(ed, c + "*WINDOW_MASK*TRACK*OBJECT SET " + S + "*TREE*9", "invalid location as parameter");
    // BOUNDING_BOX / STATISTICS of a subtree without active geometry; with one the vertex data is needed (explicit error, the blocking function is named)
    ed.execute(S + "*TREE*1 ADD BOTTOM");  // a second root: "2"
    require_eq(ed.execute(S + "*TREE*2*BOUNDING_BOX GET"), std::string("0 0 0 0 0 0 0 0 0"), "BOUNDING_BOX GET without geometry");
    require_eq(ed.execute(S + "*TREE*2*STATISTICS GET"), std::string("1 0 0"), "STATISTICS GET: one container, no vertices, no triangles");
    require_error(ed, S + "*TREE*1/2*BOUNDING_BOX GET", "GEOMETRY", true);
    // SHADER slot: no shader answers a blank; a function-less scene object has no NUMBER_OF_MASK_BITS other than 6 / 8
    require_eq(ed.execute(c + "*SHADER GET"), std::string(" "), "no shader: a blank");
}

// The engine's probes (SceneConfig::picture_probe / subtree_probe, docs/ARTIST_GL.md): TEXTURE INFO / COMPRESSION_LOCK of a loaded picture, BOUNDING_BOX / STATISTICS of a subtree
// with a geometry. The expected texts are those of CONTAINER::command 0057B9D0 ("%f" x 9, "%d %d %d") and TEXTURE::command 00669C60.
void test_engine_probes() {
    auto config = hd_config();
    std::vector<std::string> asked;
    config.picture_probe = [&](const std::string& name) -> std::optional<SceneConfig::PictureProbe> {
        asked.push_back(name);
        if (name == "IMAGE*pool/pic") return SceneConfig::PictureProbe{64, 32, true, std::nullopt};
        if (name == "IMAGE*pool/open") return SceneConfig::PictureProbe{8, 4, false, std::uint32_t(16384)};
        return std::nullopt;
    };
    std::uint32_t asked_number = 0;
    bool asked_statistics = false;
    config.subtree_probe = [&](std::uint32_t number, bool statistics) -> std::optional<SceneConfig::SubtreeProbe> {
        asked_number = number;
        asked_statistics = statistics;
        SceneConfig::SubtreeProbe probe;
        probe.statistics = {3, 20, 5};
        if (!statistics) probe.bounding_box = std::array<float, 9>{-10, -5, 0, 10, 5, 2.5f, 20, 10, 2.5f};
        return probe;
    };
    auto ed = SceneEditor::new_scene(config, kLoc);
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    ed.execute(S + "*TREE*1/1 ADD BOTTOM");
    const std::string k = S + "*TREE*1/1";
    ed.execute(k + "*IMAGE SET IMAGE*pool/pic");
    require_eq(ed.execute(k + "*TEXTURE*COMPRESSION_LOCK GET"), std::string("YES"), "a picture that stored a compression mode is locked (m_bChangeCompression false)");
    require_error(ed, k + "*TEXTURE*INFO GET", "Texturemanager::get_memory_usage_for_image", true);  // the texture was never defined by an engine frame
    ed.execute(k + "*IMAGE SET IMAGE*pool/open");
    require_eq(ed.execute(k + "*TEXTURE*COMPRESSION_LOCK GET"), std::string("NO"), "an unlocked picture");
    require_eq(ed.execute(k + "*TEXTURE*INFO GET"), std::string("8 4 16384"), "INFO GET: width, height, the texture's size");
    ed.execute(k + "*IMAGE SET IMAGE*pool/none");
    require_error(ed, k + "*TEXTURE*COMPRESSION_LOCK GET", "not in the pool", true);
    require(!asked.empty() && asked.back() == "IMAGE*pool/none", "the probe is asked with the texture's image");
    // a subtree with an active geometry: the engine's meshes
    ed.execute(S + "*TREE*1/2*GEOM SET BUILT_IN*GEOM*TEXT");
    const auto box = ed.execute(S + "*TREE*1/2*BOUNDING_BOX GET");
    require_eq(box, std::string("-10.000000 -5.000000 0.000000 10.000000 5.000000 2.500000 20.000000 10.000000 2.500000"), "BOUNDING_BOX GET: low, high, size with %f");
    require(!asked_statistics && asked_number != 0, "the probe is asked for the container's number");
    require_eq(ed.execute(S + "*TREE*1/2*STATISTICS GET"), std::string("3 20 5"), "STATISTICS GET: containers, vertices, primitives");
    require(asked_statistics, "the statistics were asked for");
}

// Plugin::command DATA GET 00607C60: one " { <value> 1 1 } " item per visible parameter by type; hidden parameters are skipped; a plugin that sets GUI state at run time is an explicit error
void test_plugin_data_get() {
    const auto catalog = [](std::string_view, std::string_view name) -> std::optional<PluginSchema> {
        if (name != "Probe" && name != "Dyn") return std::nullopt;
        PluginSchema s;
        s.name = std::string(name);
        doc::PluginParameter a, b, c, d, e;
        a.name = "Width";
        a.type = 1;
        a.scalar = 0x41200000;  // 10.0f
        b.name = "Label";
        b.type = 8;
        b.text = "say \"hi\"";
        c.name = "Run";
        c.type = 6;
        d.name = "Count";
        d.type = 2;
        d.scalar = 7;
        e.name = "About";
        e.type = 10;
        doc::PluginParameter g;
        g.name = "Enabled";
        g.type = 3;
        g.scalar = 1;
        s.parameters = {a, b, c, d, g, e};
        s.hidden = {false, false, true, false, false, false};
        s.info_text = {"", "", "", "", "", "Probe info"};
        s.gui_state_dynamic = name == "Dyn";
        return s;
    };
    auto ed = make();
    ed.set_plugin_catalog(catalog);
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    // float "%f"; text in quotes with the GUI's escaping; the hidden command skipped; int; info "<text>" with the shown flag only
    require_eq(ed.execute(c + "*FUNCTION*Probe*DATA GET"), std::string(" { 10.000000 1 1 }  { \"say \\\"hi\\\"\" 1 1 }  { 7 1 1 }  { 1 1 1 }  { \"Probe info\" 1 }"), "DATA GET");
    ed.execute(c + "*FUNCTION SET BUILT_IN*FUNCTION*Dyn");
    require_error(ed, c + "*FUNCTION*Dyn*DATA GET", "evSendGuiStatus", true);
    // INVOKE (Plugin::command 00607C60): a parameter that is not a push button runs nothing and answers an empty line; the registered push button is an explicit gap
    require_eq(ed.execute(c + "*FUNCTION*Probe*Count INVOKE"), std::string(), "INVOKE of a non-button parameter is a no-op");
    require_eq(ed.execute(c + "*FUNCTION*Probe*NoSuchParameter INVOKE"), std::string(), "INVOKE of an unregistered name is a no-op");
    require_error(ed, c + "*FUNCTION*Probe*Run INVOKE", "PLUGIN_EXEC_ACTION", true);
    // an edit of a function plugin is remembered as a FUNCTION_PLUGIN (the UI's undo_update_editor refreshes the generated function editor on that type)
    ed.execute("UNDOREDO REMEMBER_START " + c + "*FUNCTION*Probe &<function");
    ed.execute(c + "*FUNCTION*Probe*Count SET 9");
    ed.execute("UNDOREDO REMEMBER_END");
    const std::string undone = ed.execute("UNDOREDO UNDO");
    require(undone.rfind("{ FUNCTION_PLUGIN " + S + "*TREE*#", 0) == 0 && undone.size() > 18 && undone.compare(undone.size() - 18, 18, "*FUNCTION*Probe } ") == 0, "UNDO names a function plugin: " + undone);
    require_eq(ed.execute(c + "*FUNCTION*Probe*Count GET"), std::string("7"), "and restores the value");
}

void test_texture_and_image() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    const std::string c = S + "*TREE*1/1";
    // TEXTURE SET needs the location of a texture to copy; without one the engine says so
    require_error(ed, c + "*TEXTURE SET", "texture location invalid");
    // IMAGE SET (CONTAINER::command): creates the texture, sets the image, and CONTAINER::Update_texture_geom 0057B580 creates the picture geometry (type 3, "Image")
    ed.execute(c + "*IMAGE SET IMAGE*pool/pic");
    auto k = ed.document().tree.roots[0].children[0].container;
    require(k.texture && k.texture->active == 1, "texture created and active");
    require(std::get<std::string>(k.texture->object.image) == "IMAGE*pool/pic", "image reference");
    require(k.geometry && k.geometry->active == 1, "picture geometry active");
    const auto& g = std::get<doc::GeometryDoc>(k.geometry->object);
    require(g.type == 3 && g.name == "Image" && g.detail_setting == 999 && g.lod_used == 1 && g.shading == 1 && g.shading_angle == 60.0f, "picture geometry constructor values");
    // CONTAINER::command 0057B9D0 refuses GEOM sub commands on a type 3 geometry (and ACTIVE with them); GET_GROUP, TYPE and DELETE still answer
    require_error(ed, c + "*GEOM*NAME SET #422", "Container holds no GEOM reference");
    require_error(ed, c + "*GEOM*ACTIVE SET 0", "Container holds no GEOM reference");
    require_error(ed, c + "*GEOM*NAME GET", "Container holds no GEOM reference");
    // the generator therefore reports a picture geometry field that differs instead of writing a command for it
    {
        auto doc = ed.document();
        std::get<doc::GeometryDoc>(doc.tree.roots[0].children[0].container.geometry->object).name = "#422";
        const auto gen = generate_script(doc, hd_config(), kLoc, {}, "IMAGE*pool/scratch");
        bool noted = false;
        for (const auto& n : gen.unreproduced) noted = noted || n.find("picture geometry field not reachable by command") != std::string::npos;
        require(noted, "generator notes the picture geometry name");
        for (const auto& line : gen.commands) require(line.find("GEOM*NAME") == std::string::npos, "no GEOM*NAME line for a picture geometry: " + line);
    }
    // a second image keeps the geometry; GEOM DELETE brings it back because the texture is still there
    ed.execute(c + "*IMAGE SET IMAGE*pool/other");
    ed.execute(c + "*GEOM DELETE");
    require(ed.document().tree.roots[0].children[0].container.geometry.has_value(), "GEOM DELETE re-creates the picture geometry");
    // QUALITY acts on the image: it works with one
    ed.execute(c + "*TEXTURE*QUALITY SET LINEAR");
    require_eq(ed.document().tree.roots[0].children[0].container.texture->object.quality, 2u, "QUALITY LINEAR");
    require_eq(ed.execute(c + "*TEXTURE*QUALITY GET"), std::string("LINEAR"), "QUALITY GET");
    // TEXTURE SET from another container's texture copies the texture (TEXTURE::operator=)
    ed.execute(S + "*TREE*1/1 ADD BOTTOM");
    ed.execute(S + "*TREE*1/2*TEXTURE SET " + S + "*TREE*1/1*TEXTURE");
    require(ed.document().tree.roots[0].children[1].container.texture->object.quality == 2u, "texture copied");
    // TEXTURE DELETE removes the picture geometry with it
    ed.execute(c + "*TEXTURE DELETE");
    k = ed.document().tree.roots[0].children[0].container;
    require(!k.texture && !k.geometry, "TEXTURE DELETE removes texture and picture geometry");
    // a texture without an image has no QUALITY SET (the engine reads the image)
    ed.execute(S + "*BACKGROUND*IMAGE*MAPPING SET LINEAR");
    require_error(ed, S + "*BACKGROUND*IMAGE*QUALITY SET MIPMAP", "TEXTURE holds no IMAGE reference");
    // the background texture quality is reachable through an image: set, quality, reset (set_image(null) keeps the quality)
    ed.execute(S + "*BACKGROUND*IMAGE*IMAGE SET IMAGE*pool/pic");
    ed.execute(S + "*BACKGROUND*IMAGE*QUALITY SET MIPMAP");
    ed.execute(S + "*BACKGROUND*IMAGE*IMAGE RESET");
    const auto d = ed.document();
    require(d.background_image.quality == 3 && std::holds_alternative<std::monostate>(d.background_image.image), "quality 3 without an image");
}

void test_text() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string g = S + "*TREE*1*GEOM";
    ed.execute(g + " SET BUILT_IN*GEOM*TEXT");
    ed.execute(g + "*TEXT SET Hello World");
    ed.execute(g + "*FONT SET FONT*pool/Arial");
    ed.execute(g + "*KERNING SET -1.5");
    ed.execute(g + "*LINE_SPACING SET 2");
    ed.execute(g + "*WORD_SPACING SET 3.25");
    ed.execute(g + "*ORIENTATION SET RIGHT");
    ed.execute(g + "*VERTICAL_ORIENTATION SET first");
    ed.execute(g + "*STYLE SET B2");
    ed.execute(g + "*QUALITY SET HIGH");
    ed.execute(g + "*SHARPEN SET 0.5");
    ed.execute(g + "*TBOX*WIDTH SET 120");
    ed.execute(g + "*TBOX*STATE SET 1");
    ed.execute(g + "*DIRECTION SET TOP_TO_BOTTOM");
    ed.execute(g + "*BBOX_STYLE SET OLD_STYLE");
    const auto t = std::get<doc::GeomText>(std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object).data);
    require(t.text == "Hello World\n" && t.font && *t.font == "FONT*pool/Arial", "text and font (GEOM_TEXT::set_text 0049EAC0 appends the line feed)");
    require(t.kerning == -1.5f && t.line_spacing == 2.0f && t.word_spacing == 3.25f, "spacing members (GEOM_TEXT::set_kerning 0049E770 ...)");
    require(t.orientation == 2 && t.v_orientation == 6 && t.font_style == 2 && t.text_quality == 1 && t.sharpen == 0.5f, "orientation words, style, quality, sharpen");
    require(t.box_width == 120.0f && t.box_active && t.text_direction == 2 && t.bbox_method == 0, "box, direction, bbox style");
    // STYLE: any other word leaves font_style at -1 (GEOM_TEXT::command STYLE SET)
    ed.execute(g + "*STYLE SET plain");
    require_eq(std::get<doc::GeomText>(std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object).data).font_style, 0xFFFFFFFFu, "STYLE with an unknown word");
    require_error(ed, g + "*ORIENTATION SET up", "ORIENTATION SET need LEFT, CENTER, RIGHT or CHAR as parameter");
    require_error(ed, g + "*QUALITY SET best", "QUALITY SET need NORMAL or HIGH as parameter");
    // the words are matched by their first four characters (S4L)
    ed.execute(g + "*ORIENTATION SET centered");
    require_eq(ed.execute(g + "*ORIENTATION GET"), std::string("CENTER"), "S4L matching");
    // CLOCK*LOOP: atoi != 0 (the byte is 0 or 1; other bytes in files are the constructor's uninitialised bool)
    ed.execute(g + "*CLOCK*LOOP SET 7");
    require_eq(ed.execute(g + "*CLOCK*LOOP GET"), std::string("1"), "CLOCK*LOOP SET 7");
    ed.execute(g + "*CLOCK*LOOP SET 0");
    require_eq(std::get<doc::GeomText>(std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object).data).clock_loop.byte, std::uint8_t(0), "CLOCK*LOOP SET 0");
    // the rest of GEOM_TEXT::command 004A23E0's CLOCK branch: the members, their words and the original's error texts
    ed.execute(g + "*CLOCK*SYNC SET COUNT_SYNC_DIG");
    ed.execute(g + "*CLOCK*DEPEND SET DEPEND_OFFSET");
    ed.execute(g + "*CLOCK*DIRECTION SET DOWN");
    ed.execute(g + "*CLOCK*UPDATE_TEXT SET 0");
    ed.execute(g + "*CLOCK*USEFIXED SET 5");
    ed.execute(g + "*CLOCK*OFFSET SET -12");
    ed.execute(g + "*CLOCK*FIXED SET 33.5");
    ed.execute(g + "*CLOCK*MINTIME SET 1.25");
    ed.execute(g + "*CLOCK*MAXTIME SET 90");
    ed.execute(g + "*CLOCK*FORMAT SET %H:%M");
    require_eq(ed.execute(g + "*CLOCK*SYNC GET"), std::string("COUNT_SYNC_DIG"), "CLOCK*SYNC");
    require_eq(ed.execute(g + "*CLOCK*DEPEND GET"), std::string("DEPEND_OFFSET"), "CLOCK*DEPEND");
    require_eq(ed.execute(g + "*CLOCK*DIRECTION GET"), std::string("DOWN"), "CLOCK*DIRECTION");
    require_eq(ed.execute(g + "*CLOCK*UPDATE_TEXT GET"), std::string("0"), "CLOCK*UPDATE_TEXT");
    require_eq(ed.execute(g + "*CLOCK*USEFIXED GET"), std::string("1"), "CLOCK*USEFIXED: atoi != 0");
    require_eq(ed.execute(g + "*CLOCK*OFFSET GET"), std::string("-12"), "CLOCK*OFFSET");
    require_eq(ed.execute(g + "*CLOCK*FIXED GET"), std::string("33.500000"), "CLOCK*FIXED");
    require_eq(ed.execute(g + "*CLOCK*MINTIME GET"), std::string("1.250000"), "CLOCK*MINTIME");
    require_eq(ed.execute(g + "*CLOCK*MAXTIME GET"), std::string("90.000000"), "CLOCK*MAXTIME");
    require_eq(ed.execute(g + "*CLOCK*FORMAT GET"), std::string("%H:%M"), "CLOCK*FORMAT");
    require_eq(ed.execute(g + "*CLOCK*STATE GET"), std::string("0"), "CLOCK*STATE GET");
    require_eq(ed.execute(g + "*CLOCK*POSITION GET"), std::string("-1"), "CLOCK*POSITION GET: the constructor's \"-1\"");
    {
        const auto c = std::get<doc::GeomText>(std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object).data);
        require(c.clock_sync == 2 && c.clock_depend == 2 && c.clock_dir == 1 && !c.clock_update_text && c.clock_fixed_kern_use && std::int32_t(c.clock_offset) == -12 &&
                    c.clock_fixed_kern == 33.5f && c.clock_min == 1.25 && c.clock_max == 90.0 && c.clock_format == "%H:%M",
                "the clock members");
    }
    require_error(ed, g + "*CLOCK*SYNC SET sometimes", "Command SYNC SET needs COUNT_NOSYNC or COUNT_SYNC_SEC or COUNT_SYNC_DIG");
    require_error(ed, g + "*CLOCK*DEPEND SET DEPEND", "Command DEPEND SET needs DEPEND_NORMAL or DEPEND_COUNT or DEPEND_OFFSET");
    require_error(ed, g + "*CLOCK*DIRECTION SET LEFT", "Command DIRECTION SET needs UP or DOWN");
    // the bound clock (GEOM_TEXT::command 004A23E0): without one START / INIT are the error; STATE SET 1 binds old_clock_location (CLOCK0 when empty), SET 0 unbinds;
    // GENERATOR SET binds its argument; START / STOP / CONT hand the GUI CLOCK_RUNNING_STATE, INIT nothing
    require_error(ed, g + "*CLOCK START", "The clock is not active yet!");
    require_error(ed, g + "*CLOCK INIT", "The clock is not active yet!");
    require_eq(ed.execute(g + "*CLOCK*GENERATOR GET"), std::string(""), "GENERATOR GET without a bound clock");
    (void)ed.take_engine_commands();
    require_eq(ed.execute(g + "*CLOCK*STATE SET 1"), std::string(""), "STATE SET 1");
    require_eq(ed.execute(g + "*CLOCK*STATE GET"), std::string("1"), "STATE GET after SET 1");
    require_eq(ed.execute(g + "*CLOCK*GENERATOR GET"), std::string("CLOCK0"), "STATE SET 1 binds CLOCK0 when old_clock_location is empty");
    require_eq(ed.execute(g + "*CLOCK START"), std::string(""), "START of a bound clock");
    require_eq(ed.execute(g + "*CLOCK STOP"), std::string(""), "STOP of a bound clock");
    require_eq(ed.execute(g + "*CLOCK INIT"), std::string(""), "INIT of a bound clock");
    require_eq(ed.execute(g + "*CLOCK CONTINUE"), std::string(""), "CONTINUE of a bound clock");
    {
        const auto sent = ed.take_engine_commands();
        require(sent == std::vector<std::string>{"EVENT CLOCK CLOCK_RUNNING_STATE 1", "EVENT CLOCK CLOCK_RUNNING_STATE 0", "EVENT CLOCK CLOCK_RUNNING_STATE 1"},
                "the CLOCK_RUNNING_STATE events (INIT sends none)");
    }
    require_eq(ed.execute(g + "*CLOCK*GENERATOR SET CLOCK3"), std::string(""), "GENERATOR SET");
    require_eq(ed.execute(g + "*CLOCK*GENERATOR GET"), std::string("CLOCK3"), "GENERATOR GET");
    ed.execute(g + "*CLOCK*STATE SET 0");
    require_eq(ed.execute(g + "*CLOCK*GENERATOR GET"), std::string(""), "STATE SET 0 unbinds");
    require_error(ed, g + "*CLOCK STOP", "The clock is not active yet!");
    ed.execute(g + "*CLOCK*STATE SET 1");
    require_eq(ed.execute(g + "*CLOCK*GENERATOR GET"), std::string("CLOCK3"), "STATE SET 1 binds old_clock_location again");
    require_error(ed, g + "*CLOCK*GENERATOR SET SCENE*x", "", true);  // the general resolver: an explicit stop
    // POSITION SET: convert_gui_position 004A0700 on "Hello World\n" (1-based "<line>.<char>" or "<char>"; 0 when nothing matches)
    const auto position = [&](const std::string& pos) {
        ed.execute(g + "*CLOCK*POSITION SET " + pos);
        return std::get<doc::GeomText>(std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object).data).clock_position;
    };
    require(position("1.7") == 7, "POSITION 1.7");
    require(position("11") == 11, "POSITION 11 (line 1)");
    require(position("12") == 0, "POSITION 12: the line feed starts line 2");
    require(position("2.1") == 0, "POSITION 2.1: line 2 has no character");
    require(position("1.1") == 1, "POSITION 1.1");
    require(position("-1") == 0, "POSITION -1");
    require_eq(ed.execute(g + "*CLOCK*POSITION GET"), std::string("-1"), "POSITION GET answers clock_pos_gui");
    ed.execute(g + "*CLOCK*POSITION SET 1.3");
    {
        const auto& c = std::get<doc::GeomText>(std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object).data);
        require(c.clock_position == 3 && c.clock_pos_gui == "1.3" && c.clock && *c.clock == "CLOCK3" && c.clock_active, "the clock binding in the document (0227 is saved)");
    }
    ed.execute(g + "*CLOCK*STATE SET 0");
    // IME_EDITOR (the text has a font here)
    require_eq(ed.execute(g + "*IME_EDITOR GET"), std::string("0"), "IME_EDITOR GET of a closed editor");
    ed.execute(g + "*IME_EDITOR SET close");
    require_error(ed, g + "*IME_EDITOR SET shut", "Ime editor SET need OPEN, CLOSE or TEXT as parameter");
    require_error(ed, g + "*IME_EDITOR SET OPEN", "", true);
    require_error(ed, g + "*GLYPH SET 1", "Location GLYPH needs has GET only");
    // the CLOCK sub word by its first four characters
    ed.execute(g + "*CLOCK*MINT SET 2.5");
    require_eq(ed.execute(g + "*CLOCK*mintime GET"), std::string("2.500000"), "CLOCK sub word by S4L");
    require_error(ed, g + "*PROPERTY*POSITION SET 0 1 2 3", "", true);  // per-character properties are not reconstructed
    ed.execute(g + "*PROPERTY RESET");
}

void test_plugins() {
    auto ed = make();
    ed.set_plugin_catalog(test_catalog());
    ed.execute(S + "*TREE ADD");
    const std::string g = S + "*TREE*1*GEOM";
    ed.execute(g + " SET BUILT_IN*GEOM*Rectangle");
    {
        const auto geo = std::get<doc::GeometryDoc>(ed.document().tree.roots[0].container.geometry->object);
        require(geo.type == 4 && geo.name == "Plugin" && std::holds_alternative<doc::GeomPlugin>(geo.data), "plugin geometry (GEOMETRY::set_type case 4)");
    }
    ed.execute(g + "*Width SET 12.5");
    ed.execute(g + "*Label SET some text");
    require_eq(ed.execute(g + "*Width GET"), std::string("12.500000"), "plugin float parameter GET");
    require_eq(ed.execute(g + "*Label GET"), std::string("some text"), "plugin text parameter GET");
    require_error(ed, S + "*TREE*1*GEOM SET BUILT_IN*GEOM*NoSuchPlugin", "GEOMETRY location invalid");
    {  // DataTime's Init / Reset only touch the running plugin's caches: nothing to change in the document, no stop
        auto dt = make();
        dt.set_plugin_catalog(test_catalog());
        dt.execute(S + "*TREE ADD");
        dt.execute(S + "*TREE*1*FUNCTION SET BUILT_IN*FUNCTION*DataTime");
        require_eq(dt.execute(S + "*TREE*1*FUNCTION*DataTime*Init INVOKE"), std::string(), "DataTime Init");
        require_eq(dt.execute(S + "*TREE*1*FUNCTION*DataTime*Reset INVOKE"), std::string(), "DataTime Reset");
    }
    {  // ControlObject store_stops (PLUGIN_EXEC_ACTION 10019920 case 0): the Default director's events as "(time/name),...;(time/name),..."
        auto co = make();
        co.set_plugin_catalog(test_catalog());
        co.execute(S + "*TREE ADD");
        const std::string fc = S + "*TREE*1*FUNCTION";
        co.execute(fc + " SET BUILT_IN*FUNCTION*ControlObject");
        require_eq(co.execute(fc + "*ControlObject*store_stops INVOKE"), std::string(), "no events");
        require_eq(co.execute(fc + "*ControlObject*stops GET"), std::string(";"), "no events: an empty list on both sides of ;");
        const std::string ev = S + "*STAGE*DIRECTOR*Default*EVENT";
        co.execute(ev + " ADD 1.2 STOP");
        co.execute(ev + " ADD 2.5 TAG");
        co.execute(ev + " ADD 0.5 STOP");
        co.execute(ev + " ADD 4 PAUSE");
        co.execute(ev + " ADD 3.1234567 TAG");  // read back from Build_key_data's "%f" text: 3.123457, not the key's own float
        co.execute(ev + "*KEY*1*NAME SET Intro part");  // key 1 is the earliest (0.5): only the first word comes back (TagPoint::lookup_name, fourth token)
        co.execute(ev + "*KEY*3*NAME SET Loop");
        require_eq(co.execute(fc + "*ControlObject*store_stops INVOKE"), std::string(), "store_stops");
        // stops (value 0) in time order, then the tags (every other value); lexical_cast<string>(float) prints 9 significant digits
        require_eq(co.execute(fc + "*ControlObject*stops GET"), std::string("(0.5/Intro),(1.20000005/unnamed);(2.5/Loop),(3.12345695/unnamed),(4/unnamed)"), "stops text");
        // remove_stops / restore_stops: the group director lookup throws invalid_container in a scene tree, the buttons catch it and use "Default"
        const std::string full = co.execute(ev + " GET");
        require_eq(co.execute(fc + "*ControlObject*remove_stops INVOKE"), std::string(), "remove_stops");
        require_eq(co.execute(ev + " GET"), std::string("{} "), "remove_stops deletes every event key (stops and tags)");
        require_eq(co.execute(fc + "*ControlObject*restore_stops INVOKE"), std::string(), "restore_stops");
        const std::string restored = co.execute(ev + " GET");
        // five keys again, at the same times; the PAUSE key (value 3) comes back as a TAG (1); the names are checked by storing again
        require(restored.find(" 0.500000 0 ") != std::string::npos && restored.find(" 1.200000 0 ") != std::string::npos && restored.find(" 2.500000 1 ") != std::string::npos &&
                    restored.find(" 3.123457 1 ") != std::string::npos && restored.find(" 4.000000 1 ") != std::string::npos && restored != full,
                "restored keys: " + restored + " (before: " + full + ")");
        require_eq(co.execute(fc + "*ControlObject*store_stops INVOKE"), std::string(), "store again");
        require_eq(co.execute(fc + "*ControlObject*stops GET"), std::string("(0.5/Intro),(1.20000005/unnamed);(2.5/Loop),(3.12345695/unnamed),(4/unnamed)"), "restore then store: the same text");
        // a missing "/" (none up to the end of the stops part) throws invalid_data: the points read before it are added, the rest (and every tag) are not
        co.execute(fc + "*ControlObject*remove_stops INVOKE");
        co.execute(fc + "*ControlObject*stops SET (1/A),(2B);(4/D)");
        require_eq(co.execute(fc + "*ControlObject*restore_stops INVOKE"), std::string(), "restore with a broken item");
        co.execute(fc + "*ControlObject*store_stops INVOKE");
        require_eq(co.execute(fc + "*ControlObject*stops GET"), std::string("(1/A);"), "only the points before the broken one");
        // no ";": the whole text is stops
        co.execute(fc + "*ControlObject*remove_stops INVOKE");
        co.execute(fc + "*ControlObject*stops SET (2/B),(1/C)");
        co.execute(fc + "*ControlObject*restore_stops INVOKE");
        co.execute(fc + "*ControlObject*store_stops INVOKE");
        require_eq(co.execute(fc + "*ControlObject*stops GET"), std::string("(1/C),(2/B);"), "no semicolon: stops only");
        co.execute(fc + "*ControlObject*stops SET (x/A)");
        require_error(co, fc + "*ControlObject*restore_stops INVOKE", "bad_lexical_cast", true);
        co.execute(fc + "*ControlObject*stops SET (1/A),(2B),(3/C)");  // strstr finds the "/" of the next item: an inverted name range
        require_error(co, fc + "*ControlObject*restore_stops INVOKE", "inverted", true);
    }
    {  // LabelManager TakecurrentHeight (OnCommand 10010800 case 3): nothing outside a navigator scene; a Navigator plugin anywhere makes it one
        auto lm = make();
        lm.set_plugin_catalog(test_catalog());
        lm.execute(S + "*TREE ADD");
        lm.execute(S + "*TREE*1*FUNCTION SET BUILT_IN*FUNCTION*LabelManager");
        const auto before = lm.document();
        require_eq(lm.execute(S + "*TREE*1*FUNCTION*LabelManager*TakecurrentHeight INVOKE"), std::string(), "TakecurrentHeight outside a navigator scene");
        require(lm.document() == before, "and changes nothing");
        lm.execute(S + "*TREE*1 ADD BOTTOM");
        lm.execute(S + "*TREE*2*FUNCTION SET BUILT_IN*FUNCTION*Navigator");
        require_error(lm, S + "*TREE*1*FUNCTION*LabelManager*TakecurrentHeight INVOKE", "navigator scene", true);
    }
    // S4L 00401620 is case-sensitive: `Image` is not the built-in IMAGE but a plugin name (none here), `IMAGE` is the Image geometry
    require_error(ed, S + "*TREE*1*GEOM SET BUILT_IN*GEOM*Image", "GEOMETRY location invalid");
    {
        auto other = make();
        other.set_plugin_catalog(test_catalog());
        other.execute(S + "*TREE ADD");
        other.execute(S + "*TREE*1*GEOM SET BUILT_IN*GEOM*IMAGE");
        require(std::get<doc::GeometryDoc>(other.document().tree.roots[0].container.geometry->object).type == 3, "BUILT_IN*GEOM*IMAGE is an Image geometry");
    }
    // function plugins on a container and on the scene
    const std::string f = S + "*TREE*1*FUNCTION";
    ed.execute(f + " SET BUILT_IN*FUNCTION*Probe");
    ed.execute(f + "*Probe*Width SET 3");
    ed.execute(S + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(S + "*FUNCTION*Probe*Label SET scene level");
    const auto d = ed.document();
    require(d.tree.roots[0].container.function && d.tree.roots[0].container.function->plugins.size() == 1, "container function list");
    require(d.function && d.function->plugins.size() == 1, "scene function list");
    require_eq(d.function->plugins[0].plugin->parameters[1].text, std::string("scene level"), "scene plugin parameter");
    require_error(ed, f + " SET BUILT_IN*FUNCTION*Unknown", "not found");
    // a plugin with an info line of unknown text: its parameters answer, DATA GET (which prints the text) is an explicit stop
    ed.execute(f + " SET BUILT_IN*FUNCTION*Infoed");
    ed.execute(f + "*Infoed*Width SET 2.5");
    require_eq(ed.execute(f + "*Infoed*Width GET"), std::string("2.500000"), "parameter of a plugin with an unknown info text");
    require_error(ed, f + "*Infoed*DATA GET", "built at run time", true);
}

void test_stage() {
    auto ed = make();
    const std::string st = S + "*STAGE";
    ed.execute(st + " ADD Audio");
    require_error(ed, st + " ADD Audio", "DIRECTOR already exists");
    require_error(ed, st + " ADD", "command ADD needs NAME as argument");
    require_eq(ed.execute(st + "*DIRECTOR GET"), std::string("Default Audio "), "director names");
    // AN_STAGE::command 0045D8F0 ends with "unknown location"
    require_error(ed, st + "*1 SET", "unknown location");
    require_error(ed, st + "*POST*CONTINUE SET 0.0", "unknown location");
    require_error(ed, st + "*OBJECT_TYPE SET 1", "unknown location");
    ed.execute(st + "*DIRECTOR*Audio*OFFSET SET 2.5");
    require_error(ed, st + "*DIRECTOR*Audio*OFFSET SET -1", "OFFSET must not be negativ");
    ed.execute(st + "*DIRECTOR*Audio*OPEN SET 0");
    ed.execute(st + "*DIRECTOR*Audio*AUTO_START SET 1");
    ed.execute(st + "*DIRECTOR*Audio*NAME SET Sound");
    require_error(ed, st + "*DIRECTOR*Default*NAME SET Other", "Cannot rename the 'Default' director");
    require_error(ed, st + "*DIRECTOR*Sound*NAME SET Default", "Cannot rename a director to 'Default'");
    require_error(ed, st + "*DIRECTOR*Missing*OPEN SET 1", "DIRECTOR not found");
    auto d = ed.document();
    require(d.stage.directors[1].name == "Sound" && d.stage.directors[1].offset == 2.5f && !d.stage.directors[1].open && d.stage.directors[1].auto_start, "director members");
    // event keys: Add_key merges keys within 0.01 s, set_value words, key commands by index
    const std::string de = st + "*DIRECTOR*Default";
    ed.execute(de + " ADD 2 PAUSE");
    ed.execute(de + " ADD 1 TAG");
    ed.execute(de + " ADD 2.005 STOP");  // within 0.01 of the key at 2: the same key gets the new value
    ed.execute(de + " ADD 3");
    d = ed.document();
    const auto& keys = d.stage.directors[0].events.keys;
    require_eq(keys.size(), std::size_t(3), "three event keys");
    require(keys[0].time == 1.0f && keys[0].value[0] == 1.0f, "key 1 = TAG at 1");
    require(keys[1].time == 2.0f && keys[1].value[0] == 0.0f, "key 2 = STOP (merged)");
    require(keys[2].time == 3.0f && keys[2].value[0] == 0.0f, "key 3 defaults to STOP");
    ed.execute(de + "*KEY*3*VALUE SET weird");
    ed.execute(de + "*KEY*3*NAME SET Pause1");
    ed.execute(de + "*KEY*3*DIRECTION SET REVERSE");
    ed.execute(de + "*KEY*3*PAUSE_LENGTH SET 0.5");
    ed.execute(de + "*KEY*1*TIME SET 5");  // re-sorts the channel
    d = ed.document();
    const auto& k2 = d.stage.directors[0].events.keys;
    require(k2.back().time == 5.0f && k2[1].name == "Pause1" && k2[1].value[0] == 2.0f && k2[1].direction == 2 && k2[1].pause_length == 0.5f, "key edits and sort");
    require_eq(ed.execute(de + "*KEY*2*VALUE GET"), std::string("NONE"), "VALUE GET for 2");
    ed.execute(de + "*KEY*1 DELETE");
    require_eq(ed.document().stage.directors[0].events.keys.size(), std::size_t(2), "key deleted");
    require_error(ed, de + "*KEY*9*NAME GET", "invalid location");
    require_error(ed, de + "*KEY*#4*NAME GET", "system number", true);
    // actions
    ed.execute(de + "*ACTION ADD Go");
    require_eq(ed.execute(de + "*ACTION GET"), std::string("Go "), "ACTION GET");
    ed.execute(de + "*ACTION*Go DELETE");
    require(ed.document().stage.directors[0].actions.empty(), "ACTION DELETE");
    // duration
    ed.execute(st + "*DURATION_ACTIVE SET 1");
    ed.execute(st + "*DURATION SET 12.5");
    require_eq(ed.execute(st + "*DURATION GET"), std::string("12.500000"), "DURATION GET");
    require(ed.document().stage.duration_active && ed.document().stage.duration == 12.5, "duration members");
    // objects: assignment and removal; DELETE of a director moves its containers to the first one
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    ed.execute(st + "*DIRECTOR*Sound*OBJECT SET " + S + "*TREE*1/1");
    require(*ed.document().tree.roots[0].children[0].container.director == "Sound", "OBJECT SET");
    ed.execute(st + "*DIRECTOR*Sound*NAME SET Voice");  // objects follow a rename
    require(*ed.document().tree.roots[0].children[0].container.director == "Voice", "rename follows");
    ed.execute(st + "*DIRECTOR*Voice DELETE");
    require(*ed.document().tree.roots[0].children[0].container.director == "Default", "DELETE moves containers to the first director");
    require_error(ed, st + "*DIRECTOR*Default DELETE", "can not remove DIRECTOR <Default>");
    ed.execute(st + "*DIRECTOR*Default*OBJECT REMOVE " + S + "*TREE*1/1");
    require(!ed.document().tree.roots[0].children[0].container.director, "OBJECT REMOVE");
    require_error(ed, st + "*DIRECTOR*Default*OBJECT SET " + S + "*TREE*9", "invalid OBJECT location");
    require_error(ed, st + " START", "", true);  // playback commands change no document member
}

void test_animation() {
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*WINDOW_MASK SET");
    ed.execute(c + "*ALPHA SET");
    ed.execute(c + "*MATERIAL SET");
    ed.execute(c + "*ANIMATION CREATE");  // CONTAINER::Create_animation 00578550 (editor name for the call)
    auto k = ed.document().tree.roots[0].container;
    require(k.animation && k.director && *k.director == "Default", "AN_CONTAINER block and the first director");
    require(k.transformation.position.animation && k.transformation.rotation.animation && k.transformation.scaling.animation, "transformation groups");
    require(k.window_mask->object.animation && k.alpha->object.animation && std::get<doc::MaterialDoc>(k.material).animation, "groups of the objects the container holds");
    require_eq(k.window_mask->object.animation->channels.size(), std::size_t(4), "window mask channels");
    require(k.transformation.position.animation->channels[0].kind == doc::ChannelKind::Pos && k.window_mask->object.animation->channels[0].kind == doc::ChannelKind::Float, "channel kinds");
    require(!k.expert && !k.texture, "objects the container does not hold get no group");
    ed.execute(c + "*ANIMATION CREATE");  // idempotent
    require(ed.document().tree.roots[0].container == k, "second CREATE changes nothing");
    // float keys: ADD at a time, VALUE SET by index, keys stay time ordered, a key within 0.01 s is the same key
    const std::string ypos = c + "*ANIMATION*WINDOW_MASK*YPOS";
    ed.execute(ypos + " ADD 0.5");
    ed.execute(ypos + " ADD 0");
    ed.execute(ypos + " ADD 0.504");
    ed.execute(ypos + "*KEY*1*VALUE SET 99");
    ed.execute(ypos + "*KEY*2*VALUE SET 43.4");
    const auto ch = ed.document().tree.roots[0].container.window_mask->object.animation->channels[1];
    require_eq(ch.keys.size(), std::size_t(2), "two keys");
    require_eq(ch.keys[0].time, 0.0f, "key 1 time");
    require_eq(ch.keys[0].value[0], 99.0f, "key 1 value");
    require_eq(ch.keys[1].time, 0.5f, "key 2 time");
    require_eq(ch.keys[1].value[0], f32(43.4), "key 2 value");
    require(ch.keys[0].handle.left_weight == f32(0.30000001) && ch.keys[0].handle.left_mode == 0, "AN_KEY_FLOAT handle defaults");
    ed.execute(ypos + "*SWING SET 1");
    ed.execute(ypos + "*LOOP_COUNTER SET 5");
    require_error(ed, ypos + "*LOOP_COUNTER SET 1", "number higher 1");
    require(ed.document().tree.roots[0].container.window_mask->object.animation->channels[1].swing.byte == 1, "SWING SET");
    ed.execute(ypos + "*KEY*1 DELETE");
    require_eq(ed.document().tree.roots[0].container.window_mask->object.animation->channels[1].keys.size(), std::size_t(1), "key deleted");
    // what is not reconstructed says so
    ed.execute(c + "*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 1");  // A5: Pos keys (AN_CHANNEL_POS::command 00425BC0)
    ed.execute(c + "*ANIMATION*KEY UPDATE 1");  // A5b: AN_BASE::_command KEY UPDATE -> Update_keyframe is reconstructed (anim_update_tests)
    ed.execute(c + "*ANIMATION DELETE");  // CONTAINER::Delete_animation 00577050 (A5)
    require(!ed.document().tree.roots[0].container.animation, "ANIMATION DELETE");
    // a container without animation answers a blank
    ed.execute(S + "*TREE*1 ADD RIGHT");
    require_eq(ed.execute(S + "*TREE*1/1*ANIMATION*WINDOW_MASK*YPOS GET"), std::string(" "), "no animation: a blank");
}

void test_plugin_parameter_animation() {
    auto ed = make();
    ed.set_plugin_catalog(test_catalog());
    ed.execute(S + "*TREE ADD");
    const std::string c = S + "*TREE*1";
    ed.execute(c + "*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(c + "*ANIMATION CREATE");  // FUNCTION::Create_animation 005C4530: AN_FUNC_PLUGIN for every plugin (the document keeps only keyed channels)
    require(ed.document().tree.roots[0].container.function->plugins[0].animation && ed.document().tree.roots[0].container.function->plugins[0].animation->channels.empty(), "empty plugin animation");
    const std::string fp = c + "*ANIMATION*FUNCTION*Probe";
    ed.execute(fp + "*Count ADD 0.5");  // an int parameter: AN_CHANNEL_INT, keys without handle, VALUE = atoi
    ed.execute(fp + "*Count*KEY*1*VALUE SET 7.9");
    ed.execute(fp + "*Width ADD 0");  // a float parameter: AN_CHANNEL_FLOAT with the default handle
    ed.execute(fp + "*Width*KEY*1*VALUE SET 0.25");
    ed.execute(fp + "*Width ADD 1");
    ed.execute(fp + "*Width*KEY*2*VALUE SET 1");
    const auto ch = ed.document().tree.roots[0].container.function->plugins[0].animation->channels;
    require_eq(ch.size(), std::size_t(2), "two keyed channels");
    require(ch[0].name == "Width" && ch[1].name == "Count", "channels follow the parameter order");
    require(ch[0].channel.kind == doc::ChannelKind::Float && ch[1].channel.kind == doc::ChannelKind::Int, "channel kinds from the parameter types");
    require(ch[0].channel.keys.size() == 2 && ch[0].channel.keys[0].value[0] == 0.25f && ch[0].channel.keys[1].time == 1.0f, "float keys");
    require(ch[1].channel.keys.size() == 1 && ch[1].channel.keys[0].value[0] == 7.0f && ch[1].channel.keys[0].time == 0.5f, "int key");
    require_eq(ed.execute(fp + "*Count*KEY*1*VALUE GET"), std::string("7"), "int VALUE GET");
    require_error(ed, fp + "*Label ADD 0", "Invalid location FUNCTION");  // text parameters have no channel (AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 004422C0 switches on 1..6 only)
    require_error(ed, fp + "*NoSuchParam ADD 0", "Invalid location FUNCTION");
    // AN_FUNC_PLUGIN::Save 00440D90 skips channels without animation (Get_animation_end == 0, i.e. fewer than two keys): the one-key channel is not written
    const auto parsed = scene_save::parse_scene(ed.payload());
    const auto& saved = parsed.tree.roots[0].container.function->plugins[0].animation->channels;
    require(saved.size() == 1 && saved[0].name == "Width" && saved[0].channel.keys.size() == 2, "payload keeps the channel with two keys and drops the one with one key");
}
void test_scene_objects_are_explicit_errors() {
    // A4b reconstructed LIGHTn, CAMERAn and the channels (tests/scene_objects_tests.cpp); what is left is named
    auto ed = make();
    require_error(ed, S + "*CAMERA1*VIEW SET ORTHOGONAL", "not reconstructed", true);
    require_error(ed, S + "*CAMERA1*MATRIX GET", "result matrix", true);
    require_error(ed, S + "*TARGA3200*CHANNEL*1 TRIM", "video output", true);
    ed.execute(S + "*CAMERA_NEAR SET 12");  // CAMERA_NEAR is a scene setting, not a camera
    require_eq(ed.document().camera_near, 12.0f, "CAMERA_NEAR");
    require_error(ed, S + "*AUDIO*1*VOLUME SET 1", "Location SOUND needs CHANNEL*[1-16] or GLOBAL as sublocation");  // the engine's own error for a location it does not know
    require_error(ed, "NOPOOL*x ABC", "unknown pool");
    require_error(ed, "justonefield", "need Location");
}

// ---- undo / redo ----------------------------------------------------------------------------------------------------------------------------

void test_undo_redo() {
    auto ed = make();
    ed.begin_transaction("add");
    ed.execute(S + "*TREE ADD");
    ed.end_transaction();
    ed.begin_transaction("name");
    ed.execute(S + "*TREE*1*NAME SET One");
    ed.end_transaction();
    require_eq(ed.undo_state().undo_steps, 2, "two steps");
    require(ed.undo(), "undo");
    require_eq(ed.document().tree.roots[0].container.name, std::string("noname"), "undone name");
    require(ed.redo(), "redo");
    require_eq(ed.document().tree.roots[0].container.name, std::string("One"), "redone name");
    // a new transaction after an undo clears the redo stack
    require(ed.undo(), "undo again");
    ed.begin_transaction("other");
    ed.execute(S + "*TREE*1*NAME SET Other");
    ed.end_transaction();
    require_eq(ed.undo_state().redo_steps, 0, "redo cleared");
    require(!ed.redo(), "nothing to redo");
    // undo refused while a transaction is open (UNDOREDO::undo 00678570)
    ed.begin_transaction("open");
    require(!ed.undo(), "undo refused inside a transaction");
    ed.end_transaction();
    // a rejected command changes nothing, the transaction still counts as a step
    const Bytes before = ed.payload();
    ed.begin_transaction("rejected");
    require_error(ed, S + "*TREE*1*ACTIVE SET 7", "ACTIVE SET needs 0 or 1");
    ed.end_transaction();
    require(ed.payload() == before, "rejected command left the document unchanged");
    require(ed.undo(), "undo of the rejected step");
    require(ed.payload() == before, "and it restored the same bytes");
    // the command form: UNDOREDO REMEMBER_START ... REMEMBER_END, UNDO, REDO, STATE GET
    auto e2 = make();
    e2.execute("UNDOREDO REMEMBER_START " + S + " &<make root");
    e2.execute(S + "*TREE ADD");
    e2.execute("UNDOREDO REMEMBER_END");
    require_eq(e2.execute("UNDOREDO*STATE GET").substr(0, 3), std::string("1 0"), "STATE GET");
    e2.execute("UNDOREDO UNDO");
    require(e2.document().tree.roots.empty(), "UNDOREDO UNDO");
    e2.execute("UNDOREDO REDO");
    require_eq(e2.document().tree.roots.size(), std::size_t(1), "UNDOREDO REDO");
    // the objects a step remembers are named in its UNDO answer: CAMERA2 is the scene's second camera, CAMERA1X is no object (the number must be all digits)
    e2.execute("UNDOREDO REMEMBER_START " + S + "*CAMERA1X " + S + "*CAMERA2 &<cameras");
    e2.execute(S + "*TREE*1*NAME SET Cam");
    e2.execute("UNDOREDO REMEMBER_END");
    require_eq(e2.execute("UNDOREDO UNDO"), "{ RENDERCAMERA " + S + "*CAMERA2 } ", "UNDO names the remembered scene camera and not CAMERA1X");
    // the ring keeps 100 steps
    auto e3 = make();
    std::vector<Bytes> at;
    at.push_back(e3.payload());
    for (int i = 0; i < 130; ++i) {
        e3.begin_transaction("n");
        e3.execute(i == 0 ? S + "*TREE ADD" : S + "*TREE*1 ADD RIGHT");
        e3.end_transaction();
        at.push_back(e3.payload());
    }
    require_eq(e3.undo_state().undo_steps, 100, "the ring holds 100 steps");
    int n = 0;
    while (e3.undo()) ++n;
    require_eq(n, 100, "100 undos");
    require(e3.payload() == at[30], "after 100 undos the state of step 30 is back (the oldest 30 steps fell out of the ring)");
}

// ---- scripts and catalogs -------------------------------------------------------------------------------------------------------------------

void test_script_io() {
    const std::string text = "a\\b\nc\rd\te";
    require_eq(script_unescape(script_escape(text)), text, "escape round trip");
    require(script_escape(text).find('\n') == std::string::npos, "no raw newline in an escaped line");
    auto ed = make();
    const std::size_t n = run_script(ed, "# comment\n\n" + S + "*TREE ADD\n" + S + "*TREE*1*NAME SET a\\tb\n");
    require_eq(n, std::size_t(2), "two commands run");
    require_eq(ed.document().tree.roots[0].container.name, std::string("a\tb"), "unescaped argument");
    try {
        run_script(ed, S + "*TREE*7*NAME SET x\n");
        require(false, "failing script line");
    } catch (const CommandError& e) {
        require(std::string(e.what()).find("line 1") != std::string::npos, std::string("script error names the line: ") + e.what());
    }
    PluginSchema ps;
    ps.name = "P";
    doc::PluginParameter p;
    p.name = "Ab";
    p.type = 8;
    p.text = "line1\nline2";
    ps.parameters.push_back(p);
    const auto cat = read_catalog(write_catalog({{"FUNCTION", ps}}));
    const auto back = cat("FUNCTION", "P");
    require(back && back->parameters.size() == 1 && back->parameters[0].text == "line1\nline2" && back->parameters[0].name == "Ab", "catalog round trip");
    require(!cat("GEOM", "P"), "kind is part of the key");
}

// ---- generated proofs ---------------------------------------------------------------------------------------------------------------------

struct Proof {
    std::string label, unit, path, original_sha, payload_sha, kind;
};
std::vector<Proof> read_manifest() {
    std::vector<Proof> out;
    std::istringstream in(read_text(kData + "/proofs.tsv"));
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> f;
        std::istringstream ls(line);
        for (std::string cell; std::getline(ls, cell, '\t');) f.push_back(cell);
        require(f.size() == 6, "proofs.tsv row: " + line);
        out.push_back({f[0], f[1], f[2], f[3], f[4], f[5]});
    }
    return out;
}

SceneEditor build_proof(const Proof& p) {
    auto cfg = SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_" + p.unit + ".txt"));
    auto ed = SceneEditor::new_scene(cfg, p.path);
    ed.set_plugin_catalog(read_catalog(read_text(kData + "/" + p.label + ".catalog.txt")));
    run_script(ed, read_text(kData + "/" + p.label + ".edit"));
    return ed;
}

void test_proofs() {
    const auto proofs = read_manifest();
    require(proofs.size() >= 5, "at least five proof scenes");
    for (const auto& p : proofs) {
        auto ed = build_proof(p);
        const auto payload = ed.payload();
        require_eq(sha256_hex(payload), p.payload_sha, "payload hash of " + p.label);
        // the built scene parses and is a fixed point of the writer
        require(scene_save::write_scene(scene_save::parse_scene(payload), {}) == payload, "payload round trip of " + p.label);
    }
}


// The generator is the inverse of the commands: the document a proof script built, fed back through generate_script and replayed, must give the same bytes with nothing
// reported as unreproduced.
void test_generator_round_trip() {
    for (const auto& p : read_manifest()) {
        auto built = build_proof(p);
        const auto cfg = SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_" + p.unit + ".txt"));
        const auto catalog = read_catalog(read_text(kData + "/" + p.label + ".catalog.txt"));
        const auto generated = generate_script(built.document(), cfg, p.path, catalog, "IMAGE*pool/scratch");
        require(generated.unreproduced.empty(), "generator reproduces everything of " + p.label + ": " + (generated.unreproduced.empty() ? "" : generated.unreproduced.front()));
        auto ed = SceneEditor::new_scene(cfg, p.path);
        ed.set_plugin_catalog(catalog);
        for (const auto& line : generated.commands) ed.execute(line);
        require(ed.payload() == built.payload(), "replayed generated script gives the same payload for " + p.label);
        require(diff_documents(built.document(), ed.document(), 5).empty(), "no field differences for " + p.label);
    }
}
// ---- property test: random edits with undo / redo ---------------------------------------------------------------------------------------

void test_property_empty_start() {
    for (unsigned seed = 1; seed <= 24; ++seed) scene_edit_property::run_property(seed, 70, make(), S);
}

void test_property_proof_scenes() {
    const auto proofs = read_manifest();
    unsigned seed = 1000;
    for (const auto& p : proofs) {
        for (int k = 0; k < 4; ++k) scene_edit_property::run_property(seed++, 60, build_proof(p), "SCENE*" + p.path);
    }
}

void test_control_channels() {
    // SCENETREE::command 0065BE50 CONTROL_CHANNEL (the Control editor): ADD hands out the first free slot, a slot without object loses its name at the next
    // check_control_channels 006594D0 (GET of the list, Save), Save writes the bound slots with the container's tree path
    auto ed = make();
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    const std::string t = S + "*TREE*CONTROL_CHANNEL";
    require_eq(ed.execute(t + " GET"), std::string(), "no channels");
    require_eq(ed.execute(t + " ADD"), S + "*TREE*CONTROL_CHANNEL*1", "ADD answers the channel location");
    ed.execute(t + "*1*NAME SET first");
    ed.execute(t + "*1*OBJECT SET " + S + "*TREE*1/1");
    const std::string obj = S + "*TREE*#" + std::to_string(ed.document().tree.roots.size() + 1);  // the child is the second container: #2
    require_eq(ed.execute(t + "*1 GET"), std::string("first ") + obj, "a channel's GET: name and object location");
    require_eq(ed.execute(t + " ADD"), S + "*TREE*CONTROL_CHANNEL*2", "the next free slot");
    ed.execute(t + "*2*NAME SET loose");
    // the check before the list clears a slot that names no object (the Control editor's add_channel sets the object right after the name)
    require_eq(ed.execute(t + " GET"), " {1 first " + S + "*TREE*#2}", "a slot without object is cleared by the list GET");
    require_error(ed, t + "*2 GET", "invalid CONTROL_CHANNEL id");
    require_error(ed, t + "*3 GET", "invalid CONTROL_CHANNEL id");
    require_error(ed, t + "*1 BOGUS", "location CONTROL_CHANNEL*ID need GET, SET or DELETE as command");
    require_error(ed, t + "*1*OBJECT SET", "command SET need object as parameter");
    require_error(ed, t + "*1*OBJECT SET " + S + "*TREE*9", "location " + S + "*TREE*9 not found");
    require_error(ed, t + " SET", "need location");
    // the document keeps only bound slots, with their tree path
    auto d = ed.document();
    require(d.tree.control_channels.size() == 1 && d.tree.control_channels[0].name == "first" && d.tree.control_channels[0].location == "1/1", "Save writes the bound slot");
    auto ed2 = SceneEditor::from_document(d, hd_config(), kLoc);
    // loaded, the containers are numbered as stock constructs them: the child follows its parent's 6 objects (docs/OBJECT_MODEL.md "Numbers")
    require_eq(ed2.execute(t + " GET"), " {1 first " + S + "*TREE*#" + std::to_string(*ed2.object_number("1/1")) + "}", "the saved channel comes back as slot 1");
    require_eq(std::to_string(*ed2.object_number("1/1")), "7", "the loaded child is #7");
    require_eq(ed.execute(t + " ADD"), S + "*TREE*CONTROL_CHANNEL*2", "the cleared slot is free again");
    ed.execute(t + "*1 DELETE");
    require_eq(ed.execute(t + " ADD"), S + "*TREE*CONTROL_CHANNEL*1", "a deleted slot is free again");
    require_eq(ed.execute(t + " GET"), std::string(), "nothing bound");
    require(ed.document().tree.control_channels.empty(), "nothing saved");
}

void test_container_property_search() {
    // SCENETREE::command 0065BE50 SEARCH_FOR_CONTAINER_WITH_PROPERTY (the Control editor's Control Objects view): "#n " per container holding the property, pre order
    auto ed = make();
    ed.set_plugin_catalog(test_catalog());
    ed.execute(S + "*TREE ADD");
    ed.execute(S + "*TREE*1 ADD RIGHT");
    ed.execute(S + "*TREE*1/1 ADD BOTTOM");
    ed.execute(S + "*TREE*1*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(S + "*TREE*1/2*FUNCTION SET BUILT_IN*FUNCTION*Probe");
    ed.execute(S + "*TREE*1/1*ALPHA SET");
    const std::string t = S + "*TREE SEARCH_FOR_CONTAINER_WITH_PROPERTY ";
    require_eq(ed.execute(t + "FUNCTION BUILT_IN*FUNCTION*Probe"), std::string("#1 #3 "), "the containers with the Probe function, pre order");
    require_eq(ed.execute(t + "FUNCTION BUILT_IN*FUNCTION*ControlObject"), std::string(), "none with ControlObject");
    require_eq(ed.execute(t + "ALPHA"), std::string("#2 "), "the property alone (an empty location)");
    require_eq(ed.execute(t + "FONT"), std::string(), "FONT never matches (the compared object is never set)");
    require_eq(ed.execute(t + "BOGUS"), std::string(), "an unknown word matches nothing");
    require_error(ed, t + "MATERIAL MATERIAL*x", "SEARCH_FOR_CONTAINER_WITH_PROPERTY MATERIAL", true);
}

void test_property_from_document() {
    // a loaded document: from_document adds the constructor blocks an old scene lacks, so the baseline is the editor's own payload (and, for a scene written by the
    // same version, equal to the original bytes: checked over the corpus by tests/recon/scene_edit_property.cpp)
    const auto proofs = read_manifest();
    const auto& p = proofs.front();
    auto built = build_proof(p);
    auto ed = SceneEditor::from_document(built.document(), SceneConfig::from_viz_cfg(read_text(kData + "/viz_cfg_" + p.unit + ".txt")), p.path);
    require(ed.payload() == built.payload(), "from_document keeps the payload of a same-version document");
    for (unsigned seed = 5000; seed < 5006; ++seed) scene_edit_property::run_property(seed, 60, ed, "SCENE*" + p.path);
}

}  // namespace

int main() {
    struct Group {
        const char* name;
        void (*fn)();
    };
    const Group groups[] = {{"new scene", test_new_scene},
                            {"container tree", test_tree},
                            {"tree OPEN_FOLDER / invalid command", test_tree_open_folder},
                            {"container flags", test_container_flags},
                            {"transformation", test_transformation},
                            {"alpha / key / window mask / expert", test_slots},
                            {"material", test_material},
                            {"native unknown words (one unknown, one known-but-unreconstructed per object)", test_native_unknown_words},
                            {"texture, image, picture geometry", test_texture_and_image},
                            {"clock geometry", test_clock_geometry},
                            {"polygon geometry", test_polygon_geometry},
                            {"geometry reference", test_geometry_reference},
                            {"editor handlers (A4a)", test_editor_handlers},
                            {"engine probes (artist-gl)", test_engine_probes},
                            {"plugin DATA GET (A4a)", test_plugin_data_get},
                            {"text and font", test_text},
                            {"geometry and function plugins", test_plugins},
                            {"stage, directors, event keys", test_stage},
                            {"container animation and float keys", test_animation},
                            {"plugin parameter animation", test_plugin_parameter_animation},
                            {"scene objects: explicit errors", test_scene_objects_are_explicit_errors},
                            {"undo / redo", test_undo_redo},
                            {"scripts and catalogs", test_script_io},
                            {"generated proofs (golden payload hashes)", test_proofs},
                            {"generator round trip", test_generator_round_trip},
                            {"property: random edit / undo / redo from an empty scene", test_property_empty_start},
                            {"property: random edit / undo / redo from the proof scenes", test_property_proof_scenes},
                            {"property: from_document", test_property_from_document},
                            {"control channels", test_control_channels},
                            {"container property search", test_container_property_search}};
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
