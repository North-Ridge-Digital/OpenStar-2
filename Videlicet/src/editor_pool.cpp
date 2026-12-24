#include "editor_pool.hpp"

#include <cstdio>
#include <cstdlib>

namespace videlicet::viz {

std::uint32_t four_letters(const std::string& word) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4; ++i) value = (value << 8) | (i < word.size() ? static_cast<unsigned char>(word[i]) : 0u);
    return value;
}

namespace {

void reset_viewing_camera(EditorState& editor) { viewport::reset(editor.viewing[static_cast<std::size_t>(editor.viewing_camno)]); }

EditorReply answer(std::string text) {
    EditorReply r;
    r.answer = std::move(text);
    return r;
}
EditorReply error(std::string text) {
    EditorReply r;
    r.error = std::move(text);
    return r;
}
EditorReply pending(std::string what) {
    EditorReply r;
    r.pending = std::move(what);
    return r;
}

std::string joined(const std::vector<std::string>& words) {
    std::string text;
    for (std::size_t i = 0; i < words.size(); ++i) text += (i ? " " : "") + words[i];
    return text;
}

constexpr int main_layer = 6;

// the layer a command names in its first location field after the editor number (renderbase_command: default MAIN = 6; GetLayerFromString 0062CE80:
// FRONT_LAYER 12, BACK_LAYER 0, a number n is layer n - 1 when that is 0 .. 12)
int layer_of(const std::vector<std::string>& rest) {
    if (rest.empty()) return main_layer;
    if (rest[0] == "FRONT_LAYER") return 12;
    if (rest[0] == "BACK_LAYER") return 0;
    const int n = std::atoi(rest[0].c_str()) - 1;
    if (n >= 0 && n <= 12) return n;
    return main_layer;
}

}  // namespace

EditorPool::EditorPool(EditorHooks hooks) : hooks_(std::move(hooks)) { editors_.resize(1); }

EditorState* EditorPool::find(int id) {
    if (id <= 0 || id >= count_ || static_cast<std::size_t>(id) >= editors_.size()) return nullptr;
    return editors_[static_cast<std::size_t>(id)].get();
}
const EditorState* EditorPool::find(int id) const { return const_cast<EditorPool*>(this)->find(id); }

std::vector<EditorState*> EditorPool::editors() {
    std::vector<EditorState*> out;
    for (auto& e : editors_)
        if (e) out.push_back(e.get());
    return out;
}

void EditorPool::detach_scene(const std::string& scene) {
    for (auto& e : editors_)
        if (e)
            for (auto& layer : e->layers)
                if (layer == scene) {
                    layer.clear();
                    e->dirty = true;
                }
}

// RENDERER_BASE::set_scene 0062C940: the old scene of the layer loses a reference (Poolpool::delete_reference), the new one gains one (create_reference).
bool EditorPool::set_scene(EditorState& editor, const std::optional<std::string>& scene, int layer) {
    const std::string next = scene.value_or(std::string());
    std::string& current = editor.layers[static_cast<std::size_t>(layer)];
    if (current == next) return true;
    if (!current.empty()) {
        if (hooks_.reference) hooks_.reference(current, -1);
        if (hooks_.scene_attached) hooks_.scene_attached(current, false);
    }
    current = next;
    if (!next.empty()) {
        if (hooks_.reference) hooks_.reference(next, +1);
        if (layer == 6 && hooks_.scene_attached) hooks_.scene_attached(next, true);
    }
    if (layer == 6) {  // render_camno[6] = default_camera + 1 (1 without a scene)
        editor.camera = !next.empty() && hooks_.default_camera ? hooks_.default_camera(next) : 1;
        if (editor.camera <= 0) editor.camera = 1;
    }
    editor.dirty = true;  // object_changed[layer] = -1
    return true;
}

