// A5b: KEY UPDATE and the other recording / group commands of the animation (see anim_update.hpp for the function addresses).
#include "anim_update.hpp"

#include "anim_ops.hpp"
#include "stage_data.hpp"
#include "videlicet/runtime.hpp"

#include <bit>
#include <cmath>
#include <cstdio>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

double g_refresh_rate = 1001.0 / 60000.0;

// AN_CHANNEL_BASE::calculate_animation_time (swing / loop folding), as the runtime's FloatTrack::sample does it
double animation_time(const AnimChannel& ch, double seconds) {
    const double period = static_cast<double>(ch.keys.back().time) * (ch.swing ? 2 : 1);
    if (ch.loop) {
        if (period == 0) return seconds;
        const double total = ch.loop_counter * period;
        if (seconds > total) seconds = total - 0.0001;
        seconds = (seconds / period - std::trunc(seconds / period)) * period;
    }
    if (ch.swing && seconds > period * 0.5) seconds = period - seconds;
    return seconds;
}

scene::BezierHandle to_scene(const BezierHandle& h) {
    scene::BezierHandle out;
    out.left_angle = h.left_angle;
    out.left_weight = h.left_weight;
    out.left_mode = h.left_mode;
    out.right_angle = h.right_angle;
    out.right_weight = h.right_weight;
    out.right_mode = h.right_mode;
    out.extra = h.lock_mode;
    return out;
}

// The runtime's view of a document channel (what scene::read makes of the same bytes); `component` selects a scalar lane of a vector kind
scene::Channel to_scene(const AnimChannel& ch, std::size_t component) {
    scene::Channel out;
    out.swing = static_cast<bool>(ch.swing);
    out.loop = static_cast<bool>(ch.loop);
    out.loop_count = ch.loop_counter;
    for (const auto& k : ch.keys) {
        scene::Keyframe key;
        key.time = k.time;
        switch (ch.kind) {
            case ChannelKind::Pos: key.value = {k.value[0], k.value[1], k.value[2]}; break;
            case ChannelKind::Scale: key.value = {k.scale.x, k.scale.y, k.scale.z}; break;
            case ChannelKind::Rotate: key.value = {component == 0 ? k.rotation.x : component == 1 ? k.rotation.y : k.rotation.z}; break;
            default: key.value = {k.value[0]}; break;
        }
        key.has_easing = true;
        key.shape = to_scene(k.handle);
        key.speed = to_scene(k.speed_handle);
        key.time_locked = k.locked ? 1 : 0;
        key.speed_enabled = k.use_speed_handle ? 1 : 0;
        key.name = k.name;
        out.keys.push_back(std::move(key));
    }
    return out;
}

KeyValue float_value(float f) {
    KeyValue v;
    v.f[0] = f;
    return v;
}
KeyValue int_value(std::int32_t i) {
    KeyValue v;
    v.i = i;
    return v;
}
KeyValue vec_value(const Vec3& p) {
    KeyValue v;
    v.f = {p.x, p.y, p.z, 0.0f};
    return v;
}

void assign(AnimKey& k, ChannelKind kind, const KeyValue& v) {
    switch (kind) {
        case ChannelKind::Float: k.value[0] = v.f[0]; break;
        case ChannelKind::Int:
        case ChannelKind::Flag: k.value[0] = static_cast<float>(v.i); break;
        case ChannelKind::Pos: k.value = {v.f[0], v.f[1], v.f[2], k.value[3]}; break;
        case ChannelKind::Rotate: k.rotation = {v.f[0], v.f[1], v.f[2]}; break;
        case ChannelKind::Scale:
            k.scale.x = v.f[0];
            k.scale.y = v.f[1];
            k.scale.z = v.f[2];
            k.scale.locking = v.locking;
            break;
        case ChannelKind::Color: k.value = v.f; break;
        default: throw Unreconstructed("KEY UPDATE on " + channel_object_type(kind) + " channels is not reconstructed");
    }
}

const char* recompute_text = "ANIMATOR RECOMPUTE %f";

}  // namespace

void set_time_refresh_rate(double seconds) { g_refresh_rate = seconds; }
double time_refresh_rate() { return g_refresh_rate; }

KeyValue key_value_of(const AnimKey& k, ChannelKind kind) {
    KeyValue v;
    switch (kind) {
        case ChannelKind::Int:
        case ChannelKind::Flag: v.i = static_cast<std::int32_t>(k.value[0]); break;
        case ChannelKind::Rotate: v.f = {k.rotation.x, k.rotation.y, k.rotation.z, 0.0f}; break;
        case ChannelKind::Scale:
            v.f = {k.scale.x, k.scale.y, k.scale.z, 0.0f};
            v.locking = k.scale.locking;
            break;
        default: v.f = k.value; break;
    }
    return v;
}

