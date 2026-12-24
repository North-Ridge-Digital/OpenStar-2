#pragma once
// Phase A2 of the Viz Artist replica: a mutable scene document with the edit operations viz.exe implements, a command log and undo/redo.
// Platform-free (no Win32, OpenGL or UI). The document is `doc::SceneDoc` (docs/SCENE_SAVE_EVIDENCE.md); every operation is a native
// command (the same command line `videlicet serve` receives on TCP 6100, docs/VIZ_COMMAND_PROTOCOL.md) whose effect follows the
// viz.exe function named in docs/SCENE_EDIT_EVIDENCE.md. Unknown or unreconstructed commands are explicit errors, never silent drops.
#include "videlicet/peak.hpp"
#include "videlicet/plugin_gui_status.hpp"
#include "videlicet/scene_doc.hpp"
#include "videlicet/scene_save.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <set>
#include <string>
#include <utility>
#include <string_view>
#include <vector>

namespace videlicet::scene_edit {

// The members of gp_CONFIGURATION that SCENE::SCENE 00646910 and the object constructors read (VIZ.cfg SECTION SCENE_DEFAULTS and
// RENDER_OPTIONS; member names from CONFIGURATION_DATA::Save 00563F90). A new scene needs them: they are not constants of the engine.
struct SceneConfig {
    int alpha_clear_mode = 0;       // alpha_clear_mode        -> default_alpha_clear_mode
    float camera_near = 0;          // camera_near             -> default_near
    float camera_far = 0;           // camera_far              -> default_far
    int half_height_mode = 0;       // half_height_mode        -> default_half_height_mode
    int flicker_filter = 0;         // flicker_filter          -> default_flicker_filter
    int ringing_filter = 0;         // default_ringing_filter  -> m_iDefaultRingingFilter
    int camera_aspect = 0;          // default_camera_aspect   -> m_iDefault_camera_aspect
    float user_aspect = 0;          // default_userAspect      -> m_fDefault_userAspect
    int animation_style = 0;        // Default_animation_style -> m_iDefault_animation_style
    int targa_internal_keyer = 0;   // targa3200_internal_keyer
    std::array<float, 4> targa_priority{};  // targa3200_channel_priority1..4 (float members, stored as int in the channel)
    std::array<int, 4> targa_target{};      // targa3200_channel_target1..4
    std::string targa_clip_directory;       // SECTION TARGA3200 clip_data_directory -> targa3200_clip_data_directory (CLIP_NAME of a Targa channel)
    // Device answers of the clip commands; unset: no device answers (the values stock gets without one).
    // VideoOutput::GetClipLength of a Targa channel's clip, in frames (CVTarga3200Channel::command CLIP_NAME SET: clip_out = frames - 1); unset: 0.
    std::function<int(const std::string& clip)> targa_clip_frames;
    // A sound channel's track (SoundChannel::playback_track, VIZGetTrack) opening `clip` (VIZSoundOpen 518D20) and its play time in seconds (VIZSoundGetPlayTime 5197F0
    // / 1000); nullopt: the channel has no initialised track (playback_track < 0), clip_out is kept.
    std::function<std::optional<double>(int channel, const std::string& clip)> sound_clip_seconds;
    int text_orientation = 0;       // SCENE_DEFAULTS text_orientation  -> default_text_orientation   (GEOM_TEXT::GEOM_TEXT 004A1020)
    int text_bbox_style = 0;        // SCENE_DEFAULTS text_bbox_style   -> default_text_object_bbox
    int text_direction = 0;         // SCENE_DEFAULTS default_text_direction
    std::string clock_format;       // CLOCK_FORMATS Clock-format1 (clock_format[0], the member the text constructor copies)
    int font_code = 0;              // FONT_CODE font_code -> gp_CONFIGURATION->font_code (0 DEFAULT: GEOM_TEXT::convert_gui_position counts the text's bytes)
    int use_displaylist = 0;        // RENDER_OPTIONS use_displaylist -> renderoption_use_displaylist (EXPERT::EXPERT)
    double field_period = 1001.0 / 60000.0;  // gp_CONFIGURATION->VID_refresh_rate as the timecode conversions use it (59.94 Hz fields assumed; every unit is 29.97)
    int auto_key_mode = 0;          // RENDER_OPTIONS auto_key_mode -> renderoption_auto_key_mode (the scene's default auto key, not saved)
    // SCENE_DEFAULTS path_animation_speed / path_animation_path -> default_path_animation_speed / _path: AN_CHANNEL_POS::AN_CHANNEL_POS 00427CB0 takes the new keys'
    // `locked` flag from the first and uses LINEAR as the default interpolation when the second is 0. Absent keys keep these values (the corpus units all have 0 and 1).
    int path_animation_speed = 0;
    int path_animation_path = 1;
    // gp_CONFIGURATION->VID_output_size_x / _y (CONFIGURATION_DATA::Set_Output 005661C0). Not read from VIZ.cfg here (a named system needs the table of the engine's
    // gui_config); the caller sets them. 0 = unknown: the camera commands that convert between pixels and the saved percentages (CENTER_SHIFT_X / _Y) are then an explicit error.
    int output_size_x = 0, output_size_y = 0;
    // Probes of the engine for data the editing layer does not hold (docs/ARTIST_GL.md); empty in a layer used on its own: the commands that need them are then explicit stops.
    // The loaded picture of a pool image (`IMAGE*<location>`, as the texture stores it): TEXTURE `INFO GET` (PICTURE::get_width / get_height) and `COMPRESSION_LOCK GET`
    // (PICTURE::m_bChangeCompression: false once the file stored an explicit compression mode other than 4, 5BB440). `texture_bytes` is Texturemanager::get_memory_usage_for_image
    // 00670F50 (the size recorded when the engine defined the picture's texture; 0 when it has no texture): absent when the engine has not drawn the picture.
    struct PictureProbe {
        unsigned width = 0, height = 0;
        bool compression_locked = false;
        std::optional<std::uint32_t> texture_bytes;
    };
    std::function<std::optional<PictureProbe>(const std::string& image)> picture_probe;
    // The meshes of a container's subtree: CONTAINER::get_bounding_box_gui_style 0057B6F0 (calculate_bounding_box: low and high in the container's frame, empty without an
    // active geometry) and CONTAINER::get_statistics_local / get_statistics 0058A0E0 / 0058A290 (containers, vertices, primitives). `number` is the container's object number.
    struct SubtreeProbe {
        std::optional<std::array<float, 9>> bounding_box;  // low x y z, high x y z (the container's own frame) and the size (the lengths of the box's edges under CONTAINER::get_matrix)
        std::array<int, 3> statistics{};  // containers, vertices, primitives
    };
    std::function<std::optional<SubtreeProbe>(std::uint32_t number, bool statistics)> subtree_probe;
    // The screen projection of a container (TRANSFORMATION::get_screen_data 00674790) at the output size: the four projected corners of its subtree box (rtf, (r,b,f),
    // lbf, (l,t,f), window pixels, y up; a text geometry's 'L' box), the projected origin, the parent matrix and the camera's P*V (set_screen_position's unproject),
    // the size of its texture's image, and whether it is a text geometry / one without a font. `number` is the container's object number.
    struct ScreenProbe {
        std::array<std::array<float, 3>, 4> corner{};
        std::array<float, 3> origin{};
        std::array<float, 16> parent_world{}, projection{};
        std::optional<std::array<unsigned, 2>> texture_size;
        bool text = false, no_font = false;
    };
    // `width` x `height`: the output size the document answers with (output_size_x / _y), the viewport of the projection.
    std::function<std::optional<ScreenProbe>(std::uint32_t number, int width, int height)> screen_probe;
    // root_get_object_for_location of a texture's IMAGE / IMAGE2 SET argument (TEXTURE::command 00669C60): the engine finds the pool image and loads it into the pool
    // (Pool::get_object_for_location), so the image is a loaded pool object afterwards whatever AutoLoadObjects says. Returns whether the pool has it; empty in a layer used on its
    // own (the argument is then stored unchecked).
    std::function<bool(const std::string& object)> pool_object;
    // A pool geometry as Pool::Create copies it for a container's 0309 reference (CONTAINER::Load 578FF0: the copy keeps the location in GEOMETRY::db_location) and as
    // GEOMETRY::command 004B1810 POOL_LOCATION ACTIVATE reloads it (GEOMETRY::Load of Convert_location_to_filename): the parsed Peak_Geom record of `location` (with or
    // without its "GEOM*"), empty when the pool has none. Empty function in a layer used on its own: the commands of a referenced geometry are then explicit stops.
    std::function<std::optional<doc::GeometryDoc>(const std::string& location)> pool_geometry;
    // PICTURE::m_eDynamicImage of a pool picture a texture names (with or without its "IMAGE*"): 0 none, 1 procedural, 2 subscene; empty when the pool has no readable
    // picture there or in a layer used on its own (TEXTURE DATA GET then answers it as not dynamic, TEXTURE REFERENCE is an explicit stop).
    std::function<std::optional<std::uint32_t>(const std::string& location)> pool_image_dynamic;
    // Parses the text of a VIZ.cfg. Every key above must be present (std::runtime_error naming the missing key otherwise).
    static SceneConfig from_viz_cfg(std::string_view text);
};

// An error the native command reports through error_cb (the message is the engine's own text).
struct CommandError : std::runtime_error {
    using std::runtime_error::runtime_error;
};
// A native command that exists in viz.exe but whose effect is not reconstructed here (docs/SCENE_EDIT_EVIDENCE.md lists them).
struct Unreconstructed : CommandError {
    using CommandError::CommandError;
};

// The parameter schema of a plugin as its registration declares it (Plugin::initialize 00603560 fills the instance from it): names, types and default
// values in declaration order. viz.exe loads the registration from the plugin binary (.evp); the document layer cannot, so the caller supplies it.
// `kind` is "FUNCTION", "GEOM" or "SHADER". A plugin the catalog does not know fails like the engine's "FUNCTION <name> not found".
struct PluginSchema {
    std::string name;
    std::vector<doc::PluginParameter> parameters;  // defaults in `scalar` / `text` / `blob` / `resources`
    // What `Plugin::command DATA GET` (00607C60) needs beyond the values: evHideParameter's flag and the text of an info line, per parameter (same order as `parameters`; empty when
    // the catalog does not say), and whether the plugin changes the enabled / shown state of parameters at run time (evSendGuiStatus / evSendGuiParameterShow in its code, which
    // is not reconstructed): then DATA GET is an explicit error, otherwise every parameter is enabled and shown (Plugin::initialize 00603560).
    std::vector<bool> hidden;
    std::vector<std::string> info_text;
    std::vector<bool> info_unknown;  // an info line whose text is built at run time (plugins::Parameter::text_unknown): DATA GET of it is an explicit stop
    bool gui_state_dynamic = false;
    // The plugin's GUI state as plugin_gui_status.hpp evaluates it: the data offset of each parameter (same order; -1 = not known) and the rules of PLUGIN_GUI_STATUS. With
    // `gui_state_dynamic` the rules could not be extracted and `gui_stop` says why.
    std::vector<int> offsets;
    std::vector<plugins::GuiRule> gui_rules;
    std::string gui_stop;
};
using PluginCatalog = std::function<std::optional<PluginSchema>(std::string_view kind, std::string_view name)>;

// One executed command line, as the transaction log keeps it.
struct LogEntry {
    std::string command;
    std::string answer;  // answer_cb text ("" when the command answers nothing)
    std::string error;   // error_cb text; empty when the command succeeded
    bool failed = false;
};

struct UndoState {  // UNDOREDO*STATE GET 00678570 family: "<possible undo> <possible redo>"
    int undo_steps = 0, redo_steps = 0;
};

// Stock system numbers (src/scene_edit/stock_numbers.cpp, docs/OBJECT_MODEL.md "Numbers"): OBJECTBASE::OBJECTBASE 005E22E0 numbers objects in construction
// order. How many objects stock constructs for one container on load, where its Material and GEOMETRY fall among them, and whether this count is exact.
struct StockCount {
    std::uint32_t total = 0;
    std::optional<std::uint32_t> material_offset, geometry_offset;  // from the CONTAINER's own number
    bool exact = true;
    std::string reason;  // why not exact (the first part this count does not model)
};
// State carried through a scene's containers in pre order while numbering: the process-wide font cache's Fonts objects are made once
// on the first use of each face (GEOM_TEXT::Load / GEOM_TEXT_REBUILD).
struct StockNumbering {
    std::set<std::string> fonts;           // font faces whose global Fonts object (+5 TEXTURE/PICTURE pairs) was constructed
    std::set<std::string> texture_images;  // pool image locations whose PICTURE object was constructed
};
StockCount stock_container_count(const doc::ContainerDoc& container, StockNumbering* numbering = nullptr);
// Objects a scene load constructs before its first container: SCENE ... the stage's directors. The first container is `scene number + this`.
std::uint32_t stock_scene_preamble(const doc::SceneDoc& scene);
// Objects viz.exe constructs at startup before the first scene (the SCENE of the first scene loaded is this + 1).
std::uint32_t stock_startup_population();

class SceneEditor {
public:
    // A new scene: what `new SCENE` makes, SCENE::SCENE 00646910 with the constructors it runs (config dependent parts from `config`). `location` is the
    // scene's pool location (the `SCENE*<location>` name of the protocol).
    static SceneEditor new_scene(SceneConfig config, std::string location);
    // The import branch of Scenepool::command 006564E0 on top of it: camera 1 at (0,0,1000) with fov 40.0225 (the recipe a 3D import uses; the corpus scenes made in
    // the editor keep the constructor's camera, which is why `new_scene` does not apply it).
    static SceneEditor new_imported_scene(SceneConfig config, std::string location);
    // Wraps a loaded document. A scene saved before Targa3200 / CgpClip existed gets the constructor-default blocks, as the engine
    // creates them on load (docs/SCENE_SAVE_EVIDENCE.md section 1).
    // `first_object_number` is the `#n` of the first container (1 by default; the engine gives every editing session its own range so that `#n` stays unique
    // among the objects of all scenes, like the engine's global system numbers).
    static SceneEditor from_document(doc::SceneDoc scene, SceneConfig config, std::string location, std::uint32_t first_object_number = 1);

