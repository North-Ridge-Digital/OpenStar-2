// Scene save tests. The golden streams below are written out by hand from the native Save() decompile (addresses in
// docs/SCENE_SAVE_EVIDENCE.md), independently of the codec functions under test; the corpus tool
// (tests/recon/scene_roundtrip_corpus.cpp) is the check against engine-written files.
#include "scene_save/codec.hpp"

#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_save.hpp"

#include <bit>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace {

using namespace videlicet;
using namespace videlicet::doc;
using scene_save::detail::Io;
using Bytes = std::vector<std::uint8_t>;

// ---- expected stream builder ---------------------------------------------------------------------------------------
struct W {
    Bytes b;
    W& raw(std::uint8_t v) {
        b.push_back(v);
        if (v == 0xfe) b.push_back(v);
        return *this;
    }
    W& B(unsigned t) { b.push_back(0xfe); b.push_back(std::uint8_t(t >> 8)); b.push_back(std::uint8_t(t)); return *this; }
    W& E(unsigned t) { const auto c = std::uint16_t(~t); b.push_back(0xfe); b.push_back(std::uint8_t(c >> 8)); b.push_back(std::uint8_t(c)); return *this; }
    W& u8(unsigned v) { return raw(std::uint8_t(v)); }
    W& u16(unsigned v) { raw(std::uint8_t(v)); return raw(std::uint8_t(v >> 8)); }
    W& u32(std::uint32_t v) { for (int s = 0; s < 32; s += 8) raw(std::uint8_t(v >> s)); return *this; }
    W& f(float v) { return u32(std::bit_cast<std::uint32_t>(v)); }
    W& d(double v) { const auto bits = std::bit_cast<std::uint64_t>(v); u32(std::uint32_t(bits)); return u32(std::uint32_t(bits >> 32)); }
    W& s(const std::string& v) { u32(std::uint32_t(v.size())); for (unsigned char c : v) raw(c); return *this; }
    W& v3(float x, float y, float z) { return f(x).f(y).f(z); }
    W& cat(const W& o) { b.insert(b.end(), o.b.begin(), o.b.end()); return *this; }
};

std::string hex(const Bytes& v, std::size_t from = 0, std::size_t count = 48) {
    std::string out;
    for (std::size_t i = from; i < v.size() && i < from + count; ++i) {
        char t[4];
        std::snprintf(t, sizeof t, "%02x ", v[i]);
        out += t;
    }
    return out;
}

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

void same(const Bytes& got, const W& want, const std::string& name) {
    if (got == want.b) return;
    std::size_t i = 0;
    while (i < got.size() && i < want.b.size() && got[i] == want.b[i]) ++i;
    throw std::runtime_error(name + ": stream differs at byte " + std::to_string(i) + " (got " + std::to_string(got.size()) + " bytes, want " +
                             std::to_string(want.b.size()) + ")\n  got:  " + hex(got, i ? i - 1 : 0) + "\n  want: " + hex(want.b, i ? i - 1 : 0));
}

template <class T>
Bytes enc(T value, const scene_save::SaveOptions* options = nullptr) {
    scene_save::SaveOptions none;
    Io io(options ? *options : none);
    sync(io, value);
    return io.finish();
}
template <class T>
T dec(const Bytes& bytes, ChannelKind kind = ChannelKind::Float) {
    Io io(bytes);
    T value;
    if constexpr (std::is_same_v<T, AnimChannel>) value.kind = kind;  // the channel kind is chosen by the owner, not by the stream
    sync(io, value);
    io.expect_eof();
    return value;
}
// Writes the model, checks the golden stream, parses it back and writes again (idempotent).
template <class T>
T golden(const T& model, const W& want, const std::string& name) {
    const auto bytes = enc(model);
    same(bytes, want, name);
    ChannelKind kind = ChannelKind::Float;
    if constexpr (std::is_same_v<T, AnimChannel>) kind = model.kind;
    auto back = dec<T>(bytes, kind);
    require(back == model, name + ": parse(write(x)) != x");
    same(enc(back), want, name + " (second write)");
    return back;
}

AnimKey key(float time, float value, const std::string& name = "") {
    AnimKey k;
    k.time = time;
    k.value[0] = value;
    k.name = name;
    k.handle = {0.1f, 0.3f, 1, 0.2f, 0.4f, 2, 3};
    return k;
}
W bezier(const BezierHandle& h = {0.1f, 0.3f, 1, 0.2f, 0.4f, 2, 3}) {
    return W().B(0xe00).B(0xe01).f(h.left_angle).B(0xe02).f(h.left_weight).B(0xe03).u32(h.left_mode).B(0xe04).f(h.right_angle).B(0xe05)
        .f(h.right_weight).B(0xe06).u32(h.right_mode).B(0xe07).u32(h.lock_mode).E(0xe00);
}
W float_key(float t, float v, const std::string& n) {
    return W().B(0xc00).B(0xc01).f(v).B(0xc02).f(t).cat(bezier()).B(0xc1f).s(n).E(0xc00);
}
AnimChannel float_channel(std::initializer_list<std::pair<float, float>> keys) {
    AnimChannel c;
    for (auto [t, v] : keys) c.keys.push_back(key(t, v, "k"));
    return c;
}
W channel_header(unsigned token, unsigned swing, unsigned loop, unsigned count) {
    return W().B(token).B(0xc26).u8(swing).B(0xc27).u8(loop).B(0xc28).u32(count);
}
// A float channel with one key: the native writer skips the key list (Get_animation_end == 0).
AnimChannel idle() { return float_channel({}); }
W idle_w() { return channel_header(0xc03, 0, 0, 2).E(0xc03); }

// ---- tests ---------------------------------------------------------------------------------------------------------

void test_bezier_and_float_channel() {
    BezierHandle h{1, 2, 3, 4, 5, 6, 7};
    golden(h, bezier(h), "bezier handle");
    auto ch = float_channel({{0.0f, 1.0f}, {2.0f, 5.0f}});
    ch.swing = true;
    ch.loop_counter = 3;
    golden(ch, channel_header(0xc03, 1, 0, 3).cat(float_key(0, 1, "k")).cat(float_key(2, 5, "k")).E(0xc03), "float channel, two keys");
    // one key: Get_animation_end is 0, so the writer emits the header only (AN_CHANNEL_FLOAT::Save 00420180)
    auto one = float_channel({{1.0f, 1.0f}});
    same(enc(one), channel_header(0xc03, 0, 0, 2).E(0xc03), "single key channel is written without keys");
    require(one.end() == 0.0 && !one.writes_keys(), "single key end");
    // end(): last key time, doubled by swing, multiplied by the loop counter; zero times give the 1e-6 sentinel
    auto timed = float_channel({{0.0f, 0.0f}, {2.0f, 1.0f}});
    require(timed.end() == 2.0, "plain end");
    timed.swing = true;
    require(timed.end() == 4.0, "swing end");
    timed.loop = true;
    timed.loop_counter = 3;
    require(timed.end() == 12.0, "loop end");
    auto zero = float_channel({{0.0f, 0.0f}, {0.0f, 1.0f}});
    require(zero.end() == 0.000001 && zero.writes_keys(), "zero-time sentinel keeps the key list");
}

