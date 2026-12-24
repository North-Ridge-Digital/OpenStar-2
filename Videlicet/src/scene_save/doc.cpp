// Model helpers: the Get_animation_end predicates the native Save functions test before writing animation records.
#include "codec.hpp"

#include <algorithm>
#include <limits>

namespace videlicet::doc {

double AnimChannel::end() const {
    switch (kind) {
        case ChannelKind::Event:   // AN_CHANNEL_EVENT::Get_animation_end 0041D1C0, AN_CHANNEL_ACTION 00416C30: last key time
        case ChannelKind::Action:
            return keys.empty() ? 0.0 : static_cast<double>(keys.back().time);
        case ChannelKind::Sound:   // 0042CEE0, AN_CHANNEL_CGP_CLIP 00419850, DEVICE 0041C2C0, TARGA3200 0042DF00:
        case ChannelKind::CgpClip: // last key time + timecode_duration (AN_KEY_*::Load sets it to timecode_end - timecode_start)
        case ChannelKind::Device:
        case ChannelKind::Targa: {
            if (keys.empty()) return 0.0;
            const auto& k = keys.back();
            return static_cast<double>(k.time) + static_cast<double>(k.timecode_end - k.timecode_start);
        }
        default: {  // AN_CHANNEL_BASE::Get_animation_end 00417340
            if (keys.size() < 2) return 0.0;
            double v = static_cast<double>(keys.back().time);
            if (swing) v *= 2.0;
            if (loop) v = static_cast<double>(loop_counter) * v;
            return v == 0.0 ? 0.000001 : v;
        }
    }
}

bool AnimChannel::writes_keys() const {
    switch (kind) {
        case ChannelKind::Float: case ChannelKind::Int: case ChannelKind::Flag: case ChannelKind::Pos:
        case ChannelKind::Rotate: case ChannelKind::Scale: case ChannelKind::Color:
            return end() != 0.0;
        default:
            return true;
    }
}

double AnimGroup::end() const {
    double v = 0.0;
    for (const auto& c : channels) v = std::max(v, c.end());
    return v;
}

double NamedChannels::end() const {
    double v = 0.0;
    for (const auto& c : channels) v = std::max(v, c.channel.end());
    return v;
}

}  // namespace videlicet::doc

namespace videlicet::scene_save::detail {

namespace {
double group_end(const std::optional<AnimGroup>& g) { return g ? g->end() : 0.0; }
}  // namespace

double animation_end(const TransformationDoc& t) {  // AN_TRANSFORMATION::Get_animation_end 00466110
    return std::max({group_end(t.position.animation), group_end(t.rotation.animation), group_end(t.scaling.animation)});
}

double animation_end(const MaterialDoc& m) {  // AN_MATERIAL::Get_animation_end 00454F70: ambient/specular/emission/shininess only when lit
    if (!m.animation) return 0.0;
    const auto& c = m.animation->channels;
    double v = std::max(c[1].end(), c[4].end());  // diffuse, alpha
    if (m.enlighted) v = std::max({v, c[0].end(), c[2].end(), c[3].end(), c[5].end()});
    return v;
}

double animation_end(const FunctionList& f) {  // AN_FUNCTION::Get_animation_end 004434F0
    double v = 0.0;
    for (const auto& p : f.plugins)
        if (p.animation) v = std::max(v, p.animation->end());
    return v;
}

double animation_end(const GeometryDoc& g, const SaveOptions* options) {  // AN_GEOMETRY::Get_animation_end 00445DC0
    if (!std::holds_alternative<std::monostate>(g.data)) return g.animation && g.animation->plugin ? g.animation->plugin->end() : 0.0;
    return g.tree.empty() ? 0.0 : animation_end(g.tree.front(), options);
}

double animation_end(const ContainerDoc& c, const SaveOptions* options) {  // AN_CONTAINER::Get_animation_end 00430670
    double v = animation_end(c.transformation);
    if (c.geometry) {
        if (const auto* g = std::get_if<GeometryDoc>(&c.geometry->object)) {
            v = std::max(v, animation_end(*g, options));
        } else if (const auto* location = std::get_if<std::string>(&c.geometry->object)) {
            // A pooled geometry is loaded in the engine; its tree's animation counts. Unknown: assume animated.
            std::optional<double> end;
            if (options && options->geometry_animation_end) end = options->geometry_animation_end(*location);
            v = std::max(v, end ? *end : std::numeric_limits<double>::infinity());
        }
    }
    if (c.texture) v = std::max(v, group_end(c.texture->object.animation));
    if (const auto* m = std::get_if<MaterialDoc>(&c.material)) v = std::max(v, animation_end(*m));
    if (c.key) v = std::max(v, group_end(c.key->object.animation));
    if (c.alpha) v = std::max(v, group_end(c.alpha->object.animation));
    if (c.expert) v = std::max(v, group_end(c.expert->object.animation));
    if (c.window_mask) v = std::max(v, group_end(c.window_mask->object.animation));
    if (c.shader && c.shader->object.plugin && c.shader->object.plugin->animation)
        v = std::max(v, c.shader->object.plugin->animation->end());
    if (c.function) v = std::max(v, animation_end(*c.function));
    if (c.animation) v = std::max(v, c.animation->active.end());
    if (v == 0.0) return 0.0;
    return v + (c.animation ? static_cast<double>(c.animation->offset) : 0.0);
}

double animation_end(const TreeDoc& t, const SaveOptions* options) {  // SCENETREE::Get_animation_end_loop 00658420
    double v = 0.0;
    const auto walk = [&](auto&& self, const std::vector<ContainerNode>& nodes) -> void {
        for (const auto& n : nodes) {
            if (n.container.animation) v = std::max(v, animation_end(n.container, options));
            self(self, n.children);
        }
    };
    walk(walk, t.roots);
    return v;
}

double animation_end(const SoundChannelDoc::Animation& a) {  // AN_SOUND_CHANNEL::Get_animation_end 0045B5C0
    return std::max({a.events.end(), a.balance.end(), a.volume.end()});
}

double animation_end(const TargaChannelDoc::Animation& a) {  // AN_TARGA3200_CHANNEL::Get_animation_end 00461740
    double v = a.events ? a.events->end() : 0.0;
    for (const auto& c : a.floats) v = std::max(v, c.end());
    return v;
}

}  // namespace videlicet::scene_save::detail