    SceneEditor(const SceneEditor&);
    SceneEditor(SceneEditor&&) noexcept;
    SceneEditor& operator=(const SceneEditor&);
    SceneEditor& operator=(SceneEditor&&) noexcept;
    ~SceneEditor();

    void set_plugin_catalog(PluginCatalog catalog);
    const std::string& location() const;
    // SCENE::default_camera (0 based) of the document.
    std::uint32_t default_camera() const;
    // The document as the writer takes it (tree rebuilt from the edit tree).
    doc::SceneDoc document() const;
    // Bytes of the scene payload (scene_save::write_scene over document()).
    std::vector<std::uint8_t> payload(const scene_save::SaveOptions& options = {}) const;

    // Executes one native command line: `<location> <VERB> [arguments]` (docs/VIZ_COMMAND_PROTOCOL.md, processCommandNow 550C30). The
    // location is `SCENE*<name>*...` (the editor's own location) or the scene-relative part. Returns the text the engine answers
    // (answer_cb), empty when it answers nothing. Throws CommandError / Unreconstructed. The command and its outcome are logged.
    std::string execute(std::string_view command_line);

    // UNDOREDO REMEMBER_START / REMEMBER_END 00678E50 / 00679090: a transaction brackets the commands of one user action. Nested
    // starts are ignored like the engine does (only the outermost counts). The ring keeps 100 steps like the engine.
    void begin_transaction(std::string_view info = "");
    void end_transaction();
    bool in_transaction() const;
    // UNDOREDO UNDO / REDO. Return false when there is nothing to do (UNDOREDO::undo 00678570 returns 0).
    bool undo();
    bool redo();
    UndoState undo_state() const;

