// CONTAINER::command 0057B9D0: name, flags, transformation, the optional object slots (alpha, key, window mask, cache layers, texture, material, geometry,
// expert, ...) with their SET / DELETE / GET / ACTIVE verbs, the function list and the director assignment.
#include "videlicet/scene_edit.hpp"

#include "anim_ops.hpp"
#include "anim_update.hpp"
#include "object_ops.hpp"
#include "ops.hpp"

#include <algorithm>
#include <cstdio>

namespace videlicet::scene_edit {

using namespace doc;

const Table<TransformationDoc>& transformation_table();
std::string transformation_screen_command(SceneEditor::Impl& impl, std::uint32_t number, ContainerDoc& c, const std::string& sub, const std::string& verb,
                                          const Record& args);
std::optional<std::string> transformation_screen_data(SceneEditor::Impl& impl, std::uint32_t number, const ContainerDoc& c);
const Table<MaterialDoc>& material_table();
const Table<TextureDoc>& texture_table();
std::string run_texture_command(SceneEditor::Impl& m, TextureDoc& t, const Record& location, std::size_t at, const std::string& verb, const Record& args);
const Table<AlphaDoc>& alpha_table();
const Table<KeyDoc>& key_table();
const Table<WindowMaskDoc>& window_mask_table();
const Table<ExpertDoc>& expert_table();
const Table<CacheLayerDoc>& cache_source_table();
const Table<CacheLayerDoc>& cache_target_table();
std::string geometry_command(SceneEditor::Impl& m, GeometryDoc& g, const Record& location, std::size_t at, const std::string& verb, const Record& args);
GeometryDoc make_geometry(SceneEditor::Impl& m, const std::string& location_text);
GeometryDoc image_geometry();
GeometryDoc clock_geometry();
GeometryDoc polygon_geometry();
std::optional<std::string> resolve_clock_location(const std::string& location);

namespace {

// Director object number as `#n` shows it: not modelled by the engine's global numbering; the position in the stage (1-based) stands in for it
std::uint32_t director_number_impl(const SceneEditor::Impl& m, const std::string& name) {
    const auto& d = m.state.scene.stage.directors;
    for (std::size_t i = 0; i < d.size(); ++i)
        if (d[i].name == name) return static_cast<std::uint32_t>(i + 1);
    return 0;
}

std::string global_location(const SceneEditor::Impl& m, const EditNode& node, const std::string& part) {
    return "SCENE*" + m.location + "*TREE*#" + std::to_string(node.id) + "*" + part;
}

// CONTAINER::Update_texture_geom 0057B580
void update_texture_geom(ContainerDoc& c) {
    if (c.geometry) {
        if (std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3 && c.texture && c.texture->active) c.geometry->active = 1;
    } else if (c.texture) {
        c.geometry = ContainerDoc::GeometrySlot{c.texture->active ? 1u : 0u, image_geometry()};
    }
}

// `<NAME> ACTIVE GET|SET 0|1` of an optional object slot (the engine's "<NAME> ACTIVE SET needs 0 or 1")
std::string active_command(std::uint32_t& active, const char* name, const std::string& verb, const Record& args) {
    if (verb == "GET") return active ? "1" : "0";
    if (verb == "SET") {
        const int v = c_atoi(args[0]);
        if (v != 0 && v != 1) throw CommandError(std::string(name) + " ACTIVE SET needs 0 or 1");
        active = static_cast<std::uint32_t>(v);
        return {};
    }
    throw CommandError(std::string("Location ") + name + " ACTIVE needs command SET or GET");
}

// EXTRUSION ACTIVE SET (CONTAINER::command 0057B9D0): `atoi < 2` with a signed compare, so a negative number is accepted; CONTAINER::set_extrusion_active stores `value != 0`
std::string extrusion_active_command(std::uint32_t& active, const std::string& verb, const Record& args) {
    if (verb == "GET") return active ? "1" : "0";
    if (verb == "SET") {
        const int v = c_atoi(args[0]);
        if (v >= 2) throw CommandError("EXTRUSION ACTIVE SET needs 0 or 1");
        active = v != 0 ? 1u : 0u;
        return {};
    }
    throw CommandError("Location EXTRUSION ACTIVE needs command SET or GET");
}

// The pattern of every optional object of a container: `X GET`, `X SET [<object location>]` (creates the default object when there is none, marks it
// active, copies the object at the location when one is given and found), `X DELETE`, `X ACTIVE ...`, and the object's own commands below `X`.
// A4b: `run` replaces the table for objects with a hand written command function; `assign` is the class's operator= (`X SET <location>` copies what it copies);
// `before_create` runs when the SET has to create the object (CShadowReceiver: the container must be 2D); `extrusion_active` uses the signed ACTIVE rule.
template <class G>
std::string slot_command(SceneEditor::Impl& m, EditNode& node, std::optional<Gated<G>> ContainerDoc::*slot, const char* name, const std::function<G(const SceneConfig&)>& make_default,
                         const Table<G>* table, const Record& location, std::size_t at, const std::string& verb, const Record& args,
                         const std::function<std::string(G&, const Record&, std::size_t, const std::string&, const Record&)>& run = {},
                         const std::function<void(G&, const G&)>& assign = {}, const std::function<void(const ContainerDoc&)>& before_create = {},
                         bool extrusion_active = false) {
    if (at >= location.fields.size()) {
        auto& container = edit(node);
        auto& s = container.*slot;
        if (verb == "GET") return s ? global_location(m, node, name) : " ";
        if (verb == "SET") {
            // copying from another container's object: `#<id>*<NAME>` or `SCENE*<scene>*TREE*<path>*<NAME>`; anything else leaves the default object
            std::optional<G> source;
            const std::string& arg = args[0];
            if (!arg.empty()) {
                std::string path = arg;
                const std::string tail = std::string("*") + name;
                if (path.size() > tail.size() && path.compare(path.size() - tail.size(), tail.size(), tail) == 0) {
                    path.erase(path.size() - tail.size());
                    const std::string prefix = "SCENE*" + m.location + "*TREE*";
                    if (path.rfind(prefix, 0) == 0) path.erase(0, prefix.size());
                    if (EditNode* other = m.find_by_path(path)) {
                        const auto& o = view(*other).*slot;
                        if (o) source = o->object;
                    }
                }
            }
            if (!s) {
                if (before_create) before_create(container);
                s = Gated<G>{0, make_default(m.config)};
            }
            s->active = 1;
            if (source) {
                if (assign) assign(s->object, *source);
                else s->object = *source;
            }
            return {};
        }
        if (verb == "DELETE") {
            s.reset();
            return {};
        }
        throw CommandError(std::string("Location ") + name + " needs command DELETE, GET, SET or ACTIVE");
    }
    auto& s = edit(node).*slot;
    if (!s) throw CommandError(std::string("Container holds no ") + name + " reference");
    if (location.fields[at] == "ACTIVE") return extrusion_active ? extrusion_active_command(s->active, verb, args) : active_command(s->active, name, verb, args);
    if (location.fields[at] == "ANIMATION") throw Unreconstructed(std::string(name) + "*ANIMATION is not reconstructed");
    if (run) return run(s->object, location, at, verb, args);
    if (!table) throw Unreconstructed(std::string(name) + " properties are not reconstructed");
    return table->run(m, s->object, location, at, verb, args);
}

// The channel a location below `ANIMATION` names: AN_CONTAINER::command 00431A50 routes to the AN_* group of each object (TRANSFORMATION, ALPHA, EXPERT, WINDOW_MASK, ...),
// which routes to one channel by name (AN_WindowMask::command 00467D80: XPOS, YPOS, WIDTH, HEIGHT; AN_ALPHA::command: ALPHA; AN_POSITION::command: POSITION ...).
// `next` receives the index of the first location field below the channel.
AnimChannel* animation_channel(ContainerDoc& c, const Record& location, std::size_t at, std::size_t& next) {
    const auto& f = location.fields;
    const auto group_channel = [&](std::optional<AnimGroup>& group, const char* name, std::size_t index, std::size_t consumed) -> AnimChannel* {
        if (!group) throw CommandError(std::string("Invalid location ") + name);
        next = at + consumed;
        return &group->channels.at(index);
    };
    const std::string& head = f[at];
    if (head == "TRANSFORMATION") {
        if (at + 1 >= f.size()) throw CommandError("invalid command");
        const std::string& sub = f[at + 1];
        if (sub == "POSITION" && at + 2 < f.size() && f[at + 2] == "POSITION") return group_channel(c.transformation.position.animation, "TRANSFORMATION", 0, 3);
        if (sub == "ROTATION" && at + 2 < f.size() && f[at + 2] == "ROTATION") return group_channel(c.transformation.rotation.animation, "TRANSFORMATION", 0, 3);
        if (sub == "SCALING" && at + 2 < f.size() && f[at + 2] == "SCALING") return group_channel(c.transformation.scaling.animation, "TRANSFORMATION", 0, 3);
        throw Unreconstructed("ANIMATION*TRANSFORMATION*" + sub + ": commands of the group other than its channel are not reconstructed");
    }
    if (head == "FUNCTION" && at + 2 < f.size()) {  // AN_CONTAINER::command FUNCTION -> AN_FUNCTION -> AN_FUNC_PLUGIN -> channel by parameter name
        next = at + 3;
        return &function_plugin_channel(c, f[at + 1], f[at + 2]);
    }
    if (head == "GEOMETRY" && at + 1 < f.size()) {  // AN_CONTAINER::command GEOMETRY -> AN_GEOMETRY::command -> AN_GEOM_PLUGIN::command -> the channel of the parameter
        next = at + 2;
        return &geometry_plugin_channel(c, f[at + 1]);
    }
    if (head == "ALPHA" && at + 1 < f.size() && f[at + 1] == "ALPHA") {
        if (!c.alpha) throw CommandError("Invalid location ALPHA");
        return group_channel(c.alpha->object.animation, "ALPHA", 0, 2);
    }
    if (head == "WINDOW_MASK" && at + 1 < f.size()) {
        static const char* names[] = {"XPOS", "YPOS", "WIDTH", "HEIGHT"};
        for (std::size_t i = 0; i < 4; ++i)
            if (f[at + 1] == names[i]) {
                if (!c.window_mask) throw CommandError("Invalid location WINDOW_MASK");
                return group_channel(c.window_mask->object.animation, "WINDOW_MASK", i, 2);
            }
    }
    // the other groups name their channels the same way (the Save order of each group is the order of get_channel_by_index: the member names of AN_EXPERT::command
    // 0043FFB0, AN_MATERIAL::command 00455B00, AN_KEY::command 00447700, AN_TEXTURE::command 00464EB0)
    const auto by_name = [&](const std::vector<const char*>& names, std::optional<AnimGroup>& group, const char* group_name) -> AnimChannel* {
        for (std::size_t i = 0; i < names.size(); ++i)
            if (f[at + 1] == names[i]) return group_channel(group, group_name, i, 2);
        return nullptr;
    };
    if (at + 1 < f.size()) {
        AnimChannel* found = nullptr;
        if (head == "EXPERT") {
            if (!c.expert) throw CommandError("Invalid location EXPERT");
            found = by_name({"WIREFRAME", "WIREFRAME_WIDTH", "BACKSIDE", "TWOSIDED_LIGHTING", "ZBUFFER_DRAW"}, c.expert->object.animation, "EXPERT");
        } else if (head == "MATERIAL") {
            if (!std::holds_alternative<MaterialDoc>(c.material)) throw CommandError("Invalid location MATERIAL");
            found = by_name({"AMBIENT", "DIFFUSE", "SPECULAR", "EMISSION", "ALPHA", "SHININESS"}, std::get<MaterialDoc>(c.material).animation, "MATERIAL");
        } else if (head == "KEY") {
            if (!c.key) throw CommandError("Invalid location KEY");
            found = by_name({"USE_RGB", "USE_KEY", "AUTOMATIC_ALPHA", "ALPHA"}, c.key->object.animation, "KEY");
        } else if (head == "TEXTURE") {
            if (!c.texture) throw CommandError("Invalid location TEXTURE");
            found = by_name({"POSITION_X", "POSITION_Y", "ROTATION_X", "ROTATION_Y", "ROTATION_Z", "SCALING_X", "SCALING_Y", "BLEND_VALUE", "EFFECT_TYPE", "EFFECT_VALUE"}, c.texture->object.animation,
                            "TEXTURE");
        }
        if (found) return found;
    }
    throw Unreconstructed("ANIMATION*" + head + (at + 1 < f.size() ? "*" + f[at + 1] : std::string()) + ": channel names of this group are not reconstructed");
}

std::string animation_command(SceneEditor::Impl& m, ContainerDoc& c, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    // CONTAINER::command: `ANIMATION UPDATE|COPY|MOVE` creates the animation first (CONTAINER::Create_animation 00578550); `ANIMATION CREATE` is this editor's name for
    // that call alone (the engine reaches it only through those verbs and through GEOM / TEXTURE / MATERIAL / ALPHA / EXPERT / WINDOW_MASK / SHADER SET with an
    // animated source object, never as a command of its own).
    if (at >= location.fields.size() && verb == "CREATE") {
        create_container_animation(m, c);
        return {};
    }
    if (verb == "UPDATE" || verb == "COPY" || verb == "MOVE") create_container_animation(m, c);
    if (!c.animation) return " ";
    // AN_BASE::_command 004111C0, which AN_CONTAINER::command runs first: INFO, whatever the location below, prints the object's info to the console
    // (VIZ_PRINT "*********** INFO ***********", AN_BASE::info) and is handled; nothing is answered (the timeline editor's show_info sends `<container>*ANIMATION*KEY INFO`)
    if (verb == "INFO") return {};
    if (at >= location.fields.size()) {
        if (verb == "DELETE") {  // CONTAINER::Delete_animation 00577050
            delete_container_animation(c);
            return {};
        }
        if (verb == "UPDATE") return {};  // AN_BASE::_command 004111C0 answers "invalid location" after the creation; commands are atomic here, so the creation is kept and nothing is answered
        throw Unreconstructed("ANIMATION " + verb + " is not reconstructed");
    }
    const std::string& part = location.fields[at];
    if (part == "OFFSET") {  // AN_CONTAINER::command: offset of the container's animation
        if (verb == "GET") return f6(c.animation->offset);
        if (verb == "SET") {
            const double v = convert_time(args[0]);
            if (v < 0.0) throw CommandError("OFFSET must not be negativ");
            c.animation->offset = static_cast<float>(v);
            return {};
        }
    }
    if (part == "DATA" && at + 1 >= location.fields.size()) {
        // AN_CONTAINER::command 00431A50: DATA GET answers "CONTAINER %f" (the offset), what the Stage editor's object editor reads (AN_OBJECT::recompute);
        // DATA with another verb falls through to "invalid command"
        if (verb == "GET") return "CONTAINER " + f6(c.animation->offset);
        throw CommandError("invalid command");
    }
    if (part == "VISIBLE") return channel_command(m, c.animation->active, location, at + 1, verb, args, "ANIMATION*VISIBLE");
    if (part == "KEY" && at + 1 >= location.fields.size()) return container_group_key_command(m, c, verb, args);  // A5b: AN_BASE::_command KEY UPDATE | DELETE | CLEANUP | MOVE | SCALE on the AN_CONTAINER
    {
        // AN_CONTAINER::command 00431A50: after AN_BASE::_command 004111C0 (KEY, OPEN) it compares the first field with OBJECT_TYPE, VISIBLE, TRANSFORMATION, ALPHA, EXPERT,
        // WINDOW_MASK, SHADER, GEOMETRY, TEXTURE, MATERIAL, KEY, FUNCTION, OFFSET and DATA; any other word is "invalid command"
        static const std::set<std::string> words{"KEY", "OPEN", "OBJECT_TYPE", "VISIBLE", "TRANSFORMATION", "ALPHA", "EXPERT", "WINDOW_MASK", "SHADER", "GEOMETRY",
                                                 "TEXTURE", "MATERIAL", "FUNCTION", "OFFSET", "DATA"};
        if (!words.count(part)) throw CommandError("invalid command");
    }
    if (part == "SHADER") {  // AN_CONTAINER::command 00431A50: the shader's AN_SHADER, else "Invalid location SHADER"
        if (!c.shader || !c.shader->object.plugin || !c.shader->object.plugin->record || !c.shader->object.plugin->animation) throw CommandError("Invalid location SHADER");
        return shader_animation_command(m, c, location, at + 1, verb, args, "ANIMATION*SHADER");
    }
    std::size_t next = at;
    AnimChannel* channel = animation_channel(c, location, at, next);
    return channel_command(m, *channel, location, next, verb, args, "ANIMATION*" + part);
}

// Whether CONTAINER::command's PROPERTIES / DATA see a geometry: `geometry != null && geometry->type != 3` (type 3 is the picture geometry a texture creates)
bool shows_geometry(const ContainerDoc& c) {
    if (!c.geometry) return false;
    if (std::holds_alternative<GeometryDoc>(c.geometry->object)) return std::get<GeometryDoc>(c.geometry->object).type != 3;
    return true;  // a pool geometry reference
}
bool has_material(const ContainerDoc& c) { return !std::holds_alternative<std::monostate>(c.material); }

// CONTAINER::command PROPERTIES GET (0057B9D0): " " then one word per object the container holds, in the engine's order, then the function plugin types and
// "ANIMATION " when the animation has a length. Every word is followed by a blank.
std::string properties_string(const ContainerDoc& c) {
    std::string s = " TRANSFORMATION ";  // `this != -124` is always true: the transformation is a member
    if (shows_geometry(c)) s += "GEOM ";
    if (c.extrusion) s += "EXTRUSION ";
    if (has_material(c)) s += "MATERIAL ";
    if (c.texture) s += "TEXTURE ";
    if (c.shader) s += "SHADER ";
    if (c.alpha) s += "ALPHA ";
    if (c.key) s += "KEY ";
    if (c.expert) s += "EXPERT ";
    if (c.priority_active) s += "PRIORITY ";
    if (c.cache_source) s += "MASK_SOURCE ";
    if (c.cache_target) s += "MASK_TARGET ";
    if (c.shadow_caster) s += "SHADOW_CASTER ";
    if (c.shadow_receiver) s += "SHADOW_RECEIVER ";
    if (c.projector) s += "PROJECTOR ";
    if (c.projection_target) s += "PROJECTION_TARGET ";
    if (c.clipper_target) s += "CLIPPER_TARGET ";
    if (c.window_mask) s += "WINDOW_MASK ";
    if (c.function)  // FUNCTION::add_function_types 005C4DD0
        for (const auto& p : c.function->plugins)
            if (p.plugin) s += "FUNCTION*" + p.plugin->name + " ";
    if (c.animation && scene_save::animation_end(c) != 0.0) s += "ANIMATION ";
    return s;
}

// GEOMETRY::location of the container's geometry object is "#<system number>" (Pool::Create 00612270 / 00613650 `sprintf("#%d")`); the editing session numbers it by the
// container's node id (the engine routes `GEOM*#<n>` and `GEOM*<n>` to that container)
std::string geometry_object_location(const EditNode& node) { return "GEOM*#" + std::to_string(node.geometry_id ? node.geometry_id : node.id); }
// "MATERIAL*" + Material::location. The container's material is always an element of the material pool: CONTAINER::Load and MATERIAL SET make it with
// Pool::Create (a pool material is copied into a new element: CONTAINER::command 0057B9D0 MATERIAL SET, Has_Location then Pool::Create() + Material::operator=),
// whose location is "#<system number>". Stock: every MATERIAL GET / DATA GET of a loaded scene's container answers MATERIAL*#<n> (objnum-viz transcript). The
// document keeps a pool reference (0308) for saving; the object it stands for is the container's copy. Like GEOM, it is numbered by its container here.
std::string material_object_location(const EditNode& node) { return "MATERIAL*#" + std::to_string(node.material_id ? node.material_id : node.id); }


// CONTAINER::command DATA GET (0057B9D0): name, active, locked, then the global location of every object the container holds (same order as PROPERTIES, then
// the function plugins' locations and the animation), each followed by a blank.
std::string data_string(const SceneEditor::Impl& m, const EditNode& node, const ContainerDoc& c) {
    std::string s = c.name + " " + (c.active ? "1 " : "0 ") + (c.locked ? "1 " : "0 ");
    const auto at = [&](const char* part) { return global_location(m, node, part) + " "; };
    s += at("TRANSFORMATION");
    if (shows_geometry(c)) {
        // CONTAINER::command DATA GET: "GEOM*" + GEOMETRY::location, as GEOM GET. A pool reference too is the container's copy (Pool::Create: "#<system number>")
        s += geometry_object_location(node) + " ";
    }
    if (c.extrusion) s += at("EXTRUSION");
    if (has_material(c)) s += material_object_location(node) + " ";
    if (c.texture) {
        const auto* image = std::get_if<std::string>(&c.texture->object.image);  // TEXTURE::get_image_location: the picture's own location when it has one
        if (image && !image->empty()) s += (image->rfind("IMAGE*", 0) == 0 ? *image : "IMAGE*" + *image) + " ";
        else s += at("TEXTURE");
    }
    if (c.shader) {  // SHADER::get_shader_location: "SHADER*<plugin>" or nothing without a plugin
        if (c.shader->object.plugin && c.shader->object.plugin->record) s += "SHADER*" + c.shader->object.plugin->record->name;
        s += " ";
    }
    if (c.alpha) s += at("ALPHA");
    if (c.key) s += at("KEY");
    if (c.expert) s += at("EXPERT");
    if (c.priority_active) s += at("PRIORITY");
    if (c.cache_source) s += at("MASK_SOURCE");
    if (c.cache_target) s += at("MASK_TARGET");
    if (c.shadow_caster) s += at("SHADOW_CASTER");
    if (c.shadow_receiver) s += at("SHADOW_RECEIVER");
    if (c.projector) s += at("PROJECTOR");
    if (c.projection_target) s += at("PROJECTION_TARGET");
    if (c.clipper_target) s += at("CLIPPER_TARGET");
    if (c.window_mask) s += at("WINDOW_MASK");
    if (c.function)  // FUNCTION::add_function_locations 005C4C70: <function location>*<plugin name>
        for (const auto& p : c.function->plugins)
            if (p.plugin) s += global_location(m, node, "FUNCTION") + "*" + p.plugin->name + " ";
    if (c.animation && scene_save::animation_end(c) != 0.0) s += at("ANIMATION");
    return s;
}

// the hand written command functions as slot runners
const std::function<std::string(ShadowCasterDoc&, const Record&, std::size_t, const std::string&, const Record&)> shadow_caster_run = shadow_caster_command;
const std::function<std::string(ShadowReceiverDoc&, const Record&, std::size_t, const std::string&, const Record&)> shadow_receiver_run = shadow_receiver_command;
const std::function<std::string(ProjectorDoc&, const Record&, std::size_t, const std::string&, const Record&)> projector_run = projector_command;
const std::function<std::string(ProjectionTargetDoc&, const Record&, std::size_t, const std::string&, const Record&)> projection_target_run = projection_target_command;
const std::function<std::string(CacheLayerDoc&, const Record&, std::size_t, const std::string&, const Record&)> clipper_target_run = clipper_target_command;

}  // namespace

// The container's copy of a referenced pool geometry (Pool::Create / GEOMETRY::Load through SceneConfig::pool_geometry)
static GeometryDoc reference_geometry(SceneEditor::Impl& m, const std::string& location) {
    if (!m.config.pool_geometry) throw Unreconstructed("GEOM of a pool geometry (" + location + ") without a pool to load it from is not reconstructed");
    auto loaded = m.config.pool_geometry(location);
    if (!loaded) throw Unreconstructed("GEOM of a pool geometry (" + location + ") that is not a readable Peak_Geom record is not reconstructed");
    return std::move(*loaded);
}

std::string SceneEditor::Impl::container_command(EditNode& node, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (at >= location.fields.size()) throw CommandError("need location");
    const std::string& part = location.fields[at];
    command_container = node.id;
    ContainerDoc& c = edit(node);
    if (part == "OBJECT_TYPE" && verb == "GET") return "CONTAINER";

    if (part == "NAME") {
        if (verb == "GET") return c.name;
        if (verb == "SET") {
            c.name = args[0].empty() ? "noname" : args[0];
            return {};
        }
        throw CommandError("Location NAME needs command SET or GET");
    }
    if (part == "ACTIVE") {
        if (verb == "GET") return c.active ? "1" : "0";
        if (verb == "SET") {
            const int v = c_atoi(args[0]);
            if (v >= 2 || v < 0) throw CommandError("ACTIVE SET needs 0 or 1");
            c.active = static_cast<std::uint32_t>(v);  // CONTAINER::set_active 00431A20
            return {};
        }
        throw CommandError("Location ACTIVE needs command SET or GET");
    }
    if (part == "OPEN" || part == "LOCK") {
        std::uint32_t& member = part == "OPEN" ? c.open : c.locked;
        if (verb == "GET") return member ? "1" : "0";
        if (verb == "SET") {
            const int v = c_atoi(args[0]);
            if (v != 0 && v != 1) throw CommandError(part + " SET needs 0 or 1");
            member = static_cast<std::uint32_t>(v);
            return {};
        }
        throw CommandError("Location " + part + " needs command GET or SET");
    }
    if (part == "ROTATION_ORDER") {
        if (verb == "GET") return c.rotation_order == 1 ? "ZYX" : "XYZ";
        if (verb == "SET") {
            std::string w = args[0];
            std::transform(w.begin(), w.end(), w.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
            if (w == "ZYX") c.rotation_order = 1;
            else if (w == "XYZ") c.rotation_order = 0;
            else throw CommandError("ROTATION_ORDER SET needs XYZ or ZYX");
            return {};
        }
        throw CommandError("Location LOCK needs command GET or SET");
    }
    if (part == "BOUNDING_BOX" || part == "STATISTICS") {
        // CONTAINER::command 0057B9D0. BOUNDING_BOX GET: get_bounding_box_gui_style 0057B6F0 -> calculate_bounding_box 0058AB30 / _calculate_bb 0058A2D0; STATISTICS GET:
        // get_statistics_local 0058A0E0 + get_statistics 0058A290 (both walk the container and its `down` list). Only a container with an active geometry contributes a mesh
        // extent / vertex and primitive counts (EV_GEOM::get_bounding_box, EV_SUBGEOM::get_statistics, GEOMETRY::backlowleft for text, the draw-time m_pOpenGlBoundingBox): the
        // meshes of text, plugin and picture geometries are built by the engine's geometry code and are not reconstructed here, so those answer an explicit error. A subtree
        // in which no container is active with an active geometry has the native answers below.
        if (verb != "GET") throw CommandError("Location " + part + " needs command GET");
        std::size_t containers = 0;
        bool geometry = false;
        std::function<void(const EditNode&)> walk = [&](const EditNode& n) {
            const auto& cd = view(n);
            ++containers;
            if (cd.active && cd.geometry && cd.geometry->active) geometry = true;
            for (const auto& child : n.children) walk(child);
        };
        walk(node);
        if (geometry) {
            // The meshes come from the engine's renderer (SceneConfig::subtree_probe: FrameSelection::measure / ::statistics, docs/ARTIST_GL.md)
            if (!config.subtree_probe)
                throw Unreconstructed("CONTAINER*" + part + " GET of a subtree with an active geometry (the mesh of text / plugin / picture geometries: GEOMETRY::update, EV_GEOM) is not reconstructed");
            const auto probe = config.subtree_probe(node.id, part == "STATISTICS");
            if (!probe)
                throw Unreconstructed("CONTAINER*" + part + " GET of a subtree with an active geometry (the renderer cannot build the mesh of a geometry of the subtree)");
            if (part == "STATISTICS") return std::to_string(probe->statistics[0]) + " " + std::to_string(probe->statistics[1]) + " " + std::to_string(probe->statistics[2]);
            if (!probe->bounding_box) return "0 0 0 0 0 0 0 0 0";
            // get_bounding_box_gui_style: low, high and the size = the lengths of the box's edges after the container's own matrix (CONTAINER::get_matrix), "%f" each
            char text[256];
            const auto& b = *probe->bounding_box;
            std::snprintf(text, sizeof text, "%f %f %f %f %f %f %f %f %f", double(b[0]), double(b[1]), double(b[2]), double(b[3]), double(b[4]), double(b[5]), double(b[6]), double(b[7]), double(b[8]));
            return text;
        }
        if (part == "STATISTICS") return std::to_string(containers) + " 0 0";  // "%d %d %d": containers, vertices, primitives
        return "0 0 0 0 0 0 0 0 0";  // calculate_bounding_box found no extent: the native "0 0 0 0 0 0 0 0 0"
    }
    if (part == "PROPERTIES" || part == "DATA") {  // CONTAINER::command 0057B9D0, PROPERTIES / DATA: what the container holds (the Scene Tree icons, the editors' enabling)
        if (verb != "GET") throw CommandError("Location " + part + " needs command GET");
        return part == "PROPERTIES" ? properties_string(c) : data_string(*this, node, c);
    }
    if (part == "TRANSFORMATION" && at + 1 >= location.fields.size()) {  // TRANSFORMATION::command 006767B0 without a sub location: GET answers the global location, other verbs do nothing
        return verb == "GET" ? global_location(*this, node, "TRANSFORMATION") : std::string();
    }
    if (part == "TRANSFORMATION") {
        // TRANSFORMATION::command 006767B0 compares the sub word with these names and ends with error_cb("invalid location")
        const std::string& sub = location.fields[at + 1];
        static const char* const known[] = {"OBJECT_TYPE", "DATA", "ANIMATION", "POSITION", "ROTATION", "AUTO_ROTATION", "BILLBOARD_AXIS", "SCALING", "CENTER",
                                            "SCREEN_POSITION", "SCREEN_SIZE", "FULL_2D_SCREEN_DATA"};
        if (std::none_of(std::begin(known), std::end(known), [&](const char* k) { return sub == k; })) throw CommandError("invalid location");
        if (sub == "SCREEN_POSITION" || sub == "SCREEN_SIZE" || sub == "FULL_2D_SCREEN_DATA") {
            // the screen projection of the container (get_screen_data 00674790, set_screen_position 00675F90, set_screen_size 00676210), with the renderer's camera
            // and the subtree box through SceneConfig::screen_probe (transformation_ops.cpp); the argument and verb checks are the original's
            if (sub == "FULL_2D_SCREEN_DATA" && verb != "GET") throw CommandError("Location SCREEN_POSITION need command  GET");
            if (sub == "SCREEN_POSITION" && verb != "SET" && verb != "GET") throw CommandError("Location SCREEN_POSITION need command SET or GET");
            if (sub == "SCREEN_SIZE" && verb != "SET" && verb != "GET" && verb != "RESET") throw CommandError("Location SCREEN_SIZE need command SET or GET");
            if (verb == "SET" && args.fields.size() != 2) throw CommandError("Command SET need position X, Y as argument");
            return transformation_screen_command(*this, node.id, c, sub, verb, args);
        }
        if (sub == "DATA" && verb == "GET" && at + 2 >= location.fields.size()) {
            // the table answers the screen part as the original does without screen data ("0.000000 x4 INVALID"); with the renderer's projection it is the real one
            std::string text = transformation_table().run(*this, c.transformation, location, at + 1, verb, args);
            static const std::string without = " 0.000000 0.000000 0.000000 0.000000 INVALID";
            if (text.size() >= without.size() && text.compare(text.size() - without.size(), without.size(), without) == 0)
                if (const auto screen = transformation_screen_data(*this, node.id, c)) text = text.substr(0, text.size() - without.size()) + *screen;
            return text;
        }
        return transformation_table().run(*this, c.transformation, location, at + 1, verb, args);
    }
    if (part == "FUNCTION") return function_command(c.function, location, at + 1, verb, args);

    using std::placeholders::_1;
    const std::function<AlphaDoc(const SceneConfig&)> make_alpha = [](const SceneConfig&) { return AlphaDoc{}; };
    const std::function<KeyDoc(const SceneConfig&)> make_key = [](const SceneConfig&) { return KeyDoc{}; };
    const std::function<WindowMaskDoc(const SceneConfig&)> make_mask = [](const SceneConfig&) {
        WindowMaskDoc w;  // WindowMask::WindowMask 00695080
        w.x = w.y = 0;
        w.width = w.height = 10.0f;
        w.inherit = 1;
        return w;
    };
    const std::function<CacheLayerDoc(const SceneConfig&)> make_cache = [](const SceneConfig&) { return CacheLayerDoc{1}; };  // CACHE_SOURCE / TARGET: layer = 1
    if (part == "ALPHA") return slot_command<AlphaDoc>(*this, node, &ContainerDoc::alpha, "ALPHA", make_alpha, &alpha_table(), location, at + 1, verb, args);
    if (part == "KEY") return slot_command<KeyDoc>(*this, node, &ContainerDoc::key, "KEY", make_key, &key_table(), location, at + 1, verb, args);
    if (part == "WINDOW_MASK")
        return slot_command<WindowMaskDoc>(*this, node, &ContainerDoc::window_mask, "WINDOW_MASK", make_mask, &window_mask_table(), location, at + 1, verb, args);
    if (part == "EXPERT") {
        // EXPERT::EXPERT 005C2740 (use_display_list from the configuration), then `backside = !CONTAINER::is_transparent(container)` 00577780. That function reads cached
        // render state (local_alpha, local_material, GL state flags); the part the document shows is used here: alpha / material alpha below 1, key modes 2 and 3
        const std::function<ExpertDoc(const SceneConfig&)> make_expert = [&](const SceneConfig& cfg) {
            ExpertDoc e;
            e.use_display_list = Flag(cfg.use_displaylist != 0);
            bool transparent = c.alpha && c.alpha->object.alpha < 0.99999f;
            if (std::holds_alternative<MaterialDoc>(c.material) && std::get<MaterialDoc>(c.material).alpha < 0.99999f) transparent = true;
            if (c.key && (c.key->object.render_mode == 2 || c.key->object.render_mode == 3)) transparent = true;
            e.backside = Flag(!transparent);
            return e;
        };
        return slot_command<ExpertDoc>(*this, node, &ContainerDoc::expert, "EXPERT", make_expert, &expert_table(), location, at + 1, verb, args);
    }
    if (part == "MASK_SOURCE")
        return slot_command<CacheLayerDoc>(*this, node, &ContainerDoc::cache_source, "MASK_SOURCE", make_cache, &cache_source_table(), location, at + 1, verb, args);
    if (part == "MASK_TARGET")
        return slot_command<CacheLayerDoc>(*this, node, &ContainerDoc::cache_target, "MASK_TARGET", make_cache, &cache_target_table(), location, at + 1, verb, args);
    // A4b: the objects of docs/ARTIST_EDITORS.md section 7 (CONTAINER::command 0057B9D0 SHADOW_CASTER ... CLIPPER_TARGET, EXTRUSION)
    if (part == "SHADOW_CASTER")
        return slot_command<ShadowCasterDoc>(*this, node, &ContainerDoc::shadow_caster, "SHADOW_CASTER", [](const SceneConfig&) { return native_shadow_caster(); }, nullptr, location,
                                             at + 1, verb, args, shadow_caster_run, assign_shadow_caster);
    if (part == "SHADOW_RECEIVER")
        return slot_command<ShadowReceiverDoc>(
            *this, node, &ContainerDoc::shadow_receiver, "SHADOW_RECEIVER", [](const SceneConfig&) { return native_shadow_receiver(); }, nullptr, location, at + 1, verb, args,
            shadow_receiver_run, assign_shadow_receiver, [](const ContainerDoc& c) {
                // CONTAINER::is_3d 00577130: no geometry gives an empty bounding box (not 3D); the picture geometry of a texture is a flat quad; every other geometry needs
                // the bounds of its mesh (EV_GEOM::get_bounding_box, the text bounds), which are not reconstructed
                if (!c.geometry) return;
                if (std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3) return;
                throw Unreconstructed("SHADOW_RECEIVER SET on a container with a geometry: CONTAINER::is_3d 00577130 needs the bounding box of the mesh (the engine's \"Shadow receiver must be a 2D-object\")");
            });
    if (part == "PROJECTOR")
        return slot_command<ProjectorDoc>(*this, node, &ContainerDoc::projector, "PROJECTOR", [](const SceneConfig&) { return native_projector(); }, nullptr, location, at + 1, verb,
                                          args, projector_run, assign_projector);
    if (part == "PROJECTION_TARGET")
        return slot_command<ProjectionTargetDoc>(*this, node, &ContainerDoc::projection_target, "PROJECTION_TARGET", [](const SceneConfig&) { return native_projection_target(); },
                                                 nullptr, location, at + 1, verb, args, projection_target_run, assign_projection_target);
    if (part == "CLIPPER_TARGET")
        return slot_command<CacheLayerDoc>(*this, node, &ContainerDoc::clipper_target, "CLIPPER_TARGET", [](const SceneConfig&) { return native_clipper_target(); }, nullptr, location,
                                           at + 1, verb, args, clipper_target_run, assign_clipper_target);
    if (part == "EXTRUSION") {
        const std::uint32_t id = node.id;
        const std::function<std::string(ExtrusionDoc&, const Record&, std::size_t, const std::string&, const Record&)> run =
            [this, id](ExtrusionDoc& o, const Record& l, std::size_t a, const std::string& v, const Record& r) { return extrusion_command(o, extrusion_editing[id], l, a, v, r); };
        return slot_command<ExtrusionDoc>(*this, node, &ContainerDoc::extrusion, "EXTRUSION", [](const SceneConfig&) { return native_extrusion(); }, nullptr, location, at + 1, verb,
                                          args, run, {}, {}, true);
    }
    if (part == "PRIORITY") {  // PRIORITY has no data: the slot is the gate `031F` and an empty block
        if (at + 1 >= location.fields.size()) {
            if (verb == "GET") return c.priority_active ? global_location(*this, node, "PRIORITY") : " ";
            if (verb == "SET") {
                c.priority_active = 1;
                return {};
            }
            if (verb == "DELETE") {
                c.priority_active.reset();
                return {};
            }
            throw CommandError("Location PRIORITY needs command DELETE, GET, SET or ACTIVE");
        }
        if (!c.priority_active) throw CommandError("Container holds no PRIORITY reference");
        if (location.fields[at + 1] == "ACTIVE") return active_command(*c.priority_active, "PRIORITY", verb, args);
        throw CommandError("invalid command");
    }

    if (part == "IMAGE") {  // CONTAINER::command IMAGE SET: the usual way to give a container a picture (creates the texture, then Update_texture_geom)
        if (verb != "SET") throw CommandError("Location IMAGE needs command SET");
        if (args[0].empty()) throw CommandError("image location invalid");
        // root_get_object_for_location: the pool picture becomes an element of the image pool (as TEXTURE IMAGE SET)
        if (config.pool_object) config.pool_object(args[0]);
        if (!c.texture) c.texture = Gated<TextureDoc>{0, native::texture_default()};
        c.texture->object.image = args[0];  // TEXTURE::set_image 00669930; the image must exist in the pool (Imagepool::Search_for_image_file), not checked here
        c.texture->active = 1;
        update_texture_geom(c);
        return {};
    }
    if (part == "TEXTURE") {  // the first texture slot
        if (at + 1 >= location.fields.size()) {
            if (verb == "GET") return c.texture ? global_location(*this, node, "TEXTURE") : " ";
            if (verb == "SET") {
                // TEXTURE SET <location of a texture>: copies that texture (TEXTURE::operator=) into the container's first texture slot; an unknown location is the
                // error "texture location invalid" (the usual way to create a texture is IMAGE SET)
                std::optional<TextureDoc> source;
                std::string path = args[0];
                const std::string tail = "*TEXTURE";
                if (path.size() > tail.size() && path.compare(path.size() - tail.size(), tail.size(), tail) == 0) {
                    path.erase(path.size() - tail.size());
                    const std::string prefix = "SCENE*" + this->location + "*TREE*";
                    if (path.rfind(prefix, 0) == 0) path.erase(0, prefix.size());
                    if (EditNode* other = find_by_path(path))
                        if (view(*other).texture) source = view(*other).texture->object;
                }
                if (!source) throw CommandError("texture location invalid");
                if (!c.texture) c.texture = Gated<TextureDoc>{0, native::texture_default()};
                c.texture->object = *source;
                if (c.texture->object.animation) create_container_animation(*this, c);
                c.texture->active = 1;
                update_texture_geom(c);
                return {};
            }
            if (verb == "DELETE") {
                c.texture.reset();
                if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3) c.geometry.reset();
                return {};
            }
            throw CommandError("Location TEXTURE needs command DELETE, GET, SET, ACTIVE or GET_ACTIVE");
        }
        if (!c.texture) throw CommandError("Container doesn't hold any TEXTURE reference");
        if (location.fields[at + 1] == "ACTIVE") return active_command(c.texture->active, "TEXTURE", verb, args);
        return run_texture_command(*this, c.texture->object, location, at + 1, verb, args);
    }
    if (part == "MATERIAL") {
        if (at + 1 >= location.fields.size()) {
            if (verb == "GET") return has_material(c) ? material_object_location(node) : " ";
            if (verb == "SET") {
                if (!args[0].empty()) {
                    if (args[0].rfind("MATERIAL*", 0) == 0) {  // a pool material: the document keeps the reference (0308)
                        c.material = args[0];
                        return {};
                    }
                    throw CommandError("MATERIAL location invalid");
                }
                if (!std::holds_alternative<MaterialDoc>(c.material)) c.material = native::material_default();
                return {};
            }
            if (verb == "DELETE") {
                c.material = std::monostate{};
                return {};
            }
            throw CommandError("Location MATERIAL needs command DELETE, GET or SET");
        }
        if (!std::holds_alternative<MaterialDoc>(c.material)) throw CommandError("Container holds no MATERIAL reference");
        return material_table().run(*this, std::get<MaterialDoc>(c.material), location, at + 1, verb, args);
    }
    if (part == "GEOM") {
        if (at + 1 >= location.fields.size()) {
            if (verb == "GET") {
                // CONTAINER::command 0057B9D0: no geometry, or the picture geometry a texture made (type 3), answers " "
                if (!c.geometry || (std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3)) return " ";
                // "GEOM*" + GEOMETRY::location, the location of the container's own geometry object. A pool reference is the container's copy
                // (CONTAINER::Load 0x309 / GEOM SET: Pool::Create 00612270 / 00613650 set location = sprintf("#%d", system_number)), not the pool location
                return geometry_object_location(node);
            }
            if (verb == "SET") {
                // GEOM SET <location>: a built-in object (`BUILT_IN*GEOM*<name>`: TEXT, a geometry plugin) or a pool geometry
                const std::string& arg = args[0];
                reference_copies.erase(node.id);
                reference_stored.erase(node.id);
                if (arg.rfind("GEOM*", 0) == 0 && arg.rfind("GEOM*BUILT_IN", 0) != 0) {
                    c.geometry = ContainerDoc::GeometrySlot{1, arg};  // a pool reference (0309): the stored string is the whole location, as the scene files hold it (render.cpp strips the prefix)
                    return {};
                }
                c.geometry = ContainerDoc::GeometrySlot{1, make_geometry(*this, arg)};
                return {};
            }
            if (verb == "DELETE") {
                c.geometry.reset();
                reference_copies.erase(node.id);
                reference_stored.erase(node.id);
                update_texture_geom(c);  // a container that still holds a texture gets the picture geometry back
                return {};
            }
            if (verb == "GET_GROUP") {  // CONTAINER::command 0057B9D0: GROUP / UNGROUP / NONE, GEOMETRY::ungroup_possible 004B08E0
                if (!c.geometry || (std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3))
                    return node.children.empty() ? "NONE" : "GROUP";  // no geometry (or the picture geometry of a texture): GROUP when children exist
                if (!std::holds_alternative<GeometryDoc>(c.geometry->object))
                    throw Unreconstructed("GEOM GET_GROUP of a pool geometry (needs the loaded pool object's tree)");
                const GeometryDoc& g = std::get<GeometryDoc>(c.geometry->object);
                bool possible = false;
                if (const auto* text = std::get_if<GeomText>(&g.data)) possible = !text->text.empty() && text->font.has_value();  // GEOM_TEXT::ungroup_possible 0049ED00
                else if (std::holds_alternative<std::monostate>(g.data)) possible = !g.tree.empty() && !g.tree.front().roots.empty();  // the group tree has a root
                // GEOM_CLOCK 0049A830, GEOM_PLUGIN 0049D310 and EPolygon 005AD620 answer false
                return possible ? "UNGROUP" : "NONE";
            }
            // CONTAINER::command 0057B9D0: GROUP and UNGROUP (and ACTIVE as a command) are the original's words that are not reconstructed; any other verb is its error
            if (verb == "GROUP" || verb == "UNGROUP" || verb == "ACTIVE") throw Unreconstructed("GEOM " + verb + " (GROUP / UNGROUP) is not reconstructed");
            throw CommandError("Location GEOM needs command DELETE, GET, SET, ACTIVE, GROUP, UNGROUP or GET_GROUP");
        }
        const std::string& word = location.fields[at + 1];
        const auto stored = reference_stored.find(node.id);
        // GEOMETRY::get_type_name 004B0B10: REFERENCE while the geometry keeps a db_location (an active pool reference) or its container a stored location (a deactivated one)
        if (c.geometry && (std::holds_alternative<std::string>(c.geometry->object) || stored != reference_stored.end()) && word == "TYPE" && verb == "GET")
            return "REFERENCE";
        // CONTAINER::command 0057B9D0: "Container holds no GEOM reference" when the container has no geometry or the picture geometry a texture made (type 3); a pool
        // geometry is the loaded pool GEOMETRY object, which gets the command (shared by every container that references it): not modelled here
        if (!c.geometry || (std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3))
            throw CommandError("Container holds no GEOM reference");
        // GEOMETRY::command 004B1810 POOL_LOCATION (S4L "POOL"): GET answers "1 <db_location>" for an active reference, else "0 <the container's stored location>";
        // DEACTIVATE moves db_location into the container ("GEOMETRY has invalid parent type" when the parent is no container: not possible here); ACTIVATE loads the
        // geometry from the first argument's location, or without one from the container's stored location ("No location to Update Referenced GEOMETRY stored in
        // container"), sets db_location and clears the stored location (it also sends the GUI `ICON_CHANGED GEOM*<the copy's location>`, not modelled)
        if (word == "POOL_LOCATION" && location.fields.size() == at + 2) {
            const bool active = std::holds_alternative<std::string>(c.geometry->object);
            if (verb == "GET") return active ? "1 " + std::get<std::string>(c.geometry->object) : "0 " + (stored != reference_stored.end() ? stored->second : std::string());
            if (verb == "DEACTIVATE") {
                if (active) {
                    const std::string db_location = std::get<std::string>(c.geometry->object);
                    GeometryDoc copy = reference_geometry(*this, db_location);
                    c.geometry->object = std::move(copy);
                    reference_copies.erase(node.id);
                    reference_stored[node.id] = db_location;
                } else {
                    reference_stored.erase(node.id);  // the stored location becomes the (empty) db_location
                }
                return {};
            }
            if (verb == "ACTIVATE") {
                std::string from = !args.whole.empty() && args.num_fields() >= 1 ? args[1] : (stored != reference_stored.end() ? stored->second : std::string());
                if (from.empty()) throw CommandError("No location to Update Referenced GEOMETRY stored in container");
                reference_copies.erase(node.id);
                GeometryDoc loaded = reference_geometry(*this, from);  // GEOMETRY::Load of Convert_location_to_filename(from(5)): the text after its first five characters
                c.geometry->object = from;
                reference_copies[node.id] = std::move(loaded);
                reference_stored.erase(node.id);
                return {};
            }
            throw CommandError("Location POOL_LOCATION needs command GET, DEACTIVATE or ACTIVATE");
        }
        if (!std::holds_alternative<GeometryDoc>(c.geometry->object)) {
            // an active reference: the command goes to the container's own copy of the pool geometry (Pool::Create in CONTAINER::Load)
            const std::string db_location = std::get<std::string>(c.geometry->object);
            if (!reference_copies.count(node.id)) reference_copies[node.id] = reference_geometry(*this, db_location);
            GeometryDoc& copy = reference_copies[node.id];
            if (word == "ACTIVE") return active_command(c.geometry->active, "GEOM", verb, args);
            return geometry_command(*this, copy, location, at + 1, verb, args);
        }
        if (location.fields[at + 1] == "ACTIVE") return active_command(c.geometry->active, "GEOM", verb, args);
        return geometry_command(*this, std::get<GeometryDoc>(c.geometry->object), location, at + 1, verb, args);
    }
    if (part == "DIRECTOR") {
        // CONTAINER::command answers `#<system number>` of the director on GET and rejects every other verb ("Location DIRECTOR needs command SET", sic);
        // a container gets its director from CONTAINER::Create_animation 00578550 (AN_STAGE::add_object) or from `DIRECTOR*<d>*OBJECT SET`
        if (verb != "GET") throw CommandError("Location DIRECTOR needs command SET");
        return c.director ? "#" + std::to_string(director_number_impl(*this, *c.director)) : std::string();
    }
    if (part == "SHADER") {
        // CONTAINER::command 0057B9D0 SHADER: GET answers the shader's global location (blank without one), ACTIVE GET|SET (0 or 1), DELETE; below it SHADER::command 00478310:
        // `NAME GET` answers the shader plugin's name, `SHADER_PLUGIN*<parameter> GET|SET` and DATA go to Plugin::command (SHADER_PLUGIN::command 00479790). Creating a shader
        // (`SHADER SET <location>`, `SHADER_PLUGIN SET`) takes a pool / built-in shader object: not modelled.
        if (at + 1 >= location.fields.size()) {
            if (verb == "GET") return c.shader ? global_location(*this, node, "SHADER") : " ";
            if (verb == "DELETE") {
                c.shader.reset();
                return {};
            }
            if (verb == "SET") {
                // `SHADER SET <location>` (0057B9D0): an empty argument or a location that names nothing does nothing; a shader of another container is copied (SHADER::operator= 004786C0:
                // the plugin with its parameters, the animation, and CONTAINER::Create_animation for an animated one); the shader is marked active
                const std::string& arg = args[0];
                if (arg.empty()) return {};
                if (arg.rfind("BUILT_IN*", 0) == 0) throw Unreconstructed("CONTAINER*SHADER SET with a built-in plugin location (the engine casts the plugin object to a shader); use SHADER_PLUGIN SET");
                std::string path = arg;
                const std::string tail = "*SHADER";
                if (path.size() <= tail.size() || path.compare(path.size() - tail.size(), tail.size(), tail) != 0) return {};
                path.erase(path.size() - tail.size());
                const std::string prefix = "SCENE*" + this->location + "*TREE*";
                if (path.rfind(prefix, 0) == 0) path.erase(0, prefix.size());
                EditNode* other = find_by_path(path);
                if (!other || !view(*other).shader) return {};
                const ShaderDoc source = view(*other).shader->object;
                if (!source.plugin || !source.plugin->record) throw Unreconstructed("CONTAINER*SHADER SET from a shader without a plugin (the engine copies through a null plugin)");
                if (!c.shader) c.shader = Gated<ShaderDoc>{0, ShaderDoc{}};
                c.shader->active = 1;
                c.shader->object.plugin = source.plugin;
                if (c.shader->object.plugin->animation) create_container_animation(*this, c);
                return {};
            }
            throw CommandError("Location SHADER needs command DELETE, GET, SET or ACTIVE");
        }
        if (!c.shader) throw CommandError("Container holds no Shader reference");
        const std::string& sub = location.fields[at + 1];
        if (sub == "ACTIVE") return active_command(c.shader->active, "SHADER", verb, args);
        auto& plugin = c.shader->object.plugin;
        if (sub == "NAME" && verb == "GET") {
            if (!plugin || !plugin->record) throw CommandError("SHADER does not hold a shader plugin");
            return plugin->record->name;
        }
        if (sub == "SHADER_PLUGIN" && at + 2 < location.fields.size()) {
            if (!plugin || !plugin->record) throw CommandError("SHADER does not hold a shader plugin");
            if (location.fields[at + 2] == "OBJECT_TYPE" && verb == "GET") return "PLUGIN";
            return plugin_command(*this, "SHADER", *plugin->record, location.fields[at + 2], verb, args);
        }
        // SHADER::command 00478310 (CONTAINER::command forwards every other sublocation to it): OBJECT_TYPE GET, then without a shader plugin
        // "SHADER does not hold a shader plugin", NAME GET, SHADER_PLUGIN, ANIMATION; any other word is "invalid location"
        if (sub == "OBJECT_TYPE" && verb == "GET") return "SHADER";  // SHADER::get_object_type 004778F0: ON[0x78]
        if (!plugin || !plugin->record) throw CommandError("SHADER does not hold a shader plugin");
        // SHADER_PLUGIN::command 00479790 with no field below it: "need location" (OBJECT_TYPE GET below it is ON[0x46] "PLUGIN", SHADER_PLUGIN::get_object_type 00479140)
        if (sub == "SHADER_PLUGIN") throw CommandError("need location");
        if (sub == "ANIMATION") return shader_animation_command(*this, c, location, at + 2, verb, args, "SHADER*ANIMATION");
        throw CommandError("invalid location");
    }
    if (part == "SHADER_PLUGIN") {
        // CONTAINER::command 0057B9D0: `SHADER_PLUGIN SET <location>` takes the shader plugin object at the location (a built-in plugin location creates an instance with the
        // registered defaults), makes a SHADER when the container has none (SHADER::SHADER 00478630), SHADER::set_shader_plugin 00477DC0, shader_active = true; an unknown
        // location does nothing. This is what dropping a shader from the shader list onto a container sends (container_editor.itk dd_receive_object).
        if (verb != "SET") throw CommandError("Location SHADER_PLUGIN needs command SET");
        const std::string prefix = "BUILT_IN*SHADER*";
        if (args[0].rfind(prefix, 0) != 0) throw Unreconstructed("CONTAINER*SHADER_PLUGIN SET <" + args[0] + ">: only built-in shader locations are reconstructed");
        const std::string name = args[0].substr(prefix.size());
        std::optional<PluginSchema> schema;
        if (catalog) schema = catalog("SHADER", name);
        if (!schema) throw Unreconstructed("CONTAINER*SHADER_PLUGIN SET " + name + ": the registration of the shader plugin is not in the plugin catalog");
        if (!c.shader) c.shader = Gated<ShaderDoc>{0, ShaderDoc{}};
        PluginRecord record;
        record.name = schema->name;
        record.parameters = schema->parameters;
        c.shader->object.plugin = ShaderDoc::Plugin{std::move(record), std::nullopt};
        c.shader->active = 1;
        return {};
    }
    if (part == "ANIMATION") return animation_command(*this, c, location, at + 1, verb, args);
    if (part == "ANIMATION_KEYFRAME" && at + 1 >= location.fields.size()) return animation_keyframe_command(*this, node, verb, args);  // A5b: CONTAINER::command -> SCENETREE::Move_keyframe / Scale_keyframe
    if (part == "CLOCK") {
        // CONTAINER::command 0057B9D0, CLOCK (the whole word, whatever follows it): only SET; the argument must name an object
        // (root_get_object_for_location, "invalid clock location"), then a container whose geometry is not a clock (type 5) gets a new built-in CLOCK
        // geometry (Create_built_in_object, geometry_active = true), which is sent `CLOCK SET <argument>` (GEOM_CLOCK::_command 0049AE10)
        if (verb != "SET") throw CommandError("Location CLOCK needs command SET");
        const auto clock = resolve_clock_location(args[0]);
        if (!clock) throw CommandError("invalid clock location");
        const bool is_clock = c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 5 &&
                              std::holds_alternative<GeomClock>(std::get<GeometryDoc>(c.geometry->object).data);
        if (!is_clock) c.geometry = ContainerDoc::GeometrySlot{1u, clock_geometry()};
        std::get<GeomClock>(std::get<GeometryDoc>(c.geometry->object).data).clock = *clock;
        return {};
    }
    // CONTAINER::command 0057B9D0 compares the sublocation with these names (the whole word); any other name ends the chain with
    // error_cb("invalid sublocation for CONTAINER"). A name the original knows but this layer does not handle stays an explicit stop.
    static const char* const known[] = {"ABSOLUTE_PATH", "ACTIVE", "ALPHA", "ANIMATION", "ANIMATION_KEYFRAME", "BOUNDING_BOX", "CLIPPER_TARGET", "CLOCK",
                                        "CURSOR_POS", "DATA", "DIRECTOR", "EXPERT", "EXTRUSION", "FONT", "FUNCTION", "GEOM", "GEOREF", "GET_GROUP", "GROUP",
                                        "IMAGE", "KEY", "LOCK", "MASK_SOURCE", "MASK_TARGET", "MATERIAL", "MULTI_SELECT", "NAME", "OBJECT_TYPE", "OPEN",
                                        "PICKABLE", "PICK_OPTIONS", "PRIORITY", "PROJECTION_TARGET", "PROJECTOR", "PROPERTIES", "ROTATION_ORDER", "RTL_WRITE",
                                        "SCALE", "SHADER", "SHADER_PLUGIN", "SHADOW_CASTER", "SHADOW_RECEIVER", "STATISTICS", "SUB_SELECTED", "TEXT", "TEXTURE",
                                        "TRANSFORMATION", "UNGROUP", "UPDATE", "VIEWPORT_MASK", "WINDOW_MASK"};
    if (std::none_of(std::begin(known), std::end(known), [&](const char* k) { return part == k; })) throw CommandError("invalid sublocation for CONTAINER");
    throw Unreconstructed("CONTAINER*" + part + " " + verb + " is not reconstructed");
}

}  // namespace videlicet::scene_edit