void test_other_keys() {
    // flag / int keys: AN_KEY_FLAG::Save 0044C270 / AN_KEY_INT::Save 0044CEC0 write float(value)
    AnimChannel flag;
    flag.kind = ChannelKind::Flag;
    for (auto [t, v, n] : {std::tuple<float, float, const char*>{0, 1, "a"}, {1, 0, "b"}}) {
        AnimKey k;  // flag keys carry no Bezier handle
        k.time = t;
        k.value[0] = v;
        k.name = n;
        flag.keys.push_back(k);
    }
    W flag_w = channel_header(0xc0a, 0, 0, 2);
    for (auto [t, v, n] : {std::tuple<float, float, const char*>{0, 1, "a"}, {1, 0, "b"}})
        flag_w.B(0xc0b).B(0xc01).f(v).B(0xc02).f(t).B(0xc1f).s(n).E(0xc0b);
    golden(flag, flag_w.E(0xc0a), "flag channel");
    // pos channel: key C10 with two handles, C1E closed block after the keys (AN_CHANNEL_POS::Save 00423750)
    AnimChannel pos;
    pos.kind = ChannelKind::Pos;
    pos.closed = true;
    AnimKey p0;
    p0.value = {1, 2, 3, 0};
    p0.time = 0.5f;
    p0.locked = true;
    p0.handle = {1, 2, 3, 4, 5, 6, 7};
    p0.speed_handle = {7, 6, 5, 4, 3, 2, 1};
    p0.use_speed_handle = true;
    p0.name = "p";
    AnimKey p1 = p0;
    p1.time = 1.5f;
    pos.keys = {p0, p1};
    W pos_w = channel_header(0xc0f, 0, 0, 2);
    for (float t : {0.5f, 1.5f})
        pos_w.B(0xc10).B(0xc01).v3(1, 2, 3).B(0xc02).f(t).B(0xc21).u8(1).B(0xc2d).cat(bezier({1, 2, 3, 4, 5, 6, 7})).B(0xc2e)
            .cat(bezier({7, 6, 5, 4, 3, 2, 1})).B(0xc2f).u8(1).B(0xc1f).s("p").E(0xc10);
    golden(pos, pos_w.B(0xc1e).u8(1).E(0xc1e).E(0xc0f), "pos channel");
    // rotate key nests a ROTATION block (402), scale key a SCALING block (403 with 405), color key a C40 block
    AnimChannel rot;
    rot.kind = ChannelKind::Rotate;
    AnimKey r0;
    r0.rotation = {10, 20, 30};
    r0.handle = {1, 1, 1, 1, 1, 1, 1};
    r0.time = 1;
    r0.extra_spins = 2;
    r0.interpolation = 3;
    r0.name = "r";
    AnimKey r1 = r0;
    r1.time = 2;
    rot.keys = {r0, r1};
    W rot_w = channel_header(0xc32, 0, 0, 2);
    for (float t : {1.0f, 2.0f})
        rot_w.B(0xc31).B(0x402).v3(10, 20, 30).E(0x402).cat(bezier({1, 1, 1, 1, 1, 1, 1})).B(0xc02).f(t).B(0xc34).u32(2).B(0xc35).u32(3)
            .B(0xc1f).s("r").E(0xc31);
    golden(rot, rot_w.E(0xc32), "rotate channel");
    AnimChannel scale;
    scale.kind = ChannelKind::Scale;
    AnimKey s0;
    s0.scale = {1, 2, 3, 1};
    s0.handle = {0, 0, 0, 0, 0, 0, 0};
    s0.time = 1;
    s0.name = "s";
    AnimKey s1 = s0;
    s1.time = 3;
    scale.keys = {s0, s1};
    W scale_w = channel_header(0xc2a, 0, 0, 2);
    for (float t : {1.0f, 3.0f})
        scale_w.B(0xc2b).B(0x403).v3(1, 2, 3).B(0x405).u32(1).E(0x405).E(0x403).cat(bezier({0, 0, 0, 0, 0, 0, 0})).B(0xc02).f(t).B(0xc1f).s("s").E(0xc2b);
    golden(scale, scale_w.E(0xc2a), "scale channel");
    AnimChannel color;
    color.kind = ChannelKind::Color;
    AnimKey c0;
    c0.value = {0.1f, 0.2f, 0.3f, 0.4f};
    c0.time = 1;
    c0.name = "c";
    AnimKey c1 = c0;
    c1.time = 2;
    color.keys = {c0, c1};
    W color_w = channel_header(0xc3e, 0, 0, 2);
    for (float t : {1.0f, 2.0f})
        color_w.B(0xc3f).B(0xc40).f(0.1f).f(0.2f).f(0.3f).f(0.4f).E(0xc40).B(0xc02).f(t).B(0xc1f).s("c").E(0xc3f);
    golden(color, color_w.E(0xc3e), "color channel");
}

void test_event_style_channels() {
    // event channels have no header and no gate: every key is written (AN_CHANNEL_EVENT::Save 0041CE70)
    AnimChannel ev;
    ev.kind = ChannelKind::Event;
    AnimKey e;
    e.value[0] = 3;
    e.time = 1.5f;
    e.name = "go";
    e.direction = 1;
    e.pause_length = 0.25f;
    ev.keys = {e};
    golden(ev, W().B(0xc1a).B(0xc1b).B(0xc01).f(3).B(0xc02).f(1.5f).B(0xc1f).s("go").B(0xc6e).u32(1).B(0xc71).f(0.25f).E(0xc1b).E(0xc1a), "event channel");
    AnimChannel act;
    act.kind = ChannelKind::Action;
    AnimKey a;
    a.text = "SCENE*X*Y SET 1";
    a.time = 2;
    a.mode = 1;
    a.direction = 2;
    a.name = "act";
    a.use_count_down = true;
    a.count_down_value = 7;
    act.keys = {a};
    golden(act, W().B(0xc52).B(0xc53).B(0xc01).s("SCENE*X*Y SET 1").B(0xc02).f(2).B(0xc54).u32(1).B(0xc6c).u32(2).B(0xc1f).s("act").B(0xc74).u8(1).B(0xc75).u32(7).E(0xc53).E(0xc52), "action channel");
    // sound key: 0F10 repeats the clip name, and again with .idx for mp3 (AN_KEY_SOUND::Save 0044FFD0)
    AnimChannel snd;
    snd.kind = ChannelKind::Sound;
    AnimKey k;
    k.time = 1;
    k.name = "n";
    k.clipname = "a/b.MP3";
    k.timecode_start = 2;
    k.timecode_end = 5;
    snd.keys = {k};
    golden(snd, W().B(0xc6f).B(0xc70).B(0xc02).f(1).B(0xc1f).s("n").B(0x1705).s("a/b.MP3").B(0xf10).s("a/b.MP3").B(0xf10).s("a/b.MP3.idx").B(0x1706).f(2).B(0x1707).f(5).E(0xc70).E(0xc6f), "sound channel mp3");
    snd.keys[0].clipname = "x.wav";
    golden(snd, W().B(0xc6f).B(0xc70).B(0xc02).f(1).B(0xc1f).s("n").B(0x1705).s("x.wav").B(0xf10).s("x.wav").B(0x1706).f(2).B(0x1707).f(5).E(0xc70).E(0xc6f), "sound channel wav");
    require(snd.end() == 1.0 + 3.0, "sound end = time + (end - start)");
    // cgp / device / targa keys share one layout
    for (auto [kind, ct, kt] : {std::tuple<ChannelKind, unsigned, unsigned>{ChannelKind::CgpClip, 0x1727, 0x1727}, {ChannelKind::Device, 0x1703, 0x1704}, {ChannelKind::Targa, 0xc65, 0xc66}}) {
        AnimChannel c;
        c.kind = kind;
        AnimKey q;
        q.time = 1;
        q.name = "q";
        q.clipname = "clip";
        q.timecode_start = 1;
        q.timecode_end = 2;
        c.keys = {q};
        golden(c, W().B(ct).B(kt).B(0xc02).f(1).B(0xc1f).s("q").B(0x1705).s("clip").B(0x1706).f(1).B(0x1707).f(2).E(kt).E(ct), "clip style channel " + std::to_string(ct));
    }
}

