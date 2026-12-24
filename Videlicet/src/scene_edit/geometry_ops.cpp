// GEOMETRY::command 004B1810 (name, detail, shading, level of detail) and the commands of its data objects: GEOM_PLUGIN::_command 0049E080 (plugin
// parameters), GEOM_TEXT::_command 004A23E0 (text, font and the text layout members). Creation of built-in geometries: Geompool::Create_built_in_object
// 004C1480 -> GEOMETRY::set_type 004B0300.
#include "videlicet/scene_edit.hpp"

#include "ops.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <optional>

namespace videlicet::scene_edit {

using namespace doc;

std::string plugin_command(SceneEditor::Impl& m, const char* kind, PluginRecord& pr, const std::string& param, const std::string& verb, const Record& args);
const Table<GeomText>& geom_text_table();
const Table<MaterialDoc>& material_table();

namespace {

// S4L: the first four bytes of the location field as a big-endian integer, compared case-insensitively here
std::string upper4(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size() && i < 4; ++i) out += static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
    return out;
}

Table<GeometryDoc> build() {
    using G = GeometryDoc;
    Table<G> t("GEOMETRY", 0x004B1810);
    t.add("NAME", "GET", 0x004B1810, "", "answers the name", [](SceneEditor::Impl&, G& g, const Record&) { return g.name; });
    {
        auto& op = t.add("NAME", "SET", 0x004B1810, "<name>", "name = the whole argument text", [](SceneEditor::Impl&, G& g, const Record& a) {
            g.name = a[0];
            return std::string();
        });
        op.emit = [](const G& g) -> std::optional<std::string> { return g.name; };
    }
    // TYPE GET: GEOMETRY::get_type_name 004B0B10 (for a geometry that is not a pool reference): DEFAULT, IMPORT, TEXT, IMAGE, the plugin's name, CLOCK, POLYGON, else UNDEFINED
    t.add("TYPE", "GET", 0x004B0B10, "", "the type name: DEFAULT / IMPORT / TEXT / IMAGE / <plugin name> / CLOCK / POLYGON / UNDEFINED", [](SceneEditor::Impl&, G& g, const Record&) {
        switch (g.type) {
            case 0: return std::string("DEFAULT");
            case 1: return std::string("IMPORT");
            case 2: return std::string("TEXT");
            case 3: return std::string("IMAGE");
            case 4: {
                const auto* gp = std::get_if<GeomPlugin>(&g.data);
                if (!gp) return std::string("UNDEFINED");  // GEOMETRY::data is null
                return gp->plugin ? gp->plugin->name : std::string();
            }
            case 5: return std::string("CLOCK");
            case 6: return std::string("POLYGON");
            default: return std::string("UNDEFINED");
        }
    });
    // POOL_LOCATION GET (GEOMETRY::command 004B1810): "1 <db_location>" for a pool geometry, "0 <the container's stored pool location>" otherwise (empty here: "0 ")
    t.add("POOL_LOCATION", "GET", 0x004B1810, "", "\"0 \" for a geometry that is not a pool reference", [](SceneEditor::Impl&, G&, const Record&) { return std::string("0 "); });
    t.add("DETAIL", "GET", 0x004B1810, "", "AUTO for 999, else detail_setting + 1", [](SceneEditor::Impl&, G& g, const Record&) {
        return g.detail_setting == 999 ? std::string("AUTO") : std::to_string(g.detail_setting + 1);
    });
    {
        auto& op = t.add("DETAIL", "SET", 0x004B1810, "AUTO|<n>", "detail_setting = 999 for AUTO, else atoi - 1", [](SceneEditor::Impl&, G& g, const Record& a) {
            g.detail_setting = a[0] == "AUTO" ? 999u : static_cast<std::uint32_t>(c_atoi(a[0]) - 1);
            return std::string();
        });
        op.emit = [](const G& g) -> std::optional<std::string> { return g.detail_setting == 999 ? std::string("AUTO") : std::to_string(g.detail_setting + 1); };
    }
    t.add("SHADING", "GET", 0x004B1810, "", "SMOOTH or FLAT", [](SceneEditor::Impl&, G& g, const Record&) { return std::string(g.shading != 0 ? "SMOOTH" : "FLAT"); });
    {
        auto& op = t.add("SHADING", "SET", 0x004B1810, "FLAT|SMOOTH", "shading = 0 / 1", [](SceneEditor::Impl&, G& g, const Record& a) {
            if (a[0] == "FLAT") g.shading = 0;
            else if (a[0] == "SMOOTH") g.shading = 1;
            else throw CommandError("Command SET needs FLAT or SMOOTH as argument");
            return std::string();
        });
        op.emit = [](const G& g) -> std::optional<std::string> { return std::string(g.shading != 0 ? "SMOOTH" : "FLAT"); };
    }
    add_real<G>(t, "SHADING*ANGLE", 0x004B1810, "shading_angle", [](const G& g) { return g.shading_angle; }, [](G& g, double v) { g.shading_angle = static_cast<float>(v); });
    add_int<G>(t, "LOD*ACTIVE", 0x004B1810, "lod_used (0..6)", [](const G& g) { return std::int64_t(g.lod_used); }, [](G& g, int v) {
        if (static_cast<unsigned>(v) > 6) throw CommandError("Command SET needs 0 to 6 as parameter");
        g.lod_used = static_cast<std::uint32_t>(v);
    });
    add_real<G>(t, "LOD*SCALE", 0x004B1810, "lod_scale", [](const G& g) { return g.lod_scale; }, [](G& g, double v) { g.lod_scale = static_cast<float>(v); });
    return t;
}

const Table<GeometryDoc>& geometry_table() {
    static const Table<GeometryDoc> table = build();
    return table;
}

}  // namespace

