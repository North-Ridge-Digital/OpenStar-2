// The command tables of the small container objects: ALPHA 00536580, KEY 005AF6D0, WindowMask 00695300, CACHE_SOURCE / CACHE_TARGET 0053F340 / 0053F960.
#include "videlicet/scene_edit.hpp"

#include "ops.hpp"

namespace videlicet::scene_edit {

using namespace doc;

namespace {

const char* const kRenderModes[] = {"ADD", "BLEND", "REV_SUBTRACT", "SUBTRACT", "ONE_MINUS_SRC_ALPHA"};

// KEY::get_int_render_mode 005AF350: unknown words give 1 (BLEND)
std::uint32_t render_mode_from(const std::string& r) {
    if (r == "ADD") return 0;
    if (r == "SUBTRACT") return 3;
    if (r == "BLEND") return 1;
    if (r == "REV_SUBTRACT") return 2;
    return r == "ONE_MINUS_SRC_ALPHA" ? 4 : 1;
}

Table<AlphaDoc> build_alpha() {
    Table<AlphaDoc> t("ALPHA", 0x00536580);
    t.add("ALPHA", "GET", 0x00536580, "", "answers alpha * 100", [](SceneEditor::Impl&, AlphaDoc& a, const Record&) { return f6(static_cast<double>(a.alpha) * 100.0); });
    auto& op = t.add("ALPHA", "SET", 0x00536580, "<percent 0..100>", "alpha = value / 100; outside 0..100 the error is \"ALPHA GET needs value between 0.0 and 100.0\"",
                     [](SceneEditor::Impl&, AlphaDoc& a, const Record& r) {
                         const double v = c_atof(r[0]);
                         if (!(v >= 0.0 && v <= 100.0)) throw CommandError("ALPHA GET needs value between 0.0 and 100.0");
                         a.alpha = static_cast<float>(v / 100.0);
                         return std::string();
                     });
    op.emit = [](const AlphaDoc& a) -> std::optional<std::string> { return exact_double(static_cast<double>(a.alpha) * 100.0); };
    // ALPHA::command 00536580 compares the first field with OBJECT_TYPE, ALPHA and ANIMATION; anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "ALPHA", "ANIMATION"}, [](const std::string&) { return std::string("invalid command"); });
    return t;
}

Table<KeyDoc> build_key() {
    Table<KeyDoc> t("KEY", 0x005AF6D0);
    using K = KeyDoc;
    add_int<K>(t, "DRAW_RGB", 0x005AF6D0, "use_rgb", [](const K& k) { return std::int64_t(k.use_rgb ? 1 : 0); }, [](K& k, int v) { k.use_rgb = Flag(v != 0); });
    add_int<K>(t, "DRAW_KEY", 0x005AF6D0, "use_key", [](const K& k) { return std::int64_t(k.use_key ? 1 : 0); }, [](K& k, int v) { k.use_key = Flag(v != 0); });
    add_int<K>(t, "AUTOMATIC_ALPHA", 0x005AF6D0, "automatic_alpha", [](const K& k) { return std::int64_t(k.automatic_alpha ? 1 : 0); }, [](K& k, int v) { k.automatic_alpha = Flag(v != 0); });
    add_int<K>(t, "AAKO", 0x005AF6D0, "aako (alpha as key only)", [](const K& k) { return std::int64_t(k.aako ? 1 : 0); }, [](K& k, int v) { k.aako = Flag(v != 0); });
    t.add("ALPHA", "GET", 0x005AF6D0, "", "answers alpha * 100", [](SceneEditor::Impl&, K& k, const Record&) { return f6(static_cast<double>(k.alpha) * 100.0); });
    {
        auto& op = t.add("ALPHA", "SET", 0x005AF6D0, "<percent>", "alpha = atof / 100", [](SceneEditor::Impl&, K& k, const Record& r) {
            k.alpha = static_cast<float>(c_atof(r[0]) / 100.0);
            return std::string();
        });
        op.emit = [](const K& k) -> std::optional<std::string> { return exact_double(static_cast<double>(k.alpha) * 100.0); };
    }
    t.add("RENDER_MODE", "GET", 0x005AF6D0, "", "ADD / BLEND / REV_SUBTRACT / SUBTRACT / ONE_MINUS_SRC_ALPHA (KEY::answer_render_mode 005AF3D0)", [](SceneEditor::Impl&, K& k, const Record&) {
        return k.render_mode < 5 ? std::string(kRenderModes[k.render_mode]) : std::string("BLEND");
    });
    {
        auto& op = t.add("RENDER_MODE", "SET", 0x005AF350, "ADD|BLEND|REV_SUBTRACT|SUBTRACT|ONE_MINUS_SRC_ALPHA", "render_mode = KEY::get_int_render_mode (0 / 1 / 2 / 3 / 4, unknown words 1)",
                         [](SceneEditor::Impl&, K& k, const Record& r) {
                             k.render_mode = render_mode_from(r[0]);
                             return std::string();
                         });
        op.emit = [](const K& k) -> std::optional<std::string> {
            if (k.render_mode > 4) return std::nullopt;
            return std::string(kRenderModes[k.render_mode]);
        };
    }
    // KEY::command 005AF6D0: OBJECT_TYPE, ACTIVE, DRAW_RGB, DRAW_KEY, AUTOMATIC_ALPHA, ALPHA, AAKO, RENDER_MODE, ANIMATION; anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "ACTIVE", "DRAW_RGB", "DRAW_KEY", "AUTOMATIC_ALPHA", "ALPHA", "AAKO", "RENDER_MODE", "ANIMATION"}, [](const std::string&) { return std::string("invalid command"); });
    return t;
}

// EXPERT::command 005C15A0: flags are `atoi != 0`; MIRROR, RENDER_MODE, TRANSPARENCY_MODE and SHADE_MODEL take a word (a word that is not in the list leaves
// the member unchanged, except MIRROR where it selects 0)
struct ExpertWord {
    const char* name;
    std::uint32_t value;
};
void add_expert_words(Table<ExpertDoc>& t, const std::string& path, const std::string& what, std::vector<ExpertWord> words, std::function<std::uint32_t(const ExpertDoc&)> get,
                      std::function<void(ExpertDoc&, std::uint32_t)> set, bool unknown_selects_first = false) {
    t.add(path, "GET", 0x005C15A0, "", "answers the name of " + what, [words, get](SceneEditor::Impl&, ExpertDoc& e, const Record&) -> std::string {
        for (const auto& w : words)
            if (w.value == get(e)) return w.name;
        return {};
    });
    auto& op = t.add(path, "SET", 0x005C15A0, "", "sets " + what + " from the word", [words, set, unknown_selects_first](SceneEditor::Impl&, ExpertDoc& e, const Record& a) {
        for (const auto& w : words)
            if (a[0] == w.name) {
                set(e, w.value);
                return std::string();
            }
        if (unknown_selects_first) set(e, words.front().value);
        return std::string();
    });
    op.emit = [words, get](const ExpertDoc& e) -> std::optional<std::string> {
        for (const auto& w : words)
            if (w.value == get(e)) return std::string(w.name);
        return std::nullopt;
    };
}

Table<ExpertDoc> build_expert() {
    using E = ExpertDoc;
    Table<E> t("EXPERT", 0x005C15A0);
    add_int<E>(t, "BACKSIDE", 0x005C15A0, "backside", [](const E& e) { return std::int64_t(e.backside ? 1 : 0); }, [](E& e, int v) { e.backside = Flag(v != 0); });
    add_int<E>(t, "WIREFRAME", 0x005C15A0, "wireframe", [](const E& e) { return std::int64_t(e.wireframe ? 1 : 0); }, [](E& e, int v) { e.wireframe = Flag(v != 0); });
    add_int<E>(t, "OUTLINE", 0x005C15A0, "outline", [](const E& e) { return std::int64_t(e.outline ? 1 : 0); }, [](E& e, int v) { e.outline = Flag(v != 0); });
    add_real<E>(t, "WIREFRAME_WIDTH", 0x005C15A0, "wireframe_width", [](const E& e) { return e.wireframe_width; }, [](E& e, double v) { e.wireframe_width = static_cast<float>(v); });
    add_int<E>(t, "TWOSIDED_LIGHTING", 0x005C15A0, "twosided_lighting", [](const E& e) { return std::int64_t(e.twosided_lighting ? 1 : 0); }, [](E& e, int v) { e.twosided_lighting = Flag(v != 0); });
    add_int<E>(t, "SEPARATE_SPECULAR", 0x005C15A0, "separate_specular", [](const E& e) { return std::int64_t(e.separate_specular ? 1 : 0); }, [](E& e, int v) { e.separate_specular = Flag(v != 0); });
    add_int<E>(t, "ZBUFFER_DRAW", 0x005C15A0, "zbuffer_draw", [](const E& e) { return std::int64_t(e.zbuffer_draw ? 1 : 0); }, [](E& e, int v) { e.zbuffer_draw = Flag(v != 0); });
    add_int<E>(t, "LINE_ANTIA", 0x005C15A0, "line_antia", [](const E& e) { return std::int64_t(e.line_antialias ? 1 : 0); }, [](E& e, int v) { e.line_antialias = Flag(v != 0); });
    add_int<E>(t, "DISPLAY_LIST", 0x005C15A0, "m_bUseDisplayList", [](const E& e) { return std::int64_t(e.use_display_list ? 1 : 0); }, [](E& e, int v) { e.use_display_list = Flag(v != 0); });
    add_expert_words(t, "MIRROR", "mirror", {{"MIRROR_NONE", 0}, {"MIRROR_X", 1}, {"MIRROR_Y", 2}, {"MIRROR_Z", 3}}, [](const E& e) { return e.mirror; }, [](E& e, std::uint32_t v) { e.mirror = v; }, true);
    add_expert_words(t, "RENDER_MODE", "render_mode", {{"ADD", 0}, {"BLEND", 1}, {"REV_SUBTRACT", 2}, {"SUBTRACT", 3}, {"MULTIPLY", 4}, {"REV_MULTIPLY", 5}}, [](const E& e) { return e.render_mode; },
                     [](E& e, std::uint32_t v) { e.render_mode = v; });
    add_expert_words(t, "TRANSPARENCY_MODE", "transparency_mode", {{"BLEND", 0}, {"MASK", 1}, {"FASTEST", 2}, {"HIGH_QUALITY", 3}}, [](const E& e) { return e.transparency_mode; },
                     [](E& e, std::uint32_t v) { e.transparency_mode = v; });
    add_expert_words(t, "SHADE_MODEL", "shade_model", {{"FLAT", 7424}, {"SMOOTH", 7425}}, [](const E& e) { return e.shade_model; }, [](E& e, std::uint32_t v) { e.shade_model = v; });
    // EXPERT::command 005C15A0: OBJECT_TYPE, BACKSIDE, WIREFRAME, OUTLINE, WIREFRAME_WIDTH, TWOSIDED_LIGHTING, SEPARATE_SPECULAR, ZBUFFER_DRAW, LINE_ANTIA, DISPLAY_LIST,
    // MIRROR, RENDER_MODE, TRANSPARENCY_MODE, SHADE_MODEL, ANIMATION; anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "BACKSIDE", "WIREFRAME", "OUTLINE", "WIREFRAME_WIDTH", "TWOSIDED_LIGHTING", "SEPARATE_SPECULAR", "ZBUFFER_DRAW", "LINE_ANTIA",
                    "DISPLAY_LIST", "MIRROR", "RENDER_MODE", "TRANSPARENCY_MODE", "SHADE_MODEL", "ANIMATION"},
                   [](const std::string&) { return std::string("invalid command"); });
    return t;
}