void test_groups_and_owner_objects() {
    // AN_POSITION (C11 { C0F }) inside POSXYZ (401), AN_ROTATION C33, AN_SCALING C2C
    PosXyz p;
    p.pos = {1, 2, 3};
    p.animation = AnimGroup{GroupKind::Position, {AnimChannel{ChannelKind::Pos}}};
    golden(p, W().B(0x401).v3(1, 2, 3).B(0xc11).B(0xc0f).B(0xc26).u8(0).B(0xc27).u8(0).B(0xc28).u32(2).B(0xc1e).u8(0).E(0xc1e).E(0xc0f).E(0xc11).E(0x401), "posxyz with animation");
    RotationDoc r;
    r.rot = {4, 5, 6};
    r.animation = AnimGroup{GroupKind::Rotation, {AnimChannel{ChannelKind::Rotate}}};
    golden(r, W().B(0x402).v3(4, 5, 6).B(0xc33).cat(channel_header(0xc32, 0, 0, 2).E(0xc32)).E(0xc33).E(0x402), "rotation with animation");
    ScalingDoc s;
    s.scale = {1, 2, 3};
    s.locking = 1;
    s.animation = AnimGroup{GroupKind::Scaling, {AnimChannel{ChannelKind::Scale}}};
    golden(s, W().B(0x403).v3(1, 2, 3).B(0x405).u32(1).E(0x405).B(0xc2c).cat(channel_header(0xc2a, 0, 0, 2).E(0xc2a)).E(0xc2c).E(0x403), "scaling with animation");
    TransformationDoc t;
    t.position.pos = {1, 0, 0};
    t.rotation.rot = {0, 1, 0};
    t.scaling.scale = {2, 2, 2};
    t.center = {9, 8, 7};
    t.auto_rotation = 1;
    t.billboard_axis = 2;
    golden(t, W().B(0x400).B(0x401).v3(1, 0, 0).E(0x401).B(0x402).v3(0, 1, 0).E(0x402).B(0x403).v3(2, 2, 2).B(0x405).u32(0).E(0x405).E(0x403)
        .B(0x404).v3(9, 8, 7).E(0x404).B(0x408).u32(1).B(0x409).u32(2).E(0x400), "transformation");
    // AN_MATERIAL: C41 { C42..C45 colour blocks, C46/C47 float blocks }
    MaterialDoc m;
    m.ambient = {0.1f, 0.1f, 0.1f};
    m.diffuse = {0.2f, 0.2f, 0.2f};
    m.emission = {0.3f, 0.3f, 0.3f};
    m.specular = {0.4f, 0.4f, 0.4f};
    m.shininess = 25;
    m.color = {1, 0.5f, 0.25f};
    m.alpha = 0.75f;
    m.enlighted = true;
    W mw = W().B(0x500).B(0x501).v3(.1f, .1f, .1f).B(0x502).v3(.2f, .2f, .2f).B(0x504).v3(.3f, .3f, .3f).B(0x503).v3(.4f, .4f, .4f).B(0x505).f(25)
               .B(0x506).v3(1, .5f, .25f).B(0x507).f(.75f).B(0x508).u8(1);
    golden(m, W(mw).E(0x500), "material");
    AnimGroup mat{GroupKind::Material, {}};
    for (auto k : {ChannelKind::Color, ChannelKind::Color, ChannelKind::Color, ChannelKind::Color, ChannelKind::Float, ChannelKind::Float})
        mat.channels.push_back(AnimChannel{k});
    m.animation = mat;
    W anim = W().B(0xc41);
    for (unsigned w : {0xc42u, 0xc43u, 0xc44u, 0xc45u}) anim.B(w).cat(channel_header(0xc3e, 0, 0, 2).E(0xc3e)).E(w);
    for (unsigned w : {0xc46u, 0xc47u}) anim.B(w).cat(idle_w()).E(w);
    anim.E(0xc41);
    golden(m, W(mw).cat(anim).E(0x500), "material with animation");
    // KEY 901 / ALPHA 900 (value directly after the begin token) / EXPERT 1000 with its chain of marks
    KeyDoc k;
    k.use_rgb = true;
    k.use_key = false;
    k.automatic_alpha = true;
    k.alpha = 0.5f;
    k.aako = true;
    k.render_mode = 2;
    golden(k, W().B(0x901).B(0x904).u8(1).B(0x905).u8(0).B(0x906).u8(1).B(0x907).f(.5f).B(0x908).u8(1).B(0x90a).u32(2).E(0x901), "key");
    AlphaDoc a;
    a.alpha = 0.25f;
    golden(a, W().B(0x900).f(.25f).E(0x900), "alpha");
    a.animation = AnimGroup{GroupKind::Alpha, {AnimChannel{ChannelKind::Float}}};
    golden(a, W().B(0x900).f(.25f).B(0xc48).cat(idle_w()).E(0xc48).E(0x900), "alpha with animation");
    ExpertDoc e;
    e.wireframe = false;
    e.wireframe_width = 2;
    e.outline = true;
    e.backside = true;
    e.twosided_lighting = false;
    e.mirror = 1;
    e.zbuffer_draw = false;
    e.line_antialias = true;
    e.render_mode = 0;
    e.separate_specular = true;
    e.transparency_mode = 2;
    e.shade_model = 0x1d00;
    e.use_display_list = true;
    W ew = W().B(0x1000).B(0x1001).u8(0).B(0x1008).f(2).B(0x100b).u8(1).B(0x1002).u8(1).B(0x1007).u8(0).B(0x100a).u32(1).B(0x100c).u8(0).B(0x100f).u8(1)
               .B(0x1010).u32(0).B(0x1011).u8(1).B(0x1012).u32(2).B(0x1013).u32(0x1d00).B(0x1014).u8(1);
    golden(e, W(ew).E(0x1000), "expert");
    e.animation = AnimGroup{GroupKind::Expert, {AnimChannel{ChannelKind::Flag}, AnimChannel{ChannelKind::Float}, AnimChannel{ChannelKind::Flag}, AnimChannel{ChannelKind::Flag}, AnimChannel{ChannelKind::Flag}}};
    W flag_idle = channel_header(0xc0a, 0, 0, 2).E(0xc0a);
    golden(e, W(ew).B(0x1003).B(0x1004).cat(flag_idle).B(0x1009).cat(idle_w()).B(0x1005).cat(flag_idle).B(0x1007).cat(flag_idle).B(0x100d).cat(flag_idle).E(0x1003).E(0x1000), "expert with animation (unclosed slot marks)");
}

void test_window_mask_and_gated_objects() {
    WindowMaskDoc w;
    w.x = 1;
    w.y = 2;
    w.width = 30;
    w.height = 40;
    w.inherit = 1;
    w.track_container_active = true;
    W ww = W().B(0x2600).B(0x2601).f(1).f(2).B(0x2602).f(30).f(40).B(0x2603).u32(1);
    golden(w, W(ww).B(0x2605).u8(1).E(0x2605).E(0x2600), "window mask");
    w.track_container = "Top*Child";
    golden(w, W(ww).B(0x2604).s("Top*Child").E(0x2604).B(0x2605).u8(1).E(0x2605).E(0x2600), "window mask with tracking");
    w.animation = AnimGroup{GroupKind::WindowMask, std::vector<AnimChannel>(4, AnimChannel{ChannelKind::Float})};
    golden(w, W(ww).B(0x2604).s("Top*Child").E(0x2604).B(0x2605).u8(1).E(0x2605).B(0x2620).B(0x2621).cat(idle_w()).B(0x2622).cat(idle_w()).B(0x2623).cat(idle_w()).B(0x2624).cat(idle_w()).E(0x2620).E(0x2600), "window mask with animation");
    for (auto [token, name] : {std::pair<unsigned, const char*>{0x902, "cache source"}, {0x903, "cache target"}, {0x913, "clipper target"}}) {
        CacheLayerDoc c;
        c.layer = 5;
        Io io;
        scene_save::detail::sync_cache(io, c, std::uint16_t(token));
        same(io.finish(), W().B(token).u32(5).E(token), name);
    }
    ShadowCasterDoc sc;
    sc.layer = 1;
    sc.lights = 2;
    sc.alpha = .5f;
    sc.rgb = {.1f, .2f, .3f};
    sc.auto_fading = 1;
    golden(sc, W().B(0x909).B(0x1c00).u32(1).B(0x1c01).u32(2).B(0x1c02).f(.5f).B(0x1c03).v3(.1f, .2f, .3f).B(0x1c04).u32(1).E(0x909), "shadow caster");
    ShadowReceiverDoc sr;
    sr.layer = 1;
    sr.clipping = 1;
    sr.culling = 0;
    sr.alpha = .5f;
    sr.show = 1;
    sr.draw_key = 1;
    sr.key_alpha = .25f;
    golden(sr, W().B(0x910).B(0x1d00).u32(1).B(0x1d02).u32(1).B(0x1d06).u32(0).B(0x1d03).f(.5f).B(0x1d05).u32(1).B(0x1d07).u32(1).B(0x1d08).f(.25f).E(0x910), "shadow receiver");
    ProjectorDoc pj;
    pj.layer = 3;
    pj.fovy = 45;
    pj.show = 1;
    pj.tex_scale = {1, 2, 3, 4};
    pj.tex_bias = {5, 6, 7, 8};
    golden(pj, W().B(0x911).B(0x1e00).u32(3).B(0x1e02).f(45).B(0x1e04).u32(1).B(0x1e05).f(1).f(2).f(3).f(4).E(0x1e05).B(0x1e06).f(5).f(6).f(7).f(8).E(0x1e06).E(0x911), "projector");
    ProjectionTargetDoc pt;
    pt.layer = 2;
    pt.culling = 1;
    pt.alpha = .5f;
    golden(pt, W().B(0x912).B(0x1e20).u32(2).B(0x1e26).u32(1).B(0x1e23).f(.5f).E(0x912), "projection target");
}