const Table<GeometryDoc>& geometry_table_for_generator() { return geometry_table(); }

// GEOMETRY created by Geompool::Create_built_in_object("IMAGE") 004C1480: GEOMETRY::GEOMETRY 004B0D80 + GEOMETRY::set_type 004B0300 case 3 (GEOM_IMAGE, nothing to
// save: the picture mesh is rebuilt by GEOM_IMAGE::Make_geom from the texture's image), the empty name becomes "Image"
GeometryDoc image_geometry() {
    GeometryDoc g;
    g.name = "Image";
    g.detail_setting = 999;
    g.lod_scale = 0;
    g.lod_used = 1;
    g.texcoord_scale = 1;
    g.shading = 1;
    g.shading_angle = 60.0f;
    g.type = 3;
    return g;
}

// GEOMETRY created by Geompool::Create_built_in_object("CLOCK") 004C1480: GEOMETRY::set_type 004B0300 case 5, the empty name becomes "Clock"; the GEOM_CLOCK
// constructor 0049AB70 sets format "h:m:s:t", no font, no clock, orientation 1 (LEFT), kerning 0
GeometryDoc clock_geometry() {
    GeometryDoc g = image_geometry();
    g.name = "Clock";
    g.type = 5;
    GeomClock c;
    c.format = "h:m:s:t";
    c.orientation = 1;
    g.data = std::move(c);
    return g;
}

// GEOMETRY created by Geompool::Create_built_in_object("POLYGON") 004C1480: GEOMETRY::set_type 004B0300 case 6 makes `new EPolygon(1)` (EPolygon::EPolygon 005AD5D0:
// at most one spline, none yet) and names the empty geometry "Polygon"
GeometryDoc polygon_geometry() {
    GeometryDoc g = image_geometry();
    g.name = "Polygon";
    g.type = 6;
    EPolygon e;
    e.max_splines = 1;
    g.data = std::move(e);
    return g;
}

// EPolygon::GetSize 005AD1F0: the spline count, except that a single spline without points counts as none
int polygon_size(const EPolygon& e) {
    if (e.splines.size() == 1 && e.splines[0].points.empty()) return 0;
    return static_cast<int>(e.splines.size());
}

