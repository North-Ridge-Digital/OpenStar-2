// The data strings of the Stage editor: AN_STAGE::command 0045D8F0 GET_DIRECTOR_DATA / GET_OBJECT_DATA / GET_OBJECT_CHILD_DATA and the add_object_data_to_string /
// add_object_children_to_string virtuals of the AN_* classes they call (AN_DIRECTOR 00436A30 / 00436B50, AN_ACTION 0040F300, AN_CONTAINER 004310B0 / 004312E0,
// AN_TRANSFORMATION 00466430 / 00466480, AN_POSITION 004565E0 ..., AN_CAMERA 00413BF0 / 00413E00, AN_LIGHT 004534A0 / 004536B0, AN_SOUND_CHANNEL 0045B750 / 0045B910,
// AN_CGP_CLIP_CHANNEL 004152D0 / 00415490, AN_TARGA3200_CHANNEL 00461BC0 / 00461DC0 ...), the system numbers they print and the stage commands that need them.
// docs/ARTIST_ANIMATION.md "Stage data commands" has the format and the evidence.
#include "stage_data.hpp"

#include "anim_ops.hpp"
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <unordered_map>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

constexpr double kMaxTime = 999999999999.99;                           // AN_BASE::ANIMATION_MAX_TIME 008720E8
constexpr double kOldStyleEnd = static_cast<double>(0.03f);            // AN_ACTION::offset_for_get_animation_end_old_style 00871E4C
constexpr double kKeyTolerance = static_cast<double>(0.0099999998f);   // the float literal of Add_segment_list / add_channel_to_keyframe_list

}  // namespace

// ---- run time state ---------------------------------------------------------------------------------------------------------------------

struct StageRuntime {
    // System numbers (`#n`) of the objects the data strings name. The engine's numbers are global and live as long as the object; the document has none for directors,
    // channels and keys, so they are handed out here, the first time an object is printed, from a range above every container number. An object is identified by the
    // location that addresses it (`#<container>*ANIMATION*TRANSFORMATION*POSITION*POSITION`, `SCENE*<scene>*STAGE*DIRECTOR*<name>*EVENT` ...); a key by its channel and its time.
    struct Entry {
        bool is_key = false;
        std::string location;  // the object, or the channel of the key
        float time = 0;        // the key's time when it was last printed
    };
    std::uint32_t next = 0;
    std::map<std::uint32_t, Entry> by_number;
    std::unordered_map<std::string, std::uint32_t> by_location;
    std::unordered_map<std::string, std::vector<std::pair<float, std::uint32_t>>> keys;  // per channel location: (time, number) in key order
    std::unordered_map<std::string, bool> open;  // AN_BASE::open (byte +56), default true; keyed by location
    // AN_STAGE::found_keyframes_iter, found_keyframe_pointer and the scene's selected keyframe (SCENE+0x57BC `parent[351].system_number`, -1 = none)
    std::vector<std::pair<std::string, std::uint32_t>> found;  // (channel location, key number)
    int found_pointer = 0;
    std::int64_t selected_key = -1;
    bool convert_stops_to_pauses = false;  // AN_STAGE::convert_stops_to_pauses / stop_to_pause_time: run time members (AN_STAGE::Save writes only duration and its flag)
    float stop_to_pause_time = 1.0f;  // AN_STAGE::AN_STAGE 00646640
    std::vector<std::string> engine_commands;  // what command_cb was handed (AN_STAGE::select_found_keyframe -> `EDITOR*1 EDIT_KEYFRAME ...`)

    std::uint32_t number_for(const std::string& location) {
        const auto it = by_location.find(location);
        if (it != by_location.end()) return it->second;
        const std::uint32_t n = next++;
        by_location.emplace(location, n);
        Entry e;
        e.location = location;
        by_number.emplace(n, std::move(e));
        return n;
    }
};

std::pair<bool, double> stage_stop_conversion(const SceneEditor::Impl& m) {
    if (!m.stage_rt) return {false, 1.0};
    return {m.stage_rt->convert_stops_to_pauses, static_cast<double>(m.stage_rt->stop_to_pause_time)};
}

StageRuntime& stage_runtime(SceneEditor::Impl& m) {
    if (!m.stage_rt) {
        m.stage_rt = std::make_shared<StageRuntime>();
        m.stage_rt->next = m.state.next_id + 500000u;  // above every container number this editor will hand out
    }
    return *m.stage_rt;
}

namespace {

// ---- times: Get_animation_start / Get_animation_end of the AN_* classes ----------------------------------------------------------------

struct Span {
    double start = kMaxTime, end = 0.0;
};
void join(Span& a, const Span& b) {
    if (a.start > b.start) a.start = b.start;
    if (b.end > a.end) a.end = b.end;
}

// AN_CHANNEL_BASE::Get_animation_start 00417320 (fewer than two keys: none), AN_CHANNEL_EVENT 0041D1A0 / AN_CHANNEL_ACTION 00416C10 (the first key), AN_CHANNEL_SOUND 0042CEA0 and the
// clip channels (the first key, not below 0)
double channel_start(const AnimChannel& c) {
    switch (c.kind) {
        case ChannelKind::Event:
        case ChannelKind::Action: return c.keys.empty() ? kMaxTime : static_cast<double>(c.keys.front().time);
        case ChannelKind::Sound:
        case ChannelKind::CgpClip:
        case ChannelKind::Device:
        case ChannelKind::Targa: {
            if (c.keys.empty()) return kMaxTime;
            const double t = static_cast<double>(c.keys.front().time);
            return t < 0.0 ? 0.0 : t;
        }
        default: return c.keys.size() < 2 ? kMaxTime : static_cast<double>(c.keys.front().time);
    }
}
Span channel_span(const AnimChannel& c) { return {channel_start(c), c.end()}; }

// groups: the min / max of the channels (AN_TEXTURE 00463E10 / 00463FE0 ...); AN_MATERIAL 00454E40 / 00454F70 count ambient, specular, emission and shininess only for a lit material
Span group_span(const AnimGroup& g, bool lit = true) {
    Span s;
    for (std::size_t i = 0; i < g.channels.size(); ++i) {
        if (g.kind == GroupKind::Material && !lit && i != 1 && i != 4) continue;
        join(s, channel_span(g.channels[i]));
    }
    return s;
}
Span group_span(const std::optional<AnimGroup>& g, bool lit = true) { return g ? group_span(*g, lit) : Span{}; }
Span named_span(const NamedChannels& n) {
    Span s;
    for (const auto& c : n.channels) join(s, channel_span(c.channel));
    return s;
}

// AN_TRANSFORMATION::Get_animation_start 00466050 / end 00466110
Span transformation_span(const TransformationDoc& t) {
    Span s;
    join(s, group_span(t.position.animation));
    join(s, group_span(t.rotation.animation));
    join(s, group_span(t.scaling.animation));
    return s;
}

const GeometryDoc* plugin_geometry(const ContainerDoc& c) {
    if (!c.geometry || !std::holds_alternative<GeometryDoc>(c.geometry->object)) return nullptr;
    const auto& g = std::get<GeometryDoc>(c.geometry->object);
    if (!std::holds_alternative<GeomPlugin>(g.data) || !g.animation || !g.animation->plugin) return nullptr;
    return &g;
}
const MaterialDoc* inline_material(const ContainerDoc& c) { return std::get_if<MaterialDoc>(&c.material); }

// the parts of an AN_CONTAINER (its Get_animation_start 00430310 / end 00430670 min / max them), without the container's own offsets
Span container_parts_span(const ContainerDoc& c) {
    Span s;
    join(s, transformation_span(c.transformation));
    if (const GeometryDoc* g = plugin_geometry(c)) join(s, named_span(*g->animation->plugin));
    if (c.texture) join(s, group_span(c.texture->object.animation));
    if (const MaterialDoc* m = inline_material(c)) join(s, group_span(m->animation, static_cast<bool>(m->enlighted)));
    if (c.key) join(s, group_span(c.key->object.animation));
    if (c.alpha) join(s, group_span(c.alpha->object.animation));
    if (c.expert) join(s, group_span(c.expert->object.animation));
    if (c.window_mask) join(s, group_span(c.window_mask->object.animation));
    if (c.shader && c.shader->object.plugin && c.shader->object.plugin->animation) join(s, named_span(*c.shader->object.plugin->animation));
    if (c.function)
        for (const auto& p : c.function->plugins)
            if (p.animation) join(s, named_span(*p.animation));
    if (c.animation) join(s, channel_span(c.animation->active));
    return s;
}

// AN_CONTAINER::Get_animation_start / Get_animation_end: the container's offset and its director's offset are added unless there is nothing
Span container_span(const ContainerDoc& c, double director_offset) {
    Span s = container_parts_span(c);
    const double offset = c.animation ? static_cast<double>(c.animation->offset) : 0.0;
    if (s.start != kMaxTime) s.start = director_offset + offset + s.start;
    if (s.end != 0.0) s.end = director_offset + offset + s.end;
    return s;
}

// camera, light: the channels' min / max, shifted by the director's offset (AN_CAMERA 00413420 / 00413660, AN_LIGHT 00452EB0 / 00453070)
Span object_span(const std::optional<AnimGroup>& g, double director_offset) {
    Span s = group_span(g);
    if (s.start != kMaxTime) s.start += director_offset;
    if (s.end != 0.0) s.end += director_offset;
    return s;
}
// AN_SOUND_CHANNEL 0045B4E0 / 0045B5C0
Span sound_span(const SoundChannelDoc::Animation& a, double director_offset) {
    Span s;
    join(s, channel_span(a.events));
    join(s, channel_span(a.balance));
    join(s, channel_span(a.volume));
    if (s.start != kMaxTime) s.start += director_offset;
    if (s.end != 0.0) s.end += director_offset;
    return s;
}
// AN_CGP_CLIP_CHANNEL 004151A0 / 00415220
Span cgp_span(const CgpClipChannelDoc::Animation& a, double director_offset) {
    Span s = channel_span(a.events);
    if (s.start != kMaxTime) s.start += director_offset;
    if (s.end <= 0.0) s.end = 0.0;
    else s.end += director_offset;
    return s;
}
// AN_TARGA3200_CHANNEL 004614D0 / 00461740
Span targa_span(const TargaChannelDoc::Animation& a, double director_offset) {
    Span s;
    if (a.events) join(s, channel_span(*a.events));
    for (const auto& c : a.floats) join(s, channel_span(c));
    if (s.start != kMaxTime) s.start += director_offset;
    if (s.end != 0.0) s.end += director_offset;
    return s;
}

// ---- the members of a director -----------------------------------------------------------------------------------------------------------

struct Member {
    enum Kind { Action, Device, Targa, Cgp, Sound, Camera, Light, Actor } kind = Action;
    const ActionDoc* action = nullptr;
    const DeviceDoc* device = nullptr;
    const EditNode* node = nullptr;
    std::size_t index = 0;
};

void collect_actors(const std::vector<EditNode>& nodes, const std::string& director, std::vector<Member>& out) {
    for (const auto& n : nodes) {
        const ContainerDoc& c = view(n);
        if (c.animation && c.director && *c.director == director) {
            Member m;
            m.kind = Member::Actor;
            m.node = &n;
            out.push_back(m);
        }
        collect_actors(n.children, director, out);
    }
}

// in the order AN_DIRECTOR::add_object_children_to_string 00436B50 prints them: actions, devices, Targa3200, CGP clips, sound, cameras, lights, containers
std::vector<Member> members_of(SceneEditor::Impl& m, const DirectorDoc& d) {
    std::vector<Member> out;
    for (const auto& a : d.actions) {
        Member x;
        x.kind = Member::Action;
        x.action = &a;
        out.push_back(x);
    }
    for (const auto& dev : m.state.scene.stage.devices) {
        if (!dev.director || *dev.director != d.name) continue;
        Member x;
        x.kind = Member::Device;
        x.device = &dev;
        out.push_back(x);
    }
    const SceneDoc& s = m.state.scene;
    if (s.targa)
        for (std::size_t i = 0; i < s.targa->channels.size(); ++i) {
            const auto& a = s.targa->channels[i].animation;
            if (a && a->director == d.name) {
                Member x;
                x.kind = Member::Targa;
                x.index = i;
                out.push_back(x);
            }
        }
    if (s.cgp)
        for (std::size_t i = 0; i < s.cgp->channels.size(); ++i) {
            const auto& c = s.cgp->channels[i];
            if (c.animation && c.director && *c.director == d.name) {
                Member x;
                x.kind = Member::Cgp;
                x.index = i;
                out.push_back(x);
            }
        }
    for (std::size_t i = 0; i < s.sound.channels.size(); ++i) {
        const auto& c = s.sound.channels[i];
        if (c.animation && c.director && *c.director == d.name) {
            Member x;
            x.kind = Member::Sound;
            x.index = i;
            out.push_back(x);
        }
    }
    for (std::size_t i = 0; i < s.cameras.size(); ++i)
        if (s.cameras[i].animation && s.cameras[i].director && *s.cameras[i].director == d.name) {
            Member x;
            x.kind = Member::Camera;
            x.index = i;
            out.push_back(x);
        }
    for (std::size_t i = 0; i < s.lights.size(); ++i)
        if (s.lights[i].animation && s.lights[i].director && *s.lights[i].director == d.name) {
            Member x;
            x.kind = Member::Light;
            x.index = i;
            out.push_back(x);
        }
    collect_actors(m.state.roots, d.name, out);
    return out;
}

const DirectorDoc* find_director_const(const SceneDoc& s, const std::string& name) {
    for (const auto& d : s.stage.directors)
        if (d.name == name) return &d;
    return nullptr;
}
double offset_of(const SceneDoc& s, const std::optional<std::string>& director) {
    if (!director) return 0.0;
    const DirectorDoc* d = find_director_const(s, *director);
    return d ? static_cast<double>(d->offset) : 0.0;
}
double offset_of(const SceneDoc& s, const std::string& director) {
    const DirectorDoc* d = find_director_const(s, director);
    return d ? static_cast<double>(d->offset) : 0.0;
}

// ---- the emitter ---------------------------------------------------------------------------------------------------------------------------

std::string num_text(std::uint32_t n) { return std::to_string(n); }
std::string int_text(long long n) { return std::to_string(n); }

// the value two keys compare on (AN_KEY_FLOAT::operator== 0041FB10 and siblings -> value_is_equal 0041F940 005CB9E0 005CBB40 005CBA90 005CB7A0; int and flag keys compare the ints)
bool values_equal(ChannelKind kind, const AnimKey& a, const AnimKey& b) {
    const auto close = [](float x, float y) { return std::fabs(static_cast<double>(static_cast<float>(x - y))) <= 0.00099; };
    switch (kind) {
        case ChannelKind::Float: return close(a.value[0], b.value[0]);
        case ChannelKind::Int:
        case ChannelKind::Flag: return static_cast<int>(a.value[0]) == static_cast<int>(b.value[0]);
        case ChannelKind::Pos: return close(a.value[0], b.value[0]) && close(a.value[1], b.value[1]) && close(a.value[2], b.value[2]);
        case ChannelKind::Rotate: return close(a.rotation.x, b.rotation.x) && close(a.rotation.y, b.rotation.y) && close(a.rotation.z, b.rotation.z);
        case ChannelKind::Scale: return close(a.scale.x, b.scale.x) && close(a.scale.y, b.scale.y) && close(a.scale.z, b.scale.z);
        case ChannelKind::Color: return a.value == b.value;
        default: return false;
    }
}

// AN_SEGMENT_LIST::Create_segment_from_channel 004581F0: the runs of keys whose value changes (a key equal to its predecessor starts a new run; runs of zero length go)
std::vector<std::pair<float, float>> channel_segments(const AnimChannel& ch) {
    std::vector<std::pair<float, float>> segs;
    if (ch.keys.size() < 2) return segs;
    for (std::size_t i = 0; i < ch.keys.size(); ++i) {
        const AnimKey& prev = ch.keys[i == 0 ? 0 : i - 1];
        const AnimKey& cur = ch.keys[i];
        if (values_equal(ch.kind, prev, cur) || segs.empty()) segs.push_back({static_cast<float>(cur.time), static_cast<float>(cur.time)});
        segs.back().second = static_cast<float>(cur.time);
    }
    std::vector<std::pair<float, float>> out;
    for (const auto& s : segs)
        if (s.first != s.second) out.push_back(s);
    return out;
}

struct Data {
    SceneEditor::Impl& m;
    StageRuntime& rt;
    const SceneDoc& scene;
    bool new_style;
    std::string out;
    std::string scene_loc;

