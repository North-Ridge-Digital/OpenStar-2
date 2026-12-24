// Writes the operation table of the A2 editor as TSV (family, command function, location path, verb, function that implements it, arguments, effect, generator support).
// The rows of the table driven handlers come from the Op records in src/scene_edit (so the evidence page cannot drift from the code); the hand written handlers (tree,
// container, stage, channels, plugins, undo) are listed below with the function each one follows. Used by tests/recon/scene_edit_evidence.py.
//   scene_edit_ops_table > renders\a2\ops_table.tsv
#include "ops.hpp"

#include <cstdio>
#include <iostream>

using namespace videlicet;
using namespace videlicet::scene_edit;

namespace videlicet::scene_edit {
const Table<doc::SceneDoc>& scene_table();
const Table<doc::TransformationDoc>& transformation_table();
const Table<doc::MaterialDoc>& material_table();
const Table<doc::TextureDoc>& texture_table();
const Table<doc::AlphaDoc>& alpha_table();
const Table<doc::KeyDoc>& key_table();
const Table<doc::WindowMaskDoc>& window_mask_table();
const Table<doc::ExpertDoc>& expert_table();
const Table<doc::CacheLayerDoc>& cache_source_table();
const Table<doc::CacheLayerDoc>& cache_target_table();
const Table<doc::GeometryDoc>& geometry_table_for_generator();
const Table<doc::GeomText>& geom_text_table();
const Table<doc::DirectorDoc>& director_table();
}  // namespace videlicet::scene_edit

