// generate_script: the inverse of the implemented commands. For every table op that has an `emit`, the argument text of the target's value is compared with the
// one of the native default object, and a SET line is written when they differ. Objects whose commands interact (materials, the transformation centre) get their
// own ordering; the result is checked by running it (see the proof tool), not trusted.
#include "videlicet/scene_edit.hpp"

#include "anim_ops.hpp"
#include "ops.hpp"

#include <algorithm>
#include <cstdio>
#include <bit>
#include <cmath>
#include <set>

namespace videlicet::scene_edit {

using namespace doc;

const Table<SceneDoc>& scene_table();
const Table<TransformationDoc>& transformation_table();
const Table<MaterialDoc>& material_table();
const Table<TextureDoc>& texture_table();
const Table<AlphaDoc>& alpha_table();
const Table<KeyDoc>& key_table();
const Table<WindowMaskDoc>& window_mask_table();
const Table<CacheLayerDoc>& cache_source_table();
const Table<CacheLayerDoc>& cache_target_table();
const Table<ExpertDoc>& expert_table();
const Table<GeometryDoc>& geometry_table_for_generator();
const Table<GeomText>& geom_text_table();
const Table<DirectorDoc>& director_table();
GeometryDoc image_geometry();
GeometryDoc clock_geometry();
GeometryDoc polygon_geometry();
std::vector<std::string> plugin_parameter_commands(const PluginRecord& value, const PluginRecord& defaults);

namespace {

struct Gen {
    GeneratedScript& out;
    const SceneConfig& cfg;
    PluginCatalog catalog;
    SceneEditor::Impl& scratch;  // for simulating ops on copies (never the real editor)
    SceneEditor& editor;         // every emitted line is executed here; a line the engine's command rejects is reported instead of kept
    std::string scratch_image;   // a pool image location used to reach the background texture quality (see generate_script)