// CSplineEditorWnd::SetCurrentSpline 006D6B80 (bKeepSelection false): a spline of the polygon becomes current: every spline loses state bit 0 (selected), the new one gets
// 0x801; no spline: none is current. Answers whether the editor sent "POLYGON_EDIT RECOMPUTE" (command_cb) to the UI: always, except for a spline that GetSize does not
// count (then nothing changes)
bool polygon_set_current(EPolygon& e, SceneEditor::Impl::PolygonEditorLink& link, int index) {
    const int size = polygon_size(e);
    if (index >= 0) {
        if (index >= size) return false;
        for (int i = 0; i < size; ++i) e.splines[static_cast<std::size_t>(i)].state &= static_cast<std::uint16_t>(~1u);  // CSpline::ResetMouseOver: run time only
        link.current = index;
        e.splines[static_cast<std::size_t>(index)].state |= 0x801;
        return true;
    }
    for (int i = 0; i < size; ++i) e.splines[static_cast<std::size_t>(i)].state &= static_cast<std::uint16_t>(~1u);
    link.current = -1;
    return true;
}

// root_get_object_for_location 00696CC0 for a clock: the first field (before `*`) is matched by S4L; "CLOC" goes to CLOCKPOOL::get_object_for_location
// 00543500, which needs five characters and takes atoi of what follows them (so "CLOCK" and "CLOCKx" are clock 0, "CLOCK12" is none); the clocks are named
// "CLOCK<n>" (CLOCKPOOL::CLOCKPOOL 00617190), which is their global location. Returns the clock's location, nullopt when the location names no object, and
// throws Unreconstructed when it names an object of another kind (the original then stores that object as the clock).
std::optional<std::string> resolve_clock_location(const std::string& location) {
    const std::string first = location.substr(0, location.find('*'));
    if (first.size() >= 4 && first.compare(0, 4, "CLOC") == 0) {
        if (first.size() < 5) return std::nullopt;
        const long n = c_atoi(first.substr(5));
        if (n < 0 || n > 9) return std::nullopt;
        return "CLOCK" + std::to_string(n);
    }
    if (!first.empty() && first[0] == '#') throw Unreconstructed("a clock location by object number (" + location + ") is not reconstructed");
    static const char* const pools[] = {"FONT", "SCEN", "MATE", "GEOM", "IMAG", "EDIT", "DEVI", "BUIL"};
    for (const char* pool : pools)
        if (first.size() >= 4 && first.compare(0, 4, pool) == 0)
            throw Unreconstructed("a clock location that names another kind of object (" + location + ") is not reconstructed");
    return std::nullopt;
}