void test_extrusion_and_shader_and_functions() {
    ExtrusionDoc x;
    x.backface = true;
    x.follow_path = false;
    x.shading_angle = 30;
    x.bevel_closeness = 2;
    x.expert_spline.closed = true;
    x.expert_spline.closeness = 0.5f;
    BezierPoint3 bp;
    bp.position = {1, 2, 3};
    bp.control_left = {4, 5, 6};
    bp.control_right = {7, 8, 9};
    bp.handle = {1, 2, 3, 4, 5, 6, 7};
    x.expert_spline.points = {bp};
    x.mode = true;
    x.bevel_type = 2;
    x.bevel_size = 1.5f;
    x.bevel_back = true;
    W spline = W().B(0x1600).B(0x1607).u8(0).B(0x1601).u8(1).B(0x1602).f(.5f).B(0x1603).v3(1, 2, 3).E(0x1603).B(0x1604).v3(4, 5, 6).E(0x1604).B(0x1605).v3(7, 8, 9).E(0x1605)
                   .B(0x1606).cat(bezier({1, 2, 3, 4, 5, 6, 7})).E(0x1606).E(0x1600);
    W empty_spline = W().B(0x1600).B(0x1607).u8(0).B(0x1601).u8(0).B(0x1602).f(0).E(0x1600);
    golden(x, W().B(0x1400).B(0x1401).u8(1).E(0x1401).B(0x1402).u8(0).E(0x1402).B(0x1403).f(30).E(0x1403).B(0x140a).f(2).E(0x140a).B(0x1404).cat(spline).E(0x1404)
        .B(0x1405).cat(empty_spline).E(0x1405).B(0x1406).u8(1).E(0x1406).B(0x1407).u32(2).E(0x1407).B(0x1408).f(1.5f).E(0x1408).B(0x1409).u8(1).E(0x1409).E(0x1400), "extrusion");

    // plugin parameters: one of each value record type (Plugin::Save_Parameter 00605CF0)
    FunctionList fl;
    FunctionPlugin fp;
    PluginRecord rec;
    rec.name = "Plug";
    rec.active = Flag(true);
    auto param = [&](const std::string& n, unsigned type) {
        PluginParameter p;
        p.name = n;
        p.type = type;
        return p;
    };
    auto p1 = param("f", 1);
    p1.scalar = std::bit_cast<std::uint32_t>(1.5f);
    auto p2 = param("e", 2);
    p2.scalar = 9;
    auto p3 = param("b", 3);
    p3.scalar = 1;
    auto p4 = param("c", 4);
    p4.scalar = 0xff00ff;
    auto p7 = param("p7", 7);
    p7.text = "data/a";
    auto p8 = param("s", 8);
    p8.text = "hello";
    auto p9 = param("p9", 9);
    p9.text = "data/b";
    auto p11 = param("t11", 11);
    p11.text = "info";
    auto p13 = param("t13", 13);
    p13.text = "x";
    auto p14 = param("t14", 14);
    p14.text = "y";
    auto p16 = param("loc", 16);
    p16.text = "Top*C";
    auto p17 = param("blob", 17);
    p17.blob = {1, 2, 3, 0xfe, 5};
    auto p25 = param("files", 25);
    p25.resource_count = 2;
    p25.resources = {"r1", "r2"};
    auto p6 = param("info", 6);
    rec.parameters = {p1, p2, p3, p4, p7, p8, p9, p11, p13, p14, p16, p17, p25, p6};
    fp.plugin = rec;
    fl.plugins = {fp};
    W pw = W().B(0x21f);
    pw.B(0x220).s("f").B(0x221).u32(1).B(0x222).f(1.5f);
    pw.B(0x220).s("e").B(0x221).u32(2).B(0x223).u32(9);
    pw.B(0x220).s("b").B(0x221).u32(3).B(0x224).u8(1);
    pw.B(0x220).s("c").B(0x221).u32(4).B(0x225).u32(0xff00ff);
    pw.B(0x220).s("p7").B(0x221).u32(7).B(0x23f).s("data/a");
    pw.B(0x220).s("s").B(0x221).u32(8).B(0x23e).s("hello");
    pw.B(0x220).s("p9").B(0x221).u32(9).B(0x240).s("data/b");
    pw.B(0x220).s("t11").B(0x221).u32(11).B(0x257).s("info");
    pw.B(0x220).s("t13").B(0x221).u32(13).B(0x258).s("x");
    pw.B(0x220).s("t14").B(0x221).u32(14).B(0x259).s("y");
    pw.B(0x220).s("loc").B(0x221).u32(16).B(0x25c).s("Top*C");
    pw.B(0x220).s("blob").B(0x221).u32(17).B(0x271).u8(1).u8(2).u8(3).u8(0xfe).u8(5);
    pw.B(0x220).s("files").B(0x221).u32(25).B(0x279).u32(2).B(0xf10).s("r1").E(0xf10).B(0xf10).s("r2").E(0xf10).E(0x279);
    pw.B(0x220).s("info").B(0x221).u32(6);
    pw.E(0x21f);
    golden(fl, W().B(0x1500).B(0x1501).B(0x21d).B(0x21e).s("Plug").B(0x1502).u8(1).cat(pw).E(0x21d).E(0x1501).E(0x1500), "function list with every parameter type");
    // AN_FUNC_PLUGIN: 1503 { 021F name + channel } only for channels with animation (the idle channel is skipped)
    NamedChannels anim;
    anim.channels.push_back({"moving", float_channel({{0, 0}, {1, 1}})});
    anim.channels.push_back({"still", idle()});
    fl.plugins[0].animation = anim;
    const auto with_anim = enc(fl);
    W expect = W().B(0x1500).B(0x1501).B(0x21d).B(0x21e).s("Plug").B(0x1502).u8(1).cat(pw).B(0x1503).B(0x21f).s("moving")
                   .cat(channel_header(0xc03, 0, 0, 2).cat(float_key(0, 0, "k")).cat(float_key(1, 1, "k")).E(0xc03)).E(0x1503).E(0x21d).E(0x1501).E(0x1500);
    same(with_anim, expect, "function plugin animation");
    const auto back = dec<FunctionList>(with_anim);
    require(back.plugins[0].animation && back.plugins[0].animation->channels.size() == 1, "idle channel dropped");
    // a plugin that is gone: empty 021D block
    FunctionList gone;
    gone.plugins = {FunctionPlugin{}};
    golden(gone, W().B(0x1500).B(0x1501).B(0x21d).E(0x21d).E(0x1501).E(0x1500), "function plugin without plugin");
    // shader: 2B00 { 2B02 { 021E name, 021F, 2B03 } }
    ShaderDoc sh;
    ShaderDoc::Plugin sp;
    PluginRecord sr;
    sr.name = "Shade";
    sp.record = sr;
    sh.plugin = sp;
    golden(sh, W().B(0x2b00).B(0x2b02).B(0x21e).s("Shade").B(0x21f).E(0x21f).E(0x2b02).E(0x2b00), "shader");
    sh.plugin->animation = anim;
    same(enc(sh), W().B(0x2b00).B(0x2b02).B(0x21e).s("Shade").B(0x21f).E(0x21f).B(0x2b03).B(0x21f).s("moving")
                      .cat(channel_header(0xc03, 0, 0, 2).cat(float_key(0, 0, "k")).cat(float_key(1, 1, "k")).E(0xc03)).E(0x2b03).E(0x2b02).E(0x2b00), "shader plugin animation");
}