struct ChannelSampler::Impl {
    AnimChannel ch;
    std::optional<runtime::FloatTrack> f;                // Float
    std::array<std::optional<runtime::FloatTrack>, 3> r;  // Rotate: the three AN_CHANNEL_DATA lanes
    std::optional<runtime::IntegerTrack> i;
    std::optional<runtime::PositionTrack> p;
    std::optional<runtime::ScaleTrack> s;
};

ChannelSampler::ChannelSampler(const AnimChannel& ch) : impl_(std::make_shared<Impl>()) {
    impl_->ch = ch;
    if (ch.keys.size() < 2) return;
    switch (ch.kind) {
        case ChannelKind::Float: impl_->f.emplace(to_scene(ch, 0), 0.01); break;
        case ChannelKind::Int: impl_->i.emplace(to_scene(ch, 0)); break;
        case ChannelKind::Pos: impl_->p.emplace(to_scene(ch, 0)); break;
        case ChannelKind::Scale: impl_->s.emplace(to_scene(ch, 0)); break;
        case ChannelKind::Rotate:
            for (std::size_t c = 0; c < 3; ++c) impl_->r[c].emplace(to_scene(ch, c), 0.01);
            break;
        default: break;
    }
}

Vec3 quaternion_rotation_between(const AnimKey& before, const AnimKey& after, double time) {
    // AN_CHANNEL_ROTATE::DoAnimateCalculation 004296C0: t = (time - before) / (after - before) as the float parameter, the extra spins of the key before
    const auto t = static_cast<float>((time - static_cast<double>(before.time)) / (static_cast<double>(after.time) - static_cast<double>(before.time)));
    const auto r = runtime::quaternion_rotation({before.rotation.x, before.rotation.y, before.rotation.z}, {after.rotation.x, after.rotation.y, after.rotation.z}, t,
                                                static_cast<std::int32_t>(before.extra_spins));
    return {r[0], r[1], r[2]};
}

std::optional<KeyValue> channel_value_at(const AnimChannel& ch, double time) { return ChannelSampler(ch).at(time); }

std::optional<KeyValue> ChannelSampler::at(double time) const {
    const AnimChannel& ch = impl_->ch;
    if (ch.keys.size() < 2) return std::nullopt;
    const auto sample = [&](const AnimChannel&, std::size_t component, double) -> std::optional<float> {
        return ch.kind == ChannelKind::Rotate ? impl_->r[component]->sample(time) : impl_->f->sample(time);
    };
    switch (ch.kind) {
        case ChannelKind::Float: {
            const auto v = sample(ch, 0, 0.01);
            if (!v) return std::nullopt;
            return float_value(*v);
        }
        case ChannelKind::Int: {
            const auto v = impl_->i->sample(time);
            if (!v) return std::nullopt;
            return int_value(*v);
        }
        case ChannelKind::Flag: {  // AN_CHANNEL_FLAG::DoAnimateCalculation 0041EB90: the last key reached; a key within 0.01 s after the time counts as reached
            const double t = animation_time(ch, time);
            const auto reached = [&](const AnimKey& k) {
                return !(static_cast<double>(k.time) > t) || std::fabs(static_cast<double>(k.time - static_cast<float>(t))) <= static_cast<double>(0.0099999998f);
            };
            std::size_t at = 0;
            for (std::size_t i = 1; i < ch.keys.size() && reached(ch.keys[i]); ++i) at = i;
            return int_value(static_cast<std::int32_t>(ch.keys[at].value[0]));
        }
        case ChannelKind::Color: {  // AN_CHANNEL_COLOR::DoAnimateCalculation 0041A810: linear between the neighbours, the ends hold
            const double t = animation_time(ch, time);
            KeyValue v;
            if (static_cast<double>(ch.keys.front().time) > t) {
                v.f = ch.keys.front().value;
                return v;
            }
            for (std::size_t i = 1; i < ch.keys.size(); ++i) {
                if (!(static_cast<double>(ch.keys[i].time) > t)) continue;
                const AnimKey& a = ch.keys[i - 1];
                const AnimKey& b = ch.keys[i];
                const double factor = 1.0 / (static_cast<double>(b.time) - static_cast<double>(a.time)) * (t - static_cast<double>(a.time));
                for (std::size_t c = 0; c < 4; ++c) v.f[c] = static_cast<float>((b.value[c] - a.value[c]) * factor + a.value[c]);
                return v;
            }
            v.f = ch.keys.back().value;
            return v;
        }
        case ChannelKind::Pos: {
            const auto p = impl_->p->sample(time);
            if (!p) return std::nullopt;
            KeyValue v;
            v.f = {static_cast<float>((*p)[0]), static_cast<float>((*p)[1]), static_cast<float>((*p)[2]), 0.0f};
            return v;
        }
        case ChannelKind::Scale: {
            const auto p = impl_->s->sample(time);
            if (!p) return std::nullopt;
            KeyValue v;
            v.f = {static_cast<float>((*p)[0]), static_cast<float>((*p)[1]), static_cast<float>((*p)[2]), 0.0f};
            return v;
        }
        case ChannelKind::Rotate: {  // AN_CHANNEL_ROTATE::DoAnimateCalculation 004296C0: three AN_CHANNEL_DATA splines (rebuild_frame_values 0042A020, closeness 0.01) unless the
                                     // key before the time interpolates as QUATERNION
            const double t = animation_time(ch, time);
            KeyValue v;
            if (static_cast<double>(ch.keys.front().time) > t) return vec_value(ch.keys.front().rotation);
            std::size_t after = ch.keys.size();
            for (std::size_t i = 0; i < ch.keys.size(); ++i)
                if (static_cast<double>(ch.keys[i].time) > t) {
                    after = i;
                    break;
                }
            if (after == ch.keys.size()) return vec_value(ch.keys.back().rotation);
            if (ch.keys[after - 1].interpolation == 1) {  // the key before interpolates as QUATERNION (slerp of the keys' quaternions)
                const auto r = quaternion_rotation_between(ch.keys[after - 1], ch.keys[after], t);
                v.f = {r.x, r.y, r.z, 0.0f};
                return v;
            }
            for (std::size_t c = 0; c < 3; ++c) {
                const auto s = sample(ch, c, 0.01);
                if (!s) return std::nullopt;
                v.f[c] = *s;
            }
            return v;
        }
        default: return std::nullopt;
    }
}