    explicit Data(SceneEditor::Impl& impl) : m(impl), rt(stage_runtime(impl)), scene(impl.state.scene), new_style(impl.state.scene.animation_style_new != 0), scene_loc("SCENE*" + impl.location) {}

    // ---- numbers and flags
    std::uint32_t number(const std::string& location) { return rt.number_for(location); }
    bool is_open(const std::string& location) const {
        const auto it = rt.open.find(location);
        return it == rt.open.end() ? true : it->second;
    }
    std::string open_text(const std::string& location) const { return is_open(location) ? "1" : "0"; }

    // ---- AN_SEGMENT_LIST::Add_segment_to_string 00458760: "{" + "%f %f " per segment + "} "
    void segments(const AnimChannel& ch) {
        out += "{";
        for (const auto& s : channel_segments(ch)) out += format_float(static_cast<double>(s.first)) + " " + format_float(static_cast<double>(s.second)) + " ";
        out += "} ";
    }
    // the numbers of the keys of a channel, in key order. The engine's key object keeps its system number when its time changes (the Stage editor moves a key with a series of
    // `#key*TIME MOVE` commands while the mouse is dragged), so a key keeps its number while its time is unchanged, and a key whose time changed takes over the number of a key
    // that disappeared from the list: the keys that no longer have a partner in the list are paired with the new times that have none, in key order (a single moved key, also past
    // a neighbour, and a moved group, which keeps its order, are paired exactly); only keys without a partner at all get a new number.
    std::vector<std::uint32_t> key_numbers(const std::string& channel_location, const AnimChannel& ch) {
        auto& known = rt.keys[channel_location];
        std::vector<bool> used(known.size(), false);
        std::vector<std::size_t> match(ch.keys.size(), known.size());  // index into `known`, known.size() = none yet
        for (std::size_t j = 0; j < ch.keys.size(); ++j)
            for (std::size_t i = 0; i < known.size(); ++i)
                if (!used[i] && known[i].first == ch.keys[j].time) {
                    used[i] = true;
                    match[j] = i;
                    break;
                }
        std::vector<std::size_t> free_old;
        for (std::size_t i = 0; i < known.size(); ++i)
            if (!used[i]) free_old.push_back(i);
        std::size_t next_old = 0;
        std::vector<std::pair<float, std::uint32_t>> now;
        for (std::size_t j = 0; j < ch.keys.size(); ++j) {
            const auto& k = ch.keys[j];
            std::uint32_t n;
            if (match[j] < known.size()) {
                n = known[match[j]].second;
            } else if (next_old < free_old.size()) {
                n = known[free_old[next_old++]].second;  // the key with a new time keeps its number
                rt.by_number[n].time = k.time;
            } else {
                n = rt.next++;
                StageRuntime::Entry e;
                e.is_key = true;
                e.location = channel_location;
                e.time = k.time;
                rt.by_number.emplace(n, std::move(e));
            }
            now.emplace_back(k.time, n);
        }
        known = now;
        std::vector<std::uint32_t> out_numbers;
        for (const auto& p : now) out_numbers.push_back(p.second);
        return out_numbers;
    }
    // AN_CHANNEL_BASE::add_keyframe_times_to_string 004175D0: "{" + "%d %f " per key + "} "
    void keyframe_times(const std::string& location, const AnimChannel& ch) {
        const auto numbers = key_numbers(location, ch);
        out += "{";
        for (std::size_t i = 0; i < ch.keys.size(); ++i) out += int_text(numbers[i]) + " " + format_float(static_cast<double>(ch.keys[i].time)) + " ";
        out += "} ";
    }
    // AN_CHANNEL_BASE::add_object_data_to_string 00418AA0
    void channel_object(const std::string& location, const AnimChannel& ch) {
        out += " #" + num_text(number(location)) + " ";
        segments(ch);
        keyframe_times(location, ch);
        out += " {" + int_text(ch.swing.byte) + " " + int_text(ch.loop.byte) + " " + int_text(static_cast<int>(ch.loop_counter)) + " } ";
    }
    // "#%d {%f %f } " / "#%d { } " (the form of the event channels in the Action, Sound ... lines)
    void event_span(const std::string& location, const AnimChannel& ch, const char* empty_text) {
        const double s = channel_start(ch), e = ch.end();
        if (e == 0.0) out += "#" + num_text(number(location)) + " " + empty_text + " ";
        else out += "#" + num_text(number(location)) + " {" + format_float(s) + " " + format_float(e) + " } ";
    }

    // Build_key_data of the event-like channels
    //  director events (AN_CHANNEL_EVENT 0041CFA0, parent type AN_DIRECTOR): "%d %f %d "; AN_CHANNEL_ACTION 00416590: "%d %f %d %d " (mode, direction)
    void event_keys(const std::string& location, const AnimChannel& ch, bool director_style) {
        const auto numbers = key_numbers(location, ch);
        out += "{";
        for (std::size_t i = 0; i < ch.keys.size(); ++i) {
            const AnimKey& k = ch.keys[i];
            out += int_text(numbers[i]) + " " + format_float(static_cast<double>(k.time)) + " " + int_text(static_cast<int>(k.value[0])) + " ";
            if (!director_style) out += int_text(static_cast<int>(k.direction)) + " ";
        }
        out += "} ";
    }
    void action_keys(const std::string& location, const AnimChannel& ch) {
        const auto numbers = key_numbers(location, ch);
        out += "{";
        for (std::size_t i = 0; i < ch.keys.size(); ++i) {
            const AnimKey& k = ch.keys[i];
            out += int_text(numbers[i]) + " " + format_float(static_cast<double>(k.time)) + " " + int_text(static_cast<int>(k.mode)) + " " + int_text(static_cast<int>(k.direction)) + " ";
        }
        out += "} ";
    }
    // AN_CHANNEL_SOUND 0042C820 ("{clip} {wave data} "), CGP_CLIP 00419270 / TARGA3200 0042D850 ("{clip} "), DEVICE 0041BC60 ("clip "): "%d %f %f %f " then the clip
    enum class Clip { Sound, Cgp, Targa, Device };
    void clip_keys(const std::string& location, const AnimChannel& ch, Clip kind) {
        const auto numbers = key_numbers(location, ch);
        out += "{";
        for (std::size_t i = 0; i < ch.keys.size(); ++i) {
            const AnimKey& k = ch.keys[i];
            out += int_text(numbers[i]) + " " + format_float(static_cast<double>(k.time)) + " " + format_float(static_cast<double>(k.timecode_start)) + " " +
                   format_float(static_cast<double>(k.timecode_end)) + " ";
            if (k.clipname.empty()) {
                out += kind == Clip::Sound ? "{} {} " : kind == Clip::Device ? "{} " : "{} ";
            } else if (kind == Clip::Sound) {
                // VIZSoundGetWaveData would append the wave form of the clip here; the document layer has no audio files, which is the engine's own result when the data
                // cannot be read (sampleDataBegin stays null): "{clip} {} "
                out += "{" + k.clipname + "} {} ";
            } else if (kind == Clip::Device) {
                out += k.clipname + " ";
            } else {
                out += "{" + k.clipname + "} ";
            }
        }
        out += "} ";
    }

    // ---- groups and channels
    // "{ <WORD> <header><label>" + channel object + " } " with the label text as the engine writes it ("/1 -1 {Position X} ")
    void channel_line(const char* word, const std::string& header, const std::string& label, const std::string& location, const AnimChannel& ch) {
        out += std::string("{ ") + word + " " + header + label;
        channel_object(location, ch);
        out += " } ";
    }
    // the same for a channel whose group gates it on Get_animation_end() != 0
    void gated_line(const char* word, const std::string& header, const std::string& label, const std::string& location, const AnimChannel& ch) {
        if (ch.end() != 0.0) channel_line(word, header, label, location, ch);
    }
    static const char* channel_word(ChannelKind k) {
        switch (k) {
            case ChannelKind::Color: return "COLOR";
            case ChannelKind::Flag: return "FLAG";
            case ChannelKind::Float: return "FLOAT";
            case ChannelKind::Int: return "INT";
            case ChannelKind::Pos: return "POSITION";
            default: return "UNKNOWN";
        }
    }
    // "{ GROUP <header> <open> <title> #<n> {<start> <end> } {} 1 } " (AN_TEXTURE::add_object_data_to_string 004644D0 and siblings), only for a group that has a length
    void group_data(const std::string& header, const std::string& location, const std::string& title, const Span& span) {
        if (!(span.end > 0.0)) return;
        out += "{ GROUP " + header + " " + open_text(location) + " " + title;
        out += " #" + num_text(number(location)) + " ";
        out += "{" + format_float(span.start) + " " + format_float(span.end) + " }";
        out += " {} 1 } ";
    }
    // a one channel group: AN_POSITION 004565E0 "{ POSITION h -1 Position", AN_ROTATION, AN_SCALING (end > 0), AN_ALPHA 00410370 "{ FLOAT h -1 Alpha" (end != 0)
    void single_channel_data(const char* word, const std::string& header, const char* label, const std::string& location, const AnimChannel& ch, bool above_zero) {
        const double e = ch.end();
        if (above_zero ? !(e > 0.0) : e == 0.0) return;
        out += std::string("{ ") + word + " " + header + " -1 " + label;
        channel_object(location, ch);
        out += " } ";
    }