    const std::vector<LogEntry>& log() const;
    // Commands the engine sends to the user interface while it executes a command (command_cb): `STAGE*ANIMATION SEARCH_KEYFRAME` answers with `EDITOR*1 EDIT_KEYFRAME { #<channel>
    // #<key> OPEN_ABOVE} ` (AN_STAGE::select_found_keyframe 0045D260). Returns what accumulated since the last call.
    std::vector<std::string> take_engine_commands();
    // AN_STAGE::convert_stops_to_pauses and stop_to_pause_time (STAGE*CONVERT_STOPS_TO_PAUSES / STOP_TO_PAUSE_TIME SET), which Show_animation_post 45CFB0
    // hands to AN_CHANNEL_EVENT::Recalulate_timeline_using_pauses 0041D270; false and 1.0 until set (AN_STAGE::AN_STAGE 00646640)
    std::pair<bool, double> stop_conversion() const;

    // The number the engine would show as `#n` for the container reached by `path` (levels, $names or #n), nullopt if none.
    std::optional<std::uint32_t> object_number(std::string_view path) const;
    // The container whose number, geometry number or material number is `number` (docs/OBJECT_MODEL.md "Numbers"), nullopt if none.
    std::optional<std::uint32_t> container_of_object(std::uint32_t number) const;
    // The `#n` of the geometry / material object of the container numbered `container` (what GEOM GET / MATERIAL GET answer after `GEOM*` / `MATERIAL*`).
    std::uint32_t geometry_number(std::uint32_t container) const;
    std::uint32_t material_number(std::uint32_t container) const;