AnimKey* update_key(SceneEditor::Impl& m, AnimChannel& ch, double time, const KeyValue& value) {
    const ChannelKind kind = ch.kind;
    auto& keys = ch.keys;
    const auto equal = [&](const AnimKey& k) {
        AnimKey probe = k;
        assign(probe, kind, value);
        return key_values_equal(kind, k, probe);
    };
    const auto equal_value = [&](const KeyValue& other) {
        AnimKey a, b;
        assign(a, kind, value);
        assign(b, kind, other);
        return key_values_equal(kind, a, b);
    };
    const auto create = [&]() -> AnimKey* {
        AnimKey* k;
        if (kind == ChannelKind::Pos) k = &pos_add_and_setup_keyframe(m.config, ch, time, {value.f[0], value.f[1], value.f[2], 0.0f});
        else {
            k = &insert_key_at(ch, time);
            assign(*k, kind, value);
            if (kind == ChannelKind::Float || kind == ChannelKind::Scale) {
                const std::uint32_t interp = ch.runtime.default_interpolate.value_or(0u);
                handle_set_left_mode(k->handle, interp);
                handle_set_right_mode(k->handle, interp);
            } else if (kind == ChannelKind::Rotate) k->interpolation = ch.runtime.default_rotate_interpolation;
        }
        rebuild_channel(ch);
        return k;
    };
    const auto recompute = [&](const AnimKey& k) {  // AN_CHANNEL_POS::Update_key: command_cb("ANIMATOR RECOMPUTE %f") after a key took the value
        if (kind != ChannelKind::Pos) return;
        char text[64];
        std::snprintf(text, sizeof text, recompute_text, static_cast<double>(k.time));
        stage_engine_commands(m).push_back(text);
    };
    if (keys.size() == 1 && equal(keys[0])) {  // one key of that value: it moves to the time
        keys[0].time = static_cast<float>(time);
        rebuild_channel(ch);
        return &keys[0];
    }
    if (keys.empty()) return create();
    int where = 1;
    std::size_t idx = keys.size() - 1;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (key_time_equal(keys[i].time, time)) {  // a key within 0.01 s takes the value and the time
            assign(keys[i], kind, value);
            keys[i].time = static_cast<float>(time);
            rebuild_channel(ch);
            recompute(keys[i]);
            return &keys[i];
        }
        if (static_cast<double>(keys[i].time) > time) {
            where = 0;
            idx = i;
            break;
        }
    }
    AnimKey& cur = keys[idx];  // the first key after the time, or the last key when the time is behind every key
    if (!equal(cur)) {
        // the channel evaluated at the time (Animate): when the key on the other side exists and the evaluation already gives the value, nothing is recorded
        const bool neighbour = where == 1 ? idx + 1 < keys.size() : idx > 0;
        if (neighbour) {
            const auto current = channel_value_at(ch, time);
            if (current && equal_value(*current)) return nullptr;
        }
        return create();
    }
    if (where == 0) {
        if (idx + 1 < keys.size() && equal(keys[idx + 1])) {  // the run of equal values that starts at cur begins at the time now
            cur.time = static_cast<float>(time);
            rebuild_channel(ch);
            return &keys[idx + 1];
        }
        if (idx > 0 && equal(keys[idx - 1])) return nullptr;  // the value is held across the time already
        return create();
    }
    if (idx > 0 && equal(keys[idx - 1])) {  // the run of equal values that ends at the last key ends at the time now
        cur.time = static_cast<float>(time);
        rebuild_channel(ch);
        return &cur;
    }
    if (idx + 1 < keys.size() && equal(keys[idx + 1])) return nullptr;
    return create();
}