    void texture_children(const std::string& header, const std::string& base, const TextureDoc& t, const AnimGroup& g) {
        static const char* names[] = {"POSITION_X", "POSITION_Y", "ROTATION_X", "ROTATION_Y", "ROTATION_Z", "SCALING_X", "SCALING_Y", "BLEND_VALUE", "EFFECT_TYPE", "EFFECT_VALUE"};
        static const char* labels[] = {"/1 -1 {Position X} ", "/2 -1 {Position Y} ", "/3 -1 {Rotation X} ", "/4 -1 {Rotation Y} ", "/5 -1 {Rotation Z} ",
                                       "/6 -1 {Scaling X} ",  "/7 -1 {Scaling Y} ",  "/8 -1 {Blend Value} ", "/9 -1 {Effect Type} ",  "/10 -1 {Effect Value} "};
        const std::uint32_t combine = t.image2 ? t.image2->combine : 0;  // TEXTURE+0x9C: the blend value channel is listed only for combine mode 1
        for (std::size_t i = 0; i < g.channels.size() && i < 10; ++i) {
            if (i == 7 && combine != 1) continue;
            gated_line(i == 8 ? "FLAG" : "FLOAT", header, labels[i], base + "*" + names[i], g.channels[i]);
        }
    }
    void expert_children(const std::string& header, const std::string& base, const AnimGroup& g) {
        // AN_EXPERT::add_object_children_to_string 0043FBE0, literally: the width channel is listed when the *wireframe* channel has a length (the engine tests the wrong member)
        // and the Backside, Twosided Lighting and Z-Buffer Draw channels carry the suffixes /2, /3, /3
        const AnimChannel& wireframe = g.channels.at(0);
        if (wireframe.end() != 0.0) channel_line("FLAG", header, "/1 -1 Wireframe ", base + "*WIREFRAME", wireframe);
        if (wireframe.end() != 0.0) channel_line("FLOAT", header, "/1 -1 {Wireframe Width} ", base + "*WIREFRAME_WIDTH", g.channels.at(1));
        gated_line("FLAG", header, "/2 -1 Backside ", base + "*BACKSIDE", g.channels.at(2));
        gated_line("FLAG", header, "/3 -1 {Twosided Lighting} ", base + "*TWOSIDED_LIGHTING", g.channels.at(3));
        gated_line("FLAG", header, "/3 -1 {Z-Buffer Draw} ", base + "*ZBUFFER_DRAW", g.channels.at(4));
    }
    void material_children(const std::string& header, const std::string& base, const MaterialDoc& mat, const AnimGroup& g) {
        // AN_MATERIAL::add_object_children_to_string 004554F0 (slots: ambient, diffuse, specular, emission, alpha, shininess)
        if (!mat.enlighted) {
            gated_line("COLOR", header, "/1 -1 Color ", base + "*DIFFUSE", g.channels.at(1));
            gated_line("FLOAT", header, "/2 -1 Alpha ", base + "*ALPHA", g.channels.at(4));
            return;
        }
        gated_line("COLOR", header, "/1 -1 Ambient ", base + "*AMBIENT", g.channels.at(0));
        gated_line("COLOR", header, "/2 -1 Diffuse ", base + "*DIFFUSE", g.channels.at(1));
        gated_line("COLOR", header, "/3 -1 Specular ", base + "*SPECULAR", g.channels.at(2));
        gated_line("COLOR", header, "/4 -1 Emission ", base + "*EMISSION", g.channels.at(3));
        gated_line("FLOAT", header, "/5 -1 Alpha ", base + "*ALPHA", g.channels.at(4));
        gated_line("FLOAT", header, "/6 -1 Shininess ", base + "*SHININESS", g.channels.at(5));
    }
    void key_children(const std::string& header, const std::string& base, const AnimGroup& g) {
        gated_line("FLAG", header, "/1 -1 {Use RGB} ", base + "*USE_RGB", g.channels.at(0));
        gated_line("FLAG", header, "/2 -1 {Use Key} ", base + "*USE_KEY", g.channels.at(1));
        gated_line("FLAG", header, "/3 -1 {Automatic Alpha} ", base + "*AUTOMATIC_ALPHA", g.channels.at(2));
        gated_line("FLOAT", header, "/4 -1 Alpha ", base + "*ALPHA", g.channels.at(3));
    }
    void window_mask_children(const std::string& header, const std::string& base, const AnimGroup& g) {
        gated_line("FLOAT", header, "/1 -1 Xpos ", base + "*XPOS", g.channels.at(0));
        gated_line("FLOAT", header, "/2 -1 Ypos ", base + "*YPOS", g.channels.at(1));
        gated_line("FLOAT", header, "/3 -1 Width ", base + "*WIDTH", g.channels.at(2));
        gated_line("FLOAT", header, "/4 -1 Height ", base + "*HEIGHT", g.channels.at(3));
    }

    // ---- plugin channels (AN_FUNC_PLUGIN 004403F0 / 00442660, AN_GEOM_PLUGIN 00444D40, AN_SHADER_PLUGIN 00459300 / 0045A610)
    struct PluginChannel {
        std::string name;
        ChannelKind kind = ChannelKind::Float;
        bool push_button = false;
        const AnimChannel* channel = nullptr;  // null: the plugin has the channel but the document keeps none (no key)
    };
    static std::vector<PluginChannel> plugin_channels(const PluginRecord& plugin, const NamedChannels* animation, bool with_push_buttons) {
        std::vector<PluginChannel> list;
        for (const auto& p : plugin.parameters) {
            PluginChannel c;
            c.name = p.name;
            switch (p.type) {  // AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 004422C0: one channel per animatable parameter
                case 1: c.kind = ChannelKind::Float; break;
                case 2: c.kind = ChannelKind::Int; break;
                case 3:
                case 5: c.kind = ChannelKind::Flag; break;
                case 4: c.kind = ChannelKind::Color; break;
                case 6:
                    if (!with_push_buttons) continue;
                    c.push_button = true;
                    break;
                default: continue;
            }
            if (animation)
                for (const auto& nc : animation->channels)
                    if (nc.name == p.name) c.channel = &nc.channel;
            list.push_back(std::move(c));
        }
        return list;
    }
    void plugin_children(const std::string& header, const std::string& base, const PluginRecord& plugin, const NamedChannels* animation, bool function_style) {
        const auto list = plugin_channels(plugin, animation, function_style);
        int index = 0;
        for (const auto& pc : list) {
            const std::string location = base + "*" + pc.name;
            const AnimChannel fallback = pc.push_button ? empty_channel(ChannelKind::Event) : empty_channel(pc.kind);
            const AnimChannel& ch = pc.channel ? *pc.channel : fallback;
            if (ch.end() > 0.0 || pc.push_button) {
                const std::string word = pc.push_button ? "PUSH_BUTTON" : channel_word(pc.kind);
                out += "{ " + word + " " + header + "/" + int_text(index) + " -1 ";
                if (function_style) out += "{" + pc.name + "} ";
                else out += pc.name;
                if (pc.push_button) {
                    out += "#" + num_text(number(location)) + " ";
                    segments(ch);
                    event_keys(location, ch, false);
                } else {
                    channel_object(location, ch);
                }
                out += " } ";
            }
            ++index;
        }
    }

    // ---- the parts of a container
    const PluginRecord* shader_record(const ContainerDoc& c) const { return c.shader && c.shader->object.plugin && c.shader->object.plugin->record ? &*c.shader->object.plugin->record : nullptr; }

    void transformation_children(const std::string& header, const std::string& base, const TransformationDoc& t) {
        // AN_TRANSFORMATION::add_object_children_to_string 00466480: position /0, rotation /1, scaling /2 (their own data; the three classes have no children)
        if (t.position.animation) {
            const AnimGroup& g = *t.position.animation;
            single_channel_data("POSITION", header + "/0", "Position", base + "*TRANSFORMATION*POSITION*POSITION", g.channels.at(0), true);
        }
        if (t.rotation.animation) {
            const AnimGroup& g = *t.rotation.animation;
            single_channel_data("ROTATION", header + "/1", "Rotation", base + "*TRANSFORMATION*ROTATION*ROTATION", g.channels.at(0), true);
        }
        if (t.scaling.animation) {
            const AnimGroup& g = *t.scaling.animation;
            single_channel_data("SCALING", header + "/2", "Scaling", base + "*TRANSFORMATION*SCALING*SCALING", g.channels.at(0), true);
        }
    }

    // AN_CONTAINER::add_object_data_to_string 004310B0
    void container_data(const std::string& header, const EditNode& node, const ContainerDoc& c) {
        const double dir_offset = offset_of(scene, c.director);
        const Span span = container_span(c, dir_offset);
        if (!(span.end > 0.0)) return;
        const std::string base = "#" + int_text(node.id) + "*ANIMATION";
        out += "{ CONTAINER " + header + " " + open_text(base) + " " + c.name;
        out += " #" + num_text(number(base)) + " ";
        out += "{" + format_float(span.start) + " " + format_float(span.end) + " }";
        out += " {} {" + format_float(dir_offset) + " " + format_float(static_cast<double>(c.animation->offset)) + " } #" + int_text(node.id) + " } ";
    }
    // AN_CONTAINER::add_object_children_to_string 004312E0
    void container_children(const std::string& header, const EditNode& node, const ContainerDoc& c) {
        const double dir_offset = offset_of(scene, c.director);
        if (!(container_span(c, dir_offset).end > 0.0)) return;
        const std::string base = "#" + int_text(node.id) + "*ANIMATION";
        transformation_children(header, base, c.transformation);
        if (const GeometryDoc* g = plugin_geometry(c)) {  // AN_GEOMETRY 00445F40 / 00446230 -> AN_GEOM_PLUGIN 00444D40, suffix /11
            const std::string h = header + "/11";
            const std::string loc = base + "*GEOMETRY";
            const auto& plugin = std::get<GeomPlugin>(g->data).plugin;
            const Span span = named_span(*g->animation->plugin);
            if (span.end > 0.0) {
                out += "{ GROUP " + h + " " + open_text(loc) + " " + (plugin ? plugin->name : std::string("invalid"));
                out += " #" + num_text(number(loc)) + " {" + format_float(span.start) + " " + format_float(span.end) + " } {} 1 } ";
            }
            if (plugin) plugin_children(h, loc, *plugin, &*g->animation->plugin, false);
        } else if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
            const auto& geo = std::get<GeometryDoc>(c.geometry->object);
            if (std::holds_alternative<std::monostate>(geo.data) && scene_save::animation_end(geo) > 0.0)
                throw Unreconstructed("the animation of an imported geometry (AN_GEOMETRY over a scene tree) in the stage data is not reconstructed");
        }
        if (const MaterialDoc* mat = inline_material(c); mat && mat->animation) {  // /12
            const std::string h = header + "/12", loc = base + "*MATERIAL";
            group_data(h, loc, "Material", group_span(mat->animation, static_cast<bool>(mat->enlighted)));
            material_children(h, loc, *mat, *mat->animation);
        }
        if (c.texture && c.texture->object.animation) {  // /13
            const std::string h = header + "/13", loc = base + "*TEXTURE";
            group_data(h, loc, "Texture", group_span(c.texture->object.animation));
            texture_children(h, loc, c.texture->object, *c.texture->object.animation);
        }
        if (c.shader && c.shader->object.plugin && c.shader->object.plugin->animation) {  // /14, AN_SHADER 00458F60 / 00459000 -> AN_SHADER_PLUGIN
            const std::string h = header + "/14", loc = base + "*SHADER";
            const PluginRecord* rec = shader_record(c);
            group_data(h, loc, rec ? rec->name : std::string("invalid"), named_span(*c.shader->object.plugin->animation));
            if (rec) plugin_children(h, loc, *rec, &*c.shader->object.plugin->animation, false);
        }
        if (c.alpha && c.alpha->object.animation) {  // /15
            single_channel_data("FLOAT", header + "/15", "Alpha", base + "*ALPHA*ALPHA", c.alpha->object.animation->channels.at(0), false);
        }
        if (c.key && c.key->object.animation) {  // /16
            const std::string h = header + "/16", loc = base + "*KEY";
            group_data(h, loc, "Key", group_span(c.key->object.animation));
            key_children(h, loc, *c.key->object.animation);
        }
        if (c.expert && c.expert->object.animation) {  // /17
            const std::string h = header + "/17", loc = base + "*EXPERT";
            group_data(h, loc, "Expert", group_span(c.expert->object.animation));
            expert_children(h, loc, *c.expert->object.animation);
        }
        if (c.window_mask && c.window_mask->object.animation) {  // /18
            const std::string h = header + "/18", loc = base + "*WINDOW_MASK";
            group_data(h, loc, "WindowMask", group_span(c.window_mask->object.animation));
            window_mask_children(h, loc, *c.window_mask->object.animation);
        }
        if (c.function) {  // AN_FUNCTION::add_object_children_to_string 004436D0: plugins that have a length, suffix /50, /51 ...
            int counter = 50;
            for (const auto& fp : c.function->plugins) {
                if (!fp.animation || !fp.plugin) continue;
                const Span span = named_span(*fp.animation);
                if (!(span.end > 0.0)) continue;
                const std::string h = header + "/" + int_text(counter), loc = base + "*FUNCTION*" + fp.plugin->name;
                group_data(h, loc, fp.plugin->name, span);  // AN_FUNC_PLUGIN::add_object_data_to_string 004403F0
                plugin_children(h, loc, *fp.plugin, &*fp.animation, true);
                ++counter;
            }
        }
        if (c.animation->active.end() > 0.0) {  // the Active channel: "{ FLAG <header>/999 -1 Active" + channel
            out += "{ FLAG " + header + "/999 -1 Active";
            channel_object(base + "*VISIBLE", c.animation->active);
            out += " } ";
        }
    }