namespace {
// GEOM_CLOCK::_command 0049AE10 (GEOMETRY::command 004B1810 sends the words it does not handle itself to the data object; a word GEOM_CLOCK does not know is
// GEOMETRY's "unknown command <verb>")
std::string clock_command(GeomClock& c, const std::string& head, const std::string& verb, const Record& args) {
    if (head == "OBJECT_TYPE" && verb == "GET") return "CLOCK";  // ON[GEOM_CLOCK::get_object_type 0049ACE0 = 61]
    if (head == "FORMAT") {
        if (verb == "GET") return c.format;
        if (verb != "SET") throw CommandError("Location FORMAT needs command SET or GET");
        c.format = args[0];
        return {};
    }
    if (head == "FONT") {
        if (verb == "GET") return c.font ? *c.font : std::string();
        if (verb != "SET") throw CommandError("Location FONT needs command SET or GET");
        // root_get_object_for_location: a FONT location names a pool font (kept as its location text, as GEOM_TEXT's FONT is)
        const std::string& a = args[0];
        const std::string first = a.substr(0, a.find('*'));
        if (first.size() >= 4 && first.compare(0, 4, "FONT") == 0) {
            if (a.find('*') == std::string::npos || a.size() == a.find('*') + 1) throw CommandError("invalid font location");
            c.font = a;
            return {};
        }
        if (resolve_clock_location(a)) throw Unreconstructed("GEOM_CLOCK FONT SET of a clock object (the original stores it as the font) is not reconstructed");
        throw CommandError("invalid font location");
    }
    if (head == "CLOCK") {
        if (verb == "GET") return c.clock ? *c.clock : std::string();
        if (verb != "SET") throw CommandError("Location CLOCK needs command SET or GET");
        const auto clock = resolve_clock_location(args[0]);
        if (!clock) throw CommandError("invalid clock location");
        c.clock = *clock;
        return {};
    }
    if (head == "KERNING") {
        if (verb == "GET") {
            char buf[64];
            std::snprintf(buf, sizeof buf, "%f", static_cast<double>(c.kerning));
            return buf;
        }
        if (verb != "SET") throw CommandError("Location KERNING needs command SET or GET");
        c.kerning = static_cast<float>(std::strtod(args[0].c_str(), nullptr));  // atof
        return {};
    }
    if (head == "ORIENTATION") {
        if (verb == "GET") {
            if (c.orientation == 1) return "LEFT";
            if (c.orientation == 2) return "RIGHT";
            if (c.orientation == 3) return "CENTER";
            throw CommandError("invalid ORIENTATION setting");
        }
        if (verb != "SET") throw CommandError("Location ORIENTATION needs command SET or GET");
        if (args[0] == "LEFT") c.orientation = 1;
        else if (args[0] == "RIGHT") c.orientation = 2;
        else if (args[0] == "CENTER") c.orientation = 3;
        else throw CommandError("ORIENTATION SET need LEFT, CENTER or RIGHT as parameter");
        return {};
    }
    throw CommandError("unknown command " + verb);
}

// CSplineEditorWnd::CurrentSpline 006D5870: the editor's current spline while the polygon still holds it among the splines GetSize counts (else the editor forgets it)
int polygon_current(const EPolygon& e, SceneEditor::Impl::PolygonEditorLink& link) {
    if (link.current < 0) return -1;
    if (link.current >= polygon_size(e)) link.current = -1;
    return link.current;
}

// CSplineEditorWnd::GetCurrentSpline 006D7F00: with more than one spline the current one, else the first; only a spline whose state has bit 0x800 (set by
// SetCurrentSpline) and whose polygon has an editor (the test of the spline's parent, INFERRED to be EPolygon::m_pEditor) is answered
int polygon_get_current(const EPolygon& e, SceneEditor::Impl::PolygonEditorLink& link) {
    int index = -1;
    if (polygon_size(e) > 1 && polygon_current(e, link) >= 0) index = link.current;
    else if (!e.splines.empty()) index = 0;
    if (index < 0 || (e.splines[static_cast<std::size_t>(index)].state & 0x800) == 0) return -1;
    return index;
}

// CSplineHandle::Clear 006DFDC0
void clear_handle(SplineHandle& h) {
    h.angle = 0;
    h.length_default = 0;
    h.angle_default = 0;
    h.weight = 0.5f;
    h.position = {0, 0};
}

// EPolygon::_command 005AD9E0 (GEOMETRY::command hands the data object every location it does not know itself)
std::string polygon_command(SceneEditor::Impl& m, EPolygon& e, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const std::string& head = location.fields[at];
    // the editor that holds this polygon (EPolygon::m_pEditor)
    SceneEditor::Impl::PolygonEditorLink* link = nullptr;
    if (const auto owner = m.polygon_editor_of.find(m.command_container); owner != m.polygon_editor_of.end())
        if (const auto it = m.polygon_editors.find(owner->second); it != m.polygon_editors.end() && it->second.container == m.command_container) link = &it->second;
    if (head == "OBJECT_TYPE" && verb == "GET") return "SCENE";  // ON[EPolygon::get_object_type 005AD540] = ON[0]
    if (head == "SPLINE" && at + 1 < location.fields.size()) {
        const int index = c_atoi(location.fields[at + 1]) - 1;
        if (index < 0 || index >= static_cast<int>(e.splines.size())) throw CommandError("the requested SPLINE*" + location.fields[at + 1] + " is not available.");
        throw Unreconstructed("SPLINE*" + location.fields[at + 1] + " " + verb + ": CSpline::command 006D0560 is not reconstructed");
    }
    if (head.compare(0, 4, "CLOS") == 0 || head.compare(0, 4, "SMOO") == 0) {
        const bool closed = head.compare(0, 4, "CLOS") == 0;
        const std::uint32_t bit = closed ? 0x80u : 1u;
        const std::string word = closed ? "CLOSED" : "SMOOTH";
        if (verb != "SET" && verb != "GET") return {};
        // GetCurrentSpline / SetSplineProperty on EPolygon::m_pEditor: a polygon no spline editor holds dereferences a null editor in the original (undefined); here an error
        if (!link) throw CommandError("the requested current spline for " + word + " is not available (no spline editor holds the polygon; the original dereferences a null editor)");
        if (verb == "GET") {
            const int current = polygon_get_current(e, *link);
            if (current < 0) throw CommandError("the requested current spline for " + word + " is not available");
            return (e.splines[static_cast<std::size_t>(current)].style & bit) != 0 ? "1" : "0";
        }
        // CSplineEditorWnd::SetSplineProperty 006DA890 (iStyle 128 / 1, bDoForAll false): the argument is not read; every selected spline (state bits 0 and 0x800) is
        // switched to the opposite of the current spline's bit (CSpline::SetClosed 006CE3E0 / SetCalcMode 006CEBC0)
        const int current = polygon_get_current(e, *link);
        const std::uint32_t current_style = current >= 0 ? e.splines[static_cast<std::size_t>(current)].style : 0u;
        const bool on = (current_style & bit) == 0;
        const int size = polygon_size(e);
        for (int i = 0; i < size; ++i) {
            Spline2d& s = e.splines[static_cast<std::size_t>(i)];
            if ((s.state & 1) == 0 || (s.state & 0x800) == 0) continue;
            if (((s.style & bit) != 0) == on) continue;  // already so: SetClosed / SetCalcMode change nothing
            if (!s.points.empty()) {
                if (closed || on)
                    throw Unreconstructed(word + " SET of a spline with points: the handle recomputation (CSplinePoint::SetDefaultHandle 006E2650) is not reconstructed");
                for (auto& p : s.points) {  // SetCalcMode(false): every point's handles cleared, then CSpline::Calculate (the drawn points only)
                    clear_handle(p.handles[0]);
                    clear_handle(p.handles[1]);
                }
            }
            s.style = on ? (s.style | bit) : (s.style & ~bit);
        }
        return {};
    }
    if (head.compare(0, 4, "IMAG") == 0) return {};  // IMAGE: SET is accepted and does nothing, any other command too
    if (verb.compare(0, 4, "GET_") == 0) return std::to_string(polygon_size(e));
    if (verb.compare(0, 4, "IMPO") == 0) {
        if (args.num_fields() == 0) throw CommandError("no illustrator file specified");
        throw Unreconstructed("SPLINE IMPORT: EPolygon::ImportIllustratorFile 006C9690 is not reconstructed");
    }
    const auto remove_all = [&] {
        e.splines.clear();
        if (link) link->current = -1;
    };
    if (verb.compare(0, 4, "DELE") == 0) {
        // the word after the location's head: ALL removes every spline; SPLINE*<n> would need a `*` inside one location field, which the record never holds
        if (at + 1 < location.fields.size() && location.fields[at + 1] == "ALL") {
            remove_all();
            return {};
        }
        throw CommandError("delete spline needs valid spline location.");
    }
    if (verb == "ADD") throw Unreconstructed("ADD: EPolygon::OnAddSpline 005AD890 answers the new spline's system number (not modelled)");
    if (verb.compare(0, 4, "CLEA") == 0) {  // RemoveAll, set_changed
        remove_all();
        return {};
    }
    if (verb.compare(0, 4, "COPY") == 0) {
        // OnCopySplines 005AD8D0: the source is the first argument word only when there are at least two (numFields > 1), the destination the second only when there
        // are at least three (numFields > 2); both as `SPLINE*<n>` (EPolygon::GetSpline 005ACF60)
        const auto spline_at = [&](const std::string& text) -> int {
            if (text.compare(0, 7, "SPLINE*") != 0) return -1;
            const int i = std::atoi(text.c_str() + 7) - 1;
            return i >= 0 && i < static_cast<int>(e.splines.size()) ? i : -1;
        };
        const int source = args.num_fields() > 1 ? spline_at(args[0]) : -1;
        const int dest = args.num_fields() > 2 ? spline_at(args[1]) : -1;
        if (source < 0 || (dest < 0 && static_cast<int>(e.max_splines) <= static_cast<int>(e.splines.size()))) throw CommandError("error: \"invalid parameter.\"");
        if (source == dest) throw CommandError("error: \"error: can not copy the spline onto itselfe!\"");
        throw Unreconstructed("COPY: CSpline::operator= is not reconstructed");
    }
    // _command answers 0: GEOMETRY::command answers OBJECT_TYPE GET or "unknown command"
    if (upper4(head) == "OBJE" && verb == "GET") return "GEOMETRY";
    throw CommandError("unknown command " + verb);
}
}  // namespace

