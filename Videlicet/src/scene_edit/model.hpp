#pragma once
// Internal model of the editor: the edit tree (containers with object numbers), the state the undo ring snapshots, the command line
// record types (OTC_Record semantics) and the dispatch context the handlers share.
#include "videlicet/scene_edit.hpp"

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace videlicet::scene_edit {

namespace native {
doc::MaterialDoc material_default();        // Material::Material 005B1B00
doc::TextureDoc texture_default();          // TEXTURE::TEXTURE 00668710
doc::TransformationDoc transformation_default();  // TRANSFORMATION::TRANSFORMATION 006763E0
}  // namespace native

// OTC_Record: [0] is the whole text, [1..] the fields (OTC_Record::numFields = count of fields).
struct Record {
    std::string whole;
    std::vector<std::string> fields;  // 0-based storage of fields 1..n
    std::size_t num_fields() const { return fields.size(); }
    const std::string& operator[](std::size_t i) const { return i == 0 ? whole : fields.at(i - 1); }  // native indexing
    // `Location*A*B` split on '*' (the location field list); blanks inside fields are kept.
    static Record split(const std::string& text, char separator);
    // Arguments: whole text after the verb, fields split on runs of blanks.
    static Record blanks(const std::string& text);
};

// One container of the edit tree. `id` is the object number shown as `#id` (not the engine's global system number: docs/SCENE_EDIT_EVIDENCE.md).
// The container itself is shared and copied on write, so undo snapshots are cheap value copies of the tree shape.
struct EditNode {
    std::uint32_t id = 0;
    std::uint32_t geometry_id = 0, material_id = 0;  // the container's GEOMETRY / Material object numbers; 0: numbered by the container (made after the load)
    std::shared_ptr<const doc::ContainerDoc> container;
    std::vector<EditNode> children;
};

struct StageRuntime;  // stage_data.cpp

// Everything an undo step restores.
// One slot of SCENETREE's control channel arrays (control_channel_string / _object / _id). `node` is the container the channel names (0: none, the slot is
// cleared by the next check_control_channels 006594D0); `opaque` keeps a loaded location below a container (`<path>*<TYPE>...`, an object other than a
// container: get_control_channel_location 00658130) that this layer does not resolve.
struct ControlSlot {
    std::string name;
    std::uint32_t node = 0;
    std::string opaque;
};

struct State {
    doc::SceneDoc scene;  // scene.tree.roots stays empty; control channels are held in control_slots while editing (scene.tree.control_channels is empty)
    std::vector<EditNode> roots;
    std::uint32_t next_id = 1;
    std::vector<ControlSlot> control_slots;
};

struct Step {
    State before, after;
    std::string info;
    std::vector<std::pair<std::string, std::string>> objects;  // (type name, global location) of the objects REMEMBER_START named: what UNDO / REDO answers
};

doc::ContainerDoc& edit(EditNode& node);  // copy-on-write access
const doc::ContainerDoc& view(const EditNode& node);

// Result of a command: the engine answers with answer_cb text (possibly none) or fails through error_cb (exception).
struct Reply {
    std::string text;
};

struct SceneEditor::Impl {
    SceneConfig config;
    std::string location;
    State state;
    PluginCatalog catalog;
    std::vector<LogEntry> log;
    std::string edited_keyframe;     // A5b: SCENE::edited_keyframe as the `#<n>` token of the stage object ("" none): run time state, not saved, not undone
    int edited_path_handle = -1;     // A5b: SCENE::edited_path_handle (stored as n - 1)
    std::string edited_object;  // SCENE::edited_object as a location ("" none): run time state, not saved, not undone
    int audio_show = 0;  // Sound::show (Sound::Sound 0052B340 sets 0), not saved
    int targa_show = 1;  // Targa3200::show: set by the constructor, not saved, not part of the undo state
    std::uint32_t command_container = 0;  // the object number of the container the command being executed addresses (set by container_command), for run time state keyed by it
    std::map<std::uint32_t, bool> text_box_show;  // GEOM_TEXT::box_show per container: run time, not saved, not part of the undo state
    // Run time members of the scene objects (not saved, not part of the undo state): LIGHT::draw_handles (the VISIBLE command), EXTRUSION::m_bEditingMode per container,
    // and the camera members Save does not write (Rendercamera::editing_state, decouple_external, m_b2DTracking, m_trackingData2D)
    std::array<bool, 8> light_draw_handles{};
    std::map<std::uint32_t, bool> extrusion_editing;
    std::array<float, 4> targa_cue{};   // CVTarga3200Channel::clip_cue, SoundChannel::clip_cue, CgpClipChannel::clip_cue: run time (start at 0), not saved, not undone
    std::array<float, 16> sound_cue{};
    std::array<float, 7> cgp_cue{};
    std::map<std::string, bool> orphan_flags;  // LIGHT / camera `TRACK*ACTIVE` flags set while no container is tracked (the engine keeps the flag, the file does not)
    struct CameraRuntime {
        unsigned editing_state = 0;  // bit 0 VISIBLE, bit 1 INFINITE_HANDLE, bit 2 VERBOSE
        bool tracking_2d = false;
        float pan_factor = 1.0f, tilt_factor = 1.0f, x_offset = 0, y_offset = 0, wall_distance = 500.0f;
        float remember_pan = 0, remember_tilt = 0, remember_x = 0, remember_y = 0, pan_offset = 0, tilt_offset = 0;
    };
    std::array<CameraRuntime, 16> camera_runtime{};
    std::vector<SceneEditor::ActionCommand> action_commands;  // A5b: the commands AN_KEY_ACTION::execute queued for the engine's interpreter (taken by SceneEditor::take_action_commands)
    std::map<std::string, int> action_countdown;               // A5b: AN_KEY_ACTION::m_iCountDownCurrent per key (run time, not saved, not undone); absent = the key's count_down_value
    // Spline editors (POLYGON_EDITOR 0060B1F0, a CSplineEditorWnd) and the polygons they hold: CSplineEditorWnd::m_pPolygon / m_splineCurrent per editor id (the container
    // whose EPolygon it holds, the current spline's index, -1 none) and EPolygon::m_pEditor per container (the editor that took the polygon last). Run time: not saved, not undone.
    struct PolygonEditorLink {
        std::uint32_t container = 0;
        int current = -1;
    };
    std::map<int, PolygonEditorLink> polygon_editors;
    std::map<std::uint32_t, int> polygon_editor_of;
    // Referenced pool geometries, by container number (not part of the document; undo does not restore them):
    // - reference_copies: the container's own copy of an active reference (the 0309 location the document keeps), loaded on its first command (Pool::Create);
    // - reference_stored: CONTAINER's stored geometry location after POOL_LOCATION DEACTIVATE (the geometry is a local copy then, GEOMETRY::get_type_name still says REFERENCE).
    std::map<std::uint32_t, doc::GeometryDoc> reference_copies;
    std::map<std::uint32_t, std::string> reference_stored;
    std::shared_ptr<StageRuntime> stage_rt;  // stage_data.cpp: system numbers of the stage objects, AN_BASE::open flags, the found key list; run time, not saved, not undone

    // undo ring (UNDOREDO 006792C0 family): `steps[0..position)` can be undone, `steps[position..)` redone; at most 100 steps
    std::vector<Step> steps;
    std::size_t position = 0;
    bool open = false;
    State open_before;
    std::string open_info;
    std::vector<std::pair<std::string, std::string>> open_objects;

    std::string execute(std::string_view line);
    std::string dispatch(const Record& location, std::size_t at, const std::string& verb, const Record& args);

    // tree helpers
    EditNode* find_by_id(std::uint32_t id);
    EditNode* find_owner(std::uint32_t number);  // the container whose own, geometry or material number this is
    EditNode* find_by_path(const std::string& path);                 // SCENETREE::get_node_from_string 0065B730
    std::vector<EditNode>* siblings_of(EditNode* node, std::size_t* index);
    std::uint32_t allocate_id() { return state.next_id++; }
    void renumber_from(const std::vector<EditNode>& nodes);          // keeps next_id above every id in use

    // command families (one file each)
    std::string scene_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);   // SCENE::command 006411B0
    std::string tree_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);
    std::string container_property_search(const Record& args);  // SCENETREE::command SEARCH_FOR_CONTAINER_WITH_PROPERTY
    std::string control_channel_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);  // SCENETREE::command CONTROL_CHANNEL    // SCENETREE::command 0065BE50
    std::string container_command(EditNode& node, const Record& location, std::size_t at, const std::string& verb, const Record& args);  // 0057B9D0
    void begin_tx(const std::string& info, std::vector<std::pair<std::string, std::string>> objects = {});
    std::optional<std::pair<std::string, std::string>> describe_object(const std::string& location);  // (type name, global location) of an object location
    std::string undo_answer(const Step& step) const;
    void end_tx();
    bool do_undo();
    bool do_redo();
    std::string stage_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);                       // AN_STAGE::command 0045D8F0
    std::string scene_object_command(const std::string& part, const Record& location, std::size_t at, const std::string& verb, const Record& args);  // LIGHTn / CLIPPERn / CAMERAn
    // FUNCTION::command 005C5C00 / FUNC_PLUGIN::command 005C3FA0 / Plugin::command 00607C60 on a function list (scene or container)
    std::string function_command(std::optional<doc::FunctionList>& list, const Record& location, std::size_t at, const std::string& verb, const Record& args);
    std::string targa_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);  // Targa3200::command 00733AE0
    std::string copy_scene_object(const char* kind, std::size_t index, const std::string& source);  // LIGHTn|CLIPPERn|CAMERAn SET <location> (the operator= of each class)
    std::string camera_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args);  // Rendercamera::command 00624EB0
    std::string light_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args);   // LIGHT::command 005D97F0
    std::string targa_channel_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args);  // CVTarga3200Channel::command 00735550
    std::string sound_channel_command(std::size_t index, const Record& location, std::size_t at, const std::string& verb, const Record& args);  // SoundChannel::command 0052BB20
    std::string cgp_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);                            // CgpClip::command 0071B390
    std::string s2v_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);                            // SCENE::command S2V
    std::string audio_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);  // Sound::command 0052AB10
    std::string undo_command(const Record& location, std::size_t at, const std::string& verb, const Record& args);    // UNDOREDO::command 006792C0
};

// Plugin::command 00607C60 on a plugin record (parameter SET / GET / PARAMETER SET)
std::string plugin_command(SceneEditor::Impl& m, const char* kind, doc::PluginRecord& pr, const std::string& param, const std::string& verb, const Record& args);

std::string format_float(double v);  // "%f" as the engine's _sprintf answers print it

}  // namespace videlicet::scene_edit