    // ---- the other objects of a director
    // AN_ACTION::add_object_data_to_string 0040F300
    void action_data(const std::string& header, const std::string& director_location, const DirectorDoc& d, const ActionDoc& a) {
        const std::string loc = director_location + "*ACTION*" + a.name;
        out += "{ ACTION " + header + " -1 {" + a.name + "} ";
        event_span(loc, a.events, "{}");
        action_keys(loc, a.events);
        out += "{" + format_float(static_cast<double>(d.offset)) + " } #" + num_text(number(director_location)) + " } ";
    }
    // AN_CAMERA 00413BF0 / 00413E00
    void camera_data(const std::string& header, std::size_t index) {
        const CameraDoc& cam = scene.cameras[index];
        const std::string object = scene_loc + "*CAMERA" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        const double dir_offset = offset_of(scene, cam.director);
        const Span span = object_span(cam.animation, dir_offset);
        if (!(span.end > 0.0)) return;
        out += "{ CAMERA " + header + " " + open_text(loc) + " Camera" + int_text(static_cast<long long>(index) + 1);
        out += " #" + num_text(number(loc)) + " {" + format_float(span.start) + " " + format_float(span.end) + " }";
        out += " {} {" + format_float(dir_offset) + " } #" + num_text(number(object)) + " } ";
    }
    void camera_children(const std::string& header, std::size_t index) {
        const CameraDoc& cam = scene.cameras[index];
        const std::string loc = scene_loc + "*CAMERA" + int_text(static_cast<long long>(index) + 1) + "*ANIMATION";
        if (!(object_span(cam.animation, 0.0).end > 0.0)) return;
        // the save order of the slots is: position, pan, tilt, twist, zoom, focal plane near, range near, value near, plane far, range far, value far
        static const char* names[] = {"POSITION", "PAN", "TILT", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR", "FOCAL_RANGE_NEAR", "FOCAL_VALUE_NEAR", "FOCAL_PLANE_FAR", "FOCAL_RANGE_FAR", "FOCAL_VALUE_FAR"};
        struct Row {
            std::size_t slot;
            const char* word;
            const char* label;
        };
        static const Row rows[] = {{0, "POSITION", "/1 -1 Position "},        {1, "FLOAT", "/2 -1 Pan "},
                                   {2, "FLOAT", "/3 -1 Tilt "},                {3, "FLOAT", "/4 -1 Twist "},
                                   {4, "FLOAT", "/5 -1 Zoom "},                {5, "FLOAT", "/6 -1 {Focal Plane Near}"},
                                   {8, "FLOAT", "/7 -1 {Focal Plane Far}"},   {6, "FLOAT", "/8 -1 {Focal Range Near}"},
                                   {9, "FLOAT", "/9 -1 {Focal Range Far}"},   {7, "FLOAT", "/10 -1 {Focal Value Near}"},
                                   {10, "FLOAT", "/11 -1 {Focal Value Far}"}};
        for (const auto& r : rows) gated_line(r.word, header, r.label, loc + "*" + names[r.slot], cam.animation->channels.at(r.slot));
    }
    // AN_LIGHT 004534A0 / 004536B0
    void light_data(const std::string& header, std::size_t index) {
        const LightDoc& light = scene.lights[index];
        const std::string object = scene_loc + "*LIGHT" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        const double dir_offset = offset_of(scene, light.director);
        const Span span = object_span(light.animation, dir_offset);
        if (!(span.end > 0.0)) return;
        out += "{ LIGHT " + header + " " + open_text(loc) + " Light" + int_text(static_cast<long long>(index) + 1);
        out += " #" + num_text(number(loc)) + " {" + format_float(span.start) + " " + format_float(span.end) + " }";
        out += " {} {" + format_float(dir_offset) + " } #" + num_text(number(object)) + " } ";
    }
    void light_children(const std::string& header, std::size_t index) {
        const LightDoc& light = scene.lights[index];
        const std::string loc = scene_loc + "*LIGHT" + int_text(static_cast<long long>(index) + 1) + "*ANIMATION";
        const AnimGroup& g = *light.animation;  // slots: position, rotation, exponent, const, linear, quad, color, active
        gated_line("ACTIVE", header, "/1 -1 Active ", loc + "*ACTIVE", g.channels.at(7));
        gated_line("POSITION", header, "/2 -1 Position ", loc + "*POSITION", g.channels.at(0));
        gated_line("ROTATION", header, "/3 -1 Rotation ", loc + "*ROTATION", g.channels.at(1));
        gated_line("COLOR", header, "/4 -1 Color ", loc + "*COLOR", g.channels.at(6));
        if (light.type == 2) gated_line("EXPONENT", header, "/5 -1 Exponent ", loc + "*EXPONENT", g.channels.at(2));
        if (light.type != 3) {
            gated_line("CONST_ATTENUATION", header, "/6 -1 Const_Attenuation ", loc + "*CONST_ATTENUATION", g.channels.at(3));
            gated_line("LINEAR_ATTENUATION", header, "/7 -1 Linear ", loc + "*LINEAR_ATTENUATION", g.channels.at(4));
            gated_line("QUAD_ATTENUATION", header, "/8 -1 Quad_Attenuation ", loc + "*QUAD_ATTENUATION", g.channels.at(5));
        }
    }
    // AN_SOUND_CHANNEL 0045B750 / 0045B910
    void sound_data(const std::string& header, std::size_t index) {
        const SoundChannelDoc& ch = scene.sound.channels[index];
        const std::string object = scene_loc + "*AUDIO*CHANNEL*" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        out += "{ SOUND " + header + " " + open_text(loc) + " { Track " + int_text(static_cast<long long>(ch.animation->channel) + 1) + " } ";
        const Span span = sound_span(*ch.animation, offset_of(scene, ch.director));
        if (span.end == 0.0) out += "#" + num_text(number(loc)) + " { } ";
        else out += "#" + num_text(number(loc)) + " {" + format_float(span.start) + " " + format_float(span.end) + " } ";
        out += "{} { 0.0 } #" + num_text(number(object)) + " } ";
    }
    void sound_children(const std::string& header, std::size_t index) {
        const SoundChannelDoc& ch = scene.sound.channels[index];
        const std::string object = scene_loc + "*AUDIO*CHANNEL*" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        const SoundChannelDoc::Animation& a = *ch.animation;
        out += "{ SOUND_CHANNEL " + header + "/1 -1 {Clipname} ";
        event_span(loc + "*EVENT", a.events, "{ }");
        clip_keys(loc + "*EVENT", a.events, Clip::Sound);
        out += "{ 0.0 " + format_float(offset_of(scene, ch.director)) + " } #" + num_text(number(loc)) + " } ";
        gated_line("FLOAT", header, "/2 -1 {Volume} ", loc + "*VOLUME", a.volume);
        gated_line("FLOAT", header, "/3 -1 {Balance} ", loc + "*BALANCE", a.balance);
    }
    // AN_CGP_CLIP_CHANNEL 004152D0 / 00415490
    void cgp_data(const std::string& header, std::size_t index) {
        const CgpClipChannelDoc& ch = scene.cgp->channels[index];
        const std::string object = scene_loc + "*CGP_CLIP*CHANNEL*" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        out += "{ CGP_CLIP " + header + " " + open_text(loc) + " { CGP Clip Channel " + int_text(static_cast<long long>(ch.animation->channel) + 1) + " } ";
        const Span span = cgp_span(*ch.animation, offset_of(scene, ch.director));
        if (span.end == 0.0) out += "#" + num_text(number(loc)) + " { } ";
        else out += "#" + num_text(number(loc)) + " {" + format_float(span.start) + " " + format_float(span.end) + " } ";
        out += "{} { 0.0 } #" + num_text(number(object)) + " } ";
    }
    void cgp_children(const std::string& header, std::size_t index) {
        const CgpClipChannelDoc& ch = scene.cgp->channels[index];
        const std::string object = scene_loc + "*CGP_CLIP*CHANNEL*" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        out += "{ CGP_CLIP_CHANNEL " + header + "/1 -1 {Clipname} ";
        event_span(loc + "*EVENT", ch.animation->events, "{ }");
        clip_keys(loc + "*EVENT", ch.animation->events, Clip::Cgp);
        out += "{ 0.0 " + format_float(offset_of(scene, ch.director)) + " } #" + num_text(number(loc)) + " } ";
    }
    // AN_TARGA3200_CHANNEL 00461BC0 / 00461DC0
    void targa_data(const std::string& header, std::size_t index) {
        const TargaChannelDoc& ch = scene.targa->channels[index];
        const TargaChannelDoc::Animation& a = *ch.animation;
        const std::string object = scene_loc + "*TARGA3200*CHANNEL*" + int_text(static_cast<long long>(index) + 1), loc = object + "*ANIMATION";
        const double dir_offset = offset_of(scene, a.director);
        const Span span = targa_span(a, dir_offset);
        if (!(span.end > 0.0 || a.events)) return;
        out += "{ TARGA3200 " + header + " " + open_text(loc);
        static const char* names[] = {" { Input Channel 1 } ", " { Input Channel 2 } ", " { Input Channel 3 } ", " { Input Channel 4 } "};
        out += a.channel < 4 ? names[a.channel] : " { Input Channel Invalid } ";
        if (span.end == 0.0) out += "#" + num_text(number(loc)) + " { } ";
        else out += "#" + num_text(number(loc)) + " {" + format_float(span.start) + " " + format_float(span.end) + " } ";
        out += "{} { 0.0 } #" + num_text(number(object)) + " } ";
    }
    void targa_children(const std::string& header, std::size_t index) {
        const TargaChannelDoc& ch = scene.targa->channels[index];
        const TargaChannelDoc::Animation& a = *ch.animation;
        const std::string loc = scene_loc + "*TARGA3200*CHANNEL*" + int_text(static_cast<long long>(index) + 1) + "*ANIMATION";
        if (a.events) {
            out += "{ DEVICE_CHANNEL " + header + "/1 -1 {Clipname} ";
            event_span(loc + "*EVENT", *a.events, "{ }");
            clip_keys(loc + "*EVENT", *a.events, Clip::Targa);
            out += "{ 0.0 " + format_float(offset_of(scene, a.director)) + " } #" + num_text(number(loc)) + " } ";
        }
        // the floats in the save order pos_x, pos_y, size_x, size_y, crop left / right / top / bottom, audio, alpha, priority; the engine lists them as /3 .. /13
        struct Row {
            std::size_t slot;
            const char* label;
            const char* name;
        };
        static const Row rows[] = {{0, "/3 -1 {Position X} ", "POSITION_X"}, {1, "/4 -1 {Position Y} ", "POSITION_Y"},   {2, "/5 -1 {Size X} ", "SIZE_X"},
                                   {3, "/6 -1 {Size Y} ", "SIZE_Y"},         {4, "/7 -1 {Crop Left} ", "CROP_LEFT"},     {5, "/8 -1 {Crop Right} ", "CROP_RIGHT"},
                                   {6, "/9 -1 {Crop Top} ", "CROP_TOP"},     {7, "/10 -1 {Crop Bottom} ", "CROP_BOTTOM"}, {9, "/11 -1 {Alpha} ", "ALPHA"},
                                   {10, "/12 -1 {Priority} ", "PRIORITY"},   {8, "/13 -1 {Audio Volume} ", "AUDIO_VOLUME"}};
        for (const auto& r : rows) gated_line("FLOAT", header, r.label, loc + "*" + r.name, a.floats.at(r.slot));
    }

    // ---- a director
    Span member_span(const Member& mem, const DirectorDoc& d, bool for_end) const {
        const double off = static_cast<double>(d.offset);
        Span s;
        switch (mem.kind) {
            case Member::Action: {
                const Span ev = channel_span(mem.action->events);
                if (ev.start != kMaxTime) s.start = off + ev.start;
                s.end = off + kOldStyleEnd + ev.end;  // AN_ACTION::Get_animation_end 0040EC20 (the event end is never the "no key" maximum)
                if (for_end && new_style) s.end -= kOldStyleEnd;  // AN_DIRECTOR::get_end 00436530
                break;
            }
            case Member::Device: break;  // needs DEVICE_PLUGIN (not reconstructed)
            case Member::Targa: s = targa_span(*scene.targa->channels[mem.index].animation, off); break;
            case Member::Cgp: s = cgp_span(*scene.cgp->channels[mem.index].animation, off); break;
            case Member::Sound: s = sound_span(*scene.sound.channels[mem.index].animation, off); break;
            case Member::Camera: s = object_span(scene.cameras[mem.index].animation, off); break;
            case Member::Light: s = object_span(scene.lights[mem.index].animation, off); break;
            case Member::Actor: s = container_span(view(*mem.node), off); break;
        }
        return s;
    }
    // AN_DIRECTOR::get_start 004360A0 / get_end 00436530
    double start_of(const DirectorDoc& d) {
        double start = kMaxTime;
        for (const auto& mem : members_of(m, d)) start = std::min(start, member_span(mem, d, false).start);
        return start;
    }
    double end_of(const DirectorDoc& d) {
        double end = 0.0;
        for (const auto& mem : members_of(m, d)) {
            const double e = member_span(mem, d, true).end;
            if (e > end) end = e;
        }
        return end;
    }
    std::string director_location(const DirectorDoc& d) const { return scene_loc + "*STAGE*DIRECTOR*" + d.name; }

    // AN_DIRECTOR::add_object_data_to_string 00436A30
    void director_object_data(const DirectorDoc& d) {
        const std::string loc = director_location(d);
        const double s = start_of(d), e = end_of(d);
        if (e <= s) out += " #" + num_text(number(loc)) + " { } ";
        else out += " #" + num_text(number(loc)) + " {" + format_float(s) + " " + format_float(e) + " } ";
        event_keys(loc + "*EVENT", d.events, true);
        out += "{" + format_float(static_cast<double>(d.offset)) + " " + format_float(0.0) + " } ";  // the second number is the playback position (current_frame * refresh_rate): the stage is not played
    }
    // AN_DIRECTOR::add_object_children_to_string 00436B50
    void director_children(const std::string& header, const DirectorDoc& d) {
        const std::string loc = director_location(d);
        int index = 0;
        for (const auto& mem : members_of(m, d)) {
            const std::string h = header + "/" + int_text(index);
            switch (mem.kind) {
                case Member::Action:
                    action_data(h, loc, d, *mem.action);
                    ++index;
                    break;
                case Member::Device: throw Unreconstructed("AN_DEVICE data (needs DEVICE_PLUGIN::get_name and Get_Preroll of the loaded device plugin) in the stage data is not reconstructed");
                case Member::Targa: targa_data(h, mem.index); targa_children(h, mem.index); ++index; break;
                case Member::Cgp: cgp_data(h, mem.index); cgp_children(h, mem.index); ++index; break;
                case Member::Sound: sound_data(h, mem.index); sound_children(h, mem.index); ++index; break;
                case Member::Camera: camera_data(h, mem.index); camera_children(h, mem.index); ++index; break;
                case Member::Light: light_data(h, mem.index); light_children(h, mem.index); ++index; break;
                case Member::Actor: container_data(h, *mem.node, view(*mem.node)); container_children(h, *mem.node, view(*mem.node)); ++index; break;
            }
        }
    }
    // `<scene>*STAGE*ANIMATION GET_DIRECTOR_DATA` (AN_STAGE::command 0045D8F0)
    std::string director_data() {
        int index = 0;
        for (const auto& d : scene.stage.directors) {
            out += "{ DIRECTOR " + int_text(index);
            if (end_of(d) == 0.0) out += " -1 ";
            else out += " " + int_text(d.open.byte) + " ";
            out += d.name;
            director_object_data(d);
            out += "} ";
            director_children(int_text(index), d);
            ++index;
        }
        return out;
    }

    // ---- the channels of a member, in the order the class's search_all_keys visits them (AN_ACTION 0040EAD0, AN_SOUND_CHANNEL 0045B2C0, AN_CAMERA 00412E20,
    // AN_LIGHT 00452A10, AN_TARGA3200_CHANNEL 00460E60, AN_CGP_CLIP_CHANNEL 004150A0, AN_CONTAINER 0042F9F0 -> AN_TRANSFORMATION 00465D00: position, rotation, scaling only)
    void member_channels(const Member& mem, const DirectorDoc& d, const std::function<void(const std::string&, const AnimChannel&)>& fn) const {
        switch (mem.kind) {
            case Member::Action: fn(director_location(d) + "*ACTION*" + mem.action->name, mem.action->events); break;
            case Member::Device: break;
            case Member::Targa: {
                const auto& a = *scene.targa->channels[mem.index].animation;
                const std::string loc = scene_loc + "*TARGA3200*CHANNEL*" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
                static const char* names[] = {"POSITION_X", "POSITION_Y", "SIZE_X", "SIZE_Y", "CROP_LEFT", "CROP_RIGHT", "CROP_TOP", "CROP_BOTTOM", "AUDIO_VOLUME", "ALPHA", "PRIORITY"};
                if (a.events) fn(loc + "*EVENT", *a.events);
                for (std::size_t i : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 9u, 10u, 8u}) fn(loc + "*" + names[i], a.floats[i]);
                break;
            }
            case Member::Cgp:
                fn(scene_loc + "*CGP_CLIP*CHANNEL*" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION*EVENT", scene.cgp->channels[mem.index].animation->events);
                break;
            case Member::Sound: {
                const auto& a = *scene.sound.channels[mem.index].animation;
                const std::string loc = scene_loc + "*AUDIO*CHANNEL*" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
                fn(loc + "*EVENT", a.events);
                fn(loc + "*BALANCE", a.balance);
                fn(loc + "*VOLUME", a.volume);
                break;
            }
            case Member::Camera: {
                static const char* names[] = {"POSITION", "PAN", "TILT", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR", "FOCAL_RANGE_NEAR", "FOCAL_VALUE_NEAR", "FOCAL_PLANE_FAR", "FOCAL_RANGE_FAR", "FOCAL_VALUE_FAR"};
                const auto& g = *scene.cameras[mem.index].animation;
                const std::string loc = scene_loc + "*CAMERA" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
                for (std::size_t i = 0; i < g.channels.size() && i < 11; ++i) fn(loc + "*" + names[i], g.channels[i]);
                break;
            }
            case Member::Light: {
                static const char* names[] = {"POSITION", "ROTATION", "EXPONENT", "CONST_ATTENUATION", "LINEAR_ATTENUATION", "QUAD_ATTENUATION", "COLOR", "ACTIVE"};
                const auto& g = *scene.lights[mem.index].animation;
                const std::string loc = scene_loc + "*LIGHT" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
                for (std::size_t i = 0; i < g.channels.size() && i < 8; ++i) fn(loc + "*" + names[i], g.channels[i]);
                break;
            }
            case Member::Actor: {
                const ContainerDoc& c = view(*mem.node);
                const std::string base = "#" + int_text(mem.node->id) + "*ANIMATION*TRANSFORMATION*";
                if (c.transformation.position.animation) fn(base + "POSITION*POSITION", c.transformation.position.animation->channels.at(0));
                if (c.transformation.rotation.animation) fn(base + "ROTATION*ROTATION", c.transformation.rotation.animation->channels.at(0));
                if (c.transformation.scaling.animation) fn(base + "SCALING*SCALING", c.transformation.scaling.animation->channels.at(0));
                break;
            }
        }
    }
    // the location of the AN_* object of a member (its `open` flag and number)
    std::string member_location(const Member& mem, const DirectorDoc& d) const {
        switch (mem.kind) {
            case Member::Action: return director_location(d) + "*ACTION*" + mem.action->name;
            case Member::Device: return {};
            case Member::Targa: return scene_loc + "*TARGA3200*CHANNEL*" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
            case Member::Cgp: return scene_loc + "*CGP_CLIP*CHANNEL*" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
            case Member::Sound: return scene_loc + "*AUDIO*CHANNEL*" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
            case Member::Camera: return scene_loc + "*CAMERA" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
            case Member::Light: return scene_loc + "*LIGHT" + int_text(static_cast<long long>(mem.index) + 1) + "*ANIMATION";
            case Member::Actor: return "#" + int_text(mem.node->id) + "*ANIMATION";
        }
        return {};
    }
};

// ---- resolving the objects the stage commands name -----------------------------------------------------------------------------------------

EditNode* resolve_container_text(SceneEditor::Impl& m, std::string text) {  // root_get_object_for_location, containers only
    const std::string prefix = "SCENE*" + m.location + "*TREE*";
    if (text.rfind(prefix, 0) == 0) text.erase(0, prefix.size());
    if (text.empty()) return nullptr;
    return m.find_by_path(text);
}

struct Resolved {
    enum Kind { None, Container, Director, Action, Camera, Light, Sound, Cgp, Targa } kind = None;
    EditNode* node = nullptr;
    std::string director;      // Director, Action: the director's name
    std::string an_location;   // the AN_* object (its `open` flag): `#<id>*ANIMATION`, `...CAMERA2*ANIMATION` ...
    std::size_t index = 0;     // Camera, Light, Sound, Cgp, Targa: 0 based
};

bool digits_only(const std::string& s, std::size_t from) { return s.size() > from && s.find_first_not_of("0123456789", from) == std::string::npos; }

Resolved resolve_object(SceneEditor::Impl& m, const std::string& text, int depth = 0) {
    Resolved r;
    if (depth > 4) return r;
    std::string t = text;
    const std::string scene_prefix = "SCENE*" + m.location + "*";
    if (t.rfind(scene_prefix, 0) == 0) t.erase(0, scene_prefix.size());
    if (t.rfind("TREE*", 0) == 0) t.erase(0, 5);
    const std::size_t star = t.find('*');
    const std::string head = star == std::string::npos ? t : t.substr(0, star);
    const std::string rest = star == std::string::npos ? std::string() : t.substr(star + 1);
    const Record rest_fields = Record::split(rest, '*');
    const auto field = [&](std::size_t n) { return n < rest_fields.fields.size() ? rest_fields.fields[n] : std::string(); };
    if (!head.empty() && head[0] == '#') {
        if (EditNode* n = m.find_by_path(head)) {
            r.kind = Resolved::Container;
            r.node = n;
            r.an_location = "#" + std::to_string(n->id) + "*ANIMATION";
            return r;
        }
        StageRuntime& rt = stage_runtime(m);
        if (digits_only(head, 1)) {
            const auto it = rt.by_number.find(static_cast<std::uint32_t>(std::stoul(head.substr(1))));
            if (it != rt.by_number.end()) return resolve_object(m, it->second.location, depth + 1);
        }
        return r;
    }
    if (head == "STAGE" && field(0) == "DIRECTOR" && !field(1).empty()) {
        r.director = field(1);
        r.kind = field(2) == "ACTION" ? Resolved::Action : Resolved::Director;
        return r;
    }
    const auto numbered = [&](const char* word, Resolved::Kind kind, std::size_t count) -> bool {
        const std::size_t n = std::char_traits<char>::length(word);
        if (head.size() > n && head.compare(0, n, word) == 0 && digits_only(head, n)) {
            const std::size_t number = std::stoul(head.substr(n));
            if (number >= 1 && number <= count) {
                r.kind = kind;
                r.index = number - 1;
                r.an_location = scene_prefix + head + "*ANIMATION";
                return true;
            }
        }
        return false;
    };
    if (numbered("CAMERA", Resolved::Camera, 16) || numbered("LIGHT", Resolved::Light, 8)) return r;
    const auto channel_of = [&](const char* word, Resolved::Kind kind, std::size_t count) {
        if (head == word && field(0) == "CHANNEL" && digits_only(field(1), 0)) {
            const std::size_t number = std::stoul(field(1));
            if (number >= 1 && number <= count) {
                r.kind = kind;
                r.index = number - 1;
                r.an_location = scene_prefix + head + "*CHANNEL*" + field(1) + "*ANIMATION";
            }
        }
    };
    channel_of("AUDIO", Resolved::Sound, 16);
    channel_of("CGP_CLIP", Resolved::Cgp, 7);
    channel_of("TARGA3200", Resolved::Targa, 4);
    return r;
}

DirectorDoc* find_director_mut(SceneEditor::Impl& m, const std::string& name) {
    for (auto& d : m.state.scene.stage.directors)
        if (d.name == name) return &d;
    return nullptr;
}

// the director an object belongs to (empty: none)
std::string director_of(SceneEditor::Impl& m, const Resolved& r) {
    const SceneDoc& s = m.state.scene;
    switch (r.kind) {
        case Resolved::Container: return view(*r.node).director.value_or(std::string());
        case Resolved::Director:
        case Resolved::Action: return r.director;
        case Resolved::Camera: return s.cameras[r.index].director.value_or(std::string());
        case Resolved::Light: return s.lights[r.index].director.value_or(std::string());
        case Resolved::Sound: return s.sound.channels[r.index].director.value_or(std::string());
        case Resolved::Cgp: return s.cgp ? s.cgp->channels[r.index].director.value_or(std::string()) : std::string();
        case Resolved::Targa: return s.targa && s.targa->channels[r.index].animation ? s.targa->channels[r.index].animation->director : std::string();
        case Resolved::None: break;
    }
    return {};
}

// ---- the mutable walk over the channels of a director's members (AN_DIRECTOR::Scale_anim 00438190, the MOVE branch of AN_DIRECTOR::command) -----------------

void collect_actor_nodes(std::vector<EditNode>& nodes, const std::string& director, std::vector<EditNode*>& out) {
    for (auto& n : nodes) {
        const ContainerDoc& c = view(n);
        if (c.animation && c.director && *c.director == director) out.push_back(&n);
        collect_actor_nodes(n.children, director, out);
    }
}
void visit_container_channels(ContainerDoc& c, const std::function<void(AnimChannel&)>& fn) {
    const auto group = [&](std::optional<AnimGroup>& g) {
        if (g)
            for (auto& ch : g->channels) fn(ch);
    };
    const auto named = [&](std::optional<NamedChannels>& n) {
        if (n)
            for (auto& nc : n->channels) fn(nc.channel);
    };
    if (c.animation) fn(c.animation->active);
    group(c.transformation.position.animation);
    group(c.transformation.rotation.animation);
    group(c.transformation.scaling.animation);
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
        auto& g = std::get<GeometryDoc>(c.geometry->object);
        if (g.animation) named(g.animation->plugin);
    }
    if (c.texture) group(c.texture->object.animation);
    if (auto* mat = std::get_if<MaterialDoc>(&c.material)) group(mat->animation);
    if (c.key) group(c.key->object.animation);
    if (c.alpha) group(c.alpha->object.animation);
    if (c.expert) group(c.expert->object.animation);
    if (c.window_mask) group(c.window_mask->object.animation);
    if (c.shader && c.shader->object.plugin) named(c.shader->object.plugin->animation);
    if (c.function)
        for (auto& p : c.function->plugins) named(p.animation);
}
// every channel of the objects a director holds, except its own event channel; `container_offset` is the AN_CONTAINER offset for the channels of a container
void visit_member_channels(SceneEditor::Impl& m, const DirectorDoc& d, const std::function<void(AnimChannel&, const double* container_offset)>& fn) {
    SceneDoc& s = m.state.scene;
    for (auto& a : find_director_mut(m, d.name)->actions) fn(a.events, nullptr);
    if (s.targa)
        for (auto& ch : s.targa->channels)
            if (ch.animation && ch.animation->director == d.name) {
                if (ch.animation->events) fn(*ch.animation->events, nullptr);
                for (auto& f : ch.animation->floats) fn(f, nullptr);
            }
    if (s.cgp)
        for (auto& ch : s.cgp->channels)
            if (ch.animation && ch.director && *ch.director == d.name) fn(ch.animation->events, nullptr);
    for (auto& ch : s.sound.channels)
        if (ch.animation && ch.director && *ch.director == d.name) {
            fn(ch.animation->events, nullptr);
            fn(ch.animation->balance, nullptr);
            fn(ch.animation->volume, nullptr);
        }
    for (auto& cam : s.cameras)
        if (cam.animation && cam.director && *cam.director == d.name)
            for (auto& ch : cam.animation->channels) fn(ch, nullptr);
    for (auto& light : s.lights)
        if (light.animation && light.director && *light.director == d.name)
            for (auto& ch : light.animation->channels) fn(ch, nullptr);
    std::vector<EditNode*> actors;
    collect_actor_nodes(m.state.roots, d.name, actors);
    for (EditNode* n : actors) {
        ContainerDoc& c = edit(*n);
        const double offset = static_cast<double>(c.animation->offset);
        visit_container_channels(c, [&](AnimChannel& ch) { fn(ch, &offset); });
    }
}

// AN_DIRECTOR::Scale_anim 00438190: the director's own events take the times as they are, every object gets them as global times (+ `offset`) and takes its own offsets off again
// (AN_ACTION::Scale_keyframe 0040EB40, AN_CONTAINER::Scale_keyframe 0042FD80: the container's offset, then the director's; AN_CAMERA / AN_LIGHT / the clip channels: the director's)
void director_scale_anim(SceneEditor::Impl& m, DirectorDoc& d, double start, double end, double origin, double factor, double offset) {
    const double dir = static_cast<double>(d.offset);
    channel_scale_keys(d.events, start, end, origin, factor);
    visit_member_channels(m, d, [&](AnimChannel& ch, const double* container_offset) {
        double s = start + offset, e = end + offset, o = origin + offset;
        if (container_offset) {
            s -= *container_offset;
            e -= *container_offset;
            o -= *container_offset;
        }
        channel_scale_keys(ch, s - dir, e - dir, o - dir, factor);
    });
}
// the MOVE branch of AN_DIRECTOR::command: Move_key on the events, Move_keyframe(start + offset, end + offset, delta) on the members
void director_move_keys(SceneEditor::Impl& m, DirectorDoc& d, double start, double end, double delta) {
    const double dir = static_cast<double>(d.offset);
    channel_move_keys(d.events, start, end, delta);
    visit_member_channels(m, d, [&](AnimChannel& ch, const double* container_offset) {
        double s = start + dir, e = end + dir;
        if (container_offset) {
            s -= *container_offset;
            e -= *container_offset;
        }
        channel_move_keys(ch, s - dir, e - dir, delta);
    });
}

// AN_BASE::add_channel_to_keyframe_list 00410ED0: the key times (+ offset) of a channel with at least two keys, merged into the ascending list; times within 0.01 s are one entry
void merge_key_times(std::vector<double>& target, const AnimChannel& ch, double offset) {
    if (ch.keys.size() < 2) return;
    std::vector<double> result;
    std::size_t ti = 0, si = 0;
    while (ti < target.size() && si < ch.keys.size()) {
        const double t = target[ti], s = static_cast<double>(ch.keys[si].time) + offset;
        if (std::fabs(static_cast<double>(static_cast<float>(t)) - s) > kKeyTolerance) {
            if (t > s) {
                result.push_back(s);
                ++si;
            } else {
                result.push_back(t);
                ++ti;
            }
        } else {
            result.push_back(t);
            ++ti;
            ++si;
        }
    }
    for (; ti < target.size(); ++ti) result.push_back(target[ti]);
    for (; si < ch.keys.size(); ++si) result.push_back(static_cast<double>(ch.keys[si].time) + offset);
    target = std::move(result);
}
// AN_DIRECTOR::find_keyframe_time_left_to_time 0043B2E0: the last key time of the members (containers + their offset) that is not above `value`; 0 when there is none
double find_keyframe_time_left_to_time(SceneEditor::Impl& m, const DirectorDoc& d, double value) {
    std::vector<double> times;
    SceneDoc& s = m.state.scene;
    std::vector<EditNode*> actors;
    collect_actor_nodes(m.state.roots, d.name, actors);
    for (EditNode* n : actors) {
        ContainerDoc& c = edit(*n);
        const double offset = static_cast<double>(c.animation->offset);
        visit_container_channels(c, [&](AnimChannel& ch) { merge_key_times(times, ch, offset); });
    }
    if (s.targa)
        for (auto& ch : s.targa->channels)
            if (ch.animation && ch.animation->director == d.name) {
                if (ch.animation->events) merge_key_times(times, *ch.animation->events, 0.0);
                for (auto& f : ch.animation->floats) merge_key_times(times, f, 0.0);
            }
    if (s.cgp)
        for (auto& ch : s.cgp->channels)
            if (ch.animation && ch.director && *ch.director == d.name) merge_key_times(times, ch.animation->events, 0.0);
    for (auto& ch : s.sound.channels)
        if (ch.animation && ch.director && *ch.director == d.name) {
            merge_key_times(times, ch.animation->events, 0.0);
            merge_key_times(times, ch.animation->balance, 0.0);
            merge_key_times(times, ch.animation->volume, 0.0);
        }
    for (auto& cam : s.cameras)
        if (cam.animation && cam.director && *cam.director == d.name)
            for (auto& ch : cam.animation->channels) merge_key_times(times, ch, 0.0);
    for (auto& light : s.lights)
        if (light.animation && light.director && *light.director == d.name)
            for (auto& ch : light.animation->channels) merge_key_times(times, ch, 0.0);
    double left = 0.0;
    for (const double t : times) {
        if (t > value) break;
        left = t;
    }
    return left;
}

// ---- GET_OBJECT_DATA / GET_OBJECT_CHILD_DATA ------------------------------------------------------------------------------------------------

// SCENETREE::Get_animation_start / Get_animation_end 00659390 / 00659430 (+ the _loop functions): the container and everything below it
Span tree_span(const SceneDoc& scene, const EditNode& node) {
    Span s;
    const ContainerDoc& c = view(node);
    if (c.animation) s = container_span(c, offset_of(scene, c.director));
    for (const auto& child : node.children) join(s, tree_span(scene, child));
    return s;
}

// SCENETREE::add_container_with_animation_loop 006587D0: the containers below, depth first, each with an animation numbered /1, /2 ... under the header
void add_container_with_animation(Data& d, const std::string& header, const EditNode& node, int& counter) {
    for (const auto& child : node.children) {
        const ContainerDoc& c = view(child);
        if (c.animation) {
            const std::string h = header + "/" + std::to_string(++counter);
            d.container_data(h, child, c);
            d.container_children(h, child, c);
        }
        add_container_with_animation(d, header, child, counter);
    }
}

std::string object_data(Data& d, const Record& args, bool with_children) {
    for (std::size_t x = 1; x <= args.num_fields(); ++x) {
        EditNode* node = resolve_container_text(d.m, args[x]);
        if (!node) continue;
        const ContainerDoc& c = view(*node);
        std::string header = std::to_string(x);
        if (with_children || !c.animation) {
            const Span span = tree_span(d.scene, *node);
            if (span.end == 0.0) continue;
            d.out += "{ CONTAINER_GROUP " + header + " -1 \"Group " + c.name + "\" #" + std::to_string(node->id) + " ";
            d.out += "{" + format_float(span.start) + " " + format_float(span.end) + " } {} {} #" + std::to_string(node->id) + " } ";
        }
        if (c.animation) {
            if (with_children) header += "/1";
            d.container_data(header, *node, c);
            d.container_children(header, *node, c);
        }
        if (with_children) {
            int counter = 0;
            add_container_with_animation(d, header, *node, counter);
        }
    }
    return d.out;
}

// ---- opening ----------------------------------------------------------------------------------------------------------------------------

// AN_STAGE::open_tree 0045D200 / AN_DIRECTOR::open_tree 00437B60: the top level object of every member and the director itself
void open_tree(Data& d, bool open) {
    for (auto& dir : d.m.state.scene.stage.directors) {
        for (const auto& mem : members_of(d.m, dir)) {
            const std::string loc = d.member_location(mem, dir);
            if (!loc.empty()) d.rt.open[loc] = open;
        }
        dir.open = Flag(open);
    }
}
void open_director(SceneEditor::Impl& m, const std::string& name) {
    if (DirectorDoc* dir = find_director_mut(m, name)) dir->open = Flag(true);
}
// AN_STAGE::find_director_and_open 0045C200: the container the object belongs to opens its director
void open_above(Data& d, const std::string& text) {
    const Resolved r = resolve_object(d.m, text);
    if (r.kind == Resolved::Container) open_director(d.m, director_of(d.m, r));
}
// AN_STAGE::find_object_and_open_above 0045C240: the director of the object (containers, lights, cameras, clip channels, devices, actions) and the object's own animation
void open_object_and_above(Data& d, const std::string& text) {
    const Resolved r = resolve_object(d.m, text);
    if (r.kind == Resolved::None || r.kind == Resolved::Director) return;
    open_director(d.m, director_of(d.m, r));
    if (!r.an_location.empty()) d.rt.open[r.an_location] = true;
}

// ---- SEARCH_KEYFRAME ----------------------------------------------------------------------------------------------------------------------

// AN_STAGE::select_found_keyframe 0045D260: where 0 FIRST, 1 NEXT, 2 PREVIOUS, 3 LAST; the chosen key is announced with `EDITOR*1 EDIT_KEYFRAME { #<channel> #<key> OPEN_ABOVE} `
void select_found_keyframe(Data& d, int where) {
    StageRuntime& rt = d.rt;
    const int count = static_cast<int>(rt.found.size());
    if (count == 0) return;
    int v4 = 0;
    const int mode = rt.selected_key == -1 ? 0 : where;
    switch (mode) {
        case 0: rt.found_pointer = 0; break;
        case 1:
            for (const auto& f : rt.found) {
                ++v4;
                if (rt.selected_key == static_cast<std::int64_t>(f.second)) {
                    rt.found_pointer = v4;
                    break;
                }
            }
            break;
        case 2: {
            bool matched = false;
            for (const auto& f : rt.found) {
                if (rt.selected_key == static_cast<std::int64_t>(f.second)) {
                    matched = true;
                    break;
                }
                ++v4;
            }
            if (matched) rt.found_pointer = v4 - 1;
            break;
        }
        case 3: rt.found_pointer = count - 1; break;
        default: break;
    }
    if (rt.found_pointer >= count) rt.found_pointer = count - 1;
    if (rt.found_pointer < 0) rt.found_pointer = 0;
    const auto& key = rt.found[static_cast<std::size_t>(rt.found_pointer)];
    rt.engine_commands.push_back("EDITOR*1 EDIT_KEYFRAME { #" + std::to_string(d.number(key.first)) + " #" + std::to_string(key.second) + " OPEN_ABOVE} ");
    rt.selected_key = key.second;
}

void search_keyframe(Data& d, const Record& args) {
    StageRuntime& rt = d.rt;
    rt.found.clear();
    if (args.num_fields() != 2) return;
    for (const auto& dir : d.scene.stage.directors)
        for (const auto& mem : members_of(d.m, dir))
            d.member_channels(mem, dir, [&](const std::string& loc, const AnimChannel& ch) {
                const auto numbers = d.key_numbers(loc, ch);
                for (std::size_t i = 0; i < ch.keys.size(); ++i)
                    if (ch.keys[i].name == args[2]) rt.found.emplace_back(loc, numbers[i]);
            });
    if (args[1] == "FIRST") select_found_keyframe(d, 0);
    else if (args[1] == "NEXT") select_found_keyframe(d, 1);
    else if (args[1] == "PREVIOUS") select_found_keyframe(d, 2);
    else if (args[1] == "LAST") select_found_keyframe(d, 3);
    else throw CommandError("Command SEARCH: Argument 1 should be 'FIRST', 'NEXT', 'PREVIOUS' or 'LAST'");
}

}  // namespace