void test_geometry_records() {
    GeomText t;
    t.text = "Hi\xfe!";  // FE inside a string is doubled on the wire
    t.font = "FONT*Arial";
    t.kerning = 1;
    t.line_spacing = 2;
    t.word_spacing = 3;
    t.orientation = 4;
    t.v_orientation = 5;
    t.drop_shadow = true;
    t.drop_shadow_direction = 6;
    t.drop_shadow_distance = 7;
    t.drop_shadow_z_offset = 8;
    t.use_soft_shadow = true;
    t.soft_shadow_level = 9;
    t.clock_format = "%H";
    t.clock_pos_gui = "g";
    t.box_width = 500;
    t.box_height = 400;
    t.text_quality = 1;
    t.font_style = 2;
    t.sharpen = 0.5f;
    t.text_direction = 1;
    t.bbox_method = 2;
    t.wrap_on_height = true;
    auto text_stream = [&](const W& props, const W& clock) {
        W w = W().B(0x216).B(0x217).s(std::string("Hi\xfe!")).E(0x217).B(0x218).s("FONT*Arial").E(0x218).B(0x219).f(1).E(0x219).B(0x21a).f(2).E(0x21a).B(0x24d).f(3).E(0x24d)
                  .B(0x21b).u32(4).E(0x21b).B(0x237).u32(5).E(0x237).B(0x22c).u8(1).E(0x22c).B(0x22d).f(6).E(0x22d).B(0x22e).f(7).E(0x22e).B(0x22f).f(8).E(0x22f)
                  .B(0x238).u8(1).E(0x238).B(0x239).u32(9).E(0x239).cat(props).cat(clock)
                  .B(0x229).s("%H").E(0x229).B(0x243).u8(0).E(0x243).B(0x244).u32(0).E(0x244).B(0x245).d(0).E(0x245).B(0x246).d(0).E(0x246).B(0x247).u32(0).E(0x247)
                  .B(0x248).u8(0).E(0x248).B(0x249).u32(0).E(0x249).B(0x24a).u32(0).E(0x24a).B(0x24b).u32(0).E(0x24b).B(0x24c).s("g").E(0x24c).B(0x24e).f(0).E(0x24e)
                  .B(0x24f).u8(0).E(0x24f).B(0x270).u8(0).E(0x270).B(0x250).f(500).E(0x250).B(0x251).f(400).E(0x251).B(0x252).u8(0).E(0x252).B(0x253).u32(1).E(0x253)
                  .B(0x254).u32(2).E(0x254).B(0x255).f(.5f).E(0x255).B(0x25a).u8(0).E(0x25a).B(0x25b).u8(0).E(0x25b).B(0x26c).u32(1).E(0x26c).B(0x26f).u8(0).E(0x26f)
                  .B(0x276).u32(2).E(0x276).B(0x277).u8(0).E(0x277).B(0x278).u8(1).E(0x278).E(0x216);
        return w;
    };
    GeometryDoc g;
    g.name = "G";
    g.detail_setting = 999;
    g.lod_scale = 0.5f;
    g.lod_used = 1;
    g.texcoord_scale = 1;
    g.shading = 1;
    g.shading_angle = 60;
    g.type = 11;
    g.data = t;
    W head = W().B(0x600).B(0x20d).s("G").E(0x20d).B(0x21c).u32(999).B(0x272).f(.5f).B(0x23b).u32(1).B(0x23a).f(1).B(0x601).u32(1).B(0x602).f(60).B(0x215).u32(11);
    golden(g, W(head).cat(text_stream(W(), W())).E(0x600), "geometry with text, no properties");
    // glyph properties: all entries are written when any one is non-default, none otherwise (GEOM_TEXT::Save 0049F8A0)
    TextProps def, moved;
    moved.use_position = 1;
    moved.position = {1, 2, 3};
    moved.use_color = 1;
    moved.color = {.1f, .2f, .3f};
    auto prop_stream = [&](const TextProps& p) {
        return W().B(0x241).B(0x242).f(p.kerning).B(0x25d).u32(p.use_position).B(0x265).v3(p.position.x, p.position.y, p.position.z).B(0x25f).u32(0).B(0x266).v3(0, 0, 0)
            .B(0x261).u32(0).B(0x267).v3(0, 0, 0).B(0x26b).u32(0).B(0x26a).f(0).B(0x26e).u32(p.use_color).B(0x26d).v3(p.color.x, p.color.y, p.color.z).E(0x26d)
            .B(0x263).u32(0).B(0x268).v3(0, 0, 0).B(0x269).u8(0).E(0x241);
    };
    auto& gt = std::get<GeomText>(g.data);
    gt.properties = {def, def};
    same(enc(g), W(head).cat(text_stream(W(), W())).E(0x600), "all-default properties are skipped");
    gt.properties = {def, moved};
    golden(g, W(head).cat(text_stream(W().cat(prop_stream(def)).cat(prop_stream(moved)), W())).E(0x600), "properties written when one is non-default");
    gt.properties.clear();
    gt.clock = "CLOCK*c";
    golden(g, W(head).cat(text_stream(W(), W().B(0x227).s("CLOCK*c").E(0x227))).E(0x600), "text clock reference");

    GeomClock gc;
    gc.format = "%M";
    gc.font = "FONT*F";
    gc.clock = "CLOCK*C";
    gc.kerning = 1;
    gc.orientation = 2;
    GeometryDoc gcd = g;
    gcd.data = gc;
    golden(gcd, W(head).B(0x226).B(0x229).s("%M").E(0x229).B(0x228).s("FONT*F").E(0x228).B(0x227).s("CLOCK*C").E(0x227).B(0x22a).f(1).E(0x22a).B(0x22b).u32(2).E(0x22b).E(0x226).E(0x600), "clock geometry");
    GeomPlugin gp;
    gp.plugin = PluginRecord{};
    gp.plugin->name = "P";
    GeometryDoc gpd = g;
    gpd.data = gp;
    golden(gpd, W(head).B(0x21d).B(0x21e).s("P").B(0x21f).E(0x21f).E(0x21d).E(0x600), "plugin geometry (no 1502)");
    // geometry animation block C1C { C1D { 021F name + channel } }, gated on Get_animation_end
    gpd.animation = GeometryDoc::Animation{};
    gpd.animation->plugin = NamedChannels{{NamedChannel{"x", float_channel({{0, 0}, {1, 1}})}}};
    golden(gpd, W(head).B(0x21d).B(0x21e).s("P").B(0x21f).E(0x21f).E(0x21d).B(0xc1c).B(0xc1d).B(0x21f).s("x")
        .cat(channel_header(0xc03, 0, 0, 2).cat(float_key(0, 0, "k")).cat(float_key(1, 1, "k")).E(0xc03)).E(0xc1d).E(0xc1c).E(0x600), "geometry animation");
    gpd.animation->plugin->channels[0].channel = idle();
    same(enc(gpd), W(head).B(0x21d).B(0x21e).s("P").B(0x21f).E(0x21f).E(0x21d).E(0x600), "geometry animation without keys is dropped");
    // polygon: 1B00 with 1B01 max, 1B02 count, splines in 1B03 blocks; handles omitted when state & 0x4000
    EPolygon poly;
    poly.max_splines = 2;
    Spline2d sp;
    sp.style = 1;
    sp.state = 2048;
    sp.closeness = 0.5;
    sp.range = {-1, -2, 3, 4};
    SplinePoint pt;
    pt.state = 0;
    pt.position = {5, 6};
    for (auto& h : pt.handles) h = {1, 2, 3, 4, {7, 8}};
    SplinePoint pt2;  // state & 0x4000: the two handles are not written, so they come back default
    pt2.state = 0x4000;
    pt2.position = {5, 6};
    sp.points = {pt, pt2};
    poly.splines = {sp};
    auto handle_w = [](const SplineHandle& h) {
        return W().B(0x1658).B(0x1659).f(h.length_default).B(0x1660).f(h.angle_default).B(0x1661).f(h.weight).B(0x1662).f(h.angle).B(0x1663).f(h.position[0]).f(h.position[1]).E(0x1658);
    };
    W poly_w = W().B(0x1b00).B(0x1b01).u32(2).B(0x1b02).u32(1).B(0x1b03).B(0x1650).B(0x1654).u32(1).B(0x1655).u16(2048).B(0x1653).d(.5).B(0x1652).f(-1).f(-2).f(3).f(4)
                    .B(0x1651).cat(handle_w(pt.handles[0])).cat(handle_w(pt.handles[1])).B(0x1656).u16(0).B(0x1657).f(5).f(6).E(0x1651)
                    .B(0x1651).B(0x1656).u16(0x4000).B(0x1657).f(5).f(6).E(0x1651).E(0x1650).E(0x1b03).E(0x1b00);
    GeometryDoc pgd = g;
    pgd.data = poly;
    golden(pgd, W(head).cat(poly_w).E(0x600), "polygon geometry");
}

void test_ev_geom_and_group_tree() {
    GeometryDoc g;
    g.name = "E";
    EvGeom ev;
    SubGeom s;
    s.draw_mode = 4;
    s.normal = {1, 2, -3};
    s.data = {1, 2, 3, 4};
    ev.outline = {{2, s}};
    ev.imported = s;
    ev.standard = {{0, s}};
    ev.fixed_x = true;
    ev.bounds = std::make_pair(Vec3{1, 2, 3}, Vec3{4, 5, 6});
    g.geom = ev;
    auto sub = [&](const SubGeom& v) {
        W w = W().B(0x231).B(0x232).u8(v.draw_mode).B(0x208);
        for (auto n : v.normal) w.u16(std::uint16_t(n));
        w.B(0x233).u32(std::uint32_t(v.data.size())).B(0x234);
        for (auto f : v.data) w.f(f);
        return w.E(0x231);
    };
    W head = W().B(0x600).B(0x20d).s("E").E(0x20d).B(0x21c).u32(0).B(0x272).f(0).B(0x23b).u32(0).B(0x23a).f(0).B(0x601).u32(0).B(0x602).f(0).B(0x215).u32(0);
    golden(g, W(head).B(0x230).B(0x201).B(0x210).u32(2).cat(sub(s)).E(0x201).B(0x212).cat(sub(s)).E(0x212).B(0x202).B(0x210).u32(0).cat(sub(s)).E(0x202)
        .B(0x273).u8(1).B(0x274).u8(0).B(0x275).u8(0).B(0x235).v3(1, 2, 3).B(0x236).v3(4, 5, 6).E(0x230).E(0x600), "EV_GEOM");
    g.geom->fixed_x = false;
    g.geom->bounds.reset();
    same(enc(g), W(head).B(0x230).B(0x201).B(0x210).u32(2).cat(sub(s)).E(0x201).B(0x212).cat(sub(s)).E(0x212).B(0x202).B(0x210).u32(0).cat(sub(s)).E(0x202)
        .B(0x273).u8(0).B(0x274).u8(0).B(0x275).u8(0).E(0x230).E(0x600), "EV_GEOM without fixed bounds writes no 235/236");
}