    // ---- what the render window's mouse handlers read and write directly (docs/ARTIST_VIEWPORT.md) ----------------------------------
    // One container of the scene tree in pre order, the order of `TREE GET` (and of the render model's containers that are not members of a group geometry).
    struct ViewportContainer {
        std::uint32_t number = 0;
        int parent = -1;  // index of the parent container in the list, -1 for a root
        std::string path, name;  // levels path "1/3/4"
        doc::Vec3 position, rotation, scaling, center;
        bool reverse_rotation_order = false;
        bool locked = false;  // the container or one of its ancestors is locked (CONTAINER::local_locked)
        bool position_animated = false;
        bool has_geometry = false;
        bool shown = true;   // the container and every ancestor is active (the selection overlay is drawn only then: do_redraw 00653B80)
        bool has_children = false;
    };
    std::vector<ViewportContainer> viewport_containers() const;
    // The geometry slot of the container with object number `number` (`GEOM*<n>`): the inline geometry document, or the location of the pool geometry it references. Nullopt when there is
    // no such container or it has no geometry. A6a: `GEOM*<n> COPY GEOM*<folder>/<name>` saves it into the Object database.
    struct ContainerGeometry {
        std::optional<doc::GeometryDoc> inline_geometry;
        std::string pool_location;
    };
    std::optional<ContainerGeometry> container_geometry(std::uint32_t number) const;
    // The members of camera `index` (0 based) that the camera editing by mouse changes (Rendercamera::set_em_*): they change like the camera commands PAN, TILT, TWIST, ZOOM
    // and POSITION do, but direct, without a command, as the engine's mouse handlers do. Nullopt for a bad index.
    struct ViewportCamera {
        doc::Vec3 position, direction;
        float tilt = 0, pan = 0, twist = 0, fovy = 45;
        bool locked = false;
    };
    std::optional<ViewportCamera> viewport_camera(std::size_t index) const;
    bool set_viewport_camera(std::size_t index, const ViewportCamera& camera);