// ---- exported helpers ---------------------------------------------------------------------------------------------------------------------

namespace {
DirectorDoc* director_for_name(Data& d, const std::string& text);
}
std::vector<std::string>& stage_engine_commands(SceneEditor::Impl& m) { return stage_runtime(m).engine_commands; }
doc::DirectorDoc* stage_find_director(SceneEditor::Impl& m, const std::string& text) {
    Data data(m);
    return director_for_name(data, text);
}
std::uint32_t stage_event_key_number(SceneEditor::Impl& m, const std::string& director, std::size_t index) {
    Data data(m);
    const DirectorDoc* d = find_director_const(m.state.scene, director);
    if (!d || index >= d->events.keys.size()) return 0;
    return data.key_numbers(data.director_location(*d) + "*EVENT", d->events)[index];
}
std::uint32_t stage_director_number(SceneEditor::Impl& m, const std::string& name) {
    Data data(m);
    const DirectorDoc* d = find_director_const(m.state.scene, name);
    return data.number(d ? data.director_location(*d) : "SCENE*" + m.location + "*STAGE*DIRECTOR*" + name);
}
double director_start(SceneEditor::Impl& m, const std::string& name) {
    Data data(m);
    const DirectorDoc* d = find_director_const(m.state.scene, name);
    return d ? data.start_of(*d) : kMaxTime;
}
double director_end(SceneEditor::Impl& m, const std::string& name) {
    Data data(m);
    const DirectorDoc* d = find_director_const(m.state.scene, name);
    return d ? data.end_of(*d) : 0.0;
}