void test_texture_and_picture() {
    TextureDoc t;
    t.image = std::string("IMAGE*pool/a");
    t.vector_type = 1;
    t.environment = 0x2100;
    t.quality = 3;
    t.compression = 0;
    t.optimize = 0;
    t.color_quality = 1;
    t.map_pos_x = 1;
    t.map_pos_y = 2;
    t.map_rot_z = 3;
    t.map_scale_x = 4;
    t.map_scale_y = 5;
    t.map_center_x = 6;
    t.map_center_y = 7;
    t.wrap = 0x2901;
    t.map_rot_x = 8;
    t.map_rot_y = 9;
    t.map_rot_z2 = 3;
    t.resolution_value = 10;
    t.sharpen_value = 11;
    t.resolution_type = 1;
    auto tail = [&] {
        return W().B(0xa01).u32(1).E(0xa01).B(0xa02).u32(0x2100).E(0xa02).B(0xa06).u32(3).E(0xa06).B(0xa15).u32(0).E(0xa15).B(0xa14).u32(0).E(0xa14).B(0xa13).u32(1).E(0xa13)
            .B(0xa03).f(1).f(2).f(3).f(4).f(5).f(6).f(7).u32(0x2901).E(0xa03).B(0xa07).f(8).E(0xa07).B(0xa08).f(9).E(0xa08).B(0xa0a).f(3).E(0xa0a)
            .B(0xa10).f(10).E(0xa10).B(0xa12).f(11).E(0xa12).B(0xa11).u32(1).E(0xa11);
    };
    golden(t, W().B(0xa00).B(0xa05).s("IMAGE*pool/a").E(0xa05).cat(tail()).E(0xa00), "texture with image name");
    t.image2 = TextureDoc::Second{"IMAGE*b", 2, 0.5f};
    golden(t, W().B(0xa00).B(0xa05).s("IMAGE*pool/a").E(0xa05).B(0xa0c).s("IMAGE*b").E(0xa0c).B(0xa0d).u32(2).B(0xa0e).f(.5f).cat(tail()).E(0xa00), "texture with second image (0A0D/0A0E unclosed)");
    t.image2.reset();
    PictureDoc pic;
    pic.dynamic_type = 3;
    pic.format = 4;
    pic.size_x = 640;
    pic.size_y = 480;
    pic.force_free_image_data = true;
    SubSceneImage sub;
    sub.scene_type = 1;
    sub.camera_type = 2;
    sub.camera_number = 3;
    sub.light_number = 4;
    sub.container_id = 5;
    sub.scene_name = "SCENE*x";
    sub.render_mode = 6;
    sub.always_visible = true;
    sub.update_mode = 1;
    sub.crop_scene = 1;
    sub.x_offset = 10;
    sub.y_offset = 20;
    sub.size_x = 30;
    sub.size_y = 40;
    pic.subscene = sub;
    W pw = W().B(0x700).B(0x712).u32(3).E(0x712).B(0x715).u32(4).E(0x715).B(0x716).u32(640).E(0x716).B(0x717).u32(480).E(0x717)
               .B(0x748).B(0x749).u32(1).B(0x74a).u32(2).B(0x74b).u32(3).B(0x74c).u32(4).B(0x74d).u32(5).B(0x74e).s("SCENE*x").B(0x74f).u32(6).B(0x750).u8(1).B(0x752).u8(1)
               .B(0x753).u32(1).B(0x756).f(10).B(0x757).f(20).B(0x754).f(30).B(0x755).f(40).E(0x748).B(0x762).u8(1).E(0x762).E(0x700);
    golden(pic, pw, "dynamic subscene picture");
    t.image = pic;
    golden(t, W().B(0xa00).cat(pw).cat(tail()).E(0xa00), "texture with embedded picture");
    PictureDoc proc;
    proc.dynamic_type = 2;
    proc.procedural = ProceduralImage{{1, 2, 3, 4}, {5, 6, 7, 8}, 1, {{0x726, 11}, {0x727, 12}}};
    golden(proc, W().B(0x700).B(0x712).u32(2).E(0x712).B(0x715).u32(0).E(0x715).B(0x716).u32(0).E(0x716).B(0x717).u32(0).E(0x717)
        .B(0x71c).B(0x71f).u8(1).u8(2).u8(3).u8(4).E(0x71f).B(0x720).u8(5).u8(6).u8(7).u8(8).E(0x720).B(0x71d).u32(1).B(0x71e).B(0x726).u32(11).B(0x727).u32(12).E(0x71c)
        .B(0x762).u8(0).E(0x762).E(0x700), "procedural picture");
}

ContainerDoc plain_container(const std::string& name) {
    ContainerDoc c;
    c.name = name;
    return c;
}
W container_head(const std::string& name) {
    return W().B(0x301).B(0x304).s(name).E(0x304).B(0x310).u32(1).E(0x310).B(0x30a).u32(1).E(0x30a).B(0x400).B(0x401).v3(0, 0, 0).E(0x401).B(0x402).v3(0, 0, 0).E(0x402)
        .B(0x403).v3(1, 1, 1).B(0x405).u32(0).E(0x405).E(0x403).B(0x404).v3(0, 0, 0).E(0x404).B(0x408).u32(0).B(0x409).u32(0).E(0x400);
}
W container_tail() { return W().B(0x313).u32(0).E(0x313).B(0x34e).u32(0).E(0x34e).E(0x301); }

void test_container_order() {
    // The member order of CONTAINER::Save 005779F0, every optional member present.
    ContainerDoc c = plain_container("All");
    c.material = std::string("MATERIAL*m");
    c.geometry = ContainerDoc::GeometrySlot{1, std::string("GEOM*g/x")};
    TextureDoc tex;
    tex.image = std::monostate{};
    c.texture = Gated<TextureDoc>{1, tex};
    c.alpha = Gated<AlphaDoc>{1, AlphaDoc{}};
    c.key = Gated<KeyDoc>{0, KeyDoc{}};
    c.cache_source = Gated<CacheLayerDoc>{1, {3}};
    c.cache_target = Gated<CacheLayerDoc>{0, {4}};
    c.shadow_caster = Gated<ShadowCasterDoc>{1, {}};
    c.shadow_receiver = Gated<ShadowReceiverDoc>{1, {}};
    c.projector = Gated<ProjectorDoc>{1, {}};
    c.projection_target = Gated<ProjectionTargetDoc>{1, {}};
    c.clipper_target = Gated<CacheLayerDoc>{1, {5}};
    c.expert = Gated<ExpertDoc>{1, {}};
    c.window_mask = Gated<WindowMaskDoc>{1, {}};
    c.shader = Gated<ShaderDoc>{1, {}};
    c.georef = Gated<GeoRefDoc>{1, {}};
    c.priority_active = 1;
    c.extrusion = Gated<ExtrusionDoc>{1, {}};
    FunctionList fl;
    fl.plugins = {FunctionPlugin{}};
    c.function = fl;
    c.animation = ContainerDoc::AnimationBlock{};
    c.animation->active.kind = ChannelKind::Flag;
    c.animation->offset = 1.5f;
    c.director = "Default";
    c.locked = 1;
    c.rotation_order = 1;
    // the AN_CONTAINER block is written because the unresolved geometry reference counts as animated
    const auto bytes = enc(c);
    const auto parsed = dec<ContainerDoc>(bytes);
    require(parsed == c, "container parse(write(x)) != x");
    // Follow the token order through the stream.
    std::vector<unsigned> order;
    for (std::size_t i = 0; i < bytes.size();) {
        if (bytes[i] == 0xfe && i + 2 < bytes.size() && bytes[i + 1] != 0xfe) {  // a token event
            if (bytes[i + 1] < 0x80) order.push_back((bytes[i + 1] << 8) | bytes[i + 2]);
            i += 3;
        } else {
            i += bytes[i] == 0xfe ? 2 : 1;  // data byte or escaped FE
        }
    }
    const std::vector<unsigned> wanted_top = {0x301, 0x304, 0x310, 0x30a, 0x400, 0x308, 0x306, 0x309, 0x307, 0xa00, 0x30c, 0x900, 0x30d, 0x901, 0x315, 0x902, 0x316, 0x903, 0x333, 0x909,
                                              0x334, 0x910, 0x342, 0x911, 0x343, 0x912, 0x349, 0x913, 0x31b, 0x1000, 0x34d, 0x2600, 0x356, 0x2b00, 0x354, 0x2300, 0x31f, 0x1100,
                                              0x320, 0x1400, 0x1500, 0xc07, 0x312, 0x313, 0x34e};
    std::size_t at = 0;
    for (unsigned want : wanted_top) {
        while (at < order.size() && order[at] != want) ++at;
        if (at >= order.size()) {
            std::string seen;
            char buf[8];
            for (auto t : order) {
                std::snprintf(buf, sizeof buf, "%x ", t);
                seen += buf;
            }
            std::snprintf(buf, sizeof buf, "%x", want);
            throw std::runtime_error(std::string("container member order: missing token ") + buf + "; tokens seen: " + seen);
        }
        ++at;
    }
    // minimal container is exactly the head + tail
    golden(plain_container("Top"), W(container_head("Top")).cat(container_tail()), "minimal container");
    // the AN_CONTAINER block: C07 { C29 offset, flag channel } and it is dropped when nothing is animated
    ContainerDoc anim = plain_container("A");
    anim.animation = ContainerDoc::AnimationBlock{};
    anim.animation->active.kind = ChannelKind::Flag;
    same(enc(anim), W(container_head("A")).cat(container_tail()), "AN_CONTAINER block dropped when Get_animation_end is 0");
    anim.transformation.position.animation = AnimGroup{GroupKind::Position, {AnimChannel{ChannelKind::Pos}}};
    anim.transformation.position.animation->channels[0].keys = {AnimKey{}, AnimKey{}};
    anim.transformation.position.animation->channels[0].keys[1].time = 2;
    const auto out = enc(anim);
    require(dec<ContainerDoc>(out).animation.has_value(), "AN_CONTAINER block kept when a channel is animated");
    require(scene_save::detail::animation_end(anim, nullptr) == 2.0, "container end includes the transformation animation");
}