// GEOMETRY created by Geompool::Create_built_in_object: the first four characters of the name after the last `*` pick TEXT (type 2); CLOC / IMAG / POLY are the
// other built-in types; any other name is a geometry plugin (type 4) taken from the plugin catalog. S4L 00401620 copies the first four bytes (the terminating
// zero included for a shorter name) and byte-swaps them, so the match is case-sensitive: `ImageFx` is the ImageFx plugin, not an Image geometry.
GeometryDoc make_geometry(SceneEditor::Impl& m, const std::string& location_text) {
    const auto star = location_text.rfind('*');
    const std::string name = star == std::string::npos ? location_text : location_text.substr(star + 1);
    const std::string key = name.size() >= 4 ? name.substr(0, 4) : std::string();
    if (key == "TEXT") return default_text_geometry(m.config);
    if (key == "IMAG") return image_geometry();
    if (key == "CLOC") return clock_geometry();
    if (key == "POLY") return polygon_geometry();
    std::optional<PluginSchema> schema;
    if (m.catalog) schema = m.catalog("GEOM", name);
    if (!schema) throw CommandError("GEOMETRY location invalid");
    GeometryDoc g;
    g.name = "Plugin";  // set_type: an empty name becomes "Plugin"
    g.detail_setting = 999;
    g.lod_scale = 0;
    g.lod_used = 1;
    g.texcoord_scale = 1;
    g.shading = 1;
    g.shading_angle = 60.0f;
    g.type = 4;
    GeomPlugin gp;
    PluginRecord pr;
    pr.name = schema->name;
    pr.parameters = schema->parameters;
    gp.plugin = std::move(pr);
    g.data = std::move(gp);
    return g;
}