    void line(std::string text) {
        try {
            editor.execute(text);
            out.commands.push_back(std::move(text));
        } catch (const CommandError& e) {
            out.unreproduced.push_back(text + "  ->  " + e.what());
        }
    }
    void note(std::string text) { out.unreproduced.push_back(std::move(text)); }
};

// "<path> SET <arg>" (relative to the object) for every op of `table` whose emitted argument differs between `value` and `def` (in registration order, `first` paths first)
template <class T>
std::vector<std::string> table_differences(const Table<T>& table, const T& value, const T& def, const std::vector<std::string>& first = {}) {
    std::vector<std::string> out;
    std::vector<const Op<T>*> ordered;
    for (const auto& path : first)
        for (const auto& op : table.ops())
            if (op.verb == "SET" && op.emit && op.path == path) ordered.push_back(&op);
    for (const auto& op : table.ops())
        if (op.verb == "SET" && op.emit && std::find(ordered.begin(), ordered.end(), &op) == ordered.end()) ordered.push_back(&op);
    std::vector<std::string> composites;
    for (const auto& op : table.ops())
        if (op.composite) composites.push_back(op.path + "*");
    for (const Op<T>* op : ordered) {
        // covered by its composite: the axis members X, Y, Z below it (SCALING*LOCK is a member of its own)
        const std::string last = op->path.substr(op->path.rfind('*') == std::string::npos ? 0 : op->path.rfind('*') + 1);
        const bool axis = last == "X" || last == "Y" || last == "Z";
        if (axis && std::any_of(composites.begin(), composites.end(), [&](const std::string& c) { return op->path.rfind(c, 0) == 0; })) continue;
        const auto a = op->emit(value);
        if (!a) continue;
        const auto b = op->emit(def);
        if (b && *a == *b) continue;
        out.push_back((op->path.empty() ? "" : "*" + op->path) + " SET " + *a);
    }
    return out;
}

// SET lines for every op of `table` whose emitted argument differs between `value` and `def`
template <class T>
void emit_table(Gen& g, const std::string& prefix, const Table<T>& table, const T& value, const T& def, const std::vector<std::string>& first = {}) {
    for (const auto& rel : table_differences(table, value, def, first)) g.line(prefix + rel);
}

// Materials: COLOR SET resets ambient / diffuse / specular / emission, the four component commands recompute the colour. Try the two orders and keep the one a simulation
// proves; when neither reaches the target the first order is written (the check afterwards shows the difference).
void emit_material(Gen& g, const std::string& prefix, const MaterialDoc& target, const MaterialDoc& start) {
    const auto& table = material_table();
    const auto run = [&](MaterialDoc& m, const std::string& path, const std::string& verb, const std::string& args) {
        const Record a = Record::blanks(args);
        Record rec = a;
        rec.whole = args;
        const Record loc = Record::split(path, '*');
        table.run(g.scratch, m, loc, 0, verb, rec);
    };
    const auto value_of = [&](const std::string& path, const MaterialDoc& m) -> std::optional<std::string> {
        for (const auto& op : table.ops())
            if (op.path == path && op.verb == "SET" && op.emit) return op.emit(m);
        return std::nullopt;
    };
    const auto build = [&](bool color_first) {
        std::vector<std::pair<std::string, std::string>> cmds;
        MaterialDoc cur = start;
        const auto step = [&](const std::string& path) {
            const auto want = value_of(path, target);
            const auto have = value_of(path, cur);
            if (want && (!have || *want != *have)) {
                run(cur, path, "SET", *want);
                cmds.emplace_back(path, *want);
            }
        };
        if (color_first) step("COLOR");
        for (const char* p : {"AMBIENT", "DIFFUSE", "SPECULAR", "EMISSION"}) step(p);
        if (!color_first) step("COLOR");
        for (const char* p : {"SHININESS", "ALPHA", "ENLIGHTED"}) step(p);
        MaterialDoc want = target;
        want.animation = start.animation;  // the animation group is made by ANIMATION CREATE, not by colour commands
        return std::make_pair(cmds, cur == want);
    };
    auto first = build(true);
    if (!first.second) {
        auto second = build(false);
        if (second.second) first = std::move(second);
    }
    for (const auto& [path, args] : first.first) g.line(prefix + "*" + path + " SET " + args);
    if (!first.second) g.note(prefix + ": material colour state not reachable by COLOR / AMBIENT / DIFFUSE / SPECULAR / EMISSION SET");
}

void emit_functions(Gen& g, const std::string& prefix, const std::optional<FunctionList>& list, std::size_t from = 0, std::size_t to = static_cast<std::size_t>(-1)) {
    if (!list) return;
    for (std::size_t index = from; index < list->plugins.size() && index < to; ++index) {
        const auto& fp = list->plugins[index];
        if (!fp.plugin) {
            g.note(prefix + ": function plugin without a plugin record");
            continue;
        }
        const auto schema = g.catalog ? g.catalog("FUNCTION", fp.plugin->name) : std::nullopt;
        g.line(prefix + "*FUNCTION SET BUILT_IN*FUNCTION*" + fp.plugin->name);
        PluginRecord defaults;
        defaults.name = fp.plugin->name;
        if (schema) defaults.parameters = schema->parameters;
        for (const auto& cmd : plugin_parameter_commands(*fp.plugin, defaults)) g.line(prefix + "*FUNCTION*" + fp.plugin->name + "*" + cmd);
        if (fp.plugin->active && !static_cast<bool>(*fp.plugin->active)) g.line(prefix + "*FUNCTION*" + fp.plugin->name + "*ACTIVE SET 0");
        if (fp.animation && !fp.animation->channels.empty() && prefix.find("*TREE*") == std::string::npos) g.note(prefix + ": scene function plugin " + fp.plugin->name + " has keyed parameter channels (not reproduced)");
    }
}

std::string path_of(const std::string& parent, std::size_t index) { return parent.empty() ? std::to_string(index + 1) : parent + "/" + std::to_string(index + 1); }

// ---- animation ----------------------------------------------------------------------------------------------------------------------
bool header_is_default(const AnimChannel& c) { return !c.swing && !c.loop && c.loop_counter == 2; }

// ---- keys of the animation channels ---------------------------------------------------------------------------------------------------
// The commands that bring a Bezier handle from the state the engine's ADD leaves to the target (BEZIER_HANDLE::command 0053E0D0): two candidate orders (the lock mode
// that is already there propagates the left side to the right one; SINGLE first and the lock mode last), each checked on a copy with the real command code.
struct HandleCmd {
    std::string path, arg;
};

std::string degrees_text(float radians) { return exact_double(static_cast<double>(radians) * radians_to_degrees_factor()); }
std::string percent_text(float weight) { return exact_double(static_cast<double>(weight) * 100.0); }
const char* mode_word(std::uint32_t m) { return m == 0 ? "SMOOTH" : m == 1 ? "LINEAR" : "JUMP"; }

// bit identity: a stored -0 differs from +0 (LEFT_BIAS SET 0 on a LOCKED handle writes -0.0 - 0 to the right angle)
bool same_bits(float a, float b) { return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b); }
bool handle_bits_equal(const BezierHandle& a, const BezierHandle& b) {
    return same_bits(a.left_angle, b.left_angle) && same_bits(a.left_weight, b.left_weight) && a.left_mode == b.left_mode && same_bits(a.right_angle, b.right_angle) &&
           same_bits(a.right_weight, b.right_weight) && a.right_mode == b.right_mode && a.lock_mode == b.lock_mode;
}

std::optional<std::vector<HandleCmd>> plan_handle(const BezierHandle& start, const BezierHandle& target) {
    if (handle_bits_equal(start, target)) return std::vector<HandleCmd>{};
    const auto build = [&](bool single_first) {
        std::vector<HandleCmd> cmds;
        BezierHandle cur = start;
        const auto add = [&](const std::string& path, const std::string& arg) {
            bool changed = false;
            try {
                bezier_handle_command(cur, Record::split(path, '*'), 0, "SET", Record::blanks(arg), changed);
            } catch (const CommandError&) {
            }
            cmds.push_back({path, arg});
        };
        if (single_first && cur.lock_mode != 1) add("LOCK_MODE", "SINGLE");
        if (!same_bits(cur.left_angle, target.left_angle)) add("LEFT_BIAS", degrees_text(target.left_angle));
        if (!same_bits(cur.left_weight, target.left_weight)) add("LEFT_WEIGHT", percent_text(target.left_weight));
        if (cur.left_mode != target.left_mode && target.left_mode < 2) add("LEFT_MODE", mode_word(target.left_mode));
        if (!same_bits(cur.right_angle, target.right_angle)) add("RIGHT_BIAS", degrees_text(target.right_angle));
        if (!same_bits(cur.right_weight, target.right_weight)) add("RIGHT_WEIGHT", percent_text(target.right_weight));
        if (cur.right_mode != target.right_mode) add("RIGHT_MODE", mode_word(target.right_mode));
        if (cur.lock_mode != target.lock_mode) add("LOCK_MODE", target.lock_mode == 0 ? "LOCKED" : target.lock_mode == 2 ? "MIRROR" : "SINGLE");
        return std::make_pair(cmds, handle_bits_equal(cur, target));
    };
    auto first = build(false);
    if (first.second) return first.first;
    auto second = build(true);
    if (second.second) return second.first;
    return std::nullopt;
}

void emit_handle(Gen& g, const std::string& key_prefix, const char* part, const BezierHandle& start, const BezierHandle& target, const std::string& what) {
    const auto plan = plan_handle(start, target);
    if (!plan) {
        g.note(what + ": the " + part + " (angles / weights / modes / lock " + std::to_string(target.lock_mode) + ") is not reachable by the HANDLE commands");
        return;
    }
    for (const auto& c : *plan) g.line(key_prefix + "*" + part + "*" + c.path + " SET " + c.arg);
}

// the key the engine's own ADD makes in an empty channel of that kind: the state every emitted key starts from
AnimKey probe_key(Gen& g, ChannelKind kind) {
    AnimChannel probe = empty_channel(kind);
    channel_command(g.scratch, probe, Record::split("", '*'), 99, "ADD", Record::blanks("0"), "probe");
    return probe.keys.at(0);
}

// Swing / loop header and keys of one channel at `prefix` (the channel's location).
void emit_channel(Gen& g, const std::string& prefix, const AnimChannel& c, const std::string& what) {
    if (c.swing) g.line(prefix + "*SWING SET 1");
    if (c.loop) g.line(prefix + "*LOOP SET 1");
    if (c.loop_counter != 2) g.line(prefix + "*LOOP_COUNTER SET " + std::to_string(c.loop_counter));
    if (c.keys.empty()) return;
    const ChannelKind kind = c.kind;
    if (kind != ChannelKind::Float && kind != ChannelKind::Int && kind != ChannelKind::Flag && kind != ChannelKind::Color && kind != ChannelKind::Rotate && kind != ChannelKind::Scale &&
        kind != ChannelKind::Pos && kind != ChannelKind::Action) {
        g.note(what + ": " + std::to_string(c.keys.size()) + " keys of a channel kind whose key creation is not reconstructed");
        return;
    }
    const std::size_t n = c.keys.size();
    for (std::size_t i = 1; i < n; ++i)
        if (c.keys[i].time < c.keys[i - 1].time) {
            g.note(what + ": the keys are not in time order");
            return;
        }
    // Add_key merges a key within 0.01 s of the requested time: a channel with such a pair is built at temporary times (past every real time) that TIME SET then replaces
    bool colliding = false;
    for (std::size_t i = 1; i < n; ++i)
        if (std::fabs(static_cast<double>(c.keys[i].time) - static_cast<double>(c.keys[i - 1].time)) <= 0.0099999998) colliding = true;
    const double base = static_cast<double>(c.keys[n - 1].time) + 1.0;
    const auto kp = [&](std::size_t position) { return prefix + "*KEY*" + std::to_string(position + 1); };
    const AnimKey probe = probe_key(g, kind);
    // A: the keys. A Pos key is locked at once so that the retiming (rebuild_frame_values) of the intermediate states cannot move a time
    for (std::size_t i = 0; i < n; ++i) {
        g.line(prefix + " ADD " + (colliding ? exact_double(base + static_cast<double>(i)) : exact_float(c.keys[i].time)));
        if (kind == ChannelKind::Pos) g.line(kp(i) + "*LOCK SET 1");
    }
    // B: the key members
    for (std::size_t i = 0; i < n; ++i) {
        const AnimKey& k = c.keys[i];
        const std::string key_what = what + " key " + std::to_string(i + 1);
        switch (kind) {
            case ChannelKind::Float: g.line(kp(i) + "*VALUE SET " + exact_float(k.value[0])); break;
            case ChannelKind::Int:
            case ChannelKind::Flag: g.line(kp(i) + "*VALUE SET " + std::to_string(static_cast<int>(k.value[0]))); break;
            case ChannelKind::Color:
                g.line(kp(i) + "*VALUE SET " + exact_float(k.value[0]) + " " + exact_float(k.value[1]) + " " + exact_float(k.value[2]) + " " + exact_float(k.value[3]));
                break;
            case ChannelKind::Rotate:
                g.line(kp(i) + "*VALUE SET " + exact_float(k.rotation.x) + " " + exact_float(k.rotation.y) + " " + exact_float(k.rotation.z));
                if (k.extra_spins != 0) g.line(kp(i) + "*SPIN SET " + std::to_string(static_cast<std::int32_t>(k.extra_spins)));
                if (k.interpolation != probe.interpolation) g.line(kp(i) + "*INTERPOLATION SET " + std::string(k.interpolation == 1 ? "QUATERNION" : "AXIS"));
                if (k.interpolation > 1) g.note(key_what + ": interpolation " + std::to_string(k.interpolation) + " is not reachable (INTERPOLATION SET knows AXIS and QUATERNION)");
                break;
            case ChannelKind::Scale:
                g.line(kp(i) + "*VALUE SET " + exact_float(k.scale.x) + " " + exact_float(k.scale.y) + " " + exact_float(k.scale.z));
                if (k.scale.locking != 0) g.line(kp(i) + "*LOCK SET " + std::to_string(static_cast<std::int32_t>(k.scale.locking)));
                break;
            case ChannelKind::Pos:
                g.line(kp(i) + "*VALUE SET " + exact_float(k.value[0]) + " " + exact_float(k.value[1]) + " " + exact_float(k.value[2]));
                if (k.use_speed_handle) g.line(kp(i) + "*USE_SPEED_HANDLE SET 1");
                break;
            case ChannelKind::Action:
                if (k.text.find_first_of("\r\n") != std::string::npos) g.note(key_what + ": the command text holds a line break (not expressible in a script line)");
                else if (!k.text.empty()) g.line(kp(i) + "*VALUE SET " + k.text);
                if (k.mode == 1) g.line(kp(i) + "*MODE SET TASK");
                if (k.mode > 1) g.note(key_what + ": mode " + std::to_string(k.mode) + " is not reachable (MODE SET knows COMMAND and TASK)");
                if (k.direction == 1 || k.direction == 2) g.line(kp(i) + "*DIRECTION SET " + std::string(k.direction == 1 ? "NORMAL" : "REVERSE"));
                if (k.direction > 2) g.note(key_what + ": direction " + std::to_string(k.direction) + " is not reachable (DIRECTION SET knows BOTH, NORMAL, REVERSE)");
                if (k.use_count_down) g.line(kp(i) + "*USE_COUNTDOWN SET 1");
                if (k.count_down_value != 0) g.line(kp(i) + "*COUNTDOWN SET " + std::to_string(static_cast<std::int32_t>(k.count_down_value)));
                break;
            default: break;
        }
        if (!k.name.empty()) g.line(kp(i) + "*NAME SET " + k.name);
        if (kind == ChannelKind::Float || kind == ChannelKind::Rotate || kind == ChannelKind::Scale || kind == ChannelKind::Pos) emit_handle(g, kp(i), "HANDLE", probe.handle, k.handle, key_what);
        if (kind == ChannelKind::Pos) emit_handle(g, kp(i), "SPEED_HANDLE", probe.speed_handle, k.speed_handle, key_what);
    }
    // C: the real times of a channel built at temporary times, in the order that leaves keys of equal time in the target's order (the engine's sort puts a key that is
    // set to a time in front of every key of that time: a run of equal times is set last to first)
    if (colliding) {
        AnimChannel sim = empty_channel(ChannelKind::Float);
        for (std::size_t i = 0; i < n; ++i) {
            AnimKey k;
            k.time = static_cast<float>(base + static_cast<double>(i));
            k.value[0] = static_cast<float>(i);
            sim.keys.push_back(k);
        }
        std::size_t a = 0;
        while (a < n) {
            std::size_t b = a;
            while (b + 1 < n && c.keys[b + 1].time == c.keys[a].time) ++b;
            for (std::size_t j = b + 1; j-- > a;) {
                std::size_t position = 0;
                for (std::size_t p = 0; p < n; ++p)
                    if (static_cast<std::size_t>(sim.keys[p].value[0]) == j) position = p;
                g.line(kp(position) + "*TIME SET " + exact_float(c.keys[j].time));
                sim.keys[position].time = c.keys[j].time;
                sort_keys_like_engine(sim);
            }
            a = b + 1;
        }
    }
    // D: a Pos channel's own flags and the unlocking that makes the retiming produce the stored times
    if (kind == ChannelKind::Pos) {
        if (c.closed) g.line(prefix + "*CLOSE_PATH SET 1");
        for (std::size_t i = 0; i < n; ++i)
            if (!c.keys[i].locked) g.line(kp(i) + "*LOCK SET 0");
    }
}

void emit_event_keys(Gen& g, const std::string& prefix, const AnimChannel& events, const std::string& what) {
    for (std::size_t i = 0; i < events.keys.size(); ++i) {
        const AnimKey& k = events.keys[i];
        const float v = k.value[0];
        std::string value;
        if (v == 0.0f) value = "STOP";
        else if (v == 1.0f) value = "TAG";
        else if (v == 2.0f) value = "NONE";
        else if (v == 3.0f) value = "PAUSE";
        else if (v == 4.0f) value = "NEXT";
        else {
            g.note(what + ": event key " + std::to_string(i + 1) + " has value " + exact_float(v) + " (set_value reaches only 0..4)");
            value = "STOP";
        }
        g.line(prefix + " ADD " + exact_float(k.time) + " " + value);
        const std::string kp = prefix + "*KEY*" + std::to_string(i + 1);
        if (!k.name.empty()) g.line(kp + "*NAME SET " + k.name);
        if (k.direction != 0) g.line(kp + "*DIRECTION SET " + std::string(k.direction == 1 ? "NORMAL" : "REVERSE"));
        if (k.direction > 2) g.note(what + ": event key direction " + std::to_string(k.direction) + " is not reachable (DIRECTION SET knows BOTH, NORMAL, REVERSE)");
        if (k.pause_length != 0.0f) g.line(kp + "*PAUSE_LENGTH SET " + exact_float(k.pause_length));
    }
}

void emit_stage(Gen& g, const std::string& scene_prefix, const StageDoc& stage) {
    const std::string sp = scene_prefix + "*STAGE";
    if (stage.directors.empty() || stage.directors.front().name != "Default") g.note("stage: the first director is not 'Default'");
    for (std::size_t i = 1; i < stage.directors.size(); ++i) g.line(sp + " ADD " + stage.directors[i].name);
    DirectorDoc def;
    def.open = true;
    for (const auto& d : stage.directors) {
        const std::string dp = sp + "*DIRECTOR*" + d.name;
        if (d.scale != 1.0f) g.note("director " + d.name + ": scale " + exact_float(d.scale) + " (only reachable by rescaling its keys)");
        for (const auto& op : director_table().ops()) {
            if (op.verb != "SET" || !op.emit || op.path == "NAME") continue;
            const auto a = op.emit(d), b = op.emit(def);
            if (a && b && *a != *b) g.line(dp + "*" + op.path + " SET " + *a);
        }
        for (const auto& a : d.actions) {
            g.line(dp + "*ACTION ADD " + a.name);
            emit_channel(g, dp + "*ACTION*" + a.name, a.events, "director " + d.name + " action " + a.name);
        }
        emit_event_keys(g, dp, d.events, "director " + d.name);
    }
    if (stage.duration_active) g.line(sp + "*DURATION_ACTIVE SET 1");
    if (stage.duration != 10.0) g.line(sp + "*DURATION SET " + exact_double(stage.duration));
    if (!stage.devices.empty()) g.note("stage: " + std::to_string(stage.devices.size()) + " AN_DEVICE blocks (DEVICE commands not reconstructed)");
}

bool has_animation_groups(const ContainerDoc& c);

// `tp` is the container's tree location (`SCENE*<loc>*TREE*<path>`), also the object location of DIRECTOR*<d>*OBJECT SET
void emit_animation(Gen& g, const std::string& tp, const ContainerDoc& c, const std::string& first_director) {
    const bool any_group = has_animation_groups(c);
    if (!c.animation && !any_group && !c.director) return;
    g.line(tp + "*ANIMATION CREATE");
    if (c.director && *c.director != first_director) {
        const std::string scene_prefix = tp.substr(0, tp.find("*TREE*"));
        g.line(scene_prefix + "*STAGE*DIRECTOR*" + *c.director + "*OBJECT SET " + tp);
    }
    if (!c.director) {
        // groups without a director are what CONTAINER::Create_animation leaves on a container that is not part of a scene (the clipboard); in a scene the
        // state is reached by taking the object out of the director again (AN_DIRECTOR::Remove)
        const std::string scene_prefix = tp.substr(0, tp.find("*TREE*"));
        g.line(scene_prefix + "*STAGE*DIRECTOR*" + first_director + "*OBJECT REMOVE " + tp);
    }
    // groups that exist in the target; groups the engine creates but the target lacks are found by the final comparison
    const std::string ap = tp + "*ANIMATION";
    if (c.animation) {
        if (c.animation->offset != 0.0f) g.line(ap + "*OFFSET SET " + exact_float(c.animation->offset));
        emit_channel(g, ap + "*VISIBLE", c.animation->active, tp + " visibility");
    }
    const auto group = [&](const std::optional<AnimGroup>& grp, const std::string& name, const std::vector<std::string>& channel_paths) {
        if (!grp) return;
        for (std::size_t i = 0; i < grp->channels.size(); ++i) {
            const AnimChannel& ch = grp->channels[i];
            if (i < channel_paths.size()) emit_channel(g, ap + "*" + channel_paths[i], ch, tp + " " + name);
            else if (!ch.keys.empty() || !header_is_default(ch)) g.note(tp + " " + name + ": channel " + std::to_string(i) + " has keys / header (channel names of this group not reconstructed)");
        }
    };
    group(c.transformation.position.animation, "position", {"TRANSFORMATION*POSITION*POSITION"});
    group(c.transformation.rotation.animation, "rotation", {"TRANSFORMATION*ROTATION*ROTATION"});
    group(c.transformation.scaling.animation, "scaling", {"TRANSFORMATION*SCALING*SCALING"});
    if (c.alpha) group(c.alpha->object.animation, "alpha", {"ALPHA*ALPHA"});
    if (c.window_mask) group(c.window_mask->object.animation, "window mask", {"WINDOW_MASK*XPOS", "WINDOW_MASK*YPOS", "WINDOW_MASK*WIDTH", "WINDOW_MASK*HEIGHT"});
    if (c.texture)
        group(c.texture->object.animation, "texture",
              {"TEXTURE*POSITION_X", "TEXTURE*POSITION_Y", "TEXTURE*ROTATION_X", "TEXTURE*ROTATION_Y", "TEXTURE*ROTATION_Z", "TEXTURE*SCALING_X", "TEXTURE*SCALING_Y", "TEXTURE*BLEND_VALUE",
               "TEXTURE*EFFECT_TYPE", "TEXTURE*EFFECT_VALUE"});
    if (c.expert) group(c.expert->object.animation, "expert", {"EXPERT*WIREFRAME", "EXPERT*WIREFRAME_WIDTH", "EXPERT*BACKSIDE", "EXPERT*TWOSIDED_LIGHTING", "EXPERT*ZBUFFER_DRAW"});
    if (c.key) group(c.key->object.animation, "key", {"KEY*USE_RGB", "KEY*USE_KEY", "KEY*AUTOMATIC_ALPHA", "KEY*ALPHA"});
    if (std::holds_alternative<MaterialDoc>(c.material))
        group(std::get<MaterialDoc>(c.material).animation, "material", {"MATERIAL*AMBIENT", "MATERIAL*DIFFUSE", "MATERIAL*SPECULAR", "MATERIAL*EMISSION", "MATERIAL*ALPHA", "MATERIAL*SHININESS"});
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
        const auto& geo = std::get<GeometryDoc>(c.geometry->object);
        if (geo.animation && geo.animation->plugin)
            for (const auto& nc : geo.animation->plugin->channels)
                emit_channel(g, ap + "*GEOMETRY*" + nc.name, nc.channel, tp + " geometry plugin parameter " + nc.name);
    }
    if (c.function)
        for (const auto& fp : c.function->plugins)
            if (fp.animation && fp.plugin)
                for (const auto& nc : fp.animation->channels)
                    emit_channel(g, ap + "*FUNCTION*" + fp.plugin->name + "*" + nc.name, nc.channel, tp + " function plugin " + fp.plugin->name + " parameter " + nc.name);
}

