// SCENE::command 006411B0: scene level settings, the background, the scene function list, and the routes to the tree, the stage and the scene objects.
#include "videlicet/scene_edit.hpp"

#include "object_ops.hpp"
#include "stage_data.hpp"
#include "ops.hpp"
#include <algorithm>

namespace videlicet::scene_edit {

using namespace doc;

const Table<MaterialDoc>& material_table();
const Table<TextureDoc>& texture_table();
std::string run_texture_command(SceneEditor::Impl& m, TextureDoc& t, const Record& location, std::size_t at, const std::string& verb, const Record& args);

namespace {

struct NamedValue {
    const char* name;
    std::uint32_t value;
};

void add_choice(Table<SceneDoc>& t, const std::string& path, std::uint32_t addr, std::vector<NamedValue> names, std::function<std::uint32_t(const SceneDoc&)> get,
                std::function<void(SceneDoc&, std::uint32_t)> set) {
    t.add(path, "GET", addr, "", "answers the name of the value", [names, get](SceneEditor::Impl&, SceneDoc& s, const Record&) -> std::string {
        for (const auto& n : names)
            if (n.value == get(s)) return n.name;
        return {};
    });
    std::string usage;
    for (const auto& n : names) usage += (usage.empty() ? "" : "|") + std::string(n.name);
    auto& op = t.add(path, "SET", addr, usage, "sets the member from the name", [names, set, path, usage](SceneEditor::Impl&, SceneDoc& s, const Record& a) {
        for (const auto& n : names)
            if (a[0] == n.name) {
                set(s, n.value);
                return std::string();
            }
        throw CommandError("Location " + path + " SET needs " + usage + " as argument");
    });
    op.emit = [names, get](const SceneDoc& s) -> std::optional<std::string> {
        for (const auto& n : names)
            if (n.value == get(s)) return std::string(n.name);
        return std::nullopt;
    };
}

Table<SceneDoc> build() {
    using S = SceneDoc;
    Table<S> t("SCENE", 0x006411B0);
    // DEFAULT_CAMERA 1..16, FRAME_RATE 1..3
    {
        t.add("DEFAULT_CAMERA", "GET", 0x006411B0, "", "answers default_camera + 1", [](SceneEditor::Impl&, S& s, const Record&) { return std::to_string(s.default_camera + 1); });
        auto& op = t.add("DEFAULT_CAMERA", "SET", 0x006411B0, "1..16", "default_camera = n - 1", [](SceneEditor::Impl&, S& s, const Record& a) {
            const unsigned v = static_cast<unsigned>(c_atoi(a[0]) - 1);
            if (v > 15) throw CommandError("command SET needs 1 to 16 as parameter");
            s.default_camera = v;
            return std::string();
        });
        op.emit = [](const S& s) -> std::optional<std::string> { return std::to_string(s.default_camera + 1); };
    }
    {
        t.add("FRAME_RATE", "GET", 0x006411B0, "", "answers frame_rate", [](SceneEditor::Impl&, S& s, const Record&) { return std::to_string(s.frame_rate); });
        auto& op = t.add("FRAME_RATE", "SET", 0x006411B0, "1..3", "frame_rate = n", [](SceneEditor::Impl&, S& s, const Record& a) {
            const unsigned v = static_cast<unsigned>(c_atoi(a[0]));
            if (v - 1 > 2) throw CommandError("command SET needs 1 to 3 as parameter");
            s.frame_rate = v;
            return std::string();
        });
        op.emit = [](const S& s) -> std::optional<std::string> { return std::to_string(s.frame_rate); };
    }
    add_int<S>(t, "CULLING", 0x006411B0, "culling", [](const S& s) { return std::int64_t(s.culling ? 1 : 0); }, [](S& s, int v) { s.culling = Flag(v != 0); });
    add_int<S>(t, "DEPTH_BUFFER", 0x006411B0, "the depth buffer state", [](const S& s) { return std::int64_t(s.depth_buffer_state ? 1 : 0); },
               [](S& s, int v) { s.depth_buffer_state = Flag(v != 0); });
    add_real<S>(t, "ZSORT*TOLERANCE", 0x006411B0, "the z sort order tolerance", [](const S& s) { return s.zsort_order_tolerance; },
                [](S& s, double v) { s.zsort_order_tolerance = static_cast<float>(v); });
    {  // ZSORT*TRANSP: the upper 16 bits of zsort; SET reads the first field (arguments[1]); an unknown word reports an error but still ORs `v239 * 32`
        t.add("ZSORT*TRANSP", "GET", 0x006411B0, "", "OFF / ON / ORDER / GROUP_ORDER", [](SceneEditor::Impl&, S& s, const Record&) -> std::string {
            switch (s.zsort & 0xFFFF0000u) {
                case 0x10000u: return "ON";
                case 0u: return "OFF";
                case 0x20000u: return "ORDER";
                case 0x30000u: return "GROUP_ORDER";
                default: return {};
            }
        });
        auto& op = t.add("ZSORT*TRANSP", "SET", 0x006411B0, "OFF|ON|ORDER|GROUP_ORDER", "zsort = (zsort & 0xFFFF) | mode << 16", [](SceneEditor::Impl&, S& s, const Record& a) {
            const unsigned low = s.zsort & 0xFFFFu;
            const std::string w = a.num_fields() >= 1 ? a[1] : "";
            if (w == "OFF") s.zsort = low;
            else if (w == "ON") s.zsort = low | 0x10000u;
            else if (w == "ORDER") s.zsort = low | 0x20000u;
            else if (w == "GROUP_ORDER") s.zsort = low | 0x30000u;
            else throw CommandError("Unknown Zsort Mode ");
            return std::string();
        });
        op.emit = [](const S& s) -> std::optional<std::string> {
            switch (s.zsort & 0xFFFF0000u) {
                case 0x10000u: return "ON";
                case 0u: return "OFF";
                case 0x20000u: return "ORDER";
                case 0x30000u: return "GROUP_ORDER";
                default: return std::nullopt;
            }
        };
    }
    add_choice(t, "LAYOUT*TYPE", 0x006411B0, {{"NORMAL_LAYOUT", 0}, {"USE_LAYOUT", 1}}, [](const S& s) { return s.layout_type; }, [](S& s, std::uint32_t v) { s.layout_type = v; });
    {
        t.add("LAYOUT*NUMBER", "GET", 0x006411B0, "", "answers layout_number + 1", [](SceneEditor::Impl&, S& s, const Record&) { return std::to_string(s.layout_number + 1); });
        auto& op = t.add("LAYOUT*NUMBER", "SET", 0x006411B0, "<n>", "layout_number = n - 1", [](SceneEditor::Impl&, S& s, const Record& a) {
            s.layout_number = static_cast<std::uint32_t>(c_atoi(a[0]) - 1);
            return std::string();
        });
        op.emit = [](const S& s) -> std::optional<std::string> { return std::to_string(s.layout_number + 1); };
    }
    add_int<S>(t, "ENABLE_SHADOWS", 0x006411B0, "enable_shadows", [](const S& s) { return std::int64_t(s.enable_shadows); }, [](S& s, int v) { s.enable_shadows = static_cast<std::uint32_t>(v); });
    // SCENE::command 006411B0 NUMBER_OF_MASK_BITS GET: "6" with shadows enabled (two of the eight layer bits are taken by them), else "8"; the verb must be GET (the mask editors read it)
    t.add("NUMBER_OF_MASK_BITS", "GET", 0x006411B0, "", "\"6\" when enable_shadows is not 0, else \"8\"", [](SceneEditor::Impl&, S& s, const Record&) { return std::string(s.enable_shadows != 0 ? "6" : "8"); });
    {  // MASK_INVERT SET n n n: bit (n-1) for every listed n <= 8 (the mask starts at 0)
        t.add("MASK_INVERT", "GET", 0x006411B0, "", "the numbers of the set bits (1..8), each followed by a blank", [](SceneEditor::Impl&, S& s, const Record&) {
            std::string out;
            if (s.mask_invert == 0) return std::string(" ");
            for (int k = 0; k < 8; ++k)
                if ((1u << k) & s.mask_invert) out += std::to_string(k + 1) + " ";
            return out;
        });
        auto& op = t.add("MASK_INVERT", "SET", 0x006411B0, "<n> <n> ...", "mask_invert = OR of 1 << (n - 1) for n <= 8", [](SceneEditor::Impl&, S& s, const Record& a) {
            s.mask_invert = 0;
            for (std::size_t j = 1; j <= a.num_fields(); ++j)
                if (c_atoi(a[j]) <= 8) s.mask_invert |= 1u << (c_atoi(a[j]) - 1);
            return std::string();
        });
        op.emit = [](const S& s) -> std::optional<std::string> {
            if ((s.mask_invert & ~0xFFu) != 0) return std::nullopt;  // bits above 8 cannot be written by the command
            std::string out;
            for (int k = 0; k < 8; ++k)
                if ((1u << k) & s.mask_invert) out += (out.empty() ? "" : " ") + std::to_string(k + 1);
            return out.empty() ? std::optional<std::string>(" ") : std::optional<std::string>(out);
        };
    }
    add_int<S>(t, "USE_AUTO_KEY", 0x006411B0, "use_auto_key", [](const S& s) { return std::int64_t(s.use_auto_key ? 1 : 0); }, [](S& s, int v) { s.use_auto_key = Flag(v != 0); });
    // RAMPLER (one location field decides which member): LEFT RIGHT TOP BOTTOM (%4.1f answers), ACTIVE, BEGIN, END
    for (const char* name : {"LEFT", "RIGHT", "TOP", "BOTTOM"}) {
        const std::string n = name;
        auto ref = [n](S& s) -> float& { return n == "LEFT" ? s.rampler_area_left : n == "RIGHT" ? s.rampler_area_right : n == "TOP" ? s.rampler_area_top : s.rampler_area_bottom; };
        t.add("RAMPLER*" + n, "GET", 0x006411B0, "", "answers the member as %4.1f", [ref](SceneEditor::Impl&, S& s, const Record&) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "%4.1f", static_cast<double>(ref(s)));
            return std::string(buf);
        });
        auto& op = t.add("RAMPLER*" + n, "SET", 0x006411B0, "<float>", "sets the member", [ref](SceneEditor::Impl&, S& s, const Record& a) {
            ref(s) = static_cast<float>(c_atof(a[0]));
            return std::string();
        });
        op.emit = [ref](const S& s) -> std::optional<std::string> { return exact_float(ref(const_cast<S&>(s))); };
    }
    add_int<S>(t, "RAMPLER*ACTIVE", 0x006411B0, "rampler_area_active", [](const S& s) { return std::int64_t(s.rampler_area_active ? 1 : 0); },
               [](S& s, int v) { s.rampler_area_active = Flag(v != 0); });
    add_real<S>(t, "RAMPLER*BEGIN", 0x006411B0, "rampler_time_begin", [](const S& s) { return s.rampler_time_begin; }, [](S& s, double v) { s.rampler_time_begin = static_cast<float>(v); });
    add_real<S>(t, "RAMPLER*END", 0x006411B0, "rampler_time_end", [](const S& s) { return s.rampler_time_end; }, [](S& s, double v) { s.rampler_time_end = static_cast<float>(v); });
    add_choice(t, "OUTPUT_HALF_HEIGHT", 0x006411B0, {{"OFF", 0}, {"ON", 1}, {"AUTO", 2}}, [](const S& s) { return s.draw_output_half_height; },
               [](S& s, std::uint32_t v) { s.draw_output_half_height = v; });
    add_choice(t, "FSAA_MODE", 0x006411B0, {{"NONE", 0}, {"EDGE", 1}, {"4_SAMPLES", 2}, {"8_SAMPLES", 3}}, [](const S& s) { return s.draw_antialiasing_mode; },
               [](S& s, std::uint32_t v) { s.draw_antialiasing_mode = v; });
    add_choice(t, "DEFOCUS_MODE", 0x006411B0, {{"NONE", 0}, {"SAMPLE_1", 1}, {"SAMPLE_4", 2}, {"SAMPLE_8", 3}}, [](const S& s) { return s.draw_defocus_mode; },
               [](S& s, std::uint32_t v) { s.draw_defocus_mode = v; });
    {  // FLICKER_FILTER clamps to 0..3, RINGING_FILTER to 0..1
        t.add("FLICKER_FILTER", "GET", 0x006411B0, "", "answers flicker_filter", [](SceneEditor::Impl&, S& s, const Record&) { return std::to_string(s.flicker_filter); });
        auto& op = t.add("FLICKER_FILTER", "SET", 0x006411B0, "0..3", "flicker_filter = clamp(atoi, 0, 3)", [](SceneEditor::Impl&, S& s, const Record& a) {
            const int v = c_atoi(a[0]);
            s.flicker_filter = static_cast<std::uint32_t>(v < 0 ? 0 : v > 3 ? 3 : v);
            return std::string();
        });
        op.emit = [](const S& s) -> std::optional<std::string> { return std::to_string(s.flicker_filter); };
        t.add("RINGING_FILTER", "GET", 0x006411B0, "", "answers ringing_filter", [](SceneEditor::Impl&, S& s, const Record&) { return std::to_string(s.ringing_filter); });
        auto& op2 = t.add("RINGING_FILTER", "SET", 0x006411B0, "0..1", "ringing_filter = clamp(atoi, 0, 1)", [](SceneEditor::Impl&, S& s, const Record& a) {
            const int v = c_atoi(a[0]);
            s.ringing_filter = static_cast<std::uint32_t>(v < 0 ? 0 : v > 1 ? 1 : v);
            return std::string();
        });
        op2.emit = [](const S& s) -> std::optional<std::string> { return std::to_string(s.ringing_filter); };
    }
    add_real<S>(t, "CAMERA_NEAR", 0x006411B0, "camera_near (SCENE::set_camera_near)", [](const S& s) { return s.camera_near; }, [](S& s, double v) { s.camera_near = static_cast<float>(v); });
    add_real<S>(t, "CAMERA_FAR", 0x006411B0, "camera_far (SCENE::set_camera_far)", [](const S& s) { return s.camera_far; }, [](S& s, double v) { s.camera_far = static_cast<float>(v); });
    add_real<S>(t, "USER_ASPECT", 0x006411B0, "user_aspect", [](const S& s) { return s.user_aspect; }, [](S& s, double v) { s.user_aspect = static_cast<float>(v); });
    add_choice(t, "ANIMATION_STYLE", 0x006411B0, {{"OLD", 0}, {"NEW", 1}}, [](const S& s) { return s.animation_style_new; }, [](S& s, std::uint32_t v) { s.animation_style_new = v; });
    {  // BACKGROUND*ALPHA: alpha_clear_value, and the background colour's alpha (1 for FULLSCREEN, else 0)
        t.add("BACKGROUND*ALPHA", "GET", 0x006411B0, "", "VIRTUAL / FULLSCREEN / OVERLAY / BACKGROUND_IMAGE / AUTO_KEY", [](SceneEditor::Impl&, S& s, const Record&) -> std::string {
            switch (s.alpha_clear_value) {
                case 0: return "VIRTUAL";
                case 1: return "FULLSCREEN";
                case 2: return "OVERLAY";
                case 3: return "BACKGROUND_IMAGE";
                case 4: return "AUTO_KEY";
                default: return {};
            }
        });
        auto& op = t.add("BACKGROUND*ALPHA", "SET", 0x006411B0, "VIRTUAL|FULLSCREEN|OVERLAY|BACKGROUND_IMAGE|AUTO_KEY",
                         "alpha_clear_value = 0..4; background colour alpha = 1 for FULLSCREEN, else 0", [](SceneEditor::Impl&, S& s, const Record& a) {
                             static const char* names[] = {"VIRTUAL", "FULLSCREEN", "OVERLAY", "BACKGROUND_IMAGE", "AUTO_KEY"};
                             for (std::uint32_t i = 0; i < 5; ++i)
                                 if (a[0] == names[i]) {
                                     s.alpha_clear_value = i;
                                     s.background_color.alpha = i == 1 ? 1.0f : 0.0f;
                                     return std::string();
                                 }
                             throw CommandError("command SET needs VIRTUAL, FULLSCREEN, OVERLAY, BACKGROUND_IMAGE or AUTO_KEY as parameter");
                         });
        op.emit = [](const S& s) -> std::optional<std::string> {
            static const char* names[] = {"VIRTUAL", "FULLSCREEN", "OVERLAY", "BACKGROUND_IMAGE", "AUTO_KEY"};
            if (s.alpha_clear_value > 4) return std::nullopt;
            return std::string(names[s.alpha_clear_value]);
        };
    }
    {  // BACKGROUND*IMAGE*ACTIVE: and clearing it while alpha_clear_value == 3 falls back to FULLSCREEN
        t.add("BACKGROUND*IMAGE*ACTIVE", "GET", 0x006411B0, "", "1 or 0", [](SceneEditor::Impl&, S& s, const Record&) { return std::string(s.background_image_active ? "1" : "0"); });
        auto& op = t.add("BACKGROUND*IMAGE*ACTIVE", "SET", 0x006411B0, "0|1", "background_image_active; deactivating with alpha_clear_value 3 sets it to 1 (alpha 1)",
                         [](SceneEditor::Impl&, S& s, const Record& a) {
                             s.background_image_active = Flag(c_atoi(a[0]) != 0);
                             if (!s.background_image_active && s.alpha_clear_value == 3) {
                                 s.alpha_clear_value = 1;
                                 s.background_color.alpha = 1.0f;
                             }
                             return std::string();
                         });
        op.emit = [](const S& s) -> std::optional<std::string> { return std::string(s.background_image_active ? "1" : "0"); };
    }
    // VIDEO n FORMAT: RGB (6407) / RGBA (6408) of video source n (1..4 here: the table keeps four)
    for (int n = 1; n <= 4; ++n) {
        const std::string path = "VIDEO*" + std::to_string(n) + "*FORMAT";
        t.add(path, "GET", 0x006411B0, "", "RGB or RGBA", [n](SceneEditor::Impl&, S& s, const Record&) { return std::string(s.video_formats[static_cast<std::size_t>(n - 1)].format == 6407 ? "RGB" : "RGBA"); });
        auto& op = t.add(path, "SET", 0x006411B0, "RGB|RGBA", "video format 6407 / 6408", [n](SceneEditor::Impl&, S& s, const Record& a) {
            if (a[0] == "RGB") s.video_formats[static_cast<std::size_t>(n - 1)].format = 6407;
            else if (a[0] == "RGBA") s.video_formats[static_cast<std::size_t>(n - 1)].format = 6408;
            else throw CommandError("command SET needs RGB or RGBA as parameter");
            return std::string();
        });
        op.emit = [n](const S& s) -> std::optional<std::string> { return std::string(s.video_formats[static_cast<std::size_t>(n - 1)].format == 6407 ? "RGB" : "RGBA"); };
        // VIDEO*n*MODE (SCENE::command): GET answers the constant DEINTERLACED, SET does nothing
        t.add("VIDEO*" + std::to_string(n) + "*MODE", "GET", 0x006411B0, "", "the constant DEINTERLACED", [](SceneEditor::Impl&, S&, const Record&) { return std::string("DEINTERLACED"); });
        t.add("VIDEO*" + std::to_string(n) + "*MODE", "SET", 0x006411B0, "<mode>", "accepted, no effect", [](SceneEditor::Impl&, S&, const Record&) { return std::string(); });
    }
    return t;
}

}  // namespace