Table<WindowMaskDoc> build_window_mask() {
    using W = WindowMaskDoc;
    Table<W> t("WINDOW_MASK", 0x00695300);
    // POSITION / SIZE need exactly two fields; INHERIT one
    t.add("POSITION", "GET", 0x00695300, "", "answers \"x y\"", [](SceneEditor::Impl&, W& w, const Record&) { return f6(w.x) + " " + f6(w.y); });
    {
        auto& op = t.add("POSITION", "SET", 0x00695300, "<x> <y>", "xpos, ypos", [](SceneEditor::Impl&, W& w, const Record& r) {
            if (r.num_fields() != 2) throw CommandError("Command POSITION SET need position X and Y as argument");
            w.x = static_cast<float>(c_atof(r[1]));
            w.y = static_cast<float>(c_atof(r[2]));
            return std::string();
        });
        op.emit = [](const W& w) -> std::optional<std::string> { return exact_float(w.x) + " " + exact_float(w.y); };
    }
    t.add("SIZE", "GET", 0x00695300, "", "answers \"width height\"", [](SceneEditor::Impl&, W& w, const Record&) { return f6(w.width) + " " + f6(w.height); });
    {
        auto& op = t.add("SIZE", "SET", 0x00695300, "<width> <height>", "width, height", [](SceneEditor::Impl&, W& w, const Record& r) {
            if (r.num_fields() != 2) throw CommandError("Command SIZE SET need width and height as argument");
            w.width = static_cast<float>(c_atof(r[1]));
            w.height = static_cast<float>(c_atof(r[2]));
            return std::string();
        });
        op.emit = [](const W& w) -> std::optional<std::string> { return exact_float(w.width) + " " + exact_float(w.height); };
    }
    t.add("INHERIT", "GET", 0x00695300, "", "1 or 0", [](SceneEditor::Impl&, W& w, const Record&) { return std::to_string(w.inherit); });
    {
        auto& op = t.add("INHERIT", "SET", 0x00695300, "0|1", "inherit = atoi != 0", [](SceneEditor::Impl&, W& w, const Record& r) {
            if (r.num_fields() != 1) throw CommandError("Command INHERIT SET need value as argument");
            w.inherit = c_atoi(r[1]) != 0 ? 1u : 0u;
            return std::string();
        });
        op.emit = [](const W& w) -> std::optional<std::string> { return std::to_string(w.inherit); };
    }
    // TRACK*ACTIVE / TRACK*OBJECT (WindowMask::command 00695300): ACTIVE SET stores atoi != 0 whatever the tracked container (the decompile has no gate); OBJECT GET answers
    // "<global location of the tracked container> <its name>" while the container exists, else an empty answer; OBJECT SET NONE clears container, id and the flag, a CONTAINER location
    // sets the container and the flag to 1 ("invalid location as parameter" for an unknown object, "need CONTAINER location as parameter" for another kind of object). The file keeps
    // the tracked container as its tree path (the control channel target form, e.g. "1/2/2/1/1"): that is what is stored.
    t.add("TRACK*ACTIVE", "GET", 0x00695300, "", "1 or 0", [](SceneEditor::Impl&, W& w, const Record&) { return std::string(w.track_container_active ? "1" : "0"); });
    {
        auto& op = t.add("TRACK*ACTIVE", "SET", 0x00695300, "0|1", "track_container_active = atoi != 0", [](SceneEditor::Impl&, W& w, const Record& r) {
            w.track_container_active = Flag(c_atoi(r[0]) != 0);
            return std::string();
        });
        op.emit = [](const W& w) -> std::optional<std::string> { return std::string(w.track_container_active ? "1" : "0"); };
    }
    t.add("TRACK*OBJECT", "GET", 0x00695300, "", "\"<global location> <name>\" of the tracked container, empty without one", [](SceneEditor::Impl& m, W& w, const Record&) {
        if (!w.track_container) return std::string();
        EditNode* node = m.find_by_path(*w.track_container);
        if (!node) return std::string();  // the container is gone: OBJECTBASE::all.v[container_id] != container
        return "SCENE*" + m.location + "*TREE*#" + std::to_string(node->id) + " " + view(*node).name;
    });
    t.add("TRACK*OBJECT", "SET", 0x00695300, "NONE|<container location>", "NONE clears the tracked container and the flag; a container location tracks it and sets the flag", [](SceneEditor::Impl& m, W& w, const Record& r) {
        if (r[0] == "NONE") {
            w.track_container.reset();
            w.track_container_active = Flag(false);
            return std::string();
        }
        std::string text = r[0];
        const std::string prefix = "SCENE*" + m.location + "*TREE*";
        if (text.rfind(prefix, 0) == 0) text.erase(0, prefix.size());
        else if (text.rfind("SCENE*", 0) == 0) throw CommandError("invalid location as parameter");
        const Record parts = Record::split(text, '*');
        EditNode* node = parts.fields.empty() || parts.fields[0].empty() ? nullptr : m.find_by_path(parts.fields[0]);
        if (!node) throw CommandError("invalid location as parameter");
        if (parts.fields.size() != 1) throw CommandError("need CONTAINER location as parameter");
        // the tree path of the node
        std::string path;
        std::function<bool(const std::vector<EditNode>&, const std::string&)> search = [&](const std::vector<EditNode>& list, const std::string& base) {
            for (std::size_t i = 0; i < list.size(); ++i) {
                const std::string here = base + (base.empty() ? "" : "/") + std::to_string(i + 1);
                if (&list[i] == node) {
                    path = here;
                    return true;
                }
                if (search(list[i].children, here)) return true;
            }
            return false;
        };
        search(m.state.roots, "");
        if (path.empty()) throw CommandError("invalid location as parameter");
        w.track_container = path;
        w.track_container_active = Flag(true);
        return std::string();
    });
    // WindowMask::command 00695300: OBJECT_TYPE, POSITION, SIZE, INHERIT, TRACK, ANIMATION; anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "POSITION", "SIZE", "INHERIT", "TRACK", "ANIMATION"}, [](const std::string&) { return std::string("invalid command"); });
    return t;
}