bool has_animation_groups(const ContainerDoc& c) {
    if (c.function)
        for (const auto& fp : c.function->plugins)
            if (fp.animation) return true;
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).animation) return true;
    return c.transformation.position.animation || c.transformation.rotation.animation || c.transformation.scaling.animation || (c.alpha && c.alpha->object.animation) ||
           (c.texture && c.texture->object.animation) || (c.expert && c.expert->object.animation) || (c.window_mask && c.window_mask->object.animation) ||
           (c.key && c.key->object.animation) || (std::holds_alternative<MaterialDoc>(c.material) && std::get<MaterialDoc>(c.material).animation);
}

// One container. CONTAINER::Create_animation (ANIMATION CREATE here) gives an animation group to every object the container holds at that moment, and an object created
// afterwards has none, so the objects whose group is in the target are made before it and the others after it (phase 1 / phase 2). Without animation everything is phase 1.
void emit_container(Gen& g, const std::string& tree_prefix, const ContainerDoc& c, const ContainerDoc& def, const std::string& first_director) {
    const auto& tp = tree_prefix;
    g.line(tp + "*NAME SET " + c.name);
    if (c.active != def.active) g.line(tp + "*ACTIVE SET " + std::to_string(c.active));
    if (c.open != def.open) g.line(tp + "*OPEN SET " + std::to_string(c.open));
    if (c.locked != def.locked) g.line(tp + "*LOCK SET " + std::to_string(c.locked));
    if (c.rotation_order != def.rotation_order) g.line(tp + "*ROTATION_ORDER SET " + std::string(c.rotation_order == 1 ? "ZYX" : "XYZ"));
    {
        // the centre first; CENTER SET also moves the position (TRANSFORMATION::set_center), so with a non-default centre the position is always written after it, even when it is zero
        TransformationDoc def_t = def.transformation;
        if (!(c.transformation.center == def.transformation.center)) def_t.position.pos = {c.transformation.position.pos.x + 1.0f, c.transformation.position.pos.y, c.transformation.position.pos.z};
        emit_table(g, tp + "*TRANSFORMATION", transformation_table(), c.transformation, def_t, {"CENTER"});
    }
    const bool need_create = c.animation || has_animation_groups(c) || c.director;
    const auto in_phase = [&](int phase, bool has_group) { return phase == 1 ? (!need_create || has_group) : (need_create && !has_group); };
    const bool image_texture = c.texture && std::holds_alternative<std::string>(c.texture->object.image);
    const bool picture_geometry = c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3;

    const auto slots = [&](int phase) {
        if (std::holds_alternative<std::string>(c.material) && phase == 1) g.line(tp + "*MATERIAL SET " + std::get<std::string>(c.material));
        else if (std::holds_alternative<MaterialDoc>(c.material) && in_phase(phase, static_cast<bool>(std::get<MaterialDoc>(c.material).animation))) {
            g.line(tp + "*MATERIAL SET");
            emit_material(g, tp + "*MATERIAL", std::get<MaterialDoc>(c.material), native::material_default());
        }
        // A texture with a pool image is made by `IMAGE SET`, which also creates the picture geometry (CONTAINER::Update_texture_geom); it comes before the geometry
        if (c.texture && !image_texture && phase == 1) g.note(tp + ": texture without a pool image (TEXTURE SET needs a source texture, IMAGE SET an image)");
        if (image_texture && (picture_geometry ? phase == 1 : in_phase(phase, static_cast<bool>(c.texture->object.animation)))) {
            g.line(tp + "*IMAGE SET " + std::get<std::string>(c.texture->object.image));
            TextureDoc def_texture = native::texture_default();
            def_texture.image = c.texture->object.image;
            emit_table(g, tp + "*TEXTURE", texture_table(), c.texture->object, def_texture);
            if (c.texture->active != 1) g.line(tp + "*TEXTURE*ACTIVE SET " + std::to_string(c.texture->active));
        }
        if (c.geometry && phase == 1) {
            if (std::holds_alternative<std::string>(c.geometry->object)) {
                g.line(tp + "*GEOM SET GEOM*" + std::get<std::string>(c.geometry->object));
            } else {
                const auto& geo = std::get<GeometryDoc>(c.geometry->object);
                const std::string gp = tp + "*GEOM";
                if (geo.type == 3 && std::holds_alternative<std::monostate>(geo.data) && !geo.geom) {
                    // The picture geometry takes no GEOM command (CONTAINER::command 0057B9D0: "Container holds no GEOM reference" for type 3), so its header is what
                    // Geompool::Create_built_in_object made (image_geometry); a field that differs cannot be written and is reported
                    if (!image_texture) g.line(gp + " SET BUILT_IN*GEOM*IMAGE");
                    for (const auto& rel : table_differences(geometry_table_for_generator(), geo, image_geometry()))
                        g.note(tp + ": picture geometry field not reachable by command (GEOM on a picture geometry is refused): GEOM" + rel);
                } else if (std::holds_alternative<GeomText>(geo.data)) {
                    g.line(gp + " SET BUILT_IN*GEOM*TEXT");
                    const GeometryDoc def_geo = default_text_geometry(g.cfg);
                    emit_table(g, gp, geometry_table_for_generator(), geo, def_geo);
                    const auto& t = std::get<GeomText>(geo.data);
                    const auto& dt = std::get<GeomText>(def_geo.data);
                    emit_table(g, gp, geom_text_table(), t, dt);
                    if (std::holds_alternative<MaterialDoc>(t.material) && std::holds_alternative<MaterialDoc>(dt.material))
                        emit_material(g, gp + "*DROP_SHADOW*MATERIAL", std::get<MaterialDoc>(t.material), std::get<MaterialDoc>(dt.material));
                } else if (std::holds_alternative<GeomClock>(geo.data) && geo.type == 5 && !geo.geom) {
                    // built-in CLOCK (Create_built_in_object, GEOM_CLOCK 0049AB70), then the GEOM_CLOCK::_command 0049AE10 words that differ from the constructor
                    g.line(gp + " SET BUILT_IN*GEOM*CLOCK");
                    emit_table(g, gp, geometry_table_for_generator(), geo, clock_geometry());
                    const auto& ck = std::get<GeomClock>(geo.data);
                    if (ck.format != "h:m:s:t") g.line(gp + "*FORMAT SET " + ck.format);
                    if (ck.font) g.line(gp + "*FONT SET " + *ck.font);
                    if (ck.clock) g.line(gp + "*CLOCK SET " + *ck.clock);
                    if (ck.kerning != 0.0f) {
                        char buf[64];
                        std::snprintf(buf, sizeof buf, "%.9g", static_cast<double>(ck.kerning));
                        g.line(gp + "*KERNING SET " + buf);
                    }
                    if (ck.orientation == 2) g.line(gp + "*ORIENTATION SET RIGHT");
                    else if (ck.orientation == 3) g.line(gp + "*ORIENTATION SET CENTER");
                    else if (ck.orientation != 1) g.note(tp + ": clock orientation " + std::to_string(ck.orientation) + " (only LEFT, RIGHT and CENTER can be set)");
                } else if (std::holds_alternative<EPolygon>(geo.data) && geo.type == 6 && !geo.geom) {
                    // built-in POLYGON (Create_built_in_object, EPolygon 005AD5D0); the splines are drawn with the mouse in the spline editor's window, no command makes them
                    g.line(gp + " SET BUILT_IN*GEOM*POLYGON");
                    emit_table(g, gp, geometry_table_for_generator(), geo, polygon_geometry());
                    const auto& poly = std::get<EPolygon>(geo.data);
                    if (!poly.splines.empty()) g.note(tp + ": polygon with " + std::to_string(poly.splines.size()) + " splines (spline points are drawn in the spline editor's window; no command makes them)");
                    if (poly.max_splines != 1u) g.note(tp + ": polygon maximum spline count " + std::to_string(poly.max_splines) + " (a spline editor's SET_OBJECT raises it to 1000)");
                } else if (std::holds_alternative<GeomPlugin>(geo.data) && std::get<GeomPlugin>(geo.data).plugin) {
                    const PluginRecord& pr = *std::get<GeomPlugin>(geo.data).plugin;
                    g.line(gp + " SET BUILT_IN*GEOM*" + pr.name);
                    GeometryDoc def_geo;
                    def_geo.name = "Plugin";
                    def_geo.detail_setting = 999;
                    def_geo.lod_used = 1;
                    def_geo.texcoord_scale = 1;
                    def_geo.shading = 1;
                    def_geo.shading_angle = 60.0f;
                    def_geo.type = 4;
                    emit_table(g, gp, geometry_table_for_generator(), geo, def_geo);
                    const auto schema = g.catalog ? g.catalog("GEOM", pr.name) : std::nullopt;
                    PluginRecord defaults;
                    defaults.name = pr.name;
                    if (schema) defaults.parameters = schema->parameters;
                    for (const auto& cmd : plugin_parameter_commands(pr, defaults)) g.line(gp + "*" + cmd);
                } else {
                    g.note(tp + ": geometry of an unsupported kind (type " + std::to_string(geo.type) + ")");
                }
            }
            const bool picture = std::holds_alternative<GeometryDoc>(c.geometry->object) && std::get<GeometryDoc>(c.geometry->object).type == 3;
            if (c.geometry->active != 1) {
                if (picture) g.note(tp + ": picture geometry ACTIVE " + std::to_string(c.geometry->active) + " not reachable by command (GEOM on a picture geometry is refused)");
                else g.line(tp + "*GEOM*ACTIVE SET " + std::to_string(c.geometry->active));
            }
        }
        if (c.alpha && in_phase(phase, static_cast<bool>(c.alpha->object.animation))) {
            g.line(tp + "*ALPHA SET");
            emit_table(g, tp + "*ALPHA", alpha_table(), c.alpha->object, AlphaDoc{});
            if (c.alpha->active != 1) g.line(tp + "*ALPHA*ACTIVE SET " + std::to_string(c.alpha->active));
        }
        if (c.key && in_phase(phase, static_cast<bool>(c.key->object.animation))) {
            g.line(tp + "*KEY SET");
            emit_table(g, tp + "*KEY", key_table(), c.key->object, KeyDoc{});
            if (c.key->active != 1) g.line(tp + "*KEY*ACTIVE SET " + std::to_string(c.key->active));
        }
        if (c.window_mask && in_phase(phase, static_cast<bool>(c.window_mask->object.animation))) {
            g.line(tp + "*WINDOW_MASK SET");
            WindowMaskDoc def_mask;
            def_mask.width = def_mask.height = 10.0f;
            def_mask.inherit = 1;
            emit_table(g, tp + "*WINDOW_MASK", window_mask_table(), c.window_mask->object, def_mask);
            if (c.window_mask->active != 1) g.line(tp + "*WINDOW_MASK*ACTIVE SET " + std::to_string(c.window_mask->active));
            if (c.window_mask->object.track_container) g.note(tp + ": window mask tracks a container (not reproduced)");
        }
        if (c.cache_source && phase == 1) {
            g.line(tp + "*MASK_SOURCE SET");
            emit_table(g, tp + "*MASK_SOURCE", cache_source_table(), c.cache_source->object, CacheLayerDoc{1});
            if (c.cache_source->active != 1) g.line(tp + "*MASK_SOURCE*ACTIVE SET " + std::to_string(c.cache_source->active));
        }
        if (c.cache_target && phase == 1) {
            g.line(tp + "*MASK_TARGET SET");
            emit_table(g, tp + "*MASK_TARGET", cache_target_table(), c.cache_target->object, CacheLayerDoc{1});
            if (c.cache_target->active != 1) g.line(tp + "*MASK_TARGET*ACTIVE SET " + std::to_string(c.cache_target->active));
        }
        if (c.priority_active && phase == 1) {
            g.line(tp + "*PRIORITY SET");
            if (*c.priority_active != 1) g.line(tp + "*PRIORITY*ACTIVE SET " + std::to_string(*c.priority_active));
        }
        if (c.function) {
            // ANIMATION CREATE gives every plugin that exists at that moment an animation (FUNCTION::Create_animation 005C4530), a plugin added later has none: the plugins with an
            // animation come first. When an animated plugin follows an unanimated one no command order reaches it; the split that leaves fewer plugins wrong is used.
            const auto& plugins = c.function->plugins;
            std::size_t first_plain = plugins.size(), last_animated = 0;
            bool any_animated = false;
            for (std::size_t i = 0; i < plugins.size(); ++i) {
                if (plugins[i].animation) {
                    any_animated = true;
                    last_animated = i + 1;
                } else if (first_plain == plugins.size()) {
                    first_plain = i;
                }
            }
            std::size_t split = any_animated ? first_plain : 0;
            if (any_animated) {
                std::size_t plain_before = 0, animated_after = 0;
                for (std::size_t i = 0; i < last_animated; ++i) plain_before += plugins[i].animation ? 0 : 1;
                for (std::size_t i = first_plain; i < plugins.size(); ++i) animated_after += plugins[i].animation ? 1 : 0;
                if (plain_before < animated_after) split = last_animated;
                if (std::min(plain_before, animated_after) != 0) g.note(tp + ": function plugins whose animation exists are not a prefix of the list (FUNC_PLUGIN::Create_animation cannot be called for one plugin)");
            }
            if (!need_create) emit_functions(g, tp, c.function);
            else if (phase == 1) emit_functions(g, tp, c.function, 0, split);
            else emit_functions(g, tp, c.function, split);
        }
        if (c.expert && in_phase(phase, static_cast<bool>(c.expert->object.animation))) {
            g.line(tp + "*EXPERT SET");
            ExpertDoc def_expert;  // EXPERT::EXPERT 005C2740
            def_expert.use_display_list = Flag(g.cfg.use_displaylist != 0);
            def_expert.backside = Flag(!c.expert->object.backside);  // the creation default depends on cached render state: always written
            emit_table(g, tp + "*EXPERT", expert_table(), c.expert->object, def_expert, {"BACKSIDE"});
            if (c.expert->active != 1) g.line(tp + "*EXPERT*ACTIVE SET " + std::to_string(c.expert->active));
        }
    };
    slots(1);
    emit_animation(g, tp, c, first_director);  // ANIMATION CREATE, the director assignment, the keys
    if (need_create) slots(2);
    if (c.shader) g.note(tp + ": SHADER (commands not reconstructed)");
    if (c.shadow_caster || c.shadow_receiver || c.projector || c.projection_target || c.clipper_target) g.note(tp + ": shadow / projector / clipper target (commands not reconstructed)");
    if (c.georef) g.note(tp + ": GEOREF (commands not reconstructed)");
    if (c.extrusion) g.note(tp + ": EXTRUSION (commands not reconstructed)");
}
void walk(Gen& g, const std::string& scene_prefix, const std::vector<ContainerNode>& nodes, const std::string& parent_path, const ContainerDoc& def, const std::string& first_director) {
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const std::string path = path_of(parent_path, i);
        if (parent_path.empty() && i == 0) g.line(scene_prefix + "*TREE ADD");
        else if (i == 0) g.line(scene_prefix + "*TREE*" + parent_path + " ADD RIGHT");
        else g.line(scene_prefix + "*TREE*" + path_of(parent_path, i - 1) + " ADD BOTTOM");
        emit_container(g, scene_prefix + "*TREE*" + path, nodes[i].container, def, first_director);
        walk(g, scene_prefix, nodes[i].children, path, def, first_director);
    }
}