std::string geometry_command(SceneEditor::Impl& m, GeometryDoc& g, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    std::string path;
    for (std::size_t i = at; i < location.fields.size(); ++i) path += (path.empty() ? "" : "*") + location.fields[i];
    const std::string& head = location.fields[at];
    // GEOMETRY::command matches the first field by its first four characters (S4L); here the full words of the table are required
    const std::string h4 = upper4(head);
    if (head == "LOD") {
        // GEOMETRY::command 004B1810, S4L "LOD": never reaches the data object. Without a sublocation only REBUILD (nothing to do); the sublocation is matched by its
        // first four characters: ACTI and SCAL (the table above), REBU (GET answers "1"), anything else, the level numbers the geometry reference editor sends
        // (`LOD*<n>*PERCENT`, `LOD*DATA`) included, is an error
        if (at + 1 >= location.fields.size()) {
            if (verb == "REBUILD") return {};
            throw CommandError("Location LOD needs REBUILD as command");
        }
        const std::string s4 = upper4(location.fields[at + 1]);
        if (s4 == "REBU") {
            if (verb == "GET") return "1";
            throw CommandError("Location REBUILD needs GET as command");
        }
        if (s4 == "ACTI") {
            if (verb != "GET" && verb != "SET") throw CommandError("Location ACTIVE needs SET or GET as command");
            Record named = location;
            named.fields.resize(at + 2);
            named.fields[at + 1] = "ACTIVE";
            return geometry_table().run(m, g, named, at, verb, args);
        }
        if (s4 == "SCAL") {
            if (verb != "GET" && verb != "SET") throw CommandError("Location SCALE needs GET or SET as command");
            Record named = location;
            named.fields.resize(at + 2);
            named.fields[at + 1] = "SCALE";
            return geometry_table().run(m, g, named, at, verb, args);
        }
        throw CommandError("Location LOD needs sublocation 1 to 6, sublocation REBUILD or Command REBUILD");
    }
    if (geometry_table().has(path)) return geometry_table().run(m, g, location, at, verb, args);
    if (auto* clock = std::get_if<GeomClock>(&g.data)) return clock_command(*clock, head, verb, args);
    if (head == "\x01EDITOR") {
        // SceneEditor::attach_polygon_editor: POLYGON_EDITOR::set_object 0060B3E0 hands CSplineEditorWnd::set_object 006DB4B0 the geometry's data object as an EPolygon
        auto* poly = std::get_if<EPolygon>(&g.data);
        if (!poly) return "NOT_POLYGON";
        const int editor = c_atoi(args[0]);
        if (const auto old = m.polygon_editors.find(editor); old != m.polygon_editors.end()) {
            if (old->second.container == m.command_container) return "";  // the same polygon again: set_object changes nothing but its changed flag
            if (const auto owner = m.polygon_editor_of.find(old->second.container); owner != m.polygon_editor_of.end() && owner->second == editor) m.polygon_editor_of.erase(owner);
        }
        auto& link = m.polygon_editors[editor];
        link.container = m.command_container;
        link.current = -1;
        // set_object: the current spline is forgotten, SetCurrentSpline(first spline or none), then m_pPolygon->m_pEditor = this and the polygon's maximum spline count is
        // raised to the editor's (POLYGON_EDITOR's constructor passes 1000 to CSplineEditorWnd 006D7170)
        const bool recompute = polygon_set_current(*poly, link, poly->splines.empty() ? -1 : 0);
        m.polygon_editor_of[m.command_container] = editor;
        if (poly->max_splines < 1000u) poly->max_splines = 1000u;
        return recompute ? "RECOMPUTE" : "";
    }
    if (auto* poly = std::get_if<EPolygon>(&g.data)) return polygon_command(m, *poly, location, at, verb, args);
    if (h4 == "OBJE" && verb == "GET") return "GEOMETRY";
    if (std::holds_alternative<GeomPlugin>(g.data)) {
        auto& gp = std::get<GeomPlugin>(g.data);
        if (!gp.plugin) throw CommandError("unknown command " + verb);
        // GEOM_PLUGIN::_command 0049E080: `<parameter> SET|GET` of the plugin (Plugin::command)
        return plugin_command(m, "GEOM", *gp.plugin, head, verb, args);
    }
    if (std::holds_alternative<GeomText>(g.data)) {
        auto& txt = std::get<GeomText>(g.data);
        // DROP_SHADOW*MATERIAL*...: Material::command on the text's (shadow) material
        if (head == "DROP_SHADOW" && at + 1 < location.fields.size() && location.fields[at + 1] == "MATERIAL" && at + 2 < location.fields.size()) {
            if (!std::holds_alternative<MaterialDoc>(txt.material)) throw CommandError("TEXT holds no MATERIAL reference");
            return material_table().run(m, std::get<MaterialDoc>(txt.material), location, at + 2, verb, args);
        }
        // GEOM_TEXT::_command switches on S4L of the first location word (its first four characters), so `VERTICAL_JUSTIFICATION` is VERTICAL_ORIENTATION and `PROP` is PROPERTY (the
        // Text editor sends both): a word that is no head of the table is replaced by the head that agrees in its first four characters
        Record named = location;
        {
            static const char* const heads[] = {"KERNING", "LINE_SPACING", "WORD_SPACING", "SHARPEN", "ORIENTATION", "VERTICAL_ORIENTATION", "QUALITY", "DIRECTION", "STYLE", "USEFIXED",
                                                "BBOX_STYLE", "CHAR", "TBOX", "CLOCK", "PROPERTY", "FONT", "DROP_SHADOW", "SELECTION", "CURSORPOS", "GLYPH"};
            bool exact = false;
            for (const char* h : heads) exact = exact || head == h;
            if (!exact && upper4(head) != "TEXT" && upper4(head) != "GUI_")  // TEXT, TEXT_FROM_GUI, TEXTURE_FONT and GUI_TEXT are told apart by their whole words
                for (const char* h : heads)
                    if (upper4(head) == upper4(h)) {
                        named.fields[at] = h;
                        break;
                    }
        }
        // the CLOCK sub word is matched by S4L too (GEOM_TEXT::command 004A23E0: S4L of the next location field)
        if (named.fields[at] == "CLOCK" && at + 1 < named.fields.size()) {
            static const char* const subs[] = {"STATE", "POSITION", "FORMAT", "DEPEND", "GENERATOR", "MINTIME", "MAXTIME", "OFFSET", "LOOP", "DIRECTION", "UPDATE_TEXT", "USEFIXED", "SYNC", "FIXED"};
            for (const char* h : subs)
                if (upper4(named.fields[at + 1]) == upper4(h)) {
                    named.fields[at + 1] = h;
                    break;
                }
        }
        // PROPERTY*<key>*TEXTCHANGED SET <begin> <end> (the Text editor sends it before every GUI_TEXT SET): GEOM_TEXT::text_changed_for_properties moves the per character
        // properties along with an insertion or deletion. A text whose properties are all default (the document's list is empty) stays all default, so nothing changes; with
        // properties it is not reconstructed (the property machinery is: GEOM_TEXT_PROPS arrays addressed by convert_gui_position)
        if (named.fields[at] == "PROPERTY" && at + 2 < named.fields.size() && upper4(named.fields[at + 2]) == "TEXT" && verb == "SET") {
            if (args.num_fields() < 2) throw CommandError("Location PROPERTY*TEXTCHANGED needs 2 arguments");
            if (!txt.properties.empty()) throw Unreconstructed("GEOM_TEXT PROPERTY*TEXTCHANGED of a text with per character properties (text_changed_for_properties) is not reconstructed");
            return {};
        }
        return geom_text_table().run(m, txt, named, at, verb, args);
    }
    // a mesh: type 0 DEFAULT (no data object) or type 1 IMPORT (GEOM_IMPORTED::_command 0049C800 answers only OBJECT_TYPE GET, with its own object type: not modelled).
    // GEOMETRY::command 004B1810 then answers OBJECT_TYPE GET with its own ON[] entry, any other word with "unknown command <verb>"
    if (std::holds_alternative<std::monostate>(g.data) && (g.type == 0 || g.type == 1) && !(head == "OBJECT_TYPE" && verb == "GET"))
        throw CommandError("unknown command " + verb);
    throw Unreconstructed("GEOM " + path + " " + verb + ": commands of this geometry type are not reconstructed");
}

}  // namespace videlicet::scene_edit
