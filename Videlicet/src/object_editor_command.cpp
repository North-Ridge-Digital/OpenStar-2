// The commands of the object editors the Artist UI creates for pool objects (`EDITOR CREATE FONT*<loc>` / `GEOM*<loc>` / `IMAGE*<loc>`): FONT_EDITOR::command 0047D890,
// GEOM_EDITOR::command 004B4440, IMAGE_EDITOR::command 005CED70 and Editor::_command 005AB280 (SET_OBJECT). The windows themselves are drawn by the engine
// (artist_gl, docs/ARTIST_GL.md); a command here changes the view state of the editor and marks it dirty.
#include "editor_pool.hpp"

#include <cstdlib>

namespace videlicet::viz {
namespace {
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
int to_int(const std::string& text) { return std::atoi(text.c_str()); }
}  // namespace

EditorReply EditorPool::object_editor_command(EditorState& editor, const std::vector<std::string>& rest, const std::string& verb, const std::vector<std::string>& arguments) {
    const bool font = editor.type == "FONT", geom = editor.type == "GEOM", image = editor.type == "IMAGE";
    auto& v = editor.view_state;
    // Editor::Open_Editor_Window 005AA910 / Resize_Editor_Window 005AB100: the window of the editor (the answer of WINDOW_OPEN* is the window handle)
    if (rest.empty() && (verb == "WINDOW_OPEN_ON_PARENT" || verb == "WINDOW_OPEN")) {
        std::uintptr_t parent = 0;
        if (verb == "WINDOW_OPEN_ON_PARENT") {
            if (arguments.size() < 3) return error("WINDOW_OPEN_ON_PARENT needs windowID, width and height as argument");
            parent = static_cast<std::uintptr_t>(std::strtoull(arguments[0].c_str(), nullptr, 16));
            editor.width = to_int(arguments[1]);
            editor.height = to_int(arguments[2]);
        } else {
            if (arguments.size() != 2) return error("WINDOW_OPEN needs width and height as argument");
            editor.width = to_int(arguments[0]);
            editor.height = to_int(arguments[1]);
        }
        editor.parent = parent;
        const auto window = hooks_.open_window ? hooks_.open_window(parent, editor.width, editor.height) : std::uintptr_t(0);
        if (!window) return error("visual not possible");
        editor.window = window;
        editor.dirty = true;
        return answer(std::to_string(static_cast<unsigned long>(window)));
    }
    if (rest.empty() && verb == "WINDOW_RESIZE") {
        if (arguments.size() != 2) return error("WINDOW_RESIZE needs width and height as argument");
        const int w = to_int(arguments[0]), h = to_int(arguments[1]);
        if (editor.window && (w != editor.width || h != editor.height)) {
            editor.width = w;
            editor.height = h;
            if (hooks_.resize_window) hooks_.resize_window(editor.window, w, h);
            editor.dirty = true;
        }
        return {};
    }
    if (rest.empty() && (verb == "WINDOW_SHOW" || verb == "WINDOW_HIDE")) {  // the window's own show / hide of the OCS base
        editor.visible = verb == "WINDOW_SHOW";
        if (editor.window && hooks_.show_window) hooks_.show_window(editor.window, editor.visible);
        return {};
    }
    // Editor::_command 005AB280: SET_OBJECT. GEOM_EDITOR::command reaches it only with a sub location (without one it answers "Geometryeditor: need location")
    if (verb == "SET_OBJECT" && !(geom && rest.empty())) {
        if (arguments.empty() || arguments[0].empty()) {
            editor.object.clear();
        } else {
            const auto found = hooks_.find_pool_object ? hooks_.find_pool_object(joined(arguments)) : std::nullopt;
            if (!found || found->substr(0, found->find('*')) != editor.type) return error("unknown object");
            editor.object = *found;
        }
        if (image) v.image_view = 0;
        editor.dirty = true;
        return {};
    }
    if (rest.empty()) {
        if (font) return error("Fonteditor: need location");
        if (geom) return error("Geometryeditor: need location");
        return error("need location");
    }
    const std::string& part = rest[0];
    // ON[get_object_type()] through the OBJECTBASE base's virtual (slot 1): FONT_EDITOR 0047C6E0 = 73, GEOM_EDITOR 004B3360 = 74, IMAGE_EDITOR 005CD0B0 = 75; the table ?ON@@3PAPBDA
    // names them "FONT_EDITOR", "GEOM_EDITOR", "IMAGE_EDITOR" (GEOM_EDITOR::command 004B4440 asks before Editor::_command, IMAGE_EDITOR::command 005CED70 after it and after
    // its "need location"; no unit script sends it)
    if (part == "OBJECT_TYPE" && verb == "GET") return answer(font ? "FONT_EDITOR" : geom ? "GEOM_EDITOR" : "IMAGE_EDITOR");
    if (font) {
        if (part == "RESOLUTION" && verb == "SET") {
            const int n = to_int(joined(arguments));
            if (n < 0 || n > 5) return error("RESOLUTION needs one argument between 0 and 5 incl.");
            v.resolution = n;
            editor.dirty = true;
            return {};
        }
        if (part == "STRING" && verb == "SET") {
            v.text = joined(arguments).empty() ? std::string(" ") : joined(arguments);  // OTC_Record[0] is the whole argument text
            editor.dirty = true;
            return {};
        }
        if (part == "DRAW_STYLE" && verb == "SET") {
            const std::string style = joined(arguments);
            if (style == "FILLED") v.draw_mode = 'f';
            else if (style == "OUTLINE") v.draw_mode = 'o';
            else if (style == "WIREFRAME") v.draw_mode = 'w';
            else return error("DRAW_STYLE needs paramter FILLED, OUTLINE or WIREFRAME");
            editor.dirty = true;
            return {};
        }
        return {};  // an unknown location of the font editor does nothing
    }
    if (geom) return {};  // GEOM_EDITOR::command hands everything else to Editor::_command, which ignores it
    // IMAGE_EDITOR::command
    const std::string first = joined(arguments);
    const auto fields = [&]() { return arguments.size(); };  // the numFields of the argument record: the words after the first (arguments[0] of the engine's record is the whole text)
    if (part == "VIEW") {
        if (verb != "SET") return error("need command SET");
        const auto format = hooks_.pool_image_format ? hooks_.pool_image_format(editor.object) : std::nullopt;
        if (first == "RGB") {
            if (!format || *format - 6407u > 3u) return error("can not view image in RGB");
            v.image_view = 1;
            editor.dirty = true;
            return answer(" ");
        }
        if (first == "ALPHA") {
            // PICTURE::get_format - 6406: 0 (ALPHA), 2 (RGBA), 4 (LUMINANCE_ALPHA) can be viewed as alpha
            const unsigned delta = format ? *format - 6406u : 99u;
            if (delta != 0 && delta != 2 && delta != 4) return error("can not view image in ALPHA");
            v.image_view = 2;
            editor.dirty = true;
            return answer(" ");
        }
        return error("need argument RGB, or ALPHA");
    }
    if (part == "ZOOM") {
        if (verb != "SET") return error("need command SET");
        const int n = to_int(first);
        if (static_cast<unsigned>(n - 10) > 0x3DEu) return error("Zoomfactor must be between 10 and 1000");
        v.image_zoom = static_cast<int>(static_cast<double>(n) / 100.0);
        editor.dirty = true;
        return answer(" ");
    }
    if (part == "MODE") {
        if (verb != "SET") return error("need command SET");
        int mode;
        if (first == "CROP") mode = 3;
        else if (first == "SCALE") mode = 1;
        else if (first == "STRETCH") mode = 2;
        else if (first == "FLIP") mode = 4;
        else if (first == "NONE") mode = 0;
        else return error("need parameter CROP, SCALE, STRETCH, FLIP or NONE");
        v.image_mode = mode;
        editor.dirty = true;
        return answer(" ");
    }
    if (part == "MODE/CROP") {
        if (verb != "SET") return error("need command SET");
        if (fields() != 4) return error("need left, right, top and bottom offset as arguments");
        v.crop_left = to_int(arguments[0]);
        v.crop_right = to_int(arguments[1]);
        v.crop_top = to_int(arguments[2]);
        v.crop_bottom = to_int(arguments[3]);
        editor.dirty = true;
        return answer(" ");
    }
    if (part == "MODE/SCALE" || part == "MODE/STRETCH") {
        if (verb != "SET") return error("need command SET");
        if (fields() != 2) return error("need width ans height arguments");
        (part == "MODE/SCALE" ? v.scale_x : v.stretch_x) = to_int(arguments[0]);
        (part == "MODE/SCALE" ? v.scale_y : v.stretch_y) = to_int(arguments[1]);
        editor.dirty = true;
        return answer(" ");
    }
    if (part == "VIDEO") return error("no Video available");  // a pool image has no video source
    return error("invalid location");
}

}  // namespace videlicet::viz