// The settings part of RENDERER_BASE::renderbase_command 006375E0 that every renderer shares (the scene editors' and the on-air RENDERER's).
std::optional<EditorReply> renderbase_area_command(EditorState& editor, const std::string& verb, const std::vector<std::string>& arguments) {
    if (verb == "SET_PERFORMANCE") {
        if (arguments.size() != 1) return error("SET_PERFORMANCE needs one argument");
        editor.performance = std::atoi(arguments[0].c_str());
        return EditorReply{};
    }
    if (verb == "SET_SAFE_AREA" || verb == "SET_TITLE_AREA" || verb == "SET_RAMPLE_AREA" || verb == "SET_USER_AREA" || verb == "SET_AREA_MARKER" ||
        verb == "SET_CENTER_MARKER") {
        // one argument; the members are ints the renderer reads when it draws (renderbase_command 006375E0)
        if (arguments.size() != 1) return error(verb + " needs one argument");
        const int value = std::atoi(arguments[0].c_str());
        if (verb == "SET_SAFE_AREA") editor.safe_area = value;
        else if (verb == "SET_TITLE_AREA") editor.title_area = value;
        else if (verb == "SET_RAMPLE_AREA") editor.render_area = value;
        else if (verb == "SET_USER_AREA") editor.user_area = value;
        else if (verb == "SET_AREA_MARKER") editor.area_marker = value;
        else editor.center_marker = value;
        editor.dirty = true;
        return EditorReply{};
    }
    if (verb == "GET_SAFE_AREA" || verb == "GET_TITLE_AREA" || verb == "GET_USER_AREA" || verb == "GET_AREA_MARKER" || verb == "GET_CENTER_MARKER") {
        const int value = verb == "GET_SAFE_AREA" ? editor.safe_area : verb == "GET_TITLE_AREA" ? editor.title_area : verb == "GET_USER_AREA" ? editor.user_area
                          : verb == "GET_AREA_MARKER" ? editor.area_marker : editor.center_marker;
        return answer(value != 0 ? "1" : "0");
    }
    return std::nullopt;
}

std::optional<EditorReply> renderbase_hud_csc_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments) {
    // HUD and CSC (RENDERER_BASE::renderbase_command 006375E0, also the renderer's): `HUD SET [CAMERA]` / `HUD GET` ("CAMERA " or empty), `CSC SHOW|HIDE|GET`
    if (!rest.empty() && rest[0] == "HUD") {
        if (verb == "SET") {
            editor.hud = 0;
            for (const auto& word : arguments)
                if (word == "CAMERA") editor.hud |= 1u;
            editor.dirty = true;
            return EditorReply{};
        }
        if (verb == "GET") return answer((editor.hud & 1u) ? "CAMERA " : "");
        return error("Location HUD needs command GET or SET");
    }
    if (!rest.empty() && rest[0] == "CSC") {
        if (verb == "SHOW" || verb == "HIDE") {
            editor.center_shift_marker = verb == "SHOW" ? 1 : 0;
            editor.dirty = true;
            return EditorReply{};
        }
        if (verb == "GET") return answer(editor.center_shift_marker != 0 ? "1" : "0");
        return error("Location CSC needs command SHOW, HIDE or GET");
    }

    return std::nullopt;
}