namespace {

std::string hex(std::uint32_t a) {
    char b[16];
    std::snprintf(b, sizeof b, "%08X", a);
    return b;
}
std::string clean(std::string s) {
    for (auto& c : s)
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return s;
}

template <class T>
void dump(const Table<T>& t) {
    for (const auto& op : t.ops())
        std::cout << t.family() << "\t" << hex(t.command_addr()) << "\t" << op.path << "\t" << op.verb << "\t" << hex(op.addr) << "\t" << clean(op.args) << "\t" << clean(op.effect) << "\t"
                  << (op.emit ? "generated" : "") << "\n";
}

struct Row {
    const char* family;
    std::uint32_t command;
    const char* path;
    const char* verb;
    std::uint32_t addr;
    const char* args;
    const char* effect;
};

// hand written handlers (the function each follows is in the third column group)
const Row kRows[] = {
    {"SCENETREE", 0x0065BE50, "", "ADD", 0x00657350, "[RIGHT|BOTTOM|TOP]", "SCENETREE::add_node: the first node becomes the root; otherwise the position word is required; answers the new node's path"},
    {"SCENETREE", 0x0065BE50, "<node>", "DELETE", 0x00657510, "[ALL|UNDER]", "delete_node: children take the node's place; ALL removes the subtree; UNDER the children; another word deletes nothing"},
    {"SCENETREE", 0x0065BE50, "<node>", "MOVE", 0x0065A210, "<target> RIGHT|TOP|BOTTOM", "move_node; a target inside the moved subtree changes nothing; RIGHT_BOTTOM is the engine defect (Unreconstructed)"},
    {"SCENETREE", 0x0065BE50, "<node>", "COPY", 0x006592C0, "<target> RIGHT|TOP|BOTTOM|RIGHT_BOTTOM", "copy_node + CONTAINER::operator= + copy_node_loop; answers #<new id>"},
    {"SCENETREE", 0x0065BE50, "", "OPEN_ALL", 0x0065BE50, "", "sets open on the node and its ancestors"},
    {"SCENETREE", 0x0065BE50, "", "LOCK_ALL / UNLOCK_ALL / COLLAPSE / OPEN / SHOW_ALL / HIDE_ALL", 0x00658720, "", "sets locked / open / active of every container (change_lock_loop, collapse_loop, show_all_loop)"},
    {"CONTAINER", 0x0057B9D0, "NAME", "GET / SET", 0x0057B9D0, "<name>", "an empty name becomes \"noname\""},
    {"CONTAINER", 0x0057B9D0, "ACTIVE", "GET / SET", 0x00431A20, "0|1", "CONTAINER::set_active"},
    {"CONTAINER", 0x0057B9D0, "OPEN / LOCK", "GET / SET", 0x0057B9D0, "0|1", "tree display flags (saved)"},
    {"CONTAINER", 0x0057B9D0, "ROTATION_ORDER", "GET / SET", 0x0057B9D0, "XYZ|ZYX", "rotation_order"},
    {"CONTAINER", 0x0057B9D0, "TRANSFORMATION*...", "<see TRANSFORMATION table>", 0x006767B0, "", "the table of TRANSFORMATION::command"},
    {"CONTAINER", 0x0057B9D0, "ALPHA / KEY / WINDOW_MASK / MASK_SOURCE / MASK_TARGET / EXPERT", "GET / SET [<source>] / DELETE", 0x0057B9D0,
     "", "optional object slots: SET creates the default object (EXPERT: backside from CONTAINER::is_transparent, approximated) and marks it active, copies the source object when one is given; ACTIVE GET/SET; the object's own table below"},
    {"CONTAINER", 0x0057B9D0, "PRIORITY", "GET / SET / DELETE / ACTIVE", 0x0057B9D0, "", "the empty PRIORITY block"},
    {"CONTAINER", 0x0057B9D0, "TEXTURE", "GET / SET <texture location> / DELETE / ACTIVE", 0x0057B9D0, "", "SET copies an existing texture (error \"texture location invalid\" without one); DELETE also removes a picture geometry (type 3)"},
    {"CONTAINER", 0x0057B9D0, "IMAGE", "SET", 0x0057B580, "IMAGE*<pool location>", "creates the texture, TEXTURE::set_image, then CONTAINER::Update_texture_geom (creates the picture geometry \"Image\", type 3, active)"},
    {"CONTAINER", 0x0057B9D0, "MATERIAL", "GET / SET [MATERIAL*<pool>] / DELETE", 0x0057B9D0, "", "inline material (default Material::Material) or a pool reference; the material table below"},
    {"CONTAINER", 0x0057B9D0, "GEOM", "GET / SET <location> / DELETE / ACTIVE", 0x0057B9D0, "BUILT_IN*GEOM*TEXT|IMAGE|<plugin>, GEOM*<pool>", "built-in geometries (Geompool::Create_built_in_object); GROUP / UNGROUP / GET_GROUP are Unreconstructed"},
    {"CONTAINER", 0x0057B9D0, "FUNCTION", "SET BUILT_IN*FUNCTION*<name> / <name> DELETE / <name>*<param> SET|GET / <name>*ACTIVE", 0x005C5C00, "", "FUNCTION::command, FUNC_PLUGIN::command, Plugin::command (plugin registration from the catalog)"},
    {"CONTAINER", 0x0057B9D0, "DIRECTOR", "GET", 0x0057B9D0, "", "answers #<director number>; every other verb is the engine's error"},
    {"CONTAINER", 0x0057B9D0, "ANIMATION", "CREATE", 0x00578550, "", "EDITOR EXTENSION: CONTAINER::Create_animation (the engine calls it from ANIMATION UPDATE|COPY|MOVE and from object SETs with animated sources, never as a command of its own)"},
    {"CONTAINER", 0x0057B9D0, "ANIMATION", "OFFSET GET / SET, VISIBLE*..., <group>*<channel>*...", 0x00431A50, "", "AN_CONTAINER::command: offset of the container animation, the active channel, the channels of the groups (window mask, alpha; Float channels only)"},
    {"AN_STAGE", 0x0045D8F0, "", "ADD", 0x0045D8F0, "<name>", "a new director (AN_DIRECTOR::AN_DIRECTOR), error \"DIRECTOR already exists\""},
    {"AN_STAGE", 0x0045D8F0, "DIRECTOR", "GET", 0x0045D8F0, "", "answers the director names, each followed by a blank"},
    {"AN_STAGE", 0x0045D8F0, "DIRECTOR*<name>", "DELETE", 0x00439FB0, "", "AN_DIRECTOR::move_all_objects_to_director into the first director (containers); 'Default' cannot be removed"},
    {"AN_STAGE", 0x0045D8F0, "DURATION_ACTIVE", "GET / SET", 0x0045D8F0, "0|1", "duration_active"},
    {"AN_STAGE", 0x0045D8F0, "DURATION", "GET / SET", 0x0045D8F0, "<time>", "duration (convert_frame_to_second); GET answers -1.0 while DURATION_ACTIVE is off"},
    {"AN_DIRECTOR", 0x0043BEA0, "KEY*<n>|KEY*$name ... / EVENT*KEY*<n>", "DELETE, NAME, TIME (SET|MOVE|ADD|GET), VALUE, DIRECTION, PAUSE_LENGTH", 0x0044B420, "", "keys of the event channel (AN_CHANNEL_BASE::_command, AN_KEY_BASE::_command, AN_KEY_EVENT::command); KEY*#n (system number) is Unreconstructed"},
    {"AN_DIRECTOR", 0x0043BEA0, "ACTION*<name>", "DELETE", 0x0043BEA0, "", "removes the action; the action's own events are Unreconstructed"},
    {"AN_CHANNEL_FLOAT", 0x0041FD80, "<channel>", "ADD", 0x0041FD80, "<time>", "Add_key(time), value = the channel's live value (assumed 0 in a fresh channel), handle modes = the channel's default interpolation (SMOOTH)"},
    {"AN_CHANNEL_BASE", 0x004178F0, "<channel>", "SWING / LOOP / LOOP_COUNTER GET / SET, KEY*<n>*...", 0x004178F0, "", "channel header flags; keys addressed by index or $name"},
    {"AN_KEY_BASE", 0x00448E40, "KEY*<n>", "NAME GET / SET, TIME GET / SET / MOVE / ADD", 0x00448E40, "<name> | <time>", "AN_KEY_BASE::_command: the key name; TIME SET re-sorts the channel, MOVE / ADD shift by an amount (clamped at 0)"},
    {"AN_KEY_FLOAT", 0x0044C5B0, "KEY*<n>", "VALUE GET / SET", 0x0044C5B0, "<float>", "key value (HANDLE edits are Unreconstructed)"},
    {"FUNCTION", 0x005C5C00, "", "SET", 0x005C55E0, "BUILT_IN*FUNCTION*<name>", "create_func_plugin: a second SET of the same name is a no-op"},
    {"Plugin", 0x00607C60, "<parameter>", "GET / SET / PARAMETER SET", 0x00607C60, "<value>", "typed parameter parse (float, int, bool, colour, strings); INVOKE and DATA GET are Unreconstructed"},
    {"UNDOREDO", 0x006792C0, "", "REMEMBER_START / REMEMBER_END / INITIALIZE / UNDO / REDO", 0x00678E50, "<objects> &<info>", "transaction ring of 100 steps (whole document snapshots here, per object in the engine); STATE GET answers \"<undo> <redo> {info} {info}\""},
};

}  // namespace

int main() {
    dump(scene_table());
    dump(transformation_table());
    dump(material_table());
    dump(texture_table());
    dump(alpha_table());
    dump(key_table());
    dump(window_mask_table());
    dump(expert_table());
    dump(cache_source_table());
    dump(cache_target_table());
    dump(geometry_table_for_generator());
    dump(geom_text_table());
    dump(director_table());
    for (const auto& r : kRows)
        std::cout << r.family << "\t" << hex(r.command) << "\t" << r.path << "\t" << r.verb << "\t" << hex(r.addr) << "\t" << clean(r.args) << "\t" << clean(r.effect) << "\t"
                  << "hand written" << "\n";
    return 0;
}