std::string stage_animation_command(SceneEditor::Impl& m, const std::string& verb, const Record& args) {
    Data data(m);
    if (verb == "GET_DIRECTOR_DATA") return data.director_data();
    if (verb == "GET_OBJECT_DATA" || verb == "GET_OBJECT_CHILD_DATA") return object_data(data, args, verb == "GET_OBJECT_CHILD_DATA");
    if (verb == "GET_SPLINE_DATA") return {};  // answers the empty text (pszExtension)
    if (verb == "OPEN_ABOVE") {
        open_above(data, args[0]);
        return {};
    }
    if (verb == "OPEN_OBJECT_AND_ABOVE") {
        open_object_and_above(data, args[0]);
        return {};
    }
    if (verb == "OPEN_TREE" || verb == "CLOSE_TREE") {
        open_tree(data, verb == "OPEN_TREE");
        return {};
    }
    if (verb == "SEARCH_KEYFRAME") {
        search_keyframe(data, args);
        return {};
    }
    if (verb == "GET_SEARCH_RESULT") return std::to_string(data.rt.found.size());
    throw CommandError("Location ANIMATION got wrong command ");
}

namespace {

std::string fmt5(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.5f", v);
    return buf;
}

// AN_STAGE::get_animation_start 0045CE10 / get_animation_end 0045CEB0 / get_duration_end 0045D6E0
double stage_animation_start(Data& d) {
    double start = kMaxTime;
    for (const auto& dir : d.scene.stage.directors) start = std::min(start, d.start_of(dir));
    return start == kMaxTime ? 0.0 : start;
}
double stage_animation_end(Data& d) {
    double end = 0.0;
    for (const auto& dir : d.scene.stage.directors) end = std::max(end, d.end_of(dir));
    return end;
}
double stage_duration_end(Data& d) { return d.scene.stage.duration_active ? d.scene.stage.duration : stage_animation_end(d); }

// AN_STAGE::get_director_for_name 0045CAF0: "" is the first director, "#n" the director with that system number, anything else the name
DirectorDoc* director_for_name(Data& d, const std::string& text) {
    auto& dirs = d.m.state.scene.stage.directors;
    if (text.empty()) return dirs.empty() ? nullptr : &dirs.front();
    if (text[0] == '#') {
        const int n = c_atoi(text.substr(1));
        for (auto& dir : dirs)
            if (static_cast<long long>(d.number(d.director_location(dir))) == n) return &dir;
        return nullptr;
    }
    for (auto& dir : dirs)
        if (dir.name == text) return &dir;
    return nullptr;
}

// AN_STAGE::calculate_global_time_to_object 0045C190 / calculate_object_time_to_global 0045C130 and the offsets of the other objects that have a director (AN_STAGE::command 0045D8F0)
std::string convert_command(SceneEditor::Impl& m, bool global_to_object, const Record& args) {
    if (args.num_fields() != 2) throw CommandError("need TIME and OBJECT as argument");
    const double time = convert_time(args[1]);
    const Resolved r = resolve_object(m, args[2]);
    if (r.kind == Resolved::None) throw CommandError("invalid OBJECT location in argument");
    const SceneDoc& s = m.state.scene;
    if (r.kind == Resolved::Container) {
        const ContainerDoc& c = view(*r.node);
        double t = time;
        if (global_to_object) {
            if (c.director) t = t - offset_of(s, c.director);
            if (c.animation) t = t - static_cast<double>(c.animation->offset);
            return format_float(t >= 0.0 ? t : 0.0);
        }
        if (c.director) t = offset_of(s, c.director) + t;
        if (c.animation) return format_float(static_cast<double>(c.animation->offset) + t);
        return format_float(t);
    }
    const std::string director = director_of(m, r);
    if (r.kind == Resolved::Director || r.kind == Resolved::Action) {  // AN_ACTION climbs to its director (type 41)
        const double offset = offset_of(s, director);
        return format_float(global_to_object ? time - offset : offset + time);
    }
    if (director.empty()) return format_float(time);
    const double offset = offset_of(s, director);
    return format_float(global_to_object ? time - offset : offset + time);
}

}  // namespace