namespace {

AnimKey* update_slot(SceneEditor::Impl& m, std::optional<AnimGroup>& group, std::size_t slot, double time, const KeyValue& value) {
    if (!group || slot >= group->channels.size()) return nullptr;
    return update_key(m, group->channels[slot], time, value);
}

float percent(float v) { return static_cast<float>(static_cast<double>(v) * 100.0); }

// AN_FUNC_PLUGIN::Update_keyframe 00441340 / AN_GEOM_PLUGIN 004445C0 / AN_SHADER_PLUGIN: every channel takes its parameter's live value by the parameter type
// (1 float, 2 int, 3 flag of a non-null value, 5 flag, 4 colour through Color::set_long 00440350; 6 push button: the channel iterator only advances)
void update_plugin_keyframes(SceneEditor::Impl& m, const std::optional<PluginRecord>& record, std::optional<NamedChannels>& animation, double time, const char* what) {
    if (!animation) return;
    if (!record) throw Unreconstructed(std::string(what) + " KEY UPDATE: the plugin record is gone");
    for (auto& named : animation->channels) {
        const PluginParameter* param = nullptr;
        for (const auto& p : record->parameters)
            if (p.name == named.name) {
                param = &p;
                break;
            }
        if (!param) throw Unreconstructed(std::string(what) + " KEY UPDATE: the parameter " + named.name + " of the animated channel is not in the plugin record");
        switch (param->type) {
            case 1: update_key(m, named.channel, time, float_value(std::bit_cast<float>(param->scalar))); break;
            case 2: update_key(m, named.channel, time, int_value(static_cast<std::int32_t>(param->scalar))); break;
            case 3: update_key(m, named.channel, time, int_value(param->scalar != 0 ? 1 : 0)); break;
            case 5: update_key(m, named.channel, time, int_value(static_cast<std::int32_t>(param->scalar))); break;
            case 4: {
                // Color::set_long reads the long as 0xRRGGBBAA (red from the high byte), while Plugin::Set_Parameter 006078F0 stores the colour as r | g << 8 | b << 16 | a << 24:
                // the key gets the parameter's bytes in reverse order (alpha, blue, green, red). An original defect, kept: AN_FUNC_PLUGIN gives the value back through
                // Color::get_long 00440290, so playback restores the parameter's long unchanged.
                const auto byte = [&](unsigned shift) { return static_cast<float>(static_cast<double>((param->scalar >> shift) & 0xFFu) / 255.0); };
                KeyValue v;
                v.f = {byte(24), byte(16), byte(8), byte(0)};
                update_key(m, named.channel, time, v);
                break;
            }
            default: break;  // no channel for the other types (AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 004422C0)
        }
    }
}

}  // namespace