    // AN_KEY_ACTION::execute 00448060 (the timeline editor's Execute button, `<key> EXECUTE`): the command texts the key queued for the engine's command interpreter
    // (Communication::Process_Command with the prefix "-1 "; mode TASK 1 runs the raw text in a thread of its own). THIS_SCENE and THIS_EDITOR are already replaced.
    struct ActionCommand {
        std::string text;
        bool task = false;
    };
    std::vector<ActionCommand> take_action_commands();

    // ---- spline editors (EDITOR CREATE POLYGON: POLYGON_EDITOR 0060B1F0, a CSplineEditorWnd) ---------------------------------------------------------------------
    // `EDITOR*<editor> SET_OBJECT <location>` (Editor::_command 005AB280 -> POLYGON_EDITOR::set_object 0060B3E0 -> CSplineEditorWnd::set_object 006DB4B0) for a location of
    // this scene: Unknown when no object answers it (the editor's "unknown object"), NotPolygon for a geometry that is no EPolygon (the original takes its data object as one
    // unchecked: undefined), else the polygon is the editor's: its first counted spline is current (state 0x801), the maximum spline count is raised to 1000, and
    // AttachedRecompute when the editor sent "POLYGON_EDIT RECOMPUTE" to the UI (CSplineEditorWnd::SetCurrentSpline 006D6B80). Run time state, no undo step.
    enum class PolygonAttach { Unknown, NotPolygon, Attached, AttachedRecompute };
    PolygonAttach attach_polygon_editor(std::string_view location, int editor);
    // The editor lets go of its polygon (SET_OBJECT without an object, another object, CLOSE): the polygon's m_pEditor is cleared if it is this editor.
    void detach_polygon_editor(int editor);