// CACHE_SOURCE / CACHE_TARGET: LAYER SET n n n (bits 1..8)
Table<CacheLayerDoc> build_cache(const char* family, std::uint32_t addr) {
    using C = CacheLayerDoc;
    Table<C> t(family, addr);
    t.add("LAYER", "GET", addr, "", "the numbers of the set bits (1..8), each followed by a blank", [](SceneEditor::Impl&, C& c, const Record&) {
        if (c.layer == 0) return std::string(" ");
        std::string out;
        for (int i = 0; i < 8; ++i)
            if ((1u << i) & c.layer) out += std::to_string(i + 1) + " ";
        return out;
    });
    auto& op = t.add("LAYER", "SET", addr, "<n> <n> ...", "layer = OR of 1 << (n - 1) for n <= 8", [](SceneEditor::Impl&, C& c, const Record& r) {
        c.layer = 0;
        for (std::size_t j = 1; j <= r.num_fields(); ++j)
            if (c_atoi(r[j]) <= 8) c.layer |= 1u << (c_atoi(r[j]) - 1);
        return std::string();
    });
    op.emit = [](const C& c) -> std::optional<std::string> {
        if (c.layer & ~0xFFu) return std::nullopt;
        std::string out;
        for (int i = 0; i < 8; ++i)
            if ((1u << i) & c.layer) out += (out.empty() ? "" : " ") + std::to_string(i + 1);
        return out.empty() ? std::optional<std::string>(" ") : std::optional<std::string>(out);
    };
    // CACHE_SOURCE::command 0053F340 / CACHE_TARGET::command 0053F960: OBJECT_TYPE, LAYER; anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "LAYER"}, [](const std::string&) { return std::string("invalid command"); });
    return t;
}

}  // namespace

const Table<AlphaDoc>& alpha_table() { static const Table<AlphaDoc> t = build_alpha(); return t; }
const Table<KeyDoc>& key_table() { static const Table<KeyDoc> t = build_key(); return t; }
const Table<ExpertDoc>& expert_table() { static const Table<ExpertDoc> t = build_expert(); return t; }
const Table<WindowMaskDoc>& window_mask_table() { static const Table<WindowMaskDoc> t = build_window_mask(); return t; }
const Table<CacheLayerDoc>& cache_source_table() { static const Table<CacheLayerDoc> t = build_cache("MASK_SOURCE", 0x0053F340); return t; }
const Table<CacheLayerDoc>& cache_target_table() { static const Table<CacheLayerDoc> t = build_cache("MASK_TARGET", 0x0053F960); return t; }

}  // namespace videlicet::scene_edit