void update_container_keyframes(SceneEditor::Impl& m, ContainerDoc& c, double time) {
    if (!c.animation) return;
    update_key(m, c.animation->active, time, int_value(c.active != 0 ? 1 : 0));  // CONTAINER::get_active
    // AN_TRANSFORMATION::Update_keyframe 00465940 -> AN_POSITION 00456410 (the position member), AN_ROTATION 00456B50, AN_SCALING 00457780
    update_slot(m, c.transformation.position.animation, 0, time, vec_value(c.transformation.position.pos));
    update_slot(m, c.transformation.rotation.animation, 0, time, vec_value(c.transformation.rotation.rot));
    {
        KeyValue v = vec_value(c.transformation.scaling.scale);
        v.locking = c.transformation.scaling.locking;
        update_slot(m, c.transformation.scaling.animation, 0, time, v);
    }
    if (c.alpha) update_slot(m, c.alpha->object.animation, 0, time, float_value(percent(c.alpha->object.alpha)));  // AN_ALPHA 00410160: alpha * 100
    if (c.expert) {  // AN_EXPERT 0043F140
        auto& e = c.expert->object;
        update_slot(m, e.animation, 0, time, int_value(e.wireframe ? 1 : 0));
        update_slot(m, e.animation, 1, time, float_value(e.wireframe_width));
        update_slot(m, e.animation, 2, time, int_value(e.backside ? 1 : 0));
        update_slot(m, e.animation, 3, time, int_value(e.twosided_lighting ? 1 : 0));
        update_slot(m, e.animation, 4, time, int_value(e.zbuffer_draw ? 1 : 0));
    }
    if (c.window_mask) {  // AN_WindowMask 00467110
        auto& w = c.window_mask->object;
        update_slot(m, w.animation, 0, time, float_value(w.x));
        update_slot(m, w.animation, 1, time, float_value(w.y));
        update_slot(m, w.animation, 2, time, float_value(w.width));
        update_slot(m, w.animation, 3, time, float_value(w.height));
    }
    if (c.shader && c.shader->object.plugin) update_plugin_keyframes(m, c.shader->object.plugin->record, c.shader->object.plugin->animation, time, "SHADER");
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {  // AN_GEOMETRY 00445A10 -> the plugin's AN_GEOM_PLUGIN
        auto& g = std::get<GeometryDoc>(c.geometry->object);
        if (g.animation && std::holds_alternative<GeomPlugin>(g.data)) update_plugin_keyframes(m, std::get<GeomPlugin>(g.data).plugin, g.animation->plugin, time, "GEOMETRY");
    }
    if (c.texture) {  // AN_TEXTURE 00463440
        auto& t = c.texture->object;
        update_slot(m, t.animation, 0, time, float_value(t.map_pos_x));
        update_slot(m, t.animation, 1, time, float_value(t.map_pos_y));
        update_slot(m, t.animation, 2, time, float_value(t.map_rot_x));
        update_slot(m, t.animation, 3, time, float_value(t.map_rot_y));
        update_slot(m, t.animation, 4, time, float_value(t.map_rot_z));
        update_slot(m, t.animation, 5, time, float_value(t.map_scale_x));
        update_slot(m, t.animation, 6, time, float_value(t.map_scale_y));
        if (t.animation && t.animation->channels.size() > 7 && !t.image2)
            throw Unreconstructed("TEXTURE KEY UPDATE: the blend factor member of a texture without a second image is not in the document (TEXTURE A0E is written with a second image only)");
        update_slot(m, t.animation, 7, time, float_value(t.image2 ? percent(t.image2->blend_factor) : 0.0f));
        update_slot(m, t.animation, 8, time, int_value(static_cast<std::int32_t>(t.resolution_type)));
        update_slot(m, t.animation, 9, time, float_value(percent(t.resolution_value)));
    }
    if (std::holds_alternative<MaterialDoc>(c.material)) {  // AN_MATERIAL 00455FF0 (the Material members at float index 15 ambient, 19 diffuse, 23 emission, 27 specular,
                                                             // 31 shininess, 36 alpha): the diffuse colour with alpha 0.0 (tmp_color), the alpha * 100; when enlighted the
                                                             // ambient, specular and emission Colors (their alpha is the constructor's 1.0, Material::Material 005B1B00; the file
                                                             // holds three floats) and the shininess * 0.0078125 * 100
        auto& mat = std::get<MaterialDoc>(c.material);
        if (mat.animation) {
            const auto colour = [](const Vec3& v, float a) {
                KeyValue k;
                k.f = {v.x, v.y, v.z, a};
                return k;
            };
            update_slot(m, mat.animation, 1, time, colour(mat.diffuse, 0.0f));
            update_slot(m, mat.animation, 4, time, float_value(percent(mat.alpha)));
            if (mat.enlighted) {
                update_slot(m, mat.animation, 0, time, colour(mat.ambient, 1.0f));
                update_slot(m, mat.animation, 2, time, colour(mat.specular, 1.0f));
                update_slot(m, mat.animation, 3, time, colour(mat.emission, 1.0f));
                const float scaled = static_cast<float>(static_cast<double>(mat.shininess) * 0.0078125);
                update_slot(m, mat.animation, 5, time, float_value(static_cast<float>(static_cast<double>(scaled) * 100.0)));
            }
        }
    }
    if (c.key) {  // AN_KEY 00446A90
        auto& k = c.key->object;
        update_slot(m, k.animation, 0, time, int_value(k.use_rgb ? 1 : 0));
        update_slot(m, k.animation, 1, time, int_value(k.use_key ? 1 : 0));
        update_slot(m, k.animation, 2, time, int_value(k.automatic_alpha ? 1 : 0));
        update_slot(m, k.animation, 3, time, float_value(percent(k.alpha)));
    }
    if (c.function)  // AN_FUNCTION::Update_keyframe 00443080: every plugin's AN_FUNC_PLUGIN
        for (auto& fp : c.function->plugins) update_plugin_keyframes(m, fp.plugin, fp.animation, time, "FUNCTION");
}

