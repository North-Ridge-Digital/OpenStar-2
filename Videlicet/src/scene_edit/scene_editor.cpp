// SceneEditor: construction, document conversion, command execution, transaction log and undo ring.
#include "videlicet/scene_edit.hpp"

#include "anim_update.hpp"
#include "model.hpp"
#include "object_ops.hpp"
#include "stage_data.hpp"

#include <algorithm>
#include <cstdio>

namespace videlicet::scene_edit {

using namespace doc;

// ---- Record -----------------------------------------------------------------------------------------------------------------------

Record Record::split(const std::string& text, char separator) {
    Record r;
    r.whole = text;
    std::size_t start = 0;
    while (true) {
        const auto cut = text.find(separator, start);
        if (cut == std::string::npos) {
            r.fields.push_back(text.substr(start));
            break;
        }
        r.fields.push_back(text.substr(start, cut - start));
        start = cut + 1;
    }
    return r;
}

Record Record::blanks(const std::string& text) {
    Record r;
    r.whole = text;
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && text[i] == ' ') ++i;
        if (i >= text.size()) break;
        const auto start = i;
        while (i < text.size() && text[i] != ' ') ++i;
        r.fields.push_back(text.substr(start, i - start));
    }
    return r;
}

std::string format_float(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%f", v);
    return buf;
}

ContainerDoc& edit(EditNode& node) {
    if (node.container.use_count() != 1) node.container = std::make_shared<ContainerDoc>(*node.container);
    return const_cast<ContainerDoc&>(*node.container);
}
const ContainerDoc& view(const EditNode& node) { return *node.container; }

namespace {

// The numbers of a loaded container: stock's construction order (stock_numbers.cpp). The next container follows the objects this one constructs.
EditNode wrap(const ContainerNode& n, std::uint32_t& next_id, StockNumbering& numbering) {
    EditNode e;
    e.id = next_id;
    const StockCount count = stock_container_count(n.container, &numbering);
    if (count.geometry_offset) e.geometry_id = e.id + *count.geometry_offset;
    if (count.material_offset) e.material_id = e.id + *count.material_offset;
    next_id += count.total;
    e.container = std::make_shared<ContainerDoc>(n.container);
    for (const auto& c : n.children) e.children.push_back(wrap(c, next_id, numbering));
    return e;
}

ContainerNode unwrap(const EditNode& e) {
    ContainerNode n;
    n.container = *e.container;
    for (const auto& c : e.children) n.children.push_back(unwrap(c));
    return n;
}

}  // namespace

// ---- construction -----------------------------------------------------------------------------------------------------------------

