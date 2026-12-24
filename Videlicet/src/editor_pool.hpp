#pragma once
// EDITORPOOL (EDITORPOOL::command 005ABD80, create_editor 005AB810, delete_editor 005AB7D0) and the per-editor commands the Artist UI sends to the
// editors it creates (RENDERER_BASE::renderbase_command 006375E0, SCENE_EDITOR::command 006494E0, RENDER_EDITOR::command 00629F50). Platform-free: the
// engine supplies the scene pool and the window operations through `EditorHooks`; nothing here touches Win32 or OpenGL. docs/ARTIST_SCENE_OPEN.md.
#include "videlicet/viewing_state.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::viz {

// The state of one Editor object that the commands can observe or the engine draws from. Fields are named after the engine members they stand for.
struct EditorState {
    std::string type;               // "SCENE", "RENDERER", "IMAGE", "FONT", "GEOM", "POLYGON" or "MATERIAL" (create_editor 005AB810)
    int id = 0;                     // Editor::id: the n of EDITOR*n
    std::array<std::string, 13> layers;  // CUR_SCENE[0..12]: pool location of the scene on each layer (without "SCENE*"), empty = none; the editors use layer 6
    const std::string& scene() const { return layers[6]; }
    int window_type = 0;            // Editor::window_type: 1 MAIN, 2 SIDE (S4L of the type word of WINDOW_OPEN_ON_PARENT), 3 on air, 5 post, 8 preview
    std::uintptr_t parent = 0;      // ParentWindow
    std::uintptr_t window = 0;      // m_hWnd (answer of WINDOW_OPEN_ON_PARENT, `%lu`)
    int width = 0, height = 0;      // m_size
    bool visible = true;            // WINDOW_SHOW / WINDOW_HIDE
    // SCENE_EDITOR view state (the commands only store it; the offscreen preview draws the scene camera, docs/ARTIST_SCENE_OPEN.md)
    unsigned flags = 0x24;          // SCENE_EDITOR::editor_state, 36 after SCENE_EDITOR::SCENE_EDITOR 00647A00: bit 1 wireframe, 2 key, 4 bounding box, 8 silent pick, 0x10 snap, 0x20 grid, 0x100 fill (SCENE_EDITOR::command)
    // The six Viewingcameras of SCENE_EDITOR (constructed by 00647A00: set_type(0..5)) and `viewing_camno`, the one the side view shows; GRID*SIZE is the current one's grid_size.
    std::array<viewport::ViewingState, 6> viewing = {{{0, 0, 0, 5000.0f}, {1, 0, 0, -5000.0f}, {2, -5000.0f}, {3, 5000.0f}, {4, 0, 5000.0f}, {5, 0, -5000.0f}}};
    int viewing_camno = 0;
    int& grid_size() { return viewing[static_cast<std::size_t>(viewing_camno)].grid_size; }
    int grid_size() const { return viewing[static_cast<std::size_t>(viewing_camno)].grid_size; }
    bool side_view() const { return view != "PERSPECTIVE" && view != "MULTI"; }  // editor_type == 1
    int camera = 1;                 // render_camno[6]: 1-based camera number, <= 0 multi camera
    std::string view = "PERSPECTIVE";  // FRONT .. BOTTOM / MULTI / PERSPECTIVE as last set by SET_CAMERA
    int performance = 0;            // SET_PERFORMANCE
    int safe_area = 0, title_area = 0, render_area = 0, user_area = 0, area_marker = 0, center_marker = 0;  // SET_*_AREA / SET_*_MARKER (renderbase_command)
    unsigned hud = 0;                // RENDERER_BASE::hud: bit 0 = the camera HUD (`HUD SET CAMERA`)
    int center_shift_marker = 0;     // `CSC SHOW|HIDE` (the centre shift marker)
    bool dirty = true;              // object_changed: the window needs a new frame
    std::string object;             // MATERIAL editor: the global location of the material it shows (Editor::set_object), "" none. FONT / GEOM / IMAGE editors: `FONT*<loc>` ...
    // FONT_EDITOR / GEOM_EDITOR / IMAGE_EDITOR (docs/ARTIST_GL.md): what their commands set and their mouse moves change. Defaults are the constructors' (0047CFA0, 004B42A0, 005CDD70).
    struct ObjectView {
        std::string text;                         // FONT_EDITOR::string ("" until STRING SET)
        int resolution = 2;                       // FONT_EDITOR::resolution
        char draw_mode = 'f';                     // 102 FILLED, 111 OUTLINE, 119 WIREFRAME
        float trans_x = 0, trans_y = 0, trans_z = 0;  // GEOM_EDITOR
        int action = 0, old_x = 0, old_y = 0;     // GEOM_EDITOR: 1 move, 2 zoom (middle button), 3 rotate (right button)
        std::array<float, 4> rvec{0, 0, 0, 1};    // Trackball::rvec
        std::array<float, 16> rotation{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};  // Trackball::m
        int image_view = 1, image_zoom = 1, image_mode = 0;  // IMAGE_EDITOR view (1 RGB, 2 ALPHA), zoom (int(n / 100)), mode (0 none, 1 scale, 2 stretch, 3 crop, 4 flip)
        int crop_left = 0, crop_right = 0, crop_top = 0, crop_bottom = 0, scale_x = 0, scale_y = 0, stretch_x = 0, stretch_y = 0;
        int handle = -1;                          // IMAGE_EDITOR::current_handle
        unsigned stipple = 255;                   // IMAGE_EDITOR::stipple_value (rotated by one bit per frame)
        int x1 = -1, y1 = -1, x2 = -1, y2 = -1;  // the rectangle of the last frame (redraw_editing)
        int lower_left_x = 0, lower_left_y = 0;  // where the picture sits in the window
    } view_state;
};