std::string stage_global_command(SceneEditor::Impl& m, const std::string& part, const std::string& verb, const Record& args, bool& handled) {
    handled = true;
    Data data(m);
    StageRuntime& rt = data.rt;
    SceneDoc& scene = m.state.scene;
    if (part.empty()) {
        if (verb == "DIRECTOR_NAME_EXISTS") {  // AN_STAGE::command: the director exists and is not the object named by the second argument
            if (args.num_fields() != 2) throw CommandError("DIRECTOR_NAME_EXISTS needs name and object as parameter");
            DirectorDoc* dir = director_for_name(data, args[1]);
            if (!dir) return "0";
            return "#" + std::to_string(data.number(data.director_location(*dir))) != args[2] ? "1" : "0";
        }
        if (verb == "CONVERT_OBJECT_TO_GLOBAL" || verb == "CONVERT_GLOBAL_TO_OBJECT") return convert_command(m, verb == "CONVERT_GLOBAL_TO_OBJECT", args);
        handled = false;
        return {};
    }
    if (part == "AUTOSTART_DIRECTORS") {  // the command is handed to every director that has AUTO_START (AN_DIRECTOR::command), the answer is empty
        for (const auto& dir : scene.stage.directors)
            if (dir.auto_start) m.dispatch(Record::split(data.director_location(dir), '*'), 0, verb, args);
        return {};
    }
    if (part == "START_TIME" && verb == "GET") return format_float(std::min(stage_animation_start(data), 100000.0));
    if (part == "END_TIME" && verb == "GET") return format_float(std::min(stage_animation_end(data), 100000.0));
    if (part == "LENGTH") {
        if (verb == "GET") return fmt5(stage_duration_end(data));
        if (verb == "SET") {
            const double end = stage_animation_end(data);
            const float length = static_cast<float>(c_atof(args[0]));
            for (auto& dir : scene.stage.directors) director_scale_anim(m, dir, 0.0, end, 0.0, static_cast<double>(static_cast<float>(length / end)), 0.0);
            return fmt5(stage_animation_end(data));
        }
        if (verb == "SCALE") {
            double start = 0, end = 0, origin = 0, factor = 0, offset = 0;
            if (args.num_fields() == 1) {
                end = stage_animation_end(data);
                factor = static_cast<float>(c_atof(args[0]));
            } else if (args.num_fields() == 3) {
                start = static_cast<float>(c_atof(args[1]));
                end = static_cast<float>(c_atof(args[2]));
                factor = static_cast<float>(c_atof(args[3]));
            } else if (args.num_fields() == 5) {
                start = static_cast<float>(c_atof(args[1]));
                end = static_cast<float>(c_atof(args[2]));
                factor = static_cast<float>(c_atof(args[3]));
                origin = static_cast<float>(c_atof(args[4]));
                offset = static_cast<float>(c_atof(args[5]));
            } else {
                throw CommandError("Location LENGTH  command SCALE needs 1 argument( scale ) Or 3 argument (start end scale )  Or 3 argument (start end factor origin offset ) ");
            }
            for (auto& dir : scene.stage.directors) director_scale_anim(m, dir, start, end, origin, factor, offset);
            return fmt5(stage_animation_end(data));
        }
        throw CommandError("Location LENGTH needs command SET or GET SCALE");
    }
    if (part == "CONVERT_STOPS_TO_PAUSES") {
        if (verb == "GET") return rt.convert_stops_to_pauses ? "1" : "0";
        if (verb == "SET") {
            rt.convert_stops_to_pauses = c_atoi(args[0]) != 0;
            return {};
        }
        throw CommandError("Location CONVERT_STOPS_TO_PAUSES needs command SET or GET");
    }
    if (part == "STOP_TO_PAUSE_TIME") {
        if (verb == "GET") return format_float(static_cast<double>(rt.stop_to_pause_time));
        if (verb == "SET") {
            rt.stop_to_pause_time = static_cast<float>(convert_time(args[0]));
            return {};
        }
        if (verb != "COMPUTE") throw CommandError("Location STOP_TO_PAUSE_TIME needs command COMPUTE, SET or GET");
        const float wanted = static_cast<float>(convert_time(args[0]));
        if (wanted <= 0.0f) throw CommandError("Command COMPUTE needs requested time as argument. Must be higher 0.");
        if (scene.stage.directors.empty()) throw CommandError("Command COMPUTE detected invalid DIRECTOR.");
        DirectorDoc& first = scene.stage.directors.front();
        int stops = 0;
        for (const auto& k : first.events.keys)
            if (static_cast<int>(k.value[0]) == 0) ++stops;  // AN_CHANNEL_EVENT::get_number_of_stops 0041DE10: the keys whose value is STOP
        double end = 0.0;
        double duration;
        if (scene.stage.duration_active) {
            duration = scene.stage.duration;
            end = duration;
        } else {
            end = find_keyframe_time_left_to_time(m, first, kMaxTime);
            duration = end - 0.0;
        }
        if (duration <= static_cast<double>(wanted) && stops != 0) {
            rt.stop_to_pause_time = static_cast<float>((static_cast<double>(wanted) - duration) / stops);
            if (rt.stop_to_pause_time < 0.0f) rt.stop_to_pause_time = 0.0f;
        } else {
            director_scale_anim(m, first, 0.0, end, 0.0, static_cast<double>(wanted) / duration, 0.0);
            rt.stop_to_pause_time = 0.0f;
        }
        return {};
    }
    handled = false;
    return {};
}

// the verbs of AN_DIRECTOR::command 0043BEA0 that are not in the table of stage_ops.cpp
std::string director_extra_command(SceneEditor::Impl& m, doc::DirectorDoc& d, const Record& location, std::size_t at, const std::string& verb, const Record& args, bool& handled) {
    handled = true;
    std::string path;
    for (std::size_t i = at; i < location.fields.size(); ++i) path += (path.empty() ? "" : "*") + location.fields[i];
    Data data(m);
    if (path.empty()) {
        if (verb == "MOVE") {
            if (args.num_fields() != 3) throw CommandError("MOVE needs start, end and the offset as parameter");
            const double start = convert_time(args[1]), end = convert_time(args[2]), delta = convert_time(args[3]);
            // a move to the left must not run into the key before it (find_keyframe_time_left_to_time): the refusal is the answer "0"
            if (!(delta >= 0.0 || find_keyframe_time_left_to_time(m, d, start) <= start + delta - 0.02)) return "0";
            director_move_keys(m, d, start, end, delta);
            return {};
        }
        if (verb == "SCALE") {
            if (args.num_fields() != 4) throw CommandError("SCALE needs start, end, origin and scale factor as parameter");
            const double start = convert_time(args[1]), end = convert_time(args[2]), origin = convert_time(args[3]), factor = c_atof(args[4]);
            if (std::fabs(factor) < 0.01) throw CommandError("Factor must be higher than 0.01 or lower than -0.01");
            if (origin > start && factor > 1.0) {
                const double left = find_keyframe_time_left_to_time(m, d, start);
                if (left + 0.02 > (start - origin) * (factor - 1.0) + start) return "0";
            }
            director_scale_anim(m, d, start, end, origin, factor, static_cast<double>(d.offset));
            return {};
        }
        if (verb == "SET_LENGTH") {
            const double length = convert_time(args[0]);
            if (!(length > 0.0)) throw CommandError("SET_LENGTH can not set the length of a director to 0");
            const double start = data.start_of(d), end = data.end_of(d);
            const double span = end - start;
            if (!(span > 0.0)) return {};
            char text[256];
            std::snprintf(text, sizeof text, "%f %f %f %f", start, end, start, length / span);
            bool inner = false;
            return director_extra_command(m, d, location, at, "SCALE", Record::blanks(text), inner);
        }
        if (verb == "GET_STATUS" || verb == "GET_TIMELINE" || verb == "START" || verb == "START_NOSTOP" || verb == "STOP" || verb == "CONTINUE" || verb == "CONTINUE_NOSTOP" ||
            verb == "CONTINUE_IGNORE_NEXT_STOP" || verb == "SHOW" || verb == "SHOW_POST" || verb == "GOTO" || verb == "GOTO_TRIO")
            throw Unreconstructed("DIRECTOR " + verb + " (playback state) is not reconstructed");
    }
    if (path == "START_TIME" && verb == "GET") return format_float(data.start_of(d));
    if (path == "END_TIME" && verb == "GET") return format_float(data.end_of(d));
    if (path == "DATA" && verb == "GET") {  // "DIRECTOR %f %f %s": offset, playback position (0 while nothing plays), name
        char text[512];
        std::snprintf(text, sizeof text, "DIRECTOR %f %f %s", static_cast<double>(d.offset), 0.0, d.name.c_str());
        return text;
    }
    if (path == "EVENT" && verb == "GET") {  // the key data of the director's event channel
        data.out.clear();
        data.event_keys(data.director_location(d) + "*EVENT", d.events, true);
        return data.out;
    }
    // CAMERA / LIGHT / TARGA3200 / CGP_CLIP / AUDIO <n> hand the rest of the location to the animation of that object when the director holds it
    for (const char* word : {"CAMERA", "LIGHT", "TARGA3200", "CGP_CLIP", "AUDIO"}) {
        if (location.fields.size() <= at || location.fields[at] != word) continue;
        const std::string w = word;
        if (location.fields.size() == at + 1) throw CommandError("location " + w + " needs number as parameter");
        const std::string& number = location.fields[at + 1];
        const long n = std::atol(number.c_str());
        const SceneDoc& s = m.state.scene;
        std::string target;
        const auto held = [&](const std::optional<std::string>& dir) { return dir && *dir == d.name; };
        if (w == "CAMERA") {
            if (n < 1 || n > 16 || !s.cameras[static_cast<std::size_t>(n - 1)].animation || !held(s.cameras[static_cast<std::size_t>(n - 1)].director)) throw CommandError("Camera " + number + " has no animation");
            target = "SCENE*" + m.location + "*CAMERA" + std::to_string(n) + "*ANIMATION";
        } else if (w == "LIGHT") {
            if (n < 1 || n > 8 || !s.lights[static_cast<std::size_t>(n - 1)].animation || !held(s.lights[static_cast<std::size_t>(n - 1)].director)) throw CommandError("Light " + number + " has no animation");
            target = "SCENE*" + m.location + "*LIGHT" + std::to_string(n) + "*ANIMATION";
        } else if (w == "TARGA3200") {
            if (n < 1 || n > 4 || !s.targa || !s.targa->channels[static_cast<std::size_t>(n - 1)].animation || s.targa->channels[static_cast<std::size_t>(n - 1)].animation->director != d.name)
                throw CommandError("TARGA3200 Channel " + number + " not found in this director");
            target = "SCENE*" + m.location + "*TARGA3200*CHANNEL*" + std::to_string(n) + "*ANIMATION";
        } else if (w == "CGP_CLIP") {
            if (n < 1 || n > 7 || !s.cgp || !s.cgp->channels[static_cast<std::size_t>(n - 1)].animation || !held(s.cgp->channels[static_cast<std::size_t>(n - 1)].director))
                throw CommandError("CGP_CLIP Channel " + number + " not found in this director");
            target = "SCENE*" + m.location + "*CGP_CLIP*CHANNEL*" + std::to_string(n) + "*ANIMATION";
        } else {
            if (n < 1 || n > 16 || !s.sound.channels[static_cast<std::size_t>(n - 1)].animation || !held(s.sound.channels[static_cast<std::size_t>(n - 1)].director))
                throw CommandError("AUDIO Channel " + number + " not found in this director");
            target = "SCENE*" + m.location + "*AUDIO*CHANNEL*" + std::to_string(n) + "*ANIMATION";
        }
        for (std::size_t i = at + 2; i < location.fields.size(); ++i) target += "*" + location.fields[i];
        return m.dispatch(Record::split(target, '*'), 0, verb, args);
    }
    handled = false;
    return {};
}