EditorReply EditorPool::create(const std::string& type) {
    // EDITORPOOL::create_editor 005AB810: the argument is a location or a type word; an object of type SCENE (0) or the word "SCENE" gives a scene editor
    auto editor = std::make_unique<EditorState>();
    std::optional<std::string> scene;
    const auto material = hooks_.find_material ? hooks_.find_material(type) : std::nullopt;
    if (material) {
        // create_editor 005AB810: an object of type MATERIAL (10) gives a MATERIAL_EDITOR whose set_object takes it
        editor->type = "MATERIAL";
        editor->object = *material;
    } else if (type.rfind("SCENE*", 0) == 0 && hooks_.find_scene) {
        scene = hooks_.find_scene(type);
        if (!scene) return error("invalid location");
        editor->type = "SCENE";
    } else if (type == "SCENE" || type == "RENDERER" || type == "IMAGE" || type == "FONT" || type == "GEOM" || type == "POLYGON" || type == "MATERIAL") {
        editor->type = type;
    } else if (type.rfind("FONT*", 0) == 0 || type.rfind("GEOM*", 0) == 0 || type.rfind("IMAGE*", 0) == 0) {
        // create_editor 005AB810 makes FONT_EDITOR / GEOM_EDITOR / IMAGE_EDITOR (types 38 / 50 / 31) for a pool object (root_get_object_for_location gives the object, loading it
        // on demand; nothing for an unknown one: the answer "invalid location"); their windows are drawn by the engine (docs/ARTIST_GL.md)
        const auto found = hooks_.find_pool_object ? hooks_.find_pool_object(type) : std::nullopt;
        if (!found) return error("invalid location");
        editor->type = type.substr(0, type.find('*'));
        editor->object = *found;
        editor->view_state.image_view = 0;  // IMAGE_EDITOR::set_object picks it from the picture's format (the engine does when the first frame is made)
    } else {
        return error("invalid location");
    }
    editor->id = count_;
    if (static_cast<std::size_t>(count_) >= editors_.size()) editors_.resize(static_cast<std::size_t>(count_) + 1);
    EditorState* raw = editor.get();
    editors_[static_cast<std::size_t>(count_)] = std::move(editor);
    ++count_;
    if (scene) set_scene(*raw, scene);
    return answer("EDITOR*" + std::to_string(raw->id));  // sprintf("EDITOR*%d", number_of_editors - 1)
}

EditorReply EditorPool::command(const std::vector<std::string>& fields, const std::string& verb, const std::vector<std::string>& arguments) {
    if (fields.empty()) {
        if (verb == "CREATE") {
            if (arguments.empty()) return error("invalid location");
            return create(joined(arguments));
        }
        if (verb == "INFO") return {};  // VIZ_PRINT_123 console lines only
        return error("Editorpool: need commands CREATE, CLOSE or INFO");
    }
    EditorState* editor = find(std::atoi(fields[0].c_str()));
    if (!editor) return error("invalid editor");
    if (fields.size() == 1 && verb == "CLOSE") {
        if (editor->type == "POLYGON" && hooks_.polygon_set_object) hooks_.polygon_set_object(editor->id, "");  // the destructor lets go of the polygon (INFERRED)
        for (int layer = 0; layer < 13; ++layer) set_scene(*editor, std::nullopt, layer);
        if (editor->window && hooks_.close_window) hooks_.close_window(editor->window);
        editors_[static_cast<std::size_t>(editor->id)].reset();
        return {};
    }
    return editor_command(*editor, std::vector<std::string>(fields.begin() + 1, fields.end()), verb, arguments);
}

// MATERIAL_EDITOR::command 005DC680: WINDOW_OPEN / WINDOW_OPEN_ON_PARENT (Editor::Open_Editor_Window 005AA910, then its GL state), WINDOW_RESIZE (Resize_Editor_Window
// 005AB100), OBJECT_TYPE GET, and Editor::_command 005AB280 for SET_OBJECT (an empty argument clears the object, an unknown one answers "unknown object"); every other verb
// is passed to Editor::_command, which returns 0, and the editor ignores it. The window is made and answered, the material preview is not drawn (the editor's drawing code is
// not reconstructed).
EditorReply EditorPool::material_editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments) {
    if (verb == "WINDOW_OPEN_ON_PARENT" || verb == "WINDOW_OPEN") {
        std::uintptr_t parent = 0;
        if (verb == "WINDOW_OPEN_ON_PARENT") {
            if (arguments.size() < 3) return error("WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument");
            parent = static_cast<std::uintptr_t>(std::strtoull(arguments[0].c_str(), nullptr, 16));
            editor.width = std::atoi(arguments[1].c_str());
            editor.height = std::atoi(arguments[2].c_str());
        } else {
            if (arguments.size() != 2) return error("WINDOW_OPEN needs width and height as argument");
            editor.width = std::atoi(arguments[0].c_str());
            editor.height = std::atoi(arguments[1].c_str());
        }
        editor.parent = parent;
        const auto window = hooks_.open_window ? hooks_.open_window(parent, editor.width, editor.height) : std::uintptr_t(0);
        if (!window) return error("visual not possible");
        editor.window = window;
        return answer(std::to_string(static_cast<unsigned long>(window)));
    }
    if (verb == "WINDOW_RESIZE") {
        if (arguments.size() != 2) return error("WINDOW_RESIZE needs width and height as argument");
        const int w = std::atoi(arguments[0].c_str()), h = std::atoi(arguments[1].c_str());
        if (editor.window && (w != editor.width || h != editor.height)) {
            editor.width = w;
            editor.height = h;
            if (hooks_.resize_window) hooks_.resize_window(editor.window, w, h);
        }
        return {};
    }
    // ON[get_object_type()] (the virtual of the OBJECTBASE base, slot 1): MATERIAL_EDITOR::get_object_type 005DC2C0 = 72, ON[72] = "MATERIAL_EDITOR" (the table ?ON@@3PAPBDA)
    if (!rest.empty() && rest[0] == "OBJECT_TYPE" && verb == "GET") return answer("MATERIAL_EDITOR");
    if (verb == "SET_OBJECT") {
        if (arguments.empty()) {
            editor.object.clear();
            return {};
        }
        const auto material = hooks_.find_material ? hooks_.find_material(joined(arguments)) : std::nullopt;
        if (!material) return error("unknown object");
        editor.object = *material;
        return {};
    }
    return {};
}