void update_light_keyframes(SceneEditor::Impl& m, LightDoc& light, double time) {
    if (!light.animation) return;
    // AN_LIGHT::Update_keyframe 00452630, in the slot order of AN_LIGHT::get_channel_by_index 00453C20 (= AN_LIGHT::Save 00452370). The members it reads, by the LIGHT layout
    // of the PDB (LIGHT::Save 005D8290 names them): +0x70 the position (POSXYZ 0x38 + its OBJECTBASE), +0x80 the ROTATION, +0x190 exponent, +0x1AC / +0x1B0 / +0x1B4 the
    // constant / linear / quadratic attenuation, +0x148 = the light's Material `color` (+0xC8) member m_color (+0x80), +0x184 active. No cutoff channel.
    // m_color: red / green / blue are what Material::Save writes (MaterialDoc::color); its alpha is the constructor's 1.0 (Material::Material 005B1B00; Material::Load reads
    // three floats, Material::update_color 005B1820 sets only red / green / blue).
    update_slot(m, light.animation, 0, time, vec_value(light.position.pos));
    update_slot(m, light.animation, 1, time, vec_value(light.rotation.rot));
    update_slot(m, light.animation, 2, time, float_value(light.exponent));
    update_slot(m, light.animation, 3, time, float_value(light.const_attenuation));
    update_slot(m, light.animation, 4, time, float_value(light.linear_attenuation));
    update_slot(m, light.animation, 5, time, float_value(light.quad_attenuation));
    {
        KeyValue colour;
        colour.f = {light.color.color.x, light.color.color.y, light.color.color.z, 1.0f};
        update_slot(m, light.animation, 6, time, colour);
    }
    update_slot(m, light.animation, 7, time, int_value(static_cast<std::int32_t>(light.active)));
}

void update_camera_keyframes(SceneEditor::Impl& m, CameraDoc& cam, double time) {
    if (!cam.animation) return;
    // AN_CAMERA::Update_keyframe 00414C90 in the channel order of AN_CAMERA::command 00414670
    update_slot(m, cam.animation, 0, time, vec_value(cam.pos.pos));
    update_slot(m, cam.animation, 1, time, float_value(cam.pan));
    update_slot(m, cam.animation, 2, time, float_value(cam.tilt));
    update_slot(m, cam.animation, 3, time, float_value(cam.twist));
    update_slot(m, cam.animation, 4, time, float_value(cam.fovy));
    update_slot(m, cam.animation, 5, time, float_value(cam.focal_plane_near));
    update_slot(m, cam.animation, 6, time, float_value(cam.focal_range_near));
    update_slot(m, cam.animation, 7, time, float_value(cam.focal_value_near));
    update_slot(m, cam.animation, 8, time, float_value(cam.focal_plane_far));
    update_slot(m, cam.animation, 9, time, float_value(cam.focal_range_far));
    update_slot(m, cam.animation, 10, time, float_value(cam.focal_value_far));
}