    // ---- A5b: the live pose of the editors' playback (docs/ARTIST_ANIMATION.md "KEY UPDATE follows the engine") ----------------------------------------------
    // What AN_*::Animate wrote into one container's objects at the stage's time: AN_POSITION::Animate 004563B0 the position member, AN_ROTATION 00457000, AN_SCALING
    // 00457720, AN_ALPHA 004100F0 the alpha member (0..1), AN_WindowMask 00467020 (x y width height). These are the members Save writes and KEY UPDATE records. An unset
    // member was not animated.
    struct LivePose {
        std::optional<doc::Vec3> position, rotation, scaling;
        std::optional<float> alpha;
        std::optional<std::array<float, 4>> window_mask;
        // The director local time of the pose (apply_director_pose: the director's time less its start). With it the document evaluates the rotation channel itself, as
        // AN_CHANNEL_ROTATE::DoAnimateCalculation 004296C0 does (three scalar splines; the render model draws a rotation animation with its position track), at
        // `time - AN_CONTAINER::offset` (AN_CONTAINER::Animate 004322E0).
        std::optional<double> time;
    };
    // Writes the poses (one per container in pre order, the order of `viewport_containers`; a shorter list stops early) into the document the way the engine's animation
    // writes the live objects: no command, no undo step, no change of the document's generation. A member is written only where the container's channel has two or more
    // keys (DoAnimateCalculation returns 0 below that and Animate leaves the member alone). Returns the number of members written.
    std::size_t write_live_pose(const std::vector<LivePose>& poses);