// POLYGON_EDITOR::command 0060B4D0 = CSplineEditorWnd::command 006DF840: WINDOW_OPEN / WINDOW_OPEN_ON_PARENT / WINDOW_RESIZE as every editor window, OBJECT_TYPE GET
// (ON[POLYGON_EDITOR::get_object_type 0060B4B0 = 87] = "POLYGON_EDITOR"), SET_BACKGROUND_IMAGE / SET_BACKGROUND_TRANSPARENCY with one sublocation (the editor window's
// drawing: accepted, not drawn), and Editor::_command 005AB280 for SET_OBJECT; every other verb does nothing. The spline editing itself is the window's mouse work.
EditorReply EditorPool::polygon_editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments) {
    if (verb == "WINDOW_OPEN_ON_PARENT" || verb == "WINDOW_OPEN" || verb == "WINDOW_RESIZE") return material_editor_command(editor, rest, verb, arguments);
    if (!rest.empty() && rest[0] == "OBJECT_TYPE" && verb == "GET") return answer("POLYGON_EDITOR");
    if (rest.size() == 1 && (verb == "SET_BACKGROUND_IMAGE" || verb == "SET_BACKGROUND_TRANSPARENCY")) return {};
    if (verb == "SET_OBJECT") {
        EditorReply reply;
        const std::string object = joined(arguments);
        if (!hooks_.polygon_set_object) return pending("EDITOR*" + std::to_string(editor.id) + " (POLYGON editor) SET_OBJECT");
        const auto result = hooks_.polygon_set_object(editor.id, object);
        if (!object.empty() && !result) return error("unknown object");
        editor.object = object;
        if (result && *result) reply.gui.push_back("POLYGON_EDIT RECOMPUTE");
        return reply;
    }
    return {};
}