namespace {

// every animation channel of the container's objects, in the order AN_CONTAINER::Delete_keyframe / Cleanup / Move_keyframe / Scale_keyframe visit them
template <class F>
void for_each_channel(ContainerDoc& c, F&& f) {
    const auto group = [&](std::optional<AnimGroup>& g) {
        if (g)
            for (auto& ch : g->channels) f(ch);
    };
    const auto named = [&](std::optional<NamedChannels>& n) {
        if (n)
            for (auto& nc : n->channels) f(nc.channel);
    };
    if (c.animation) f(c.animation->active);
    group(c.transformation.position.animation);
    group(c.transformation.rotation.animation);
    group(c.transformation.scaling.animation);
    if (c.alpha) group(c.alpha->object.animation);
    if (c.expert) group(c.expert->object.animation);
    if (c.window_mask) group(c.window_mask->object.animation);
    if (c.shader && c.shader->object.plugin) named(c.shader->object.plugin->animation);
    if (c.geometry && std::holds_alternative<GeometryDoc>(c.geometry->object)) {
        auto& g = std::get<GeometryDoc>(c.geometry->object);
        if (g.animation) named(g.animation->plugin);
    }
    if (c.texture) group(c.texture->object.animation);
    if (std::holds_alternative<MaterialDoc>(c.material)) group(std::get<MaterialDoc>(c.material).animation);
    if (c.key) group(c.key->object.animation);
    if (c.function)
        for (auto& fp : c.function->plugins) named(fp.animation);
}

// AN_CONTAINER::Move_keyframe 0042FA30 / Scale_keyframe 0042FD80: the container's animation offset and its director's offset are taken off the global times
double container_time_offset(SceneEditor::Impl& m, const ContainerDoc& c) {
    double offset = c.animation ? static_cast<double>(c.animation->offset) : 0.0;
    if (c.director)
        if (const DirectorDoc* d = stage_find_director(m, *c.director)) offset += static_cast<double>(d->offset);
    return offset;
}

void group_move(SceneEditor::Impl& m, ContainerDoc& c, double start, double end, double delta) {
    const double offset = container_time_offset(m, c);
    for_each_channel(c, [&](AnimChannel& ch) { channel_move_keys(ch, start - offset, end - offset, delta); });
}
void group_scale(SceneEditor::Impl& m, ContainerDoc& c, double start, double end, double origin, double factor) {
    const double offset = container_time_offset(m, c);
    for_each_channel(c, [&](AnimChannel& ch) { channel_scale_keys(ch, start - offset, end - offset, origin - offset, factor); });
}

void check_move_args(const Record& args) {
    if (args.num_fields() != 3) throw CommandError("MOVE needs start, end and the offset as parameter");
}
void check_scale_args(const Record& args) {
    if (args.num_fields() != 4) throw CommandError("SCALE needs start, end, origin and scale factor as parameter");
    if (std::fabs(c_atof(args[4])) < 0.01) throw CommandError("Factor must be higher than 0.01");
}

}  // namespace

std::string container_group_key_command(SceneEditor::Impl& m, ContainerDoc& c, const std::string& verb, const Record& args) {
    if (!c.animation) return " ";
    if (verb == "UPDATE") {
        update_container_keyframes(m, c, c_atof(args[0]));
        return {};
    }
    if (verb == "DELETE") {  // AN_CONTAINER::Delete_keyframe 0042F240: Delete_key of every channel
        const double t = c_atof(args[0]);
        for_each_channel(c, [&](AnimChannel& ch) {
            for (auto it = ch.keys.begin(); it != ch.keys.end(); ++it) {
                if (key_time_equal(it->time, t)) {
                    ch.keys.erase(it);
                    break;
                }
                if (!(static_cast<double>(it->time) <= t)) break;
            }
            rebuild_channel(ch);
        });
        return {};
    }
    if (verb == "CLEANUP") {  // AN_CONTAINER::Cleanup 00430140
        for_each_channel(c, [&](AnimChannel& ch) { channel_cleanup(ch); });
        return {};
    }
    if (verb == "MOVE") {
        check_move_args(args);
        group_move(m, c, c_atof(args[1]), c_atof(args[2]), c_atof(args[3]));
        return {};
    }
    if (verb == "SCALE") {
        check_scale_args(args);
        group_scale(m, c, c_atof(args[1]), c_atof(args[2]), c_atof(args[3]), c_atof(args[4]));
        return {};
    }
    throw CommandError("Location KEY need command UPDATE, DELETE, MOVE, SCALE or GET");
}

std::string animation_keyframe_command(SceneEditor::Impl& m, EditNode& node, const std::string& verb, const Record& args) {
    // CONTAINER::command 0057B9D0 ANIMATION_KEYFRAME: SCENETREE::Move_keyframe 00659830 / Scale_keyframe 006598B0 (node_start = this container): the container's animation, then
    // Move_keyframe_loop 006585D0 over every container below it
    const auto walk = [&](auto&& self, EditNode& n, auto&& apply) -> void {
        if (view(n).animation) apply(edit(n));
        for (auto& child : n.children) self(self, child, apply);
    };
    if (verb == "MOVE") {
        check_move_args(args);
        const double start = c_atof(args[1]), end = c_atof(args[2]), delta = c_atof(args[3]);
        walk(walk, node, [&](ContainerDoc& c) { group_move(m, c, start, end, delta); });
        return {};
    }
    if (verb == "SCALE") {
        check_scale_args(args);
        const double start = c_atof(args[1]), end = c_atof(args[2]), origin = c_atof(args[3]), factor = c_atof(args[4]);
        walk(walk, node, [&](ContainerDoc& c) { group_scale(m, c, start, end, origin, factor); });
        return {};
    }
    throw CommandError("ANIMATION_KEYFRAME needs command MOVE or SCALE");
}