SceneEditor::SceneEditor(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
SceneEditor::SceneEditor(const SceneEditor& o) : impl_(std::make_unique<Impl>(*o.impl_)) {}
SceneEditor::SceneEditor(SceneEditor&&) noexcept = default;
SceneEditor& SceneEditor::operator=(const SceneEditor& o) {
    if (this != &o) impl_ = std::make_unique<Impl>(*o.impl_);
    return *this;
}
SceneEditor& SceneEditor::operator=(SceneEditor&&) noexcept = default;
SceneEditor::~SceneEditor() = default;

SceneEditor SceneEditor::from_document(SceneDoc scene, SceneConfig config, std::string location, std::uint32_t first_object_number) {
    auto impl = std::make_unique<Impl>();
    impl->state.next_id = first_object_number < 1 ? 1 : first_object_number;
    impl->config = config;
    impl->location = std::move(location);
    // Scenes written before Targa3200 / CgpClip existed: the engine's constructors create the blocks on load.
    const SceneDoc defaults = default_scene(config);
    if (!scene.targa) scene.targa = defaults.targa;
    if (!scene.cgp) scene.cgp = defaults.cgp;
    StockNumbering numbering;
    for (const auto& n : scene.tree.roots) impl->state.roots.push_back(wrap(n, impl->state.next_id, numbering));
    scene.tree.roots.clear();
    // the saved control channels (SCENETREE::Save writes only the bound ones: name + get_control_channel_location) become slots 1..n; a container path that
    // names no container is a slot the next check clears
    for (const auto& c : scene.tree.control_channels) {
        ControlSlot slot;
        slot.name = c.name;
        const auto star = c.location.find('*');
        const std::string path = c.location.substr(0, star);
        if (EditNode* node = path.empty() ? nullptr : impl->find_by_path(path)) {
            if (star == std::string::npos) slot.node = node->id;
            else slot.opaque = c.location;
        }
        impl->state.control_slots.push_back(std::move(slot));
    }
    scene.tree.control_channels.clear();
    impl->state.scene = std::move(scene);
    return SceneEditor(std::move(impl));
}

SceneEditor SceneEditor::new_scene(SceneConfig config, std::string location) {
    // `new SCENE`: SCENE::SCENE 00646910 and the constructors it runs (cameras, lights, clippers, stage, Targa3200, sound, CGP, the configuration defaults)
    auto impl = std::make_unique<Impl>();
    impl->config = config;
    impl->location = std::move(location);
    impl->state.scene = default_scene(config);
    return SceneEditor(std::move(impl));
}

SceneEditor SceneEditor::new_imported_scene(SceneConfig config, std::string location) {
    SceneEditor editor = new_scene(std::move(config), std::move(location));
    // Scenepool::command 006564E0, IMPORT branch (XSI / VRML file into a new scene): camera 1 at (0, 0, 1000), fovx and fovy 40.0225 (Rendercamera::Set_Fovx 004E5F00 /
    // Set_Fovy 00412080 clamp to 0.0001..100); the scene tree gets its root node from SCENETREE::add_node(0, 0), which is the caller's next step (`TREE ADD`), and the
    // imported geometry is not modelled here.
    CameraDoc& camera = editor.impl_->state.scene.cameras[1];
    camera.pos.pos.x = 0.0f;
    camera.pos.pos.y = 0.0f;
    camera.pos.pos.z = 1000.0f;
    camera.fovy = 40.022499f;
    return editor;
}

void SceneEditor::set_plugin_catalog(PluginCatalog catalog) { impl_->catalog = std::move(catalog); }

peak::Header scene_file_header(unsigned compression_level, std::uint16_t reserved) { return scene_save::scene_header(compression_level, reserved); }

const std::string& SceneEditor::location() const { return impl_->location; }
std::uint32_t SceneEditor::default_camera() const { return impl_->state.scene.default_camera; }

SceneDoc SceneEditor::document() const {
    SceneDoc d = impl_->state.scene;
    d.tree.roots.clear();
    for (const auto& n : impl_->state.roots) d.tree.roots.push_back(unwrap(n));
    // SCENETREE::Save 0065A070: check_control_channels, then every slot that still names an object, its location by get_control_channel_location
    d.tree.control_channels.clear();
    for (const auto& s : impl_->state.control_slots) {
        if (!s.opaque.empty()) {
            d.tree.control_channels.push_back({s.name, s.opaque});
            continue;
        }
        if (s.node == 0) continue;
        const EditNode* node = const_cast<Impl&>(*impl_).find_by_id(s.node);
        if (!node) continue;
        if (auto path = container_tree_path(const_cast<Impl&>(*impl_), node)) d.tree.control_channels.push_back({s.name, *path});
    }
    return d;
}

std::vector<std::uint8_t> SceneEditor::payload(const scene_save::SaveOptions& options) const {
    return scene_save::write_scene(document(), options);
}

const std::vector<LogEntry>& SceneEditor::log() const { return impl_->log; }

std::vector<std::string> SceneEditor::take_engine_commands() {
    std::vector<std::string> out;
    if (impl_->stage_rt) out.swap(stage_engine_commands(*impl_));
    return out;
}

// ---- execution --------------------------------------------------------------------------------------------------------------------

std::string SceneEditor::execute(std::string_view line) { return impl_->execute(line); }
std::pair<bool, double> SceneEditor::stop_conversion() const { return stage_stop_conversion(*impl_); }

SceneEditor::PolygonAttach SceneEditor::attach_polygon_editor(std::string_view location, int editor) {
    // the location's object is reached the way a command reaches it; the internal word \x01EDITOR (no protocol line can hold it) makes geometry_command attach the editor
    State backup = impl_->state;
    std::string answer;
    try {
        answer = impl_->dispatch(Record::split(std::string(location) + "*\x01EDITOR", '*'), 0, "GET", Record::blanks(std::to_string(editor)));
    } catch (const std::exception&) {
        impl_->state = std::move(backup);
        return PolygonAttach::Unknown;
    }
    if (answer == "NOT_POLYGON") return PolygonAttach::NotPolygon;
    return answer == "RECOMPUTE" ? PolygonAttach::AttachedRecompute : PolygonAttach::Attached;
}

void SceneEditor::detach_polygon_editor(int editor) {
    const auto it = impl_->polygon_editors.find(editor);
    if (it == impl_->polygon_editors.end()) return;
    // CSplineEditorWnd::set_object: `if (m_pPolygon->m_pEditor == this) m_pPolygon->m_pEditor = nullptr`
    if (const auto owner = impl_->polygon_editor_of.find(it->second.container); owner != impl_->polygon_editor_of.end() && owner->second == editor) impl_->polygon_editor_of.erase(owner);
    impl_->polygon_editors.erase(it);
}
std::vector<SceneEditor::ActionCommand> SceneEditor::take_action_commands() {
    std::vector<ActionCommand> out;
    out.swap(impl_->action_commands);
    return out;
}

std::string SceneEditor::Impl::execute(std::string_view text) {
    LogEntry entry;
    entry.command = std::string(text);
    State backup = state;  // commands are atomic: an error leaves the document as it was
    set_time_refresh_rate(config.field_period);  // A5b: gp_CONFIGURATION->VID_refresh_rate of the frame / timecode time arguments
    try {
        // processCommandNow 550C30: location, verb and arguments at the first two blanks; a body without a blank is the error "need Location"
        std::string line(text);
        while (!line.empty() && line.front() == ' ') line.erase(line.begin());
        const auto first = line.find(' ');
        if (first == std::string::npos) throw CommandError("need Location");
        std::string loc = line.substr(0, first);
        std::string rest = line.substr(first + 1);
        while (!rest.empty() && rest.front() == ' ') rest.erase(rest.begin());
        const auto second = rest.find(' ');
        std::string verb = second == std::string::npos ? rest : rest.substr(0, second);
        std::string args = second == std::string::npos ? std::string() : rest.substr(second + 1);
        Record location = Record::split(loc, '*');
        Record arguments = Record::blanks(args);
        entry.answer = dispatch(location, 0, verb, arguments);
    } catch (const std::exception& e) {
        state = std::move(backup);
        entry.failed = true;
        entry.error = e.what();
        log.push_back(entry);
        if (dynamic_cast<const CommandError*>(&e)) throw;
        throw CommandError(e.what());
    }
    log.push_back(entry);
    return entry.answer;
}

std::string SceneEditor::Impl::dispatch(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    const auto& head = location.fields.at(at);
    if (head == "SCENE") {
        // Scenepool::command 006564E0 descends into the object named by the next location field; the scene is the one this editor holds.
        if (at + 1 >= location.fields.size()) throw CommandError("need location");
        if (location.fields[at + 1] != this->location) throw CommandError("unknown Scene");
        return scene_command(location, at + 2, verb, args);
    }
    if (head == "UNDOREDO") return undo_command(location, at + 1, verb, args);
    if (head == "MAIN" && at + 1 < location.fields.size() && location.fields[at + 1] == "UNDOREDO") return undo_command(location, at + 2, verb, args);
    if (!head.empty() && head[0] == '#') {  // root_get_object_for_location: a container by object number
        if (auto answer = stage_number_command(*this, head, location, at, verb, args)) return *answer;  // the number of a stage object (director, channel, key ...)
        EditNode* node = find_by_path(head);
        if (!node) throw CommandError("invalid Objectnumber");
        return container_command(*node, location, at + 1, verb, args);
    }
    throw CommandError("unknown pool");
}

// ---- transactions and undo (UNDOREDO 006792C0 family) ---------------------------------------------------------------------------

void SceneEditor::Impl::begin_tx(const std::string& info, std::vector<std::pair<std::string, std::string>> objects) {
    if (open) return;  // UNDOREDO::remember_start 00678E50 does nothing while object_undo_start is non-empty
    open = true;
    open_before = state;
    open_info = info;
    open_objects = std::move(objects);
}

void SceneEditor::Impl::end_tx() {
    if (!open) return;  // remember_end 00679090 acts only after a start
    open = false;
    steps.resize(position);  // possible_redo_steps = 0
    Step step;
    step.before = std::move(open_before);
    step.after = state;
    step.info = std::move(open_info);
    step.objects = std::move(open_objects);
    steps.push_back(std::move(step));
    if (steps.size() > 100) steps.erase(steps.begin());  // the ring keeps the last 100 steps
    position = steps.size();
}

bool SceneEditor::Impl::do_undo() {
    if (open || position == 0) return false;  // UNDOREDO::undo 00678570: refused while a remember is open, 0 without steps
    --position;
    state = steps[position].before;
    return true;
}

bool SceneEditor::Impl::do_redo() {
    if (open || position >= steps.size()) return false;
    state = steps[position].after;
    ++position;
    return true;
}

void SceneEditor::begin_transaction(std::string_view info) { impl_->begin_tx(std::string(info)); }
void SceneEditor::end_transaction() { impl_->end_tx(); }
bool SceneEditor::in_transaction() const { return impl_->open; }
bool SceneEditor::undo() { return impl_->do_undo(); }
bool SceneEditor::redo() { return impl_->do_redo(); }

UndoState SceneEditor::undo_state() const {
    return {static_cast<int>(impl_->position), static_cast<int>(impl_->steps.size() - impl_->position)};
}

// (type name, global location) of an object a REMEMBER_START location names: a container (`...TREE*<path|#n|$names>`, global location `SCENE*<scene>*TREE*#<number>`) or one of
// its parts (`*ALPHA`, `*TRANSFORMATION*POSITION`, `*FUNCTION*<plugin>` ...; the type word is the last part, which is what ON[get_object_type] prints for those objects).
// Other objects (cameras, lights, scene settings) are remembered by the engine too; their answer words are not modelled and they are left out.
std::optional<std::pair<std::string, std::string>> SceneEditor::Impl::describe_object(const std::string& text) {
    if (auto stage_object = describe_stage_object(*this, text)) return stage_object;  // a director, channel or key of the stage (`#n`)
    std::string rest = text;
    const std::string prefix = "SCENE*" + location + "*TREE*";
    // `GEOM*<n>`: the inline geometry of the container with object number n (root_get_object_for_location finds it in the geometry pool). Its global location is the
    // container's plus "*GEOM", its type name GEOM (OBJECTBASE::get_global_location 00403630, object type 50; do_undo_redo 00678B70 prints ON[type] and that location)
    if (text.rfind("GEOM*", 0) == 0 && text.size() > 5 && text.find_first_not_of("0123456789", 5) == std::string::npos) {
        EditNode* owner = find_owner(static_cast<std::uint32_t>(std::atoi(text.c_str() + 5)));
        if (!owner) return std::nullopt;
        const auto& g = view(*owner).geometry;
        if (!g || !std::holds_alternative<doc::GeometryDoc>(g->object)) return std::nullopt;
        return std::make_pair(std::string("GEOM"), prefix + "#" + std::to_string(owner->id) + "*GEOM");
    }
    // the scene's own objects `SCENE*<scene>*LIGHT3` / `*CAMERA2` / `*CLIPPER1`: global location = their location (SCENE::SCENE names them "*LIGHT%d" ...), type name ON[type]
    const std::string scene_prefix = "SCENE*" + location + "*";
    if (text.rfind(scene_prefix, 0) == 0) {
        const std::string tail = text.substr(scene_prefix.size());
        const struct {
            const char* word;
            const char* type;
            std::size_t count;
        } kinds[] = {{"LIGHT", "LIGHT", 8}, {"CAMERA", "RENDERCAMERA", 16}, {"CLIPPER", "CLIPPER", 6}};
        for (const auto& k : kinds) {
            const std::size_t n = std::char_traits<char>::length(k.word);
            if (tail.size() > n && tail.compare(0, n, k.word) == 0 && tail.find_first_not_of("0123456789", n) == std::string::npos) {
                const std::size_t number = static_cast<std::size_t>(std::atoi(tail.c_str() + n));
                if (number >= 1 && number <= k.count) return std::make_pair(std::string(k.type), text);
            }
        }
    }
    if (rest.rfind(prefix, 0) == 0) rest.erase(0, prefix.size());
    else if (rest.rfind("SCENE*", 0) == 0) return std::nullopt;
    const Record parts = Record::split(rest, '*');
    if (parts.fields.empty() || parts.fields[0].empty()) return std::nullopt;
    EditNode* node = find_by_path(parts.fields[0]);
    if (!node) return std::nullopt;
    std::string global = prefix + "#" + std::to_string(node->id);
    for (std::size_t i = 1; i < parts.fields.size(); ++i) global += "*" + parts.fields[i];
    // a function plugin of the container (`...*FUNCTION*<plugin>`): the object is a FUNC_PLUGIN, whose type name the undo handler of the UI (library/everest/undo_functions.itk,
    // `FUNCTION_PLUGIN`) matches to refresh the generated function editor; the last part would be the plugin's name
    if (parts.fields.size() >= 3 && parts.fields[parts.fields.size() - 2] == "FUNCTION") return std::make_pair(std::string("FUNCTION_PLUGIN"), global);
    return std::make_pair(parts.fields.size() == 1 ? std::string("CONTAINER") : parts.fields.back(), global);
}

std::string SceneEditor::Impl::undo_answer(const Step& step) const {
    std::string text;
    for (const auto& [type, where] : step.objects) text += "{ " + type + " " + where + " } ";
    return text;
}

std::string SceneEditor::Impl::undo_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    // UNDOREDO::command 006792C0. The object list of REMEMBER_START only decides what the engine snapshots; this editor snapshots the
    // whole document (docs/SCENE_EDIT_EVIDENCE.md), so the list just has to name at least one existing object, as the engine requires.
    if (at >= location.fields.size()) {
        if (verb == "REMEMBER_START") {
            bool any = false;
            std::string info;
            std::vector<std::pair<std::string, std::string>> objects;
            // UNDOREDO::command REMEMBER_START 006792C0: with more than one field, fields 1 .. n-1 are object locations until the field that holds the "&<" marker
            // (the last field is never taken as an object); a single field remembers nothing
            for (std::size_t i = 1; args.num_fields() > 1 && i < args.num_fields(); ++i) {
                std::string f = args[i];
                // the UI sends a Tcl list: a leading `#` makes Tcl quote the first element (`{#500019}`), which is the same word to this editor
                if (f.size() >= 2 && f.front() == '{' && f.back() == '}') f = f.substr(1, f.size() - 2);
                if (f.find("&<") != std::string::npos) break;  // the "&<" marker ends the object list
                if (f.rfind("SCENE*", 0) == 0 || find_by_path(f)) any = true;
                if (auto object = describe_object(f)) {
                    objects.push_back(std::move(*object));
                    any = true;  // `GEOM*<n>` (the Text editor's object) is found by its number
                }
            }
            // UNDOREDO::command 006792C0: the info text is what follows the "&<" marker in the whole argument text (OTC_String::after(index("&<") + 1)),
            // whichever field holds it, and is only kept when at least one object was found
            if (const auto marker = args.whole.find("&<"); marker != std::string::npos) info = args.whole.substr(marker + 2);
            if (any) begin_tx(info, std::move(objects));
            return {};
        }
        if (verb == "REMEMBER_END") {
            end_tx();
            return {};
        }
        if (verb == "INITIALIZE") {  // UNDOREDO::initialize_undo 00679240
            steps.clear();
            position = 0;
            open = false;
            return {};
        }
        if (verb == "UNDO" || verb == "REDO") {
            // UNDOREDO::do_undo_redo 00678B70 answers "{ <type> <global location> } " for every object the undone / redone step had remembered; the UI refreshes the
            // editors of exactly those objects (undo_update_editor). Nothing to do: the empty answer.
            const bool done = verb == "UNDO" ? do_undo() : do_redo();
            if (!done) return {};
            return undo_answer(steps[verb == "UNDO" ? position : position - 1]);
        }
        throw CommandError("invalid command");
    }
    if (location.fields[at] == "STATE" && verb == "GET") {
        const int undo_n = static_cast<int>(position), redo_n = static_cast<int>(steps.size() - position);
        std::string s = std::to_string(undo_n) + " " + std::to_string(redo_n);
        s += undo_n > 0 ? " {" + steps[position - 1].info + "}" : " {}";
        s += redo_n > 0 ? " {" + steps[position].info + "}" : " {}";
        return s;
    }
    throw CommandError("invalid command");
}

}  // namespace videlicet::scene_edit