    struct Impl;  // opaque here; the command handlers in src/scene_edit see it

private:
    explicit SceneEditor(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;
};

// ---- plugin catalog files ----------------------------------------------------------------------------------------------------------
// Text form of a set of plugin schemas, one `PLUGIN <kind> <name>` line followed by one `PARAM <name> <type> <default>` line per parameter (default: `0x..` raw bits for
// the numeric types, escaped text for the string types, see script_escape).
std::string write_catalog(const std::vector<std::pair<std::string, PluginSchema>>& schemas);  // (kind, schema) pairs
PluginCatalog read_catalog(std::string_view text);
// A stand-in for the plugin registrations: for every plugin that occurs in `scenes` the parameter names, types and order of its first occurrence, and as default
// of each parameter the value that occurs most often over all occurrences (an assumption: the registration's default is what most scenes still carry).
std::vector<std::pair<std::string, PluginSchema>> catalog_from_documents(const std::vector<const doc::SceneDoc*>& scenes);

// ---- scripts -----------------------------------------------------------------------------------------------------------------------
// Script text: one native command per line; `#` starts a comment line; backslash, newline, carriage return and tab inside a line are written as the two
// characters backslash+backslash, backslash+n, backslash+r and backslash+t.
std::string script_escape(std::string_view text);
std::string script_unescape(std::string_view text);

// The native commands that rebuild `target` from the native new scene (SceneEditor::new_scene) when run in order. Everything that has no implemented command, or whose
// command cannot reproduce the stored value, is listed in `unreproduced` instead of being invented. The script is generated from the document, not written by hand
// (docs/SCENE_EDIT_EVIDENCE.md).
struct GeneratedScript {
    std::vector<std::string> commands;
    std::vector<std::string> unreproduced;  // commands the engine's command rejected, and features with no implemented command
    doc::SceneDoc result;                   // the document after the commands (the generator runs them as it writes them)
};
// `scratch_image` (optional) is a pool image location: it lets the generator reach a background texture quality other than the new scene's without an image (see script_gen.cpp)
GeneratedScript generate_script(const doc::SceneDoc& target, const SceneConfig& config, const std::string& location, const PluginCatalog& catalog, const std::string& scratch_image = {});

// Runs a script text on `editor` (comment and blank lines skipped, lines unescaped); returns the number of commands executed. A failing command throws CommandError
// prefixed with its line number.
std::size_t run_script(SceneEditor& editor, std::string_view script);

// Native constructor defaults, exposed for the tests and the corpus tools.
doc::SceneDoc default_scene(const SceneConfig& config);
doc::ContainerDoc default_container(const SceneConfig& config);  // CONTAINER::CONTAINER 0057A500 ("noname")
doc::MaterialDoc default_material();                              // Material::Material 005B1B00 (a new pool material)
// Geompool::Create_built_in_object 004C1480: GEOMETRY::GEOMETRY 004B0D80 + GEOMETRY::set_type 004B0300 with GEOM_TEXT::GEOM_TEXT 004A1020 ("TEXT")
doc::GeometryDoc default_text_geometry(const SceneConfig& config);

// convert_timecode_to_second 005CAB90: the text after the T of a time argument (hh:mm:ss:ff, hh:mm:ss.ff one field more) in seconds; `refresh_rate` = gp_CONFIGURATION->VID_refresh_rate (the field
// period); 0 when the first character is no digit. Shared with the engine's own time arguments (convert_frame_to_second 005CBBF0).
double convert_timecode_to_second(const std::string& text, double refresh_rate);

// Field level differences between two documents ("path: a -> b"), at most `limit` lines, deterministic order. Used to classify
// differences between a built scene and the corpus original.
std::vector<std::string> diff_documents(const doc::SceneDoc& a, const doc::SceneDoc& b, std::size_t limit = 200);

std::vector<std::string> diff_geometries(const doc::GeometryDoc& a, const doc::GeometryDoc& b, std::size_t limit = 200);
std::vector<std::string> diff_containers(const doc::ContainerDoc& a, const doc::ContainerDoc& b, std::size_t limit = 200);

// Header the engine's WriteHeader writes (identity + the compression level of VIZ.cfg FILE_COMPRESSION Scenes) with the two
// stack-residue flag bytes taken from `reserved` (never invented).
peak::Header scene_file_header(unsigned compression_level, std::uint16_t reserved);

}  // namespace videlicet::scene_edit