void test_tree_and_scene_list() {
    TreeDoc tree;
    ContainerNode a, b, c;
    a.container = plain_container("A");
    b.container = plain_container("B");
    c.container = plain_container("C");
    b.children.push_back(c);
    tree.roots = {a, b};
    tree.control_channels = {{"cc", "Top*A"}};
    // save_loop 006572F0: container, 0303 + child list ~0303 when it has children, and a final ~0303 for the top-level list
    W w = W().B(0x302).cat(W(container_head("A")).cat(container_tail())).cat(W(container_head("B")).cat(container_tail())).B(0x303)
                .cat(W(container_head("C")).cat(container_tail())).E(0x303).E(0x303).B(0x30e).s("cc").B(0x30f).s("Top*A").E(0x302);
    golden(tree, w, "scene tree");
    // an empty tree has no top-level ~0303
    TreeDoc empty;
    golden(empty, W().B(0x302).E(0x302), "empty tree");
}

void test_stage_and_scene_records() {
    DirectorDoc d;
    d.offset = 1;
    d.scale = 2;
    d.name = "Default";
    d.open = true;
    d.auto_start = true;
    AnimKey e;
    e.value[0] = 1;
    e.time = 3;
    e.name = "ev";
    d.events.kind = ChannelKind::Event;
    d.events.keys = {e};
    ActionDoc a;
    a.name = "act";
    a.events.kind = ChannelKind::Action;
    d.actions = {a};
    StageDoc s;
    s.duration_active = true;
    s.duration = 12.5;
    s.directors = {d};
    DeviceDoc dev;
    dev.id = 7;
    dev.director = "Default";
    AnimChannel dc;
    dc.kind = ChannelKind::Device;
    dev.channels = {dc};
    s.devices = {dev};
    golden(s, W().B(0xc18).B(0xc72).u8(1).B(0xc73).d(12.5)
                  .B(0xc14).B(0xc15).f(1).f(2).s("Default").E(0xc15).B(0xc30).u8(1).E(0xc30).B(0xc6d).u8(1)
                  .B(0xc16).B(0xc1a).B(0xc1b).B(0xc01).f(1).B(0xc02).f(3).B(0xc1f).s("ev").B(0xc6e).u32(0).B(0xc71).f(0).E(0xc1b).E(0xc1a).E(0xc16)
                  .B(0x1200).B(0x1201).s("act").B(0x1202).B(0xc52).E(0xc52).E(0x1202).E(0x1200).E(0xc14)
                  .B(0x1708).B(0x1700).B(0x1701).u32(7).B(0x1709).s("Default").B(0x1702).B(0x1703).E(0x1703).E(0x1702).E(0x1700).E(0x1708).E(0xc18), "stage");

    LightDoc l;
    l.type = 3;
    l.active = 1;
    l.cutoff = 90;
    l.exponent = 70;
    l.name = "Light1";
    l.pos_tracking = TrackingRef{"Top*A", true};
    l.rot_tracking = TrackingRef{"Top*B", false};
    l.director = "Default";
    l.const_attenuation = 1;
    W color = W().B(0x500).B(0x501).v3(0, 0, 0).B(0x502).v3(0, 0, 0).B(0x504).v3(0, 0, 0).B(0x503).v3(0, 0, 0).B(0x505).f(0).B(0x506).v3(0, 0, 0).B(0x507).f(1).B(0x508).u8(0).E(0x500);
    golden(l, W().B(0x800).B(0x401).v3(0, 0, 0).E(0x401).B(0x402).v3(0, 0, 0).E(0x402).cat(color).B(0x801).u32(3).E(0x801).B(0x802).u32(1).E(0x802).B(0x803).f(90).E(0x803)
                  .B(0x804).f(70).E(0x804).B(0x805).s("Light1").E(0x805).B(0x806).s("Top*A").E(0x806).B(0x807).u8(1).E(0x807).B(0x808).s("Top*B").E(0x808).B(0x809).u8(0).E(0x809)
                  .B(0x80a).s("Default").E(0x80a).B(0x80b).f(1).E(0x80b).B(0x80c).f(0).E(0x80c).B(0x80d).f(0).E(0x80d).E(0x800), "light");
    ClipperDoc cl;
    cl.active = true;
    cl.container = "Top*A";
    cl.track_container_active = true;
    golden(cl, W().B(0x2200).B(0x401).v3(0, 0, 0).E(0x401).B(0x402).v3(0, 0, 0).E(0x402).B(0x2201).u8(1).E(0x2201).B(0x2202).u8(0).E(0x2202).B(0x2203).u8(0).E(0x2203)
                  .B(0x2204).s("Top*A").E(0x2204).B(0x2205).u8(1).E(0x2205).E(0x2200), "clipper");
    CameraDoc cam;
    cam.fovy = 45;
    cam.cx_percent = 5;
    cam.pos_tracking = TrackingRef{"Top*A", true};
    cam.rot_tracking = CameraDoc::RotTracking{"Top*B", true, true};
    cam.projection = 1;
    cam.director = "Default";
    cam.ortho = {-1, 1, -2, 2};
    cam.use_front_lens_offset = true;
    W cw = W().B(0xd00).B(0x401).v3(0, 0, 0).E(0x401).B(0xd01).f(0).E(0xd01).B(0xd02).f(0).E(0xd02).B(0xd07).f(0).E(0xd07).B(0xd03).f(45).E(0xd03);
    for (unsigned t : {0xd04u, 0xd1cu, 0xd1eu, 0xd1du, 0xd13u, 0xd15u, 0xd16u, 0xd17u, 0xd18u, 0xd20u, 0xd21u, 0xd22u, 0xd23u, 0xd24u}) cw.B(t).f(0).E(t);
    cw.B(0xd0f).f(5).E(0xd0f).B(0xd10).f(0).E(0xd10).B(0xd08).B(0x401).v3(0, 0, 0).E(0x401).E(0xd08).B(0xd09).s("Top*A").E(0xd09).B(0xd0a).u8(1).E(0xd0a)
      .B(0xd0b).s("Top*B").E(0xd0b).B(0xd0c).u8(1).E(0xd0c).B(0xd14).u8(1).E(0xd14).B(0xd0d).u32(1).B(0xd0e).u8(0).B(0xd11).u8(0).B(0xd12).s("Default").E(0xd12)
      .B(0xd19).f(-1).f(1).f(-2).f(2).E(0xd19).B(0xd1a).u8(0).E(0xd1a).B(0xd1b).u8(0).E(0xd1b).B(0xd1f).u8(1).E(0xd1f).E(0xd00);
    golden(cam, cw, "camera");
}

void test_sound_cgp_targa() {
    SoundChannelDoc s;
    s.channel_id = 2;
    s.active = true;
    s.clip_name = "a.wav";
    s.d3 = SoundChannelDoc::D3{"Top*A", true};
    s.director = "Default";
    W sw = W().B(0x2802).B(0x2803).u32(2).B(0x2804).u8(1).B(0x2818).f(0).B(0x2817).f(0).B(0x280f).s("a.wav").B(0x2810).f(0).B(0x2811).f(0).B(0x2812).u8(0).B(0x2819).u8(0)
               .B(0x281a).f(0).B(0x281b).f(0).B(0x2813).s("Top*A").B(0x2814).u8(1).B(0x2815).f(0);
    golden(s, W(sw).B(0x1709).s("Default").E(0x1709).E(0x2802), "sound channel");
    // AN_SOUND_CHANNEL block only with Get_animation_end != 0 (events + volume/balance channels)
    s.animation = SoundChannelDoc::Animation{};
    s.animation->events.kind = ChannelKind::Sound;
    same(enc(s), W(sw).B(0x1709).s("Default").E(0x1709).E(0x2802), "idle sound animation is dropped");
    AnimKey k;
    k.time = 1;
    k.name = "n";
    k.clipname = "a.wav";
    k.timecode_start = 0;
    k.timecode_end = 2;
    s.animation->channel = 3;
    s.animation->events.keys = {k};
    W kw = W().B(0xc70).B(0xc02).f(1).B(0xc1f).s("n").B(0x1705).s("a.wav").B(0xf10).s("a.wav").B(0x1706).f(0).B(0x1707).f(2).E(0xc70);
    golden(s, W(sw).B(0x1720).B(0x1721).u32(3).E(0x1721).B(0x1702).B(0xc6f).cat(kw).E(0xc6f).E(0x1702).B(0x1723).cat(idle_w()).E(0x1723).B(0x1724).cat(idle_w()).E(0x1724).E(0x1720)
                  .B(0x1709).s("Default").E(0x1709).E(0x2802), "sound channel with animation");
    CgpClipChannelDoc c;
    c.channel_id = 1;
    c.clip_name = "c.mov";
    c.clip_autorun = true;
    golden(c, W().B(0x2901).B(0x2902).u32(1).B(0x2904).s("c.mov").B(0x2905).f(0).B(0x2906).f(0).B(0x2907).u8(1).E(0x2901), "cgp channel");
    TargaChannelDoc t;
    t.channel_id = 1;
    t.clip_name_relative = "t.mov";
    t.alpha_mask_image = "IMAGE*m";
    W tw = W().B(0x2302).B(0x2303).u32(1).B(0x2313).u32(0).B(0x2305).f(0).B(0x2306).f(0).B(0x2307).f(0).B(0x2308).f(0).B(0x2309).f(0).B(0x230a).f(0).B(0x230b).f(0).B(0x230c).f(0)
               .B(0x2318).f(0).B(0x230d).f(0).B(0x230e).u32(0).B(0x230f).s("t.mov").B(0x2310).f(0).B(0x2311).f(0).B(0x2312).u8(0).B(0x2314).u32(0).B(0x2330).s("IMAGE*m");
    golden(t, W(tw).E(0x2302), "targa channel with alpha mask (2330 unclosed)");
    t.animation = TargaChannelDoc::Animation{};
    t.animation->director = "Default";
    same(enc(t), W(tw).E(0x2302), "targa animation requires Get_animation_end != 0");
}

