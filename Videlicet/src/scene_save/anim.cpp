// Animation records: BEZIER_HANDLE, AN_CHANNEL_* with their AN_KEY_* keyframes, and the AN_* slot groups.
#include "codec.hpp"

#include <algorithm>
#include <cctype>

namespace videlicet::scene_save::detail {

namespace {

constexpr std::uint16_t channel_token(ChannelKind k) {
    switch (k) {
        case ChannelKind::Float: return 0x0c03;
        case ChannelKind::Int: return 0x0c08;
        case ChannelKind::Flag: return 0x0c0a;
        case ChannelKind::Pos: return 0x0c0f;
        case ChannelKind::Rotate: return 0x0c32;
        case ChannelKind::Scale: return 0x0c2a;
        case ChannelKind::Color: return 0x0c3e;
        case ChannelKind::Event: return 0x0c1a;
        case ChannelKind::Action: return 0x0c52;
        case ChannelKind::Sound: return 0x0c6f;
        case ChannelKind::CgpClip: return 0x1727;
        case ChannelKind::Device: return 0x1703;
        case ChannelKind::Targa: return 0x0c65;
    }
    return 0;
}

constexpr std::uint16_t key_token(ChannelKind k) {
    switch (k) {
        case ChannelKind::Float: return 0x0c00;
        case ChannelKind::Int: return 0x0c09;
        case ChannelKind::Flag: return 0x0c0b;
        case ChannelKind::Pos: return 0x0c10;
        case ChannelKind::Rotate: return 0x0c31;
        case ChannelKind::Scale: return 0x0c2b;
        case ChannelKind::Color: return 0x0c3f;
        case ChannelKind::Event: return 0x0c1b;
        case ChannelKind::Action: return 0x0c53;
        case ChannelKind::Sound: return 0x0c70;
        case ChannelKind::CgpClip: return 0x1727;
        case ChannelKind::Device: return 0x1704;
        case ChannelKind::Targa: return 0x0c66;
    }
    return 0;
}

// Header (swing / loop / loop counter) kinds: AN_CHANNEL_FLOAT/INT/FLAG/POS/ROTATE/SCALE/COLOR.
constexpr bool has_header(ChannelKind k) {
    return k == ChannelKind::Float || k == ChannelKind::Int || k == ChannelKind::Flag || k == ChannelKind::Pos ||
           k == ChannelKind::Rotate || k == ChannelKind::Scale || k == ChannelKind::Color;
}

bool ends_with_mp3(const std::string& s) {
    if (s.size() < 3) return false;
    const auto tail = s.substr(s.size() - 3);
    return std::tolower(static_cast<unsigned char>(tail[0])) == 'm' && std::tolower(static_cast<unsigned char>(tail[1])) == 'p' &&
           tail[2] == '3';
}

void clip_tail(Io& io, AnimKey& k) {
    io.m_str(0x1705, k.clipname);
    io.m_f32(0x1706, k.timecode_start);
    io.m_f32(0x1707, k.timecode_end);
}

void sync_key(Io& io, ChannelKind kind, AnimKey& k) {
    const auto token = key_token(kind);
    switch (kind) {
        case ChannelKind::Float:  // AN_KEY_FLOAT::Save 0044C910
            io.open(token);
            io.m_f32(0x0c01, k.value[0]);
            io.m_f32(0x0c02, k.time);
            sync(io, k.handle);
            io.m_str(0x0c1f, k.name);
            io.close(token);
            break;
        case ChannelKind::Int:   // AN_KEY_INT::Save 0044CEC0, value stored as float(value)
        case ChannelKind::Flag:  // AN_KEY_FLAG::Save 0044C270
            io.open(token);
            io.m_f32(0x0c01, k.value[0]);
            io.m_f32(0x0c02, k.time);
            io.m_str(0x0c1f, k.name);
            io.close(token);
            break;
        case ChannelKind::Pos:  // AN_KEY_POS::Save 0044DF00
            io.open(token);
            io.mark(0x0c01);
            io.f32(k.value[0]);
            io.f32(k.value[1]);
            io.f32(k.value[2]);
            io.m_f32(0x0c02, k.time);
            io.m_flag(0x0c21, k.locked);
            io.mark(0x0c2d);
            sync(io, k.handle);
            io.mark(0x0c2e);
            sync(io, k.speed_handle);
            io.m_flag(0x0c2f, k.use_speed_handle);
            io.m_str(0x0c1f, k.name);
            io.close(token);
            break;
        case ChannelKind::Rotate:  // AN_KEY_ROTATE::Save 0044EE00: value is a ROTATION without animation
            io.open(token);
            io.open(0x0402);
            io.vec3(k.rotation);
            io.close(0x0402);
            sync(io, k.handle);
            io.m_f32(0x0c02, k.time);
            io.m_u32(0x0c34, k.extra_spins);
            io.m_u32(0x0c35, k.interpolation);
            io.m_str(0x0c1f, k.name);
            io.close(token);
            break;
        case ChannelKind::Scale:  // AN_KEY_SCALE::Save 0044FC00: value is a SCALING without animation
            io.open(token);
            io.open(0x0403);
            io.f32(k.scale.x);
            io.f32(k.scale.y);
            io.f32(k.scale.z);
            io.b_u32(0x0405, k.scale.locking);
            io.close(0x0403);
            sync(io, k.handle);
            io.m_f32(0x0c02, k.time);
            io.m_str(0x0c1f, k.name);
            io.close(token);
            break;
        case ChannelKind::Color:  // AN_KEY_COLOR::Save 0044A1F0
            io.open(token);
            io.open(0x0c40);
            for (auto& c : k.value) io.f32(c);
            io.close(0x0c40);
            io.m_f32(0x0c02, k.time);
            io.m_str(0x0c1f, k.name);
            io.close(token);
            break;
        case ChannelKind::Event:  // AN_KEY_EVENT::Save 0044BC20
            io.open(token);
            io.m_f32(0x0c01, k.value[0]);
            io.m_f32(0x0c02, k.time);
            io.m_str(0x0c1f, k.name);
            io.m_u32(0x0c6e, k.direction);
            io.m_f32(0x0c71, k.pause_length);
            io.close(token);
            break;
        case ChannelKind::Action:  // AN_KEY_ACTION::Save 00447A60
            io.open(token);
            io.m_str(0x0c01, k.text);
            io.m_f32(0x0c02, k.time);
            io.m_u32(0x0c54, k.mode);
            io.m_u32(0x0c6c, k.direction);
            io.m_str(0x0c1f, k.name);
            io.m_flag(0x0c74, k.use_count_down);
            io.m_u32(0x0c75, k.count_down_value);
            io.close(token);
            break;
        case ChannelKind::Sound: {  // AN_KEY_SOUND::Save 0044FFD0: 0F10 repeats the clip name, and again with ".idx" for mp3
            io.open(token);
            io.m_f32(0x0c02, k.time);
            io.m_str(0x0c1f, k.name);
            io.m_str(0x1705, k.clipname);
            std::string hint = k.clipname;
            io.m_str(0x0f10, hint);
            if (io.reading() && hint != k.clipname) io.fail("0F10 does not repeat the clip name");
            if (ends_with_mp3(k.clipname)) {
                std::string idx = k.clipname + ".idx";
                io.m_str(0x0f10, idx);
                if (io.reading() && idx != k.clipname + ".idx") io.fail("second 0F10 is not clip name + .idx");
            }
            io.m_f32(0x1706, k.timecode_start);
            io.m_f32(0x1707, k.timecode_end);
            io.close(token);
            break;
        }
        case ChannelKind::CgpClip:  // AN_KEY_CGP_CLIP::Save 004492A0
        case ChannelKind::Device:   // AN_KEY_DEVICE::Save 0044A740
        case ChannelKind::Targa:    // AN_KEY_TARGA3200::Save 00451230
            io.open(token);
            io.m_f32(0x0c02, k.time);
            io.m_str(0x0c1f, k.name);
            clip_tail(io, k);
            io.close(token);
            break;
    }
}

// ---- AN_* slot groups ---------------------------------------------------------------------------

struct Slot {
    std::uint16_t wrapper;  // 0 = channel written directly inside the group
    ChannelKind kind;
    bool block;             // wrapper closed with its complement token (else a mark)
};
struct GroupSpec {
    std::uint16_t token;
    std::vector<Slot> slots;
};

const GroupSpec& spec(GroupKind kind) {
    using K = ChannelKind;
    static const GroupSpec position{0x0c11, {{0, K::Pos, false}}};
    static const GroupSpec rotation{0x0c33, {{0, K::Rotate, false}}};
    static const GroupSpec scaling{0x0c2c, {{0, K::Scale, false}}};
    static const GroupSpec alpha{0x0c48, {{0, K::Float, false}}};
    static const GroupSpec key{0x0c4c, {{0x0c4e, K::Flag, true}, {0x0c4f, K::Flag, true}, {0x0c50, K::Flag, true}, {0x0c51, K::Float, true}}};
    static const GroupSpec material{0x0c41, {{0x0c42, K::Color, true}, {0x0c43, K::Color, true}, {0x0c44, K::Color, true},
                                             {0x0c45, K::Color, true}, {0x0c46, K::Float, true}, {0x0c47, K::Float, true}}};
    static const GroupSpec texture{0x0c36, {{0x0c37, K::Float, true}, {0x0c38, K::Float, true}, {0x0c39, K::Float, true},
                                            {0x0c3a, K::Float, true}, {0x0c3b, K::Float, true}, {0x0c3c, K::Float, true},
                                            {0x0c3d, K::Float, true}, {0x0c49, K::Float, true}, {0x0c4a, K::Flag, true},
                                            {0x0c4b, K::Float, true}}};
    static const GroupSpec expert{0x1003, {{0x1004, K::Flag, false}, {0x1009, K::Float, false}, {0x1005, K::Flag, false},
                                           {0x1007, K::Flag, false}, {0x100d, K::Flag, false}}};
    static const GroupSpec window_mask{0x2620, {{0x2621, K::Float, false}, {0x2622, K::Float, false}, {0x2623, K::Float, false},
                                                {0x2624, K::Float, false}}};
    static const GroupSpec camera{0x0c55, {{0x0c56, K::Pos, true}, {0x0c57, K::Float, true}, {0x0c58, K::Float, true},
                                           {0x0c59, K::Float, true}, {0x0c5a, K::Float, true}, {0x0c5b, K::Float, true},
                                           {0x0c67, K::Float, true}, {0x0c68, K::Float, true}, {0x0c69, K::Float, true},
                                           {0x0c6a, K::Float, true}, {0x0c6b, K::Float, true}}};
    static const GroupSpec light{0x0c5c, {{0x0c5d, K::Pos, true}, {0x0c5e, K::Rotate, true}, {0x0c60, K::Float, true},
                                          {0x0c62, K::Float, true}, {0x0c63, K::Float, true}, {0x0c64, K::Float, true},
                                          {0x0c5f, K::Color, true}, {0x0c61, K::Flag, true}}};
    switch (kind) {
        case GroupKind::Position: return position;
        case GroupKind::Rotation: return rotation;
        case GroupKind::Scaling: return scaling;
        case GroupKind::Alpha: return alpha;
        case GroupKind::Key: return key;
        case GroupKind::Material: return material;
        case GroupKind::Texture: return texture;
        case GroupKind::Expert: return expert;
        case GroupKind::WindowMask: return window_mask;
        case GroupKind::Camera: return camera;
        case GroupKind::Light: return light;
    }
    return position;
}

}  // namespace

ChannelKind kind_from_channel_token(std::uint16_t token, bool& ok) {
    ok = true;
    for (auto k : {ChannelKind::Float, ChannelKind::Int, ChannelKind::Flag, ChannelKind::Pos, ChannelKind::Rotate, ChannelKind::Scale,
                   ChannelKind::Color, ChannelKind::Event, ChannelKind::Action, ChannelKind::Sound, ChannelKind::CgpClip,
                   ChannelKind::Device, ChannelKind::Targa})
        if (channel_token(k) == token) return k;
    ok = false;
    return ChannelKind::Float;
}

void sync(Io& io, BezierHandle& h) {  // BEZIER_HANDLE::Save 0053EBD0
    io.open(0x0e00);
    io.m_f32(0x0e01, h.left_angle);
    io.m_f32(0x0e02, h.left_weight);
    io.m_u32(0x0e03, h.left_mode);
    io.m_f32(0x0e04, h.right_angle);
    io.m_f32(0x0e05, h.right_weight);
    io.m_u32(0x0e06, h.right_mode);
    io.m_u32(0x0e07, h.lock_mode);
    io.close(0x0e00);
}

void sync(Io& io, AnimChannel& ch) {  // AN_CHANNEL_*::Save, e.g. AN_CHANNEL_FLOAT::Save 00420180
    const auto token = channel_token(ch.kind);
    const auto ktoken = key_token(ch.kind);
    io.open(token);
    if (has_header(ch.kind)) {
        io.m_flag(0x0c26, ch.swing);
        io.m_flag(0x0c27, ch.loop);
        io.m_u32(0x0c28, ch.loop_counter);
        // The keys are written only when Get_animation_end != 0.
        if (io.writing()) {
            if (ch.writes_keys())
                for (auto& k : ch.keys) sync_key(io, ch.kind, k);
        } else {
            list(io, ch.keys, ktoken, [&](AnimKey& k) { sync_key(io, ch.kind, k); });
        }
        if (ch.kind == ChannelKind::Pos) io.b_flag(0x0c1e, ch.closed);  // AN_CHANNEL_POS::Save 00423750
    } else {
        list(io, ch.keys, ktoken, [&](AnimKey& k) { sync_key(io, ch.kind, k); });
    }
    io.close(token);
}

void sync(Io& io, AnimGroup& g) {
    const auto& s = spec(g.kind);
    io.open(s.token);
    if (io.reading()) g.channels.assign(s.slots.size(), AnimChannel{});
    else if (g.channels.size() != s.slots.size()) io.fail("animation group has the wrong channel count");
    for (std::size_t i = 0; i < s.slots.size(); ++i) {
        const auto& slot = s.slots[i];
        auto& ch = g.channels[i];
        ch.kind = slot.kind;
        if (slot.wrapper) {
            if (slot.block) io.open(slot.wrapper);
            else io.mark(slot.wrapper);
        }
        sync(io, ch);
        if (slot.wrapper && slot.block) io.close(slot.wrapper);
    }
    io.close(s.token);
}

void sync_named(Io& io, NamedChannels& nc, std::uint16_t token) {
    io.open(token);
    if (io.reading()) {
        while (in(io.peek(), {0x021f})) {
            io.mark(0x021f);
            NamedChannel c;
            io.str(c.name);
            const auto next = io.peek();
            bool ok = false;
            if (next) c.channel.kind = kind_from_channel_token(*next, ok);
            if (!ok) io.fail("parameter channel of unknown kind");
            sync(io, c.channel);
            nc.channels.push_back(std::move(c));
        }
    } else {
        for (auto& c : nc.channels) {
            if (c.channel.end() == 0.0) continue;  // AN_FUNC_PLUGIN::Save 00440D90 skips channels without animation
            io.mark(0x021f);
            io.str(c.name);
            sync(io, c.channel);
        }
    }
    io.close(token);
}

}  // namespace videlicet::scene_save::detail

namespace videlicet::doc {

std::vector<ChannelKind> group_layout(GroupKind kind) {
    std::vector<ChannelKind> out;
    for (const auto& slot : scene_save::detail::spec(kind).slots) out.push_back(slot.kind);
    return out;
}

}  // namespace videlicet::doc