// The animation of the scene's own objects LIGHT1..8 and CAMERA1..16 (LIGHT::command 005D97F0 / Rendercamera::command 00624EB0 below `ANIMATION`): `UPDATE` creates the
// AN_LIGHT / AN_CAMERA (Create_animation puts the object into the first director), the channels are named as the objects name them. Only the animation and the director are
// emitted here; the other members of these objects (position, direction, colour ...) are not part of this generator.
void emit_object_animation(Gen& g, const std::string& scene_prefix, const char* word, std::size_t number, const std::optional<AnimGroup>& animation, const std::optional<std::string>& director,
                           const std::vector<std::string>& names, const std::string& first_director) {
    if (!animation && !director) return;
    const std::string object = scene_prefix + "*" + word + std::to_string(number);
    const std::string what = std::string(word) + std::to_string(number);
    g.line(object + "*ANIMATION UPDATE");
    if (!director) g.note(what + ": no director although it has an animation object (AN_DIRECTOR::Remove of a light / camera is not reconstructed)");
    else if (*director != first_director) g.note(what + ": director " + *director + " (DIRECTOR OBJECT SET takes containers only)");
    if (!animation) return;
    for (std::size_t i = 0; i < animation->channels.size(); ++i) {
        const AnimChannel& ch = animation->channels[i];
        if (i < names.size()) emit_channel(g, object + "*ANIMATION*" + names[i], ch, what + " animation");
        else if (!ch.keys.empty() || !header_is_default(ch)) g.note(what + ": channel " + std::to_string(i) + " has keys / header (channel names not reconstructed)");
    }
}

}  // namespace