void execute_action_key(SceneEditor::Impl& m, const std::string& id, const AnimKey& key) {  // the split is runtime::split_action_text, shared with playback
    if (key.text.empty()) return;
    if (key.use_count_down) {
        auto it = m.action_countdown.find(id);
        int current = it == m.action_countdown.end() ? static_cast<int>(key.count_down_value) : it->second;
        const bool negative = current - 1 < 0;
        m.action_countdown[id] = current - 1;
        if (negative) return;
    }
    // gp_GLOBAL->is_on_air is false in an editing session: THIS_EDITOR is EDITOR*1
    for (auto& command : runtime::split_action_text(key.text, static_cast<std::int32_t>(key.mode), "SCENE*" + m.location, "EDITOR*1"))
        m.action_commands.push_back({std::move(command.text), command.task});
}

// ---- Color::set_hsv 005B0710 / get_hsv 005B0F90 -------------------------------------------------------------------------------------------------------------------

void color_set_hsv(std::array<float, 4>& rgba, float h, float s, float v) {
    if (s == 0.0f) {
        rgba[0] = rgba[1] = rgba[2] = v;
        return;
    }
    const float sector = static_cast<float>(h == 360.0f ? 0.0 : static_cast<double>(h) / 60.0);
    const int i = static_cast<int>(std::floor(static_cast<double>(sector)));  // the round-to-nearest of 005B0710 corrected downwards when above the value
    const float fraction = sector - static_cast<float>(i);
    const float q = static_cast<float>((1.0 - static_cast<double>(fraction * s)) * v);
    const float p = static_cast<float>((1.0 - static_cast<double>(s)) * v);
    const float t = static_cast<float>((1.0 - (1.0 - static_cast<double>(sector) + static_cast<double>(i)) * s) * v);
    switch (i) {
        case 0: rgba = {v, t, p, rgba[3]}; break;
        case 1: rgba = {q, v, p, rgba[3]}; break;
        case 2: rgba = {p, v, t, rgba[3]}; break;
        case 3: rgba = {p, q, v, rgba[3]}; break;
        case 4: rgba = {t, p, v, rgba[3]}; break;
        case 5: rgba = {v, p, q, rgba[3]}; break;
        default: break;  // a sector outside 0..5 changes nothing
    }
}

std::array<float, 3> color_get_hsv(const std::array<float, 4>& rgba) {
    const float r = rgba[0], g = rgba[1], b = rgba[2];
    float max = r <= g ? g : r;
    max = max <= b ? b : max;
    float min = g <= r ? g : r;
    min = b <= min ? b : min;
    float h = 0, s = 0;
    const float v = max;
    if (max != 0.0f) s = (max - min) / max;
    if (s != 0.0f) {
        const float d = max - min;
        const float rc = (max - r) / d, gc = (max - g) / d, bc = (max - b) / d;
        double value;
        if (r == max) value = static_cast<double>(bc) - static_cast<double>(gc);
        else if (g == max) value = static_cast<double>(rc) + 2.0 - static_cast<double>(bc);
        else value = static_cast<double>(gc) + 4.0 - static_cast<double>(rc);
        h = static_cast<float>(value);
        h = static_cast<float>(static_cast<double>(h) * 60.0);
        if (h < 0.0f) h = static_cast<float>(static_cast<double>(h) + 360.0);
    }
    return {h, s, v};
}

// ---- convert_timecode_to_second 005CAB90 --------------------------------------------------------------------------------------------------------------------------

double convert_timecode_to_second(const std::string& text, double refresh_rate) {
    char tmp[13] = {};
    for (std::size_t i = 0; i < 12 && i < text.size(); ++i) tmp[i] = text[i];
    const double extra = tmp[8] == '.' ? refresh_rate : 0.0;  // "hh:mm:ss.ff": one field more
    tmp[2] = tmp[5] = tmp[8] = 0;
    if (!std::isdigit(static_cast<unsigned char>(tmp[0]))) return 0.0;
    const double minutes = c_atof(&tmp[3]) * 60.0;
    const double hours = c_atof(tmp) * 3600.0 + minutes;
    const double seconds = c_atof(&tmp[6]) + hours;
    const double frames = c_atof(&tmp[9]);
    return (frames + frames) * refresh_rate + seconds + static_cast<double>(static_cast<float>(extra));
}

}  // namespace videlicet::scene_edit