void test_scene_roundtrip_and_cross_check() {
    SceneDoc scene;
    ContainerNode root;
    root.container = plain_container("Top");
    root.container.director = "Default";
    GeometryDoc g;
    g.name = "txt";
    GeomText text;
    text.text = "Hello";
    text.font = "FONT*Arial";
    g.data = text;
    root.container.geometry = ContainerDoc::GeometrySlot{1, g};
    ContainerNode child;
    child.container = plain_container("Child");
    child.container.transformation.position.pos = {10, 20, 30};
    child.container.active = 0;
    root.children.push_back(child);
    scene.tree.roots.push_back(root);
    scene.cameras[0].pos.pos = {0, 0, 500};
    scene.cameras[0].fovy = 45;
    scene.background_color.color = {0.25f, 0.5f, 0.75f};
    scene.sort_priority = {0, 3, 5};
    scene.zsort = 0x10002;
    DirectorDoc d;
    d.name = "Default";
    d.events.kind = ChannelKind::Event;
    scene.stage.directors = {d};
    scene.camera_near = 1;
    scene.camera_far = 20000;
    scene.misc_info = "made by test";
    const auto payload = scene_save::write_scene(scene);
    require(scene_save::parse_scene(payload) == scene, "scene parse(write(x)) != x");
    require(scene_save::write_scene(scene_save::parse_scene(payload)) == payload, "scene write is idempotent");
    // the file wrapper: every compression level, header preserved
    for (unsigned level = 0; level <= 9; ++level) {
        const auto file = scene_save::write_scene_file(scene, scene_save::scene_header(level, 0x18));
        const auto loaded = scene_save::load_scene_file(file);
        require(loaded.scene == scene && loaded.header.kind == "Peak_Scene" && loaded.header.type_id == 7 && loaded.header.flags == (1u | level << 8 | 0x18u << 16),
                "scene file level " + std::to_string(level));
    }
    // SCENE::Save(path): the file lands where asked (test working directory), and an unopenable path is an error
    {
        const std::filesystem::path path = "scene_save_test_output.peak";
        scene_save::save_scene_file(path, scene, scene_save::scene_header(1));
        std::ifstream in(path, std::ios::binary);
        const Bytes disk((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        std::filesystem::remove(path);
        require(disk == scene_save::write_scene_file(scene, scene_save::scene_header(1)), "saved file bytes");
        bool threw = false;
        try {
            scene_save::save_scene_file("no_such_directory_for_scene_save/x.peak", scene, scene_save::scene_header(1));
        } catch (const std::runtime_error&) {
            threw = true;
        }
        require(threw, "unopenable path throws");
    }
    // independent loader (scene::read works on the recovered tag tree, not on this codec)
    const auto loaded = peak::load(scene_save::write_scene_file(scene, scene_save::scene_header(1)));
    const auto tags = peak::parse_tags(loaded.payload);
    const auto model = scene::read(loaded, tags);
    require(model.containers.size() == 2, "loader sees two containers");
    require(model.containers[0].name == "Top" && model.containers[1].name == "Child", "loader container names");
    require(model.containers[1].parent && *model.containers[1].parent == 0, "loader hierarchy from 0303");
    require(!model.containers[1].visible && model.containers[0].visible, "loader visibility (0310)");
    require(model.containers[1].transform.position && model.containers[1].transform.position->y == 20, "loader position");
    require(model.containers[0].text_state && model.containers[0].text_state->text == "Hello", "loader text");
    require(model.timelines.size() == 1 && model.timelines[0].name == "Default", "loader director");
    require(!model.cameras.empty() && model.cameras[0].position.z == 500 && model.cameras[0].fovy == 45, "loader camera");
    require(model.background[0] == 0.25f && model.background[2] == 0.75f, "loader background");
    require(model.zsort == 0x10002 && model.sort_priority == std::vector<std::uint32_t>({0, 3, 5}), "loader zsort");
}

void test_failures() {
    auto fails = [](const Bytes& payload, const std::string& fragment, const std::string& name) {
        try {
            scene_save::parse_scene(payload);
        } catch (const scene_save::ParseFailure& e) {
            require(std::string(e.what()).find(fragment) != std::string::npos, name + ": message " + e.what());
            return;
        }
        throw std::runtime_error(name + ": no ParseFailure");
    };
    fails({}, "expected begin 0300", "empty payload");
    fails(W().B(0x301).b, "expected begin 0300", "wrong first token");
    fails(W().B(0x300).B(0xc18).u8(0).b, "expected begin 0c72", "stage field missing");
    SceneDoc scene;
    auto payload = scene_save::write_scene(scene);
    auto trailing = payload;
    trailing.push_back(0x41);
    fails(trailing, "trailing", "trailing bytes after the scene");
    auto truncated = payload;
    truncated.resize(truncated.size() - 5);
    try {
        scene_save::parse_scene(truncated);
        throw std::runtime_error("truncated payload parsed");
    } catch (const scene_save::ParseFailure&) {
    }
    // a path is reported
    try {
        scene_save::parse_scene(W().B(0x300).B(0xc18).B(0xc72).u8(0).B(0xc73).d(0).B(0x999).b);
        throw std::runtime_error("bad token parsed");
    } catch (const scene_save::ParseFailure& e) {
        require(e.path == "0300 0c18", std::string("failure path ") + e.path);
    }
}

void test_flag_bytes_and_escape() {
    // Uninitialised bool members reach the file as arbitrary bytes (0x62 in clock_loop); the model keeps them.
    GeomText t;
    t.clock_loop.byte = 0x62;
    t.char_orient.byte = 0xfe;
    GeometryDoc g;
    g.data = t;
    const auto bytes = enc(g);
    const auto back = dec<GeometryDoc>(bytes);
    require(std::get<GeomText>(back.data).clock_loop.byte == 0x62, "flag byte 0x62 preserved");
    require(std::get<GeomText>(back.data).char_orient.byte == 0xfe, "flag byte 0xfe preserved");
    require(enc(back) == bytes, "flag bytes rewrite identically");
    // 0xFE is doubled on the wire
    bool doubled = false;
    for (std::size_t i = 0; i + 1 < bytes.size(); ++i) doubled = doubled || (bytes[i] == 0xfe && bytes[i + 1] == 0xfe);
    require(doubled, "0xFE inside data is escaped");
}

void test_unmatched_end_is_explicit() {
    peak::TagWriter w;
    w.begin(0x302);
    require(true, "ok");
    w.unchecked_end(0x303);
    w.end(0x302);
    const auto bytes = std::move(w).finish();
    require(bytes.size() == 9 && bytes[3] == 0xfe && bytes[4] == 0xfc && bytes[5] == 0xfc, "~0303 written without a begin");
    peak::TagWriter strict;
    strict.begin(0x302);
    bool threw = false;
    try {
        strict.end(0x303);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "end() stays strict");
}

}  // namespace

int main() {
    const std::vector<std::pair<const char*, void (*)()>> tests = {
        {"bezier and float channel", test_bezier_and_float_channel},
        {"other keys and channels", test_other_keys},
        {"event style channels", test_event_style_channels},
        {"groups and owner objects", test_groups_and_owner_objects},
        {"window mask and gated objects", test_window_mask_and_gated_objects},
        {"extrusion, shader, functions", test_extrusion_and_shader_and_functions},
        {"geometry records", test_geometry_records},
        {"EV_GEOM", test_ev_geom_and_group_tree},
        {"texture and picture", test_texture_and_picture},
        {"container order", test_container_order},
        {"tree and control channels", test_tree_and_scene_list},
        {"stage, light, clipper, camera", test_stage_and_scene_records},
        {"sound, cgp, targa", test_sound_cgp_targa},
        {"scene round trip and loader cross-check", test_scene_roundtrip_and_cross_check},
        {"parse failures", test_failures},
        {"flag bytes and escaping", test_flag_bytes_and_escape},
        {"unchecked end", test_unmatched_end_is_explicit},
    };
    int failures = 0;
    for (const auto& [name, test] : tests) {
        try {
            test();
            std::cout << "ok    " << name << '\n';
        } catch (const std::exception& e) {
            ++failures;
            std::cout << "FAIL  " << name << ": " << e.what() << '\n';
        }
    }
    std::cout << (tests.size() - failures) << '/' << tests.size() << " scene save tests passed\n";
    return failures ? 1 : 0;
}