const Table<SceneDoc>& scene_table() {
    static const Table<SceneDoc> table = build();
    return table;
}

std::string SceneEditor::Impl::scene_command(const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    // SCENE::command 006411B0
    if (at >= location.fields.size()) throw CommandError("unknown command");
    const std::string& part = location.fields[at];
    if (part == "TREE") return tree_command(location, at + 1, verb, args);
    if (part == "OBJECT_TYPE" && verb == "GET") return "SCENE";
    if (part == "FUNCTION") return function_command(state.scene.function, location, at + 1, verb, args);
    if (part == "STAGE") return stage_command(location, at + 1, verb, args);
    if (part == "BACKGROUND" && at + 1 < location.fields.size()) {
        const std::string& sub = location.fields[at + 1];
        if (sub == "COLOR") return material_table().run(*this, state.scene.background_color, location, at + 2, verb, args);
        if (sub == "IMAGE" && !(at + 2 < location.fields.size() && location.fields[at + 2] == "ACTIVE")) {
            if (at + 2 < location.fields.size()) return run_texture_command(*this, state.scene.background_image, location, at + 2, verb, args);
            // `BACKGROUND*IMAGE <verb>`: the texture command sees its own `IMAGE` sub location; afterwards an empty image with alpha_clear_value 3 falls back to 1
            const std::string out = run_texture_command(*this, state.scene.background_image, location, at + 1, verb, args);
            if (std::holds_alternative<std::monostate>(state.scene.background_image.image) && state.scene.alpha_clear_value == 3) {
                state.scene.alpha_clear_value = 1;
                state.scene.background_color.alpha = 1.0f;
            }
            return out;
        }
    }
    if (part == "EDITED_OBJECT") {
        // SCENE::command 006411B0: SET stores the system number of the object at the location (SCENE::set_edited_object; an unknown location clears it), GET answers the
        // global location of that object or nothing. Run time state: not saved, not part of the undo state. Here the stored object is the location of a container (or one of
        // its parts) of this scene, in its `SCENE*<scene>*TREE*#<n>[*<part>]` form.
        if (verb == "SET") {
            edited_object.clear();
            const std::string prefix = "SCENE*" + this->location + "*TREE*";
            const std::string& text = args[0];
            if (text.rfind(prefix, 0) == 0) {
                std::string rest = text.substr(prefix.size());
                const auto star = rest.find('*');
                if (find_by_path(rest.substr(0, star))) edited_object = text;
            }
        }
        if (verb == "GET") return edited_object;
        return {};
    }
    // SCENE::command 006411B0 EDITED_KEYFRAME (set_edited_keyframe 0045C0F0: SET stores the system number of the object at the location, an unknown location -1 and marks the scene
    // changed; GET answers its global location or nothing) and EDITED_PATH_HANDLE (SET n stores n - 1, GET answers n). Run time state that only the render window reads (the
    // keyframe handle overlay, not drawn here): not saved, not part of the undo state. A5b: the Stage editor sends `EDITED_KEYFRAME SET #<key>` with every key it selects.
    if (part == "EDITED_KEYFRAME") {
        if (verb == "SET") edited_keyframe = is_stage_number(*this, args[0]) ? args[0] : std::string();
        if (verb == "GET") {
            if (edited_keyframe.empty()) return {};
            const auto described = describe_stage_object(*this, edited_keyframe);
            return described ? described->second : std::string();
        }
        return {};
    }
    if (part == "EDITED_PATH_HANDLE") {
        if (verb == "SET") edited_path_handle = c_atoi(args[0]) - 1;
        if (verb == "GET") return std::to_string(edited_path_handle + 1);
        return {};
    }
    // SCENE::command 006411B0 takes LIGHT / CLIPPER / CAMERA objects by prefix and atoi of the rest of the name (a name longer than the prefix; `LIGHTX` is number 0)
    const auto prefixed = [&](const char* prefix, int& number) {
        const std::size_t n = std::char_traits<char>::length(prefix);
        if (part.size() <= n || part.compare(0, n, prefix) != 0) return false;
        number = c_atoi(part.substr(n));
        return true;
    };
    if (part == "CAMERA") {  // CAMERA*DATA GET: "{ <get_camera_data> } " for each of the 16 cameras
        if (at + 1 >= location.fields.size() || location.fields[at + 1] != "DATA") throw CommandError("Location CAMERA needs sublocation DATA");
        if (verb == "SET") return {};
        if (verb != "GET") throw CommandError("Location CAMERA*DATA needs command GET or SET");
        std::string text;
        for (std::size_t i = 0; i < state.scene.cameras.size(); ++i) {
            const auto& cam = state.scene.cameras[i];
            const auto& rt = camera_runtime[i];
            text += "{ {} {" + std::to_string(cam.use_external ? 1 : 0) + "} {" + std::to_string(rt.editing_state & 1) + "} {" + std::to_string((rt.editing_state & 2) != 0 ? 1 : 0) + "} {" +
                    std::to_string(cam.locked ? 1 : 0) + "}  } ";  // Rendercamera::get_camera_data 0061DF50 plus the " } " the caller appends
        }
        return text;
    }
    int number = 0;
    if (prefixed("LIGHT", number)) {
        if (static_cast<unsigned>(number - 1) > 7) throw CommandError("LIGHT needs number 1 to 8");
        if (at + 1 == location.fields.size() && verb == "SET") return copy_scene_object("LIGHT", static_cast<std::size_t>(number - 1), args[0]);
        return light_command(static_cast<std::size_t>(number - 1), location, at + 1, verb, args);
    }
    if (prefixed("CLIPPER", number)) {
        if (static_cast<unsigned>(number - 1) > 5) throw CommandError("CLIPPER needs number 1 to 6");
        if (at + 1 == location.fields.size() && verb == "SET") return copy_scene_object("CLIPPER", static_cast<std::size_t>(number - 1), args[0]);
        return scene_object_command("CLIPPER" + std::to_string(number), location, at + 1, verb, args);
    }
    if (prefixed("CAMERA", number) && static_cast<unsigned>(number - 1) <= 15) {
        if (at + 1 == location.fields.size() && verb == "SET") return copy_scene_object("CAMERA", static_cast<std::size_t>(number - 1), args[0]);
        return camera_command(static_cast<std::size_t>(number - 1), location, at + 1, verb, args);
    }
    if (part == "TARGA3200") return targa_command(location, at + 1, verb, args);
    if (part == "AUDIO") return audio_command(location, at + 1, verb, args);
    if (part == "CGP_CLIP") return cgp_command(location, at + 1, verb, args);
    if (part == "AUTO_KEY_POS") return posxyz_command(state.scene.auto_key_pos, location, at + 1, verb, args);  // the position of the auto key plane: POSXYZ::command on a scene member
    if (part == "S2V") return s2v_command(location, at + 1, verb, args);
    if (part == "CAMERA_ASPECT") {  // CONFIGURATION_DATA::handelCamera_aspectOption 0055CBF0
        static const char* names[] = {"ASPECT_CONFIG", "ASPECT_4X3", "ASPECT_16X9_HORIZONTAL", "ASPECT_16X9_VERTICAL", "ASPECT_USER"};
        if (verb == "SET") {
            for (std::uint32_t i = 0; i < 5; ++i)
                if (args[0] == names[i]) {
                    state.scene.camera_aspect = i;
                    return {};
                }
            throw CommandError("location CAMERA_ASPECT SET needs ASPECT_CONFIG, ASPECT_4X3, ASPECT_16X9_HORIZONTAL ASPECT_USER or ASPECT_16X9_VERTICAL as arguments");
        }
        if (verb != "GET") throw CommandError("location CAMERA_ASPECT needs SET or GET");
        return state.scene.camera_aspect < 5 ? names[state.scene.camera_aspect] : "";
    }
    // SCENE::command 006411B0 compares the sublocation with these names (LIGHT / CLIPPER / CAMERA by prefix above) and ends its chain with
    // error_cb("unknown location"). Names such as VALUE, TIME, SCREEN_POSITION, CLIPNAME or DYNAMIC belong to key frames, clocks,
    // transformations and pictures, not to the scene: sent to a scene they get that error. A name the original knows but this layer does
    // not handle stays an explicit stop (Table::run).
    static const char* const known[] = {"ACTIVE", "ALPHA", "ANIMATION_STYLE", "AUDIO", "AUTO_KEY", "AUTO_KEY_POS", "BACKGROUND", "BACKGROUND_IMAGE", "CAMERA",
                                        "CAMERA_ASPECT", "CAMERA_FAR", "CAMERA_NEAR", "CGP_CLIP", "CHROMAKEY_MODE", "CULLING", "DATA", "DEFAULT_CAMERA",
                                        "DEFOCUS_MODE", "DEINTERLACED", "DEPTH_BUFFER", "EDGE", "EDITED_KEYFRAME", "EDITED_OBJECT", "EDITED_PATH_HANDLE",
                                        "ENABLE_SHADOWS", "FLICKER_FILTER", "FRAME_RATE", "FSAA_MODE", "FULLSCREEN", "FUNCTION", "GEOM", "GROUP_ORDER", "IMAGE",
                                        "INITIALIZE", "LAYOUT", "MASK_INVERT", "NORMAL_LAYOUT", "NUMBER_OF_MASK_BITS", "OBJECT_TYPE", "OUTPUT_HALF_HEIGHT",
                                        "RAMPLER", "RINGING_FILTER", "S2V", "SAVE_DATE", "SCENE_DATA", "STAGE", "TARGA3200", "TREE", "USER_ASPECT", "USE_AUTO_KEY",
                                        "USE_LAYOUT", "VIDEO", "ZSORT"};
    bool listed = std::any_of(std::begin(known), std::end(known), [&](const char* k) { return part == k; });
    for (const auto& op : scene_table().ops()) {
        const auto star = op.path.find('*');
        listed = listed || op.path.substr(0, star) == part;
    }
    if (!listed) throw CommandError("unknown location");
    return scene_table().run(*this, state.scene, location, at, verb, args);
}

}  // namespace videlicet::scene_edit