EditorReply EditorPool::editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments) {
    if (editor.type == "MATERIAL") return material_editor_command(editor, rest, verb, arguments);
    if (editor.type == "POLYGON") return polygon_editor_command(editor, rest, verb, arguments);
    if (editor.type == "FONT" || editor.type == "GEOM" || editor.type == "IMAGE") return object_editor_command(editor, rest, verb, arguments);
    const bool renderer_based = editor.type == "SCENE" || editor.type == "RENDERER";
    if (!renderer_based) return pending("EDITOR*" + std::to_string(editor.id) + " (" + editor.type + " editor) " + verb);

    // ---- RENDERER_BASE::renderbase_command 006375E0 ----------------------------------------------------------------------------------
    if (verb == "WINDOW_SHOW" || verb == "WINDOW_HIDE") {
        editor.visible = verb == "WINDOW_SHOW";
        if (editor.window && hooks_.show_window) hooks_.show_window(editor.window, editor.visible);
        return {};
    }
    if (verb == "CLEANUP") {  // Clean_All_Layers
        for (int layer = 0; layer < 13; ++layer) set_scene(editor, std::nullopt, layer);
        return {};
    }
    if (verb == "SET_OBJECT" || verb == "SET_OBJECT_ONCE") {
        const int layer = layer_of(rest);
        if (arguments.empty()) {  // arguments[0] == "": the layer is emptied
            set_scene(editor, std::nullopt, layer);
            return {};
        }
        const std::string object = joined(arguments);
        const auto scene = hooks_.find_scene ? hooks_.find_scene(object) : std::nullopt;
        if (!scene) return error("unknown object");
        set_scene(editor, scene, layer);
        return {};
    }
    if (rest.empty()) {
        if (verb == "WINDOW_OPEN_ON_PARENT" || verb == "WINDOW_OPEN") {
            // Editor::Open_Editor_Window 005AA910: WINDOW_OPEN_ON_PARENT <hex window id> <width> <height> [<type word>], WINDOW_OPEN <width> <height>
            std::uintptr_t parent = 0;
            if (verb == "WINDOW_OPEN_ON_PARENT") {
                if (arguments.size() < 3) return error("WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument");
                parent = static_cast<std::uintptr_t>(std::strtoull(arguments[0].c_str(), nullptr, 16));  // _strtol(..., 16)
                editor.width = std::atoi(arguments[1].c_str());
                editor.height = std::atoi(arguments[2].c_str());
                if (arguments.size() == 4) {
                    switch (four_letters(arguments[3])) {
                        case 0x4D41494Eu: editor.window_type = 1; break;  // MAIN
                        case 0x53494445u: editor.window_type = 2; break;  // SIDE
                        case 0x4F4E4149u: editor.window_type = 3; break;  // ONAI(R)
                        case 0x504F5354u: editor.window_type = 5; break;  // POST
                        case 0x50524556u: editor.window_type = 8; break;  // PREV(IEW)
                        default: break;
                    }
                }
            } else {
                if (arguments.size() != 2) return error("WINDOW_OPEN needs width and height as argument");
                editor.width = std::atoi(arguments[0].c_str());
                editor.height = std::atoi(arguments[1].c_str());
            }
            editor.parent = parent;
            const auto window = hooks_.open_window ? hooks_.open_window(parent, editor.width, editor.height) : std::uintptr_t(0);
            if (!window) return error("visual not possible");
            editor.window = window;
            editor.dirty = true;
            return answer(std::to_string(static_cast<unsigned long>(window)));  // sprintf("%lu", m_hWnd)
        }
        if (verb == "WINDOW_GET_ID") {
            char text[32];
            std::snprintf(text, sizeof text, "0x%x", static_cast<unsigned>(editor.parent));
            return answer(text);
        }
        if (auto reply = renderbase_area_command(editor, verb, arguments)) return *reply;
        if (verb == "WINDOW_RESIZE") {
            if (arguments.size() != 2) return error("WINDOW_RESIZE needs width and height as argument");
            const int w = std::atoi(arguments[0].c_str()), h = std::atoi(arguments[1].c_str());
            if (editor.window && (w != editor.width || h != editor.height)) {
                editor.width = w;
                editor.height = h;
                if (hooks_.resize_window) hooks_.resize_window(editor.window, w, h);
                editor.dirty = true;
            }
            return {};
        }
    }
    if (verb == "DEFAULT_CAMERA_GET") {
        const int layer = layer_of(rest);
        const std::string& shown = editor.layers[static_cast<std::size_t>(layer)];
        if (shown.empty()) return answer("");  // no scene on the layer: the empty string
        const int camera = hooks_.default_camera ? hooks_.default_camera(shown) : 1;
        if (camera <= 0) return answer("MULTI");  // default_camera + 1 <= 0
        return answer(std::to_string(camera));
    }

    if (auto reply = renderbase_hud_csc_command(editor, rest, verb, arguments)) return *reply;

    // ---- SCENE_EDITOR::command 006494E0 (only the scene editor's own verbs) ----------------------------------------------------------
    if (editor.type == "RENDERER") return pending("RENDER_EDITOR " + verb);
    if (!rest.empty()) {
        if (rest[0] == "OBJECT_TYPE" && verb == "GET") return answer("SCENE_EDITOR");  // after renderbase_command: ON[SCENE_EDITOR::get_object_type 00647C30] = ON[57]
        if (rest[0] == "TEXT_EDITOR") {
            if (verb != "SET") return error("Location TEXT_EDITOR needs SET");
            editor.dirty = true;
            return {};
        }
        if (rest[0] == "GRID") {
            if (verb == "HOME") {  // Viewingcamera::reset of the current viewing camera
                reset_viewing_camera(editor);
                editor.dirty = true;
                return {};
            }
            if (rest.size() < 2) return error("invalid location");
            unsigned bit = 0;
            if (rest[1] == "SHOW") bit = 0x20;
            else if (rest[1] == "SNAP") bit = 0x10;
            else if (rest[1] == "SIZE") {
                // SCENE_EDITOR::command 006494E0: GET answers "%d" of the current viewing camera's grid_size (Viewingcamera::Viewingcamera 0067E6E0 sets 100), SET takes atoi
                if (verb == "GET") return answer(std::to_string(editor.grid_size()));
                if (verb != "SET") return error("SIZE need command SET or GET");
                editor.grid_size() = arguments.empty() ? 0 : std::atoi(arguments[0].c_str());
                editor.dirty = true;
                return {};
            } else return pending("EDITOR GRID " + rest[1]);
            if (verb == "GET") return answer((editor.flags & bit) ? "1" : "0");
            if (verb != "SET") return error(rest[1] + " need command SET or GET");
            const int on = arguments.empty() ? 0 : std::atoi(arguments[0].c_str());
            editor.flags = on ? (editor.flags | bit) : (editor.flags & ~bit);
            editor.dirty = true;
            return {};
        }
    }
    if (verb == "SET_CAMERA") {
        if (arguments.empty()) return error("need camera number or FRONT, BACK, TOP, BOTTOM, LEFT, RIGHT or PERSPECTIVE as argument");
        if (editor.layers[static_cast<std::size_t>(layer_of(rest))].empty()) return error("cannot set camera without scene");
        const std::string& which = arguments[0];
        if (which == "FRONT" || which == "BACK" || which == "LEFT" || which == "RIGHT" || which == "TOP" || which == "BOTTOM") {
            editor.view = which;
            // viewing_camno = FRONT 0, BACK 1, LEFT 2, RIGHT 3, TOP 4, BOTTOM 5; editor_type = 1
            editor.viewing_camno = which == "FRONT" ? 0 : which == "BACK" ? 1 : which == "LEFT" ? 2 : which == "RIGHT" ? 3 : which == "TOP" ? 4 : 5;
        } else if (which == "MULTI") {
            editor.view = "MULTI";
            editor.camera = 1;
        } else {
            editor.view = "PERSPECTIVE";
            editor.camera = std::atoi(which.c_str());  // render_camno
        }
        editor.dirty = true;
        return {};
    }
    if (verb == "RESET_CAMERA") {  // Viewingcamera::reset of the current viewing camera (the same code as GRID HOME)
        reset_viewing_camera(editor);
        editor.dirty = true;
        return {};
    }
    if (verb == "SET_KEY" || verb == "SET_FILL" || verb == "SET_WIREFRAME" || verb == "SET_BB") {
        if (arguments.size() != 1) return error(verb + " needs argument (0 or 1)");
        const unsigned bit = verb == "SET_KEY" ? 2u : verb == "SET_FILL" ? 0x100u : verb == "SET_WIREFRAME" ? 1u : 4u;
        if (arguments[0] == "0") editor.flags &= ~bit;
        if (arguments[0] == "1") editor.flags |= bit;
        editor.dirty = true;
        return {};
    }
    if (verb == "DROP") return pending("EDITOR DROP (picking in the render window)");
    return error("SCENEEDITOR: unknown command <" + verb + ">");
}

}  // namespace videlicet::viz