GeneratedScript generate_script(const SceneDoc& target, const SceneConfig& config, const std::string& location, const PluginCatalog& catalog, const std::string& scratch_image) {
    GeneratedScript out;
    SceneEditor editor = SceneEditor::new_scene(config, location);
    editor.set_plugin_catalog(catalog);
    SceneEditor::Impl scratch;  // simulation scratch: only used for ops that need an Impl
    Gen g{out, config, catalog, scratch, editor, scratch_image};
    const SceneDoc def = default_scene(config);
    const std::string scene_prefix = "SCENE*" + location;
    emit_stage(g, scene_prefix, target.stage);
    walk(g, scene_prefix, target.tree.roots, "", default_container(config), std::string("Default"));  // the native new scene's first director
    {
        static const std::vector<std::string> light_names = {"POSITION", "ROTATION", "EXPONENT", "CONST_ATTENUATION", "LINEAR_ATTENUATION", "QUAD_ATTENUATION", "COLOR", "ACTIVE"};
        static const std::vector<std::string> camera_names = {"POSITION", "PAN", "TILT", "TWIST", "ZOOM", "FOCAL_PLANE_NEAR", "FOCAL_RANGE_NEAR", "FOCAL_VALUE_NEAR", "FOCAL_PLANE_FAR", "FOCAL_RANGE_FAR", "FOCAL_VALUE_FAR"};
        for (std::size_t i = 0; i < target.lights.size(); ++i)
            emit_object_animation(g, scene_prefix, "LIGHT", i + 1, target.lights[i].animation, target.lights[i].director, light_names, "Default");
        for (std::size_t i = 0; i < target.cameras.size(); ++i)
            emit_object_animation(g, scene_prefix, "CAMERA", i + 1, target.cameras[i].animation, target.cameras[i].director, camera_names, "Default");
    }
    emit_table(g, scene_prefix, scene_table(), target, def);
    emit_material(g, scene_prefix + "*BACKGROUND*COLOR", target.background_color, def.background_color);
    {
        // TEXTURE::command QUALITY acts on the texture's picture, so the background texture quality (1 in the new scene) can only change while an image is set. A scene
        // whose quality differs and that has no image is reached by setting `scratch_image`, the quality, and resetting the image (IMAGE RESET = set_image(null), which
        // keeps the quality). The scratch image has to exist in the pool of the unit the script runs on.
        const std::string bgp = scene_prefix + "*BACKGROUND*IMAGE";
        const TextureDoc& bg = target.background_image;
        if (std::holds_alternative<std::monostate>(bg.image) && bg.quality != def.background_image.quality) {
            if (g.scratch_image.empty()) {
                g.note(bgp + ": quality " + std::to_string(bg.quality) + " without an image needs a scratch pool image (QUALITY SET acts on the image)");
                TextureDoc t2 = bg;
                t2.quality = def.background_image.quality;
                emit_table(g, bgp, texture_table(), t2, def.background_image);
            } else {
                g.line(bgp + "*IMAGE SET " + g.scratch_image);
                TextureDoc t2 = bg, d2 = def.background_image;
                t2.image = d2.image = g.scratch_image;
                emit_table(g, bgp, texture_table(), t2, d2);
                g.line(bgp + "*IMAGE RESET");
            }
        } else {
            emit_table(g, bgp, texture_table(), bg, def.background_image, {"IMAGE"});
        }
    }
    emit_functions(g, scene_prefix, target.function);
    out.result = editor.document();
    return out;
}

}  // namespace videlicet::scene_edit