// ---- `#n` ----------------------------------------------------------------------------------------------------------------------------------

namespace {

// the channel an object location names, anywhere in the document (the locations of Data's emitters)
AnimChannel* channel_by_location(SceneEditor::Impl& m, const std::string& location) {
    SceneDoc& s = m.state.scene;
    const std::string scene_loc = "SCENE*" + m.location;
    AnimChannel* found = nullptr;
    const auto probe = [&](const std::string& loc, AnimChannel& ch) {
        if (!found && loc == location) found = &ch;
    };
    for (auto& d : s.stage.directors) {
        probe(scene_loc + "*STAGE*DIRECTOR*" + d.name + "*EVENT", d.events);
        for (auto& a : d.actions) probe(scene_loc + "*STAGE*DIRECTOR*" + d.name + "*ACTION*" + a.name, a.events);
    }
    static const char* camera_names[] = {"POSITION", "PAN", "TILT", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR", "FOCAL_RANGE_NEAR", "FOCAL_VALUE_NEAR", "FOCAL_PLANE_FAR", "FOCAL_RANGE_FAR", "FOCAL_VALUE_FAR"};
    static const char* light_names[] = {"POSITION", "ROTATION", "EXPONENT", "CONST_ATTENUATION", "LINEAR_ATTENUATION", "QUAD_ATTENUATION", "COLOR", "ACTIVE"};
    for (std::size_t i = 0; i < s.cameras.size(); ++i)
        if (s.cameras[i].animation)
            for (std::size_t k = 0; k < s.cameras[i].animation->channels.size() && k < 11; ++k)
                probe(scene_loc + "*CAMERA" + std::to_string(i + 1) + "*ANIMATION*" + camera_names[k], s.cameras[i].animation->channels[k]);
    for (std::size_t i = 0; i < s.lights.size(); ++i)
        if (s.lights[i].animation)
            for (std::size_t k = 0; k < s.lights[i].animation->channels.size() && k < 8; ++k)
                probe(scene_loc + "*LIGHT" + std::to_string(i + 1) + "*ANIMATION*" + light_names[k], s.lights[i].animation->channels[k]);
    for (std::size_t i = 0; i < s.sound.channels.size(); ++i)
        if (s.sound.channels[i].animation) {
            const std::string loc = scene_loc + "*AUDIO*CHANNEL*" + std::to_string(i + 1) + "*ANIMATION";
            probe(loc + "*EVENT", s.sound.channels[i].animation->events);
            probe(loc + "*BALANCE", s.sound.channels[i].animation->balance);
            probe(loc + "*VOLUME", s.sound.channels[i].animation->volume);
        }
    if (s.cgp)
        for (std::size_t i = 0; i < s.cgp->channels.size(); ++i)
            if (s.cgp->channels[i].animation) probe(scene_loc + "*CGP_CLIP*CHANNEL*" + std::to_string(i + 1) + "*ANIMATION*EVENT", s.cgp->channels[i].animation->events);
    if (s.targa)
        for (std::size_t i = 0; i < s.targa->channels.size(); ++i)
            if (s.targa->channels[i].animation) {
                static const char* names[] = {"POSITION_X", "POSITION_Y", "SIZE_X", "SIZE_Y", "CROP_LEFT", "CROP_RIGHT", "CROP_TOP", "CROP_BOTTOM", "AUDIO_VOLUME", "ALPHA", "PRIORITY"};
                const std::string loc = scene_loc + "*TARGA3200*CHANNEL*" + std::to_string(i + 1) + "*ANIMATION";
                if (s.targa->channels[i].animation->events) probe(loc + "*EVENT", *s.targa->channels[i].animation->events);
                for (std::size_t k = 0; k < 11; ++k) probe(loc + "*" + names[k], s.targa->channels[i].animation->floats[k]);
            }
    if (!found && location.size() > 1 && location[0] == '#') {  // a channel of a container
        const std::size_t star = location.find('*');
        EditNode* node = m.find_by_path(location.substr(0, star));
        if (node && star != std::string::npos) {
            ContainerDoc& c = edit(*node);
            const std::string base = location.substr(0, star) + "*ANIMATION";
            static const char* texture_names[] = {"POSITION_X", "POSITION_Y", "ROTATION_X", "ROTATION_Y", "ROTATION_Z", "SCALING_X", "SCALING_Y", "BLEND_VALUE", "EFFECT_TYPE", "EFFECT_VALUE"};
            static const char* material_names[] = {"AMBIENT", "DIFFUSE", "SPECULAR", "EMISSION", "ALPHA", "SHININESS"};
            static const char* key_names[] = {"USE_RGB", "USE_KEY", "AUTOMATIC_ALPHA", "ALPHA"};
            static const char* expert_names[] = {"WIREFRAME", "WIREFRAME_WIDTH", "BACKSIDE", "TWOSIDED_LIGHTING", "ZBUFFER_DRAW"};
            static const char* mask_names[] = {"XPOS", "YPOS", "WIDTH", "HEIGHT"};
            const auto group = [&](std::optional<AnimGroup>& g, const std::string& prefix, const char* const* names, std::size_t count) {
                if (g)
                    for (std::size_t k = 0; k < g->channels.size() && k < count; ++k) probe(prefix + names[k], g->channels[k]);
            };
            const auto named = [&](std::optional<NamedChannels>& n, const std::string& prefix) {
                if (n)
                    for (auto& nc : n->channels) probe(prefix + nc.name, nc.channel);
            };
            if (c.animation) probe(base + "*VISIBLE", c.animation->active);
            if (c.transformation.position.animation) probe(base + "*TRANSFORMATION*POSITION*POSITION", c.transformation.position.animation->channels.at(0));
            if (c.transformation.rotation.animation) probe(base + "*TRANSFORMATION*ROTATION*ROTATION", c.transformation.rotation.animation->channels.at(0));
            if (c.transformation.scaling.animation) probe(base + "*TRANSFORMATION*SCALING*SCALING", c.transformation.scaling.animation->channels.at(0));
            if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
                auto& g = std::get<GeometryDoc>(c.geometry->object);
                if (g.animation) named(g.animation->plugin, base + "*GEOMETRY*");
            }
            if (c.texture) group(c.texture->object.animation, base + "*TEXTURE*", texture_names, 10);
            if (auto* mat = std::get_if<MaterialDoc>(&c.material)) group(mat->animation, base + "*MATERIAL*", material_names, 6);
            if (c.key) group(c.key->object.animation, base + "*KEY*", key_names, 4);
            if (c.alpha && c.alpha->object.animation) probe(base + "*ALPHA*ALPHA", c.alpha->object.animation->channels.at(0));
            if (c.expert) group(c.expert->object.animation, base + "*EXPERT*", expert_names, 5);
            if (c.window_mask) group(c.window_mask->object.animation, base + "*WINDOW_MASK*", mask_names, 4);
            if (c.shader && c.shader->object.plugin) named(c.shader->object.plugin->animation, base + "*SHADER*");
            if (c.function)
                for (auto& p : c.function->plugins)
                    if (p.plugin) named(p.animation, base + "*FUNCTION*" + p.plugin->name + "*");
        }
    }
    return found;
}

// the position (1 based) of a key in its channel: `KEY GET_ID <time>` answers "#<index>"
std::string key_index(SceneEditor::Impl& m, const StageRuntime::Entry& key) {
    const std::string index = m.dispatch(Record::split(key.location + "*KEY", '*'), 0, "GET_ID", Record::blanks(exact_double(static_cast<double>(key.time))));
    if (index.size() < 2 || index[0] != '#') throw CommandError("invalid Objectnumber");
    return index.substr(1);
}

}  // namespace

bool is_stage_number(SceneEditor::Impl& m, const std::string& token) {
    if (token.size() < 2 || token[0] != '#' || token.find_first_not_of("0123456789", 1) != std::string::npos || !m.stage_rt) return false;
    return m.stage_rt->by_number.count(static_cast<std::uint32_t>(std::stoul(token.substr(1)))) != 0;
}

std::optional<std::pair<std::string, std::string>> describe_stage_object(SceneEditor::Impl& m, const std::string& token) {
    if (!is_stage_number(m, token)) return std::nullopt;
    const StageRuntime::Entry entry = m.stage_rt->by_number.at(static_cast<std::uint32_t>(std::stoul(token.substr(1))));
    const AnimChannel* ch = channel_by_location(m, entry.location);
    if (entry.is_key) return std::make_pair(ch ? key_object_type(ch->kind) : std::string("AN_KEY"), token);
    if (ch) return std::make_pair(channel_object_type(ch->kind), token);
    return std::make_pair(std::string(entry.location.find("*STAGE*DIRECTOR*") != std::string::npos ? "AN_DIRECTOR" : "AN_BASE"), token);
}

std::optional<std::string> stage_number_command(SceneEditor::Impl& m, const std::string& head, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    if (head.size() < 2 || head[0] != '#' || head.find_first_not_of("0123456789", 1) != std::string::npos || !m.stage_rt) return std::nullopt;
    StageRuntime& rt = *m.stage_rt;
    const auto it = rt.by_number.find(static_cast<std::uint32_t>(std::stoul(head.substr(1))));
    if (it == rt.by_number.end()) return std::nullopt;
    const StageRuntime::Entry entry = it->second;
    std::vector<std::string> rest(location.fields.begin() + static_cast<std::ptrdiff_t>(at) + 1, location.fields.end());
    const bool is_director = entry.location.find("*STAGE*DIRECTOR*") != std::string::npos && entry.location.find("*EVENT") == std::string::npos &&
                             entry.location.find("*ACTION*") == std::string::npos;
    if (!entry.is_key && rest.size() == 1 && rest[0] == "OPEN" && !is_director) {  // AN_BASE::_command 004111C0: the open flag of the object
        if (verb == "GET") return std::string(rt.open.count(entry.location) && !rt.open[entry.location] ? "0" : "1");
        if (verb != "SET") throw CommandError("Location OPEN needs command GET or SET");
        const int v = c_atoi(args[0]);
        if (v != 0 && v != 1) throw CommandError("OPEN SET needs 0 or 1");
        rt.open[entry.location] = v != 0;
        return std::string();
    }
    std::string target = entry.location;
    if (entry.is_key) {
        target += "*KEY*" + key_index(m, entry);  // the key is addressed by its position in the channel
    } else if (rest.empty() && (verb == "NEXT" || verb == "PREVIOUS")) {
        if (AnimChannel* ch = channel_by_location(m, entry.location)) {  // AN_CHANNEL_BASE::_command 004178F0: the number of the key after / before the key named by the argument
            if (args.whole.empty()) return std::string();
            Data data(m);
            const auto numbers = data.key_numbers(entry.location, *ch);
            const std::uint32_t wanted = static_cast<std::uint32_t>(c_atoi(args.whole.substr(1)));
            for (std::size_t i = 0; i < numbers.size(); ++i) {
                if (numbers[i] != wanted) continue;
                if (verb == "NEXT") return i + 1 < numbers.size() ? "#" + std::to_string(numbers[i + 1]) : std::string();
                return i > 0 ? "#" + std::to_string(numbers[i - 1]) : std::string();
            }
            return std::string();
        }
    }
    for (std::size_t i = 0; i + 1 < rest.size(); ++i) {  // `<channel>*KEY*#<key>`: the key by its system number
        const std::string& sel = rest[i + 1];
        if (rest[i] != "KEY" || sel.size() < 2 || sel[0] != '#' || sel.find_first_not_of("0123456789", 1) != std::string::npos) continue;
        const auto k = rt.by_number.find(static_cast<std::uint32_t>(std::stoul(sel.substr(1))));
        if (k == rt.by_number.end() || !k->second.is_key || k->second.location != entry.location) throw CommandError("Invalid KEY location");
        rest[i + 1] = key_index(m, k->second);
    }
    for (const auto& f : rest) target += "*" + f;
    std::string result = m.dispatch(Record::split(target, '*'), 0, verb, args);
    if (!entry.is_key && rest.empty() && verb == "ADD" && result.size() > 1 && result[0] == '#' && result.find_first_not_of("0123456789", 1) == std::string::npos) {
        // A5b: `<channel> ADD <time>` answers "#%d" of the key's system number (AN_CHANNEL_FLOAT::command 0041FD80); the channel commands below answer the position in the list,
        // here the key gets its number (the Stage editor's Add button edits the key it is given)
        if (AnimChannel* ch = channel_by_location(m, entry.location)) {
            Data data(m);
            const auto numbers = data.key_numbers(entry.location, *ch);
            const std::size_t index = static_cast<std::size_t>(std::stoul(result.substr(1)));
            if (index >= 1 && index <= numbers.size()) result = "#" + std::to_string(numbers[index - 1]);
        }
    }
    return result;
}

}  // namespace videlicet::scene_edit