// What the engine provides to the pool.
struct EditorHooks {
    // root_get_object_for_location of SET_OBJECT's argument for a scene: the scene location when `object` is `SCENE*<location>` of a loaded scene.
    std::function<std::optional<std::string>(const std::string& object)> find_scene;
    // Poolpool::delete_reference / OBJECTBASE::create_reference on a scene.
    std::function<void(const std::string& scene, int delta)> reference;
    // SCENE::default_camera + 1 of a loaded scene.
    std::function<int(const std::string& scene)> default_camera;
    // Open_Editor_Window: a child window of `parent` with the given size, 0 when it cannot be created.
    std::function<std::uintptr_t(std::uintptr_t parent, int width, int height)> open_window;
    std::function<void(std::uintptr_t window, int width, int height)> resize_window;
    std::function<void(std::uintptr_t window, bool show)> show_window;
    std::function<void(std::uintptr_t window)> close_window;
    // root_get_object_for_location of an object that is not a scene: the global location of a material (object type 10) the argument names, or nothing. EDITOR CREATE <material
    // location> and the MATERIAL editor's SET_OBJECT take it (create_editor 005AB810, Editor::_command 005AB280).
    std::function<std::optional<std::string>(const std::string& object)> find_material;
    // root_get_object_for_location of `FONT*<loc>` / `GEOM*<loc>` / `IMAGE*<loc>` (docs/ARTIST_GL.md): the object when it exists in the pool (Pool::get_object_for_location loads it on
    // demand, like the engine's LOAD), as its global location; nothing for an unknown one.
    std::function<std::optional<std::string>(const std::string& object)> find_pool_object;
    // PICTURE::get_format of a loaded `IMAGE*<loc>` (IMAGE_EDITOR::command VIEW SET checks it; set_object picks the first view from it), nothing when it is not loaded.
    std::function<std::optional<unsigned>(const std::string& object)> pool_image_format;
    // Called whenever the scene an editor shows changes (the engine opens or drops the editing session behind it).
    std::function<void(const std::string& scene, bool attached)> scene_attached;
    // POLYGON_EDITOR::set_object 0060B3E0 (CSplineEditorWnd::set_object 006DB4B0) of spline editor `editor`: the object `object` names becomes its polygon. Answers nothing
    // when no object answers the location (the editor's "unknown object"), else whether the editor sent "POLYGON_EDIT RECOMPUTE" to the UI. An empty `object`: the editor
    // lets go of its polygon.
    std::function<std::optional<bool>(int editor, const std::string& object)> polygon_set_object;
};

// Result of a command: the engine's answer_cb text or error_cb text (at most one of them) or "not reconstructed".
struct EditorReply {
    std::optional<std::string> answer;
    std::optional<std::string> error;
    std::optional<std::string> pending;  // an existing viz.exe command that is not reconstructed
    std::vector<std::string> gui;        // command_cb lines the command sent to the user interface
};

class EditorPool {
public:
    explicit EditorPool(EditorHooks hooks);
    // `fields` are the location fields after "EDITOR" (so {} for "EDITOR", {"1"} for "EDITOR*1", {"1","GRID","SHOW"} ...), `arguments` the blank separated
    // argument words.
    EditorReply command(const std::vector<std::string>& fields, const std::string& verb, const std::vector<std::string>& arguments);
    // 1 + number of editors ever created (EDITORPOOL::number_of_editors; deleted slots stay empty and are never reused).
    int number_of_editors() const { return count_; }
    EditorState* find(int id);
    const EditorState* find(int id) const;
    std::vector<EditorState*> editors();
    // An editor shows `scene`: used when the engine closes the scene behind the editors' back (pool close with force).
    void detach_scene(const std::string& scene);

private:
    EditorReply create(const std::string& type);
    EditorReply polygon_editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments);
    EditorReply material_editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments);
    EditorReply editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments);
    // FONT_EDITOR::command 0047D890, GEOM_EDITOR::command 004B4440, IMAGE_EDITOR::command 005CED70 (src/object_editor_command.cpp)
    EditorReply object_editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments);
    bool set_scene(EditorState& editor, const std::optional<std::string>& scene, int layer = 6);
    EditorHooks hooks_;
    int count_ = 1;  // EDITORPOOL::EDITORPOOL 005AB730: number_of_editors = 1, slot 0 empty
    std::vector<std::unique_ptr<EditorState>> editors_;  // index = id; nullptr for deleted
};

// RENDERER_BASE::renderbase_command 006375E0, the parts every renderer shares: SET_PERFORMANCE, SET_/GET_ SAFE_AREA, TITLE_AREA, RAMPLE_AREA,
// USER_AREA, AREA_MARKER, CENTER_MARKER (location without sublocation) and the HUD / CSC sublocations. nullopt: not one of these commands.
std::optional<EditorReply> renderbase_area_command(EditorState& editor, const std::string& verb, const std::vector<std::string>& arguments);
std::optional<EditorReply> renderbase_hud_csc_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments);

// S4L: the first four characters of a word as a big endian 32 bit value (zero padded).
std::uint32_t four_letters(const std::string& word);

}  // namespace videlicet::viz
