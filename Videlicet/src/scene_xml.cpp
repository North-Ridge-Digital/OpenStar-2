// Scene document <-> XML; see include/videlicet/scene_xml.hpp. The visitor functions below name every member of doc::SceneDoc once and serve both directions.
#include "videlicet/scene_xml.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace videlicet::scene_xml {
using namespace videlicet::doc;

namespace {

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error("scene xml: " + message); }

// ---- text ---------------------------------------------------------------------------------------------------------------------------------------------
bool xml_char_ok(unsigned c) { return c == 9 || c == 10 || c == 13 || (c >= 0x20 && c != 0xFFFE && c != 0xFFFF && !(c >= 0xD800 && c <= 0xDFFF) && c <= 0x10FFFF); }

bool valid_xml_utf8(const std::string& s) {
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        unsigned cp = 0;
        std::size_t len = 1;
        if (c < 0x80) cp = c;
        else if (c >= 0xC2 && c <= 0xDF) { len = 2; cp = c & 0x1F; }
        else if (c >= 0xE0 && c <= 0xEF) { len = 3; cp = c & 0x0F; }
        else if (c >= 0xF0 && c <= 0xF4) { len = 4; cp = c & 0x07; }
        else return false;
        if (i + len > s.size()) return false;
        for (std::size_t k = 1; k < len; ++k) {
            const unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if ((len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000)) return false;
        if (!xml_char_ok(cp)) return false;
        i += len;
    }
    return true;
}

void append_utf8(std::string& out, unsigned cp) {
    if (cp < 0x80) out += static_cast<char>(cp);
    else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
    else { out += static_cast<char>(0xF0 | (cp >> 18)); out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
}

std::string windows1252_to_utf8(const std::string& s) {
    static const unsigned high[32] = {0x20AC, 0xFFFD, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0xFFFD, 0x017D, 0xFFFD,
                                      0xFFFD, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0xFFFD, 0x017E, 0x0178};
    std::string out;
    for (const char ch : s) {
        const unsigned c = static_cast<unsigned char>(ch);
        if (c == 9 || c == 10 || c == 13 || (c >= 0x20 && c < 0x80)) out += static_cast<char>(c);
        else if (c < 0x20 || c == 0x7F) append_utf8(out, 0xFFFD);
        else if (c < 0xA0) append_utf8(out, high[c - 0x80]);
        else append_utf8(out, c);
    }
    return out;
}

std::string to_hex(const std::string& s) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (const char ch : s) {
        const unsigned c = static_cast<unsigned char>(ch);
        out += digits[c >> 4];
        out += digits[c & 15];
    }
    return out;
}
int hex_digit(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
std::string from_hex(const std::string& s) {
    if (s.size() % 2) fail("odd hexadecimal string");
    std::string out;
    for (std::size_t i = 0; i < s.size(); i += 2) {
        const int hi = hex_digit(s[i]), lo = hex_digit(s[i + 1]);
        if (hi < 0 || lo < 0) fail("bad hexadecimal digit");
        out += static_cast<char>(hi * 16 + lo);
    }
    return out;
}

// ---- numbers ------------------------------------------------------------------------------------------------------------------------------------------
std::string to_s(float v) {
    if (std::isnan(v)) {
        std::uint32_t bits;
        std::memcpy(&bits, &v, 4);
        char b[32];
        std::snprintf(b, sizeof b, "nan:0x%08x", bits);
        return b;
    }
    if (std::isinf(v)) return v < 0 ? "-inf" : "inf";
    char b[48];
    if (v == std::floor(v) && std::fabs(v) < 1e15f) {  // integral values print without an exponent
        std::snprintf(b, sizeof b, "%.0f", static_cast<double>(v));
        if (std::strtof(b, nullptr) == v && std::signbit(std::strtof(b, nullptr)) == std::signbit(v)) return b;
    }
    for (int p = 1; p <= 9; ++p) {
        std::snprintf(b, sizeof b, "%.*g", p, static_cast<double>(v));
        const float back = std::strtof(b, nullptr);
        if (back == v && std::signbit(back) == std::signbit(v)) return b;
    }
    return b;
}
std::string to_s(double v) {
    if (std::isnan(v)) {
        std::uint64_t bits;
        std::memcpy(&bits, &v, 8);
        char b[40];
        std::snprintf(b, sizeof b, "nan:0x%016llx", static_cast<unsigned long long>(bits));
        return b;
    }
    if (std::isinf(v)) return v < 0 ? "-inf" : "inf";
    char b[64];
    if (v == std::floor(v) && std::fabs(v) < 1e15) {
        std::snprintf(b, sizeof b, "%.0f", v);
        if (std::strtod(b, nullptr) == v && std::signbit(std::strtod(b, nullptr)) == std::signbit(v)) return b;
    }
    for (int p = 1; p <= 17; ++p) {
        std::snprintf(b, sizeof b, "%.*g", p, v);
        const double back = std::strtod(b, nullptr);
        if (back == v && std::signbit(back) == std::signbit(v)) return b;
    }
    return b;
}
std::string to_s(std::uint32_t v) { return std::to_string(v); }
std::string to_s(std::uint16_t v) { return std::to_string(v); }
std::string to_s(std::uint8_t v) { return std::to_string(static_cast<unsigned>(v)); }
std::string to_s(std::int16_t v) { return std::to_string(static_cast<int>(v)); }
std::string to_s(const Flag& f) { return f.byte == 0 ? "false" : f.byte == 1 ? "true" : std::to_string(static_cast<unsigned>(f.byte)); }

void from_s(const std::string& s, float& v) {
    if (s.rfind("nan:0x", 0) == 0) {
        const std::uint32_t bits = static_cast<std::uint32_t>(std::strtoull(s.c_str() + 6, nullptr, 16));
        std::memcpy(&v, &bits, 4);
        return;
    }
    char* end = nullptr;
    v = std::strtof(s.c_str(), &end);
    if (s.empty() || end != s.c_str() + s.size()) fail("bad float '" + s + "'");
}
void from_s(const std::string& s, double& v) {
    if (s.rfind("nan:0x", 0) == 0) {
        const std::uint64_t bits = std::strtoull(s.c_str() + 6, nullptr, 16);
        std::memcpy(&v, &bits, 8);
        return;
    }
    char* end = nullptr;
    v = std::strtod(s.c_str(), &end);
    if (s.empty() || end != s.c_str() + s.size()) fail("bad double '" + s + "'");
}
unsigned long long parse_unsigned(const std::string& s) {
    char* end = nullptr;
    const unsigned long long v = std::strtoull(s.c_str(), &end, 0);
    if (s.empty() || end != s.c_str() + s.size()) fail("bad integer '" + s + "'");
    return v;
}
void from_s(const std::string& s, std::uint32_t& v) { v = static_cast<std::uint32_t>(parse_unsigned(s)); }
void from_s(const std::string& s, std::uint16_t& v) { v = static_cast<std::uint16_t>(parse_unsigned(s)); }
void from_s(const std::string& s, std::uint8_t& v) { v = static_cast<std::uint8_t>(parse_unsigned(s)); }
void from_s(const std::string& s, std::int16_t& v) {
    char* end = nullptr;
    v = static_cast<std::int16_t>(std::strtol(s.c_str(), &end, 0));
    if (s.empty() || end != s.c_str() + s.size()) fail("bad integer '" + s + "'");
}
void from_s(const std::string& s, Flag& f) {
    if (s == "true") f.byte = 1;
    else if (s == "false") f.byte = 0;
    else f.byte = static_cast<std::uint8_t>(parse_unsigned(s));
}

template <class T> bool same(const T& a, const T& b) {
    if constexpr (std::is_floating_point_v<T>) return std::memcmp(&a, &b, sizeof(T)) == 0;
    else return a == b;
}

std::vector<std::string> split_tokens(const std::string& s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && s[i] == ' ') ++i;
        const std::size_t j = s.find(' ', i);
        if (i < s.size()) out.push_back(s.substr(i, j == std::string::npos ? std::string::npos : j - i));
        if (j == std::string::npos) break;
        i = j;
    }
    return out;
}

const char* const channel_names[] = {"Float", "Int", "Flag", "Pos", "Rotate", "Scale", "Color", "Event", "Action", "Sound", "CgpClip", "Device", "Targa"};
const char* const group_names[] = {"Position", "Rotation", "Scaling", "Alpha", "Key", "Material", "Texture", "Expert", "WindowMask", "Camera", "Light"};

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// ---- the archive --------------------------------------------------------------------------------------------------------------------------------------
struct Ar {
    bool reading = false;
    Node* cur = nullptr;
    Stats* st = nullptr;
    std::vector<std::string> comps;  // tree path components of the container being visited
    std::map<std::pair<std::string, std::string>, std::size_t> asset_index;

    void leaf(std::size_t n = 1) { st->leaves += n; }
    std::string where() const {
        if (comps.empty()) return "scene";
        std::string out;
        for (const auto& c : comps) out += (out.empty() ? "" : "/") + c;
        return out;
    }
    void probe(const std::string& v) {
        std::string kind;
        const std::string up = upper(v.substr(0, 9));
        if (up.rfind("IMAGE*", 0) == 0) kind = "image";
        else if (up.rfind("FONT*", 0) == 0) kind = "font";
        else if (up.rfind("GEOM*", 0) == 0) kind = "geometry";
        else if (up.rfind("MATERIAL*", 0) == 0) kind = "material";
        else if (v.size() > 3 && v[1] == ':' && (v[2] == '\\' || v[2] == '/')) {
            const std::string low = upper(v.substr(v.size() > 5 ? v.size() - 5 : 0));
            for (const char* ext : {".JPG", ".JPEG", ".TIF", ".TIFF", ".TGA", ".PNG", ".BMP", ".SGI"})
                if (low.size() >= std::strlen(ext) && low.compare(low.size() - std::strlen(ext), std::string::npos, ext) == 0) kind = "diskImage";
        }
        if (kind.empty()) return;
        auto [it, fresh] = asset_index.try_emplace({kind, v}, st->assets.size());
        if (fresh) st->assets.push_back({kind, v, {}});
        auto& uses = st->assets[it->second].usedBy;
        const std::string w = where();
        if (std::find(uses.begin(), uses.end(), w) == uses.end()) uses.push_back(w);
    }

    // -- attributes
    void put(const std::string& n, const std::string& v) { cur->attrs.emplace_back(n, v); }
    const std::string* get(const std::string& n) {
        for (std::size_t i = 0; i < cur->attrs.size(); ++i)
            if (cur->attrs[i].first == n) {
                cur->used[i] = 1;
                return &cur->attrs[i].second;
            }
        return nullptr;
    }
    bool has(const std::string& n) const {
        for (const auto& a : cur->attrs)
            if (a.first == n) return true;
        return false;
    }
    void put_text(const std::string& n, const std::string& bytes) {
        if (valid_xml_utf8(bytes)) put(n, bytes);
        else {
            put(n, windows1252_to_utf8(bytes));
            put("x-raw-" + n, to_hex(bytes));
        }
    }
    std::string get_text(const std::string& n) {
        const std::string* s = get(n);
        if (!s) fail("missing attribute '" + n + "' in <" + cur->name + ">");
        for (const auto& a : cur->attrs)
            if (a.first == "x-raw-" + n) return from_hex(a.second);
        return *s;
    }
    template <class T> void emit(const char* n, const T& x) {
        if constexpr (std::is_same_v<T, std::string>) {
            put_text(n, x);
            probe(x);
        } else put(n, to_s(x));
        leaf();
    }
    template <class T> void load(const char* n, T& x) {
        if constexpr (std::is_same_v<T, std::string>) x = get_text(n);
        else {
            const std::string* s = get(n);
            if (!s) fail(std::string("missing attribute '") + n + "' in <" + cur->name + ">");
            from_s(*s, x);
        }
        leaf();
    }
    template <class T> void a(const char* n, T& x) {
        if (reading) load(n, x);
        else emit(n, x);
    }
    // written when different from `def` (or forced)
    template <class T> void ad(const char* n, T& x, const T& def, bool force = false) {
        if (!reading) {
            if (force || !same(x, def)) emit(n, x);
        } else if (has(n)) load(n, x);
        else x = def;
    }
    template <class T> void oa(const char* n, std::optional<T>& o) {
        if (!reading) {
            if (o) emit(n, *o);
        } else if (has(n)) {
            o.emplace();
            load(n, *o);
        } else o.reset();
    }
    template <class T> void en(const char* n, T& e, const char* const* names, std::size_t count) {
        if (!reading) {
            const auto i = static_cast<std::size_t>(e);
            if (i >= count) fail("enum out of range");
            put(n, names[i]);
        } else {
            const std::string* s = get(n);
            if (!s) fail(std::string("missing attribute '") + n + "'");
            std::size_t i = 0;
            while (i < count && *s != names[i]) ++i;
            if (i == count) fail("unknown enum value '" + *s + "'");
            e = static_cast<T>(i);
        }
        leaf();
    }
    // space separated floats; the trailing +0.0 values beyond `force` are left out
    void floats(const char* n, float* p, std::size_t count, std::size_t force) {
        if (!reading) {
            std::size_t k = count;
            const float zero = 0;
            while (k > force && std::memcmp(&p[k - 1], &zero, 4) == 0) --k;
            if (k == 0) return;
            std::string s;
            for (std::size_t i = 0; i < k; ++i) s += (i ? " " : "") + to_s(p[i]);
            put(n, s);
            leaf(k);
        } else {
            const std::string* s = get(n);
            for (std::size_t i = 0; i < count; ++i) p[i] = 0;
            if (!s) {
                if (force) fail(std::string("missing attribute '") + n + "'");
                return;
            }
            const auto t = split_tokens(*s);
            if (t.size() > count || (force && t.size() < force)) fail(std::string("bad float list '") + n + "'");
            for (std::size_t i = 0; i < t.size(); ++i) from_s(t[i], p[i]);
            leaf(t.size());
        }
    }
    void uints(const char* n, std::vector<std::uint32_t>& v) {
        if (!reading) {
            std::string s;
            for (std::size_t i = 0; i < v.size(); ++i) s += (i ? " " : "") + to_s(v[i]);
            put(n, s);
            leaf(v.size());
        } else {
            const std::string* s = get(n);
            if (!s) fail(std::string("missing attribute '") + n + "'");
            v.clear();
            for (const auto& t : split_tokens(*s)) {
                std::uint32_t x;
                from_s(t, x);
                v.push_back(x);
            }
            leaf(v.size());
        }
    }
    void floatvec(const char* n, std::vector<float>& v) {
        if (!reading) {
            std::string s;
            for (std::size_t i = 0; i < v.size(); ++i) s += (i ? " " : "") + to_s(v[i]);
            put(n, s);
            leaf(v.size());
        } else {
            const std::string* s = get(n);
            if (!s) fail(std::string("missing attribute '") + n + "'");
            v.clear();
            for (const auto& t : split_tokens(*s)) {
                float x;
                from_s(t, x);
                v.push_back(x);
            }
            leaf(v.size());
        }
    }
    void bytes4(const char* n, std::array<std::uint8_t, 4>& v) {
        std::vector<std::uint32_t> t(v.begin(), v.end());
        uints(n, t);
        if (reading) {
            if (t.size() != 4) fail("bad byte quad");
            for (int i = 0; i < 4; ++i) v[i] = static_cast<std::uint8_t>(t[i]);
        }
    }
    void blob(const char* n, std::vector<std::uint8_t>& v) {
        if (!reading) {
            if (v.empty()) return;
            put(n, to_hex(std::string(v.begin(), v.end())));
            leaf();
        } else {
            const std::string* s = get(n);
            v.clear();
            if (!s) return;
            const std::string raw = from_hex(*s);
            v.assign(raw.begin(), raw.end());
            leaf();
        }
    }
    void note(const std::string& n, const std::string& v) {
        if (!reading) put("x-" + n, v);
    }

    // -- elements
    const Node* peek_node() const { return cur->pos < cur->children.size() ? &cur->children[cur->pos] : nullptr; }
    bool peek(const char* n) const {
        const Node* c = peek_node();
        return c && c->name == n;
    }
    void check(Node* c) {
        for (std::size_t i = 0; i < c->attrs.size(); ++i)
            if (c->attrs[i].first.rfind("x-", 0) != 0 && !c->used[i]) fail("attribute '" + c->attrs[i].first + "' of <" + c->name + "> was not consumed");
        if (c->pos != c->children.size()) fail("element <" + c->children[c->pos].name + "> in <" + c->name + "> was not consumed");
    }
    template <class F> void obj(const char* n, F&& f) {
        Node* c;
        if (!reading) {
            cur->children.emplace_back();
            c = &cur->children.back();
            c->name = n;
        } else {
            if (!peek(n)) fail(std::string("missing element <") + n + "> in <" + cur->name + ">");
            c = &cur->children[cur->pos++];
            c->used.assign(c->attrs.size(), 0);
            c->pos = 0;
        }
        Node* saved = cur;
        cur = c;
        f();
        cur = saved;
        if (reading) check(c);
    }
    template <class S, class F> void oobj(const char* n, std::optional<S>& o, F f) {
        if (!reading) {
            if (o) obj(n, [&] { f(*o); });
        } else if (peek(n)) {
            o.emplace();
            obj(n, [&] { f(*o); });
        } else o.reset();
    }
    template <class S, class F> void dobj(const char* n, S& x, const S& def, bool force, F f) {
        if (!reading) {
            if (force || !(x == def)) obj(n, [&] { f(x); });
        } else if (peek(n)) obj(n, [&] { f(x); });
        else x = def;
    }
    template <class S, class F> void list(const char* n, const char* item, std::vector<S>& v, F f) {
        if (!reading) {
            if (v.empty()) return;
            obj(n, [&] {
                for (std::size_t i = 0; i < v.size(); ++i) obj(item, [&] { f(v[i], i); });
            });
        } else {
            v.clear();
            if (!peek(n)) return;
            obj(n, [&] {
                while (peek(item)) {
                    v.emplace_back();
                    obj(item, [&] { f(v.back(), v.size() - 1); });
                }
            });
        }
    }
    template <class S, std::size_t N, class F> void alist(const char* n, const char* item, std::array<S, N>& v, F f) {
        obj(n, [&] {
            for (std::size_t i = 0; i < N; ++i) obj(item, [&] { f(v[i], i); });
        });
    }
};

// ---- visitors -----------------------------------------------------------------------------------------------------------------------------------------
void vec3(Ar& r, const char* n, Vec3& v) {
    float t[3] = {v.x, v.y, v.z};
    r.floats(n, t, 3, 3);
    v = Vec3{t[0], t[1], t[2]};
}
void vec3_zero(Ar& r, const char* n, Vec3& v, bool force) {
    float t[3] = {v.x, v.y, v.z};
    r.floats(n, t, 3, force ? 3 : 0);
    v = Vec3{t[0], t[1], t[2]};
}
void farray(Ar& r, const char* n, std::array<float, 4>& v, std::size_t force) { r.floats(n, v.data(), 4, force); }

void handle_body(Ar& r, BezierHandle& h) {
    r.a("leftAngle", h.left_angle);
    r.a("leftWeight", h.left_weight);
    r.a("leftMode", h.left_mode);
    r.a("rightAngle", h.right_angle);
    r.a("rightWeight", h.right_weight);
    r.a("rightMode", h.right_mode);
    r.a("lockMode", h.lock_mode);
}
void handle_obj(Ar& r, const char* n, BezierHandle& h) { r.obj(n, [&] { handle_body(r, h); }); }

void key_body(Ar& r, AnimKey& k, ChannelKind kind) {
    const bool is_float = kind == ChannelKind::Float, is_pos = kind == ChannelKind::Pos, is_rot = kind == ChannelKind::Rotate, is_scale = kind == ChannelKind::Scale;
    const bool is_event = kind == ChannelKind::Event, is_action = kind == ChannelKind::Action;
    const bool is_clip = kind == ChannelKind::Sound || kind == ChannelKind::CgpClip || kind == ChannelKind::Device || kind == ChannelKind::Targa;
    r.a("time", k.time);
    r.a("name", k.name);
    const std::size_t nv = (is_float || kind == ChannelKind::Int || kind == ChannelKind::Flag || is_event) ? 1 : is_pos ? 3 : kind == ChannelKind::Color ? 4 : 0;
    farray(r, "value", k.value, nv);
    const BezierHandle zero_handle;
    r.dobj("handle", k.handle, zero_handle, is_float || is_pos || is_rot || is_scale, [&](BezierHandle& h) { handle_body(r, h); });
    r.dobj("speedHandle", k.speed_handle, zero_handle, is_pos, [&](BezierHandle& h) { handle_body(r, h); });
    r.ad("locked", k.locked, Flag(false), is_pos);
    r.ad("useSpeedHandle", k.use_speed_handle, Flag(false), is_pos);
    vec3_zero(r, "rotation", k.rotation, is_rot);
    r.ad("extraSpins", k.extra_spins, 0u, is_rot);
    r.ad("interpolation", k.interpolation, 0u, is_rot);
    {
        float t[3] = {k.scale.x, k.scale.y, k.scale.z};
        const float def[3] = {1, 1, 1};
        if (!r.reading) {
            if (is_scale || std::memcmp(t, def, sizeof t) != 0) r.floats("scale", t, 3, 3);
        } else if (r.has("scale")) {
            r.floats("scale", t, 3, 3);
            k.scale.x = t[0], k.scale.y = t[1], k.scale.z = t[2];
        } else k.scale.x = k.scale.y = k.scale.z = 1;
        r.ad("scaleLocking", k.scale.locking, 0u, is_scale);
    }
    r.ad("direction", k.direction, 0u, is_event || is_action);
    r.ad("pauseLength", k.pause_length, 0.f, is_event);
    r.ad("text", k.text, std::string(), is_action);
    r.ad("mode", k.mode, 0u, is_action);
    r.ad("countDownValue", k.count_down_value, 0u, is_action);
    r.ad("useCountDown", k.use_count_down, Flag(false), is_action);
    r.ad("clipName", k.clipname, std::string(), is_clip);
    r.ad("timecodeStart", k.timecode_start, 0.f, is_clip);
    r.ad("timecodeEnd", k.timecode_end, 0.f, is_clip);
}

void channel_body(Ar& r, AnimChannel& c) {
    r.en("kind", c.kind, channel_names, 13);
    const bool header = c.kind == ChannelKind::Float || c.kind == ChannelKind::Int || c.kind == ChannelKind::Flag || c.kind == ChannelKind::Pos || c.kind == ChannelKind::Rotate ||
                        c.kind == ChannelKind::Scale || c.kind == ChannelKind::Color;
    r.ad("swing", c.swing, Flag(false), header);
    r.ad("loop", c.loop, Flag(false), header);
    r.ad("loopCounter", c.loop_counter, 2u, header);
    r.ad("closed", c.closed, Flag(false), c.kind == ChannelKind::Pos);
    r.list("keys", "key", c.keys, [&](AnimKey& k, std::size_t i) {
        r.note("index", std::to_string(i));
        key_body(r, k, c.kind);
    });
    ++r.st->channels;
    r.st->keys += c.keys.size();
}
void channel_obj(Ar& r, const char* n, AnimChannel& c) { r.obj(n, [&] { channel_body(r, c); }); }

void group_body(Ar& r, AnimGroup& g) {
    r.en("kind", g.kind, group_names, 11);
    r.list("channels", "channel", g.channels, [&](AnimChannel& c, std::size_t i) {
        r.note("slot", std::to_string(i));
        channel_body(r, c);
    });
}
void anim(Ar& r, std::optional<AnimGroup>& o) {
    r.oobj("animation", o, [&](AnimGroup& g) { group_body(r, g); });
}
void named(Ar& r, const char* n, std::optional<NamedChannels>& o) {
    r.oobj(n, o, [&](NamedChannels& c) {
        r.list("channels", "namedChannel", c.channels, [&](NamedChannel& nc, std::size_t) {
            r.a("name", nc.name);
            channel_obj(r, "channel", nc.channel);
        });
    });
}

void posxyz(Ar& r, const char* n, PosXyz& p) {
    r.obj(n, [&] {
        vec3(r, "value", p.pos);
        anim(r, p.animation);
    });
}
void transformation(Ar& r, TransformationDoc& t) {
    r.obj("transformation", [&] {
        posxyz(r, "position", t.position);
        r.obj("rotation", [&] {
            vec3(r, "value", t.rotation.rot);
            anim(r, t.rotation.animation);
        });
        r.obj("scaling", [&] {
            vec3(r, "value", t.scaling.scale);
            r.a("locking", t.scaling.locking);
            anim(r, t.scaling.animation);
        });
        vec3(r, "center", t.center);
        r.a("autoRotation", t.auto_rotation);
        r.a("billboardAxis", t.billboard_axis);
    });
}

void material_body(Ar& r, MaterialDoc& m) {
    vec3(r, "ambient", m.ambient);
    vec3(r, "diffuse", m.diffuse);
    vec3(r, "emission", m.emission);
    vec3(r, "specular", m.specular);
    r.a("shininess", m.shininess);
    vec3(r, "color", m.color);
    r.a("alpha", m.alpha);
    r.a("enlighted", m.enlighted);
    anim(r, m.animation);
}
void material_obj(Ar& r, const char* n, MaterialDoc& m) { r.obj(n, [&] { material_body(r, m); }); }
void material_slot(Ar& r, MaterialSlot& s) {
    if (!r.reading) {
        if (const auto* ref = std::get_if<std::string>(&s)) r.a("materialRef", const_cast<std::string&>(*ref));
        else if (auto* m = std::get_if<MaterialDoc>(&s)) material_obj(r, "material", *m);
    } else if (r.has("materialRef")) {
        std::string ref;
        r.a("materialRef", ref);
        s = ref;
    } else if (r.peek("material")) {
        MaterialDoc m;
        material_obj(r, "material", m);
        s = std::move(m);
    } else s = std::monostate{};
}

void picture_body(Ar& r, PictureDoc& p) {
    r.oa("dynamicType", p.dynamic_type);
    r.a("format", p.format);
    r.a("sizeX", p.size_x);
    r.a("sizeY", p.size_y);
    r.oobj("procedural", p.procedural, [&](ProceduralImage& pi) {
        r.bytes4("colorA", pi.color_a);
        r.bytes4("colorB", pi.color_b);
        r.a("type", pi.type);
        r.list("leaves", "leaf", pi.leaves, [&](std::pair<std::uint16_t, std::uint32_t>& l, std::size_t) {
            r.a("tag", l.first);
            r.a("value", l.second);
        });
    });
    r.oobj("subscene", p.subscene, [&](SubSceneImage& s) {
        r.a("sceneType", s.scene_type);
        r.a("cameraType", s.camera_type);
        r.a("cameraNumber", s.camera_number);
        r.a("lightNumber", s.light_number);
        r.a("containerId", s.container_id);
        r.a("sceneName", s.scene_name);
        r.a("renderMode", s.render_mode);
        r.a("alwaysVisible", s.always_visible);
        r.a("updateMode", s.update_mode);
        r.a("cropScene", s.crop_scene);
        r.a("xOffset", s.x_offset);
        r.a("yOffset", s.y_offset);
        r.a("sizeX", s.size_x);
        r.a("sizeY", s.size_y);
    });
    r.a("forceFreeImageData", p.force_free_image_data);
}

void texture_body(Ar& r, TextureDoc& t) {
    if (!r.reading) {
        if (const auto* ref = std::get_if<std::string>(&t.image)) r.a("image", const_cast<std::string&>(*ref));
        else if (auto* p = std::get_if<PictureDoc>(&t.image)) r.obj("picture", [&] { picture_body(r, *p); });
    } else if (r.has("image")) {
        std::string ref;
        r.a("image", ref);
        t.image = ref;
    } else if (r.peek("picture")) {
        PictureDoc p;
        r.obj("picture", [&] { picture_body(r, p); });
        t.image = std::move(p);
    } else t.image = std::monostate{};
    r.oobj("secondImage", t.image2, [&](TextureDoc::Second& s) {
        r.a("name", s.name);
        r.a("combine", s.combine);
        r.a("blendFactor", s.blend_factor);
    });
    r.a("vectorType", t.vector_type);
    r.a("environment", t.environment);
    r.a("quality", t.quality);
    r.a("compression", t.compression);
    r.a("optimize", t.optimize);
    r.a("colorQuality", t.color_quality);
    r.a("mapPosX", t.map_pos_x);
    r.a("mapPosY", t.map_pos_y);
    r.a("mapRotZ", t.map_rot_z);
    r.a("mapScaleX", t.map_scale_x);
    r.a("mapScaleY", t.map_scale_y);
    r.a("mapCenterX", t.map_center_x);
    r.a("mapCenterY", t.map_center_y);
    r.a("wrap", t.wrap);
    r.a("mapRotX", t.map_rot_x);
    r.a("mapRotY", t.map_rot_y);
    r.a("mapRotZ2", t.map_rot_z2);
    r.a("resolutionValue", t.resolution_value);
    r.a("sharpenValue", t.sharpen_value);
    r.a("resolutionType", t.resolution_type);
    anim(r, t.animation);
}
void texture_obj(Ar& r, const char* n, TextureDoc& t) { r.obj(n, [&] { texture_body(r, t); }); }

void plugin_record(Ar& r, PluginRecord& p) {
    r.a("name", p.name);
    r.oa("active", p.active);
    r.list("parameters", "parameter", p.parameters, [&](PluginParameter& q, std::size_t) {
        r.a("name", q.name);
        r.a("type", q.type);
        const bool scalar = q.type == 1 || q.type == 2 || q.type == 3 || q.type == 4 || q.type == 5 || q.type == 12 || q.type == 15;
        const bool text = q.type == 7 || q.type == 8 || q.type == 9 || q.type == 11 || q.type == 13 || q.type == 14 || q.type == 16;
        r.ad("scalar", q.scalar, 0u, scalar);
        if (scalar && !r.reading) {  // reading aids only; the 4 bytes are the value. Type 1 reads as a float (custom_duration 5.0 = 0x40a00000), 2/5/12/15 as an integer, 3 as a flag; type 4 shows both.
            float f;
            std::memcpy(&f, &q.scalar, 4);
            if (q.type == 1 || q.type == 4) r.note("asFloat", to_s(f));
            if (q.type != 1 && q.type != 3) r.note("asInt", std::to_string(static_cast<std::int32_t>(q.scalar)));
        }
        r.ad("text", q.text, std::string(), text);
        r.blob("blob", q.blob);
        r.ad("resourceCount", q.resource_count, 0u);
        r.list("resources", "resource", q.resources, [&](std::string& s, std::size_t) { r.a("value", s); });
    });
}

void function_list(Ar& r, std::optional<FunctionList>& f) {
    r.oobj("function", f, [&](FunctionList& l) {
        r.list("plugins", "functionPlugin", l.plugins, [&](FunctionPlugin& p, std::size_t) {
            r.oobj("plugin", p.plugin, [&](PluginRecord& rec) { plugin_record(r, rec); });
            named(r, "animation", p.animation);
        });
    });
}

void text_props(Ar& r, TextProps& t) {
    r.a("kerning", t.kerning);
    r.a("usePosition", t.use_position);
    vec3(r, "position", t.position);
    r.a("useRotation", t.use_rotation);
    vec3(r, "rotation", t.rotation);
    r.a("useScaling", t.use_scaling);
    vec3(r, "scaling", t.scaling);
    r.a("useAlpha", t.use_alpha);
    r.a("alpha", t.alpha);
    r.a("useColor", t.use_color);
    vec3(r, "color", t.color);
    r.a("useCenter", t.use_center);
    vec3(r, "center", t.center);
    r.a("centerUpdatesPosition", t.center_updates_position);
}

void geom_text(Ar& r, GeomText& g) {
    r.a("text", g.text);
    r.oa("font", g.font);
    r.a("kerning", g.kerning);
    r.a("lineSpacing", g.line_spacing);
    r.a("wordSpacing", g.word_spacing);
    r.a("orientation", g.orientation);
    r.a("vOrientation", g.v_orientation);
    r.a("dropShadow", g.drop_shadow);
    r.a("dropShadowDirection", g.drop_shadow_direction);
    r.a("dropShadowDistance", g.drop_shadow_distance);
    r.a("dropShadowZOffset", g.drop_shadow_z_offset);
    r.a("useSoftShadow", g.use_soft_shadow);
    r.a("softShadowLevel", g.soft_shadow_level);
    material_slot(r, g.material);
    r.list("properties", "property", g.properties, [&](TextProps& t, std::size_t i) {
        r.note("glyph", std::to_string(i));
        text_props(r, t);
    });
    r.oa("clock", g.clock);
    r.a("clockFormat", g.clock_format);
    r.a("clockActive", g.clock_active);
    r.a("clockDepend", g.clock_depend);
    r.a("clockMin", g.clock_min);
    r.a("clockMax", g.clock_max);
    r.a("clockOffset", g.clock_offset);
    r.a("clockLoop", g.clock_loop);
    r.a("clockDir", g.clock_dir);
    r.a("clockSync", g.clock_sync);
    r.a("clockPosition", g.clock_position);
    r.a("clockPosGui", g.clock_pos_gui);
    r.a("clockFixedKern", g.clock_fixed_kern);
    r.a("clockFixedKernUse", g.clock_fixed_kern_use);
    r.a("clockUpdateText", g.clock_update_text);
    r.a("boxWidth", g.box_width);
    r.a("boxHeight", g.box_height);
    r.a("boxActive", g.box_active);
    r.a("textQuality", g.text_quality);
    r.a("fontStyle", g.font_style);
    r.a("sharpen", g.sharpen);
    r.a("charOrient", g.char_orient);
    r.a("fixedKernUse", g.fixed_kern_use);
    r.a("textDirection", g.text_direction);
    r.a("isImeEditor", g.is_ime_editor);
    r.a("bboxMethod", g.bbox_method);
    r.a("wrapOnAnyChar", g.wrap_on_any_char);
    r.a("wrapOnHeight", g.wrap_on_height);
}

void sub_geom(Ar& r, SubGeom& s) {
    r.a("drawMode", s.draw_mode);
    for (int i = 0; i < 3; ++i) {
        const char* names[3] = {"normalX", "normalY", "normalZ"};
        r.a(names[i], s.normal[i]);
    }
    r.floatvec("data", s.data);
}
void indexed_sub_geoms(Ar& r, const char* n, std::vector<std::pair<std::uint32_t, SubGeom>>& v) {
    r.list(n, "subGeom", v, [&](std::pair<std::uint32_t, SubGeom>& p, std::size_t) {
        r.a("index", p.first);
        sub_geom(r, p.second);
    });
}

void tree_body(Ar& r, TreeDoc& t);

void spline3(Ar& r, const char* n, Spline3d& s) {
    r.obj(n, [&] {
        r.a("interpolate", s.interpolate);
        r.a("closed", s.closed);
        r.a("closeness", s.closeness);
        r.list("points", "point", s.points, [&](BezierPoint3& p, std::size_t) {
            vec3(r, "position", p.position);
            vec3(r, "controlLeft", p.control_left);
            vec3(r, "controlRight", p.control_right);
            handle_obj(r, "handle", p.handle);
        });
    });
}

void geometry_body(Ar& r, GeometryDoc& g) {
    r.a("name", g.name);
    r.a("detailSetting", g.detail_setting);
    r.a("lodScale", g.lod_scale);
    r.a("lodUsed", g.lod_used);
    r.a("texcoordScale", g.texcoord_scale);
    r.a("shading", g.shading);
    r.a("shadingAngle", g.shading_angle);
    r.a("type", g.type);
    // data variant: monostate, text, plugin, clock, polygon
    enum { None, Text, Plugin, Clock, Polygon };
    int which = None;
    if (!r.reading) which = static_cast<int>(g.data.index());
    else if (r.peek("text")) which = Text;
    else if (r.peek("plugin")) which = Plugin;
    else if (r.peek("clock")) which = Clock;
    else if (r.peek("polygon")) which = Polygon;
    if (r.reading) {
        switch (which) {
            case Text: g.data = GeomText{}; break;
            case Plugin: g.data = GeomPlugin{}; break;
            case Clock: g.data = GeomClock{}; break;
            case Polygon: g.data = EPolygon{}; break;
            default: g.data = std::monostate{};
        }
    }
    if (which == Text) r.obj("text", [&] { geom_text(r, std::get<GeomText>(g.data)); });
    else if (which == Plugin) r.obj("plugin", [&] {
        auto& p = std::get<GeomPlugin>(g.data);
        r.oobj("pluginRecord", p.plugin, [&](PluginRecord& rec) { plugin_record(r, rec); });
    });
    else if (which == Clock) r.obj("clock", [&] {
        auto& c = std::get<GeomClock>(g.data);
        r.a("format", c.format);
        r.oa("font", c.font);
        r.oa("clock", c.clock);
        r.a("kerning", c.kerning);
        r.a("orientation", c.orientation);
    });
    else if (which == Polygon) r.obj("polygon", [&] {
        auto& e = std::get<EPolygon>(g.data);
        r.a("maxSplines", e.max_splines);
        r.list("splines", "spline", e.splines, [&](Spline2d& s, std::size_t) {
            r.a("style", s.style);
            r.a("state", s.state);
            r.a("closeness", s.closeness);
            farray(r, "range", s.range, 4);
            r.list("points", "point", s.points, [&](SplinePoint& p, std::size_t) {
                r.a("state", p.state);
                float pos[2] = {p.position[0], p.position[1]};
                r.floats("position", pos, 2, 2);
                p.position = {pos[0], pos[1]};
                for (int h = 0; h < 2; ++h) {
                    const char* names[2] = {"handle0", "handle1"};
                    r.dobj(names[h], p.handles[h], SplineHandle{}, (p.state & 0x4000) == 0, [&](SplineHandle& s2) {
                        r.a("lengthDefault", s2.length_default);
                        r.a("angleDefault", s2.angle_default);
                        r.a("weight", s2.weight);
                        r.a("angle", s2.angle);
                        r.floats("position", s2.position.data(), 2, 2);
                    });
                }
            });
        });
    });
    r.oobj("evGeom", g.geom, [&](EvGeom& e) {
        indexed_sub_geoms(r, "outline", e.outline);
        r.oobj("imported", e.imported, [&](SubGeom& s) { sub_geom(r, s); });
        indexed_sub_geoms(r, "standard", e.standard);
        r.list("texture", "texture", e.texture, [&](TextureDoc& t, std::size_t) { texture_body(r, t); });
        r.a("fixedX", e.fixed_x);
        r.a("fixedY", e.fixed_y);
        r.a("fixedZ", e.fixed_z);
        r.oobj("bounds", e.bounds, [&](std::pair<Vec3, Vec3>& b) {
            vec3(r, "min", b.first);
            vec3(r, "max", b.second);
        });
    });
    r.comps.push_back("geom");
    r.list("groupTree", "tree", g.tree, [&](TreeDoc& t, std::size_t) { tree_body(r, t); });
    r.comps.pop_back();
    r.oobj("animation", g.animation, [&](GeometryDoc::Animation& a) { named(r, "plugin", a.plugin); });
    if (!r.reading) r.note("dataKind", which == Text ? "text" : which == Plugin ? "plugin" : which == Clock ? "clock" : which == Polygon ? "polygon" : g.geom ? "evGeom" : "none");
}

template <class T, class F> void gated(Ar& r, const char* n, std::optional<Gated<T>>& g, F f) {
    r.oobj(n, g, [&](Gated<T>& x) {
        r.a("gateActive", x.active);
        f(x.object);
    });
}

void spline_extrusion(Ar& r, ExtrusionDoc& e) {
    r.a("backface", e.backface);
    r.a("followPath", e.follow_path);
    r.a("shadingAngle", e.shading_angle);
    r.a("bevelCloseness", e.bevel_closeness);
    spline3(r, "expertSpline", e.expert_spline);
    spline3(r, "simpleSpline", e.simple_spline);
    r.a("mode", e.mode);
    r.a("bevelType", e.bevel_type);
    r.a("bevelSize", e.bevel_size);
    r.a("bevelBack", e.bevel_back);
}

void container_body(Ar& r, ContainerNode& node, std::size_t index) {
    ContainerDoc& c = node.container;
    r.comps.push_back(std::to_string(index + 1));
    ++r.st->containers;
    r.note("path", r.where());
    r.a("name", c.name);
    r.a("active", c.active);
    r.a("open", c.open);
    r.a("locked", c.locked);
    r.a("rotationOrder", c.rotation_order);
    r.oa("director", c.director);
    transformation(r, c.transformation);
    material_slot(r, c.material);
    r.oobj("geometrySlot", c.geometry, [&](ContainerDoc::GeometrySlot& g) {
        r.a("active", g.active);
        if (!r.reading) {
            if (auto* ref = std::get_if<std::string>(&g.object)) r.a("geometryRef", *ref);
            else r.obj("geometry", [&] { geometry_body(r, std::get<GeometryDoc>(g.object)); });
        } else if (r.has("geometryRef")) {
            std::string ref;
            r.a("geometryRef", ref);
            g.object = ref;
        } else {
            GeometryDoc d;
            r.obj("geometry", [&] { geometry_body(r, d); });
            g.object = std::move(d);
        }
    });
    gated(r, "texture", c.texture, [&](TextureDoc& t) { texture_body(r, t); });
    gated(r, "alpha", c.alpha, [&](AlphaDoc& a) {
        r.a("alpha", a.alpha);
        anim(r, a.animation);
    });
    gated(r, "key", c.key, [&](KeyDoc& k) {
        r.a("useRgb", k.use_rgb);
        r.a("useKey", k.use_key);
        r.a("automaticAlpha", k.automatic_alpha);
        r.a("alpha", k.alpha);
        r.a("aako", k.aako);
        r.a("renderMode", k.render_mode);
        anim(r, k.animation);
    });
    gated(r, "cacheSource", c.cache_source, [&](CacheLayerDoc& l) { r.a("layer", l.layer); });
    gated(r, "cacheTarget", c.cache_target, [&](CacheLayerDoc& l) { r.a("layer", l.layer); });
    gated(r, "shadowCaster", c.shadow_caster, [&](ShadowCasterDoc& s) {
        r.a("layer", s.layer);
        r.a("lights", s.lights);
        r.a("alpha", s.alpha);
        vec3(r, "rgb", s.rgb);
        r.a("autoFading", s.auto_fading);
    });
    gated(r, "shadowReceiver", c.shadow_receiver, [&](ShadowReceiverDoc& s) {
        r.a("layer", s.layer);
        r.a("clipping", s.clipping);
        r.a("culling", s.culling);
        r.a("alpha", s.alpha);
        r.a("show", s.show);
        r.a("drawKey", s.draw_key);
        r.a("keyAlpha", s.key_alpha);
    });
    gated(r, "projector", c.projector, [&](ProjectorDoc& p) {
        r.a("layer", p.layer);
        r.a("fovy", p.fovy);
        r.a("show", p.show);
        farray(r, "texScale", p.tex_scale, 4);
        farray(r, "texBias", p.tex_bias, 4);
    });
    gated(r, "projectionTarget", c.projection_target, [&](ProjectionTargetDoc& p) {
        r.a("layer", p.layer);
        r.a("culling", p.culling);
        r.a("alpha", p.alpha);
    });
    gated(r, "clipperTarget", c.clipper_target, [&](CacheLayerDoc& l) { r.a("layer", l.layer); });
    gated(r, "expert", c.expert, [&](ExpertDoc& e) {
        r.a("wireframe", e.wireframe);
        r.a("wireframeWidth", e.wireframe_width);
        r.a("outline", e.outline);
        r.a("backside", e.backside);
        r.a("twosidedLighting", e.twosided_lighting);
        r.a("mirror", e.mirror);
        r.a("zbufferDraw", e.zbuffer_draw);
        r.a("lineAntialias", e.line_antialias);
        r.a("renderMode", e.render_mode);
        r.a("separateSpecular", e.separate_specular);
        r.a("transparencyMode", e.transparency_mode);
        r.a("shadeModel", e.shade_model);
        r.a("useDisplayList", e.use_display_list);
        anim(r, e.animation);
    });
    gated(r, "windowMask", c.window_mask, [&](WindowMaskDoc& w) {
        r.a("x", w.x);
        r.a("y", w.y);
        r.a("width", w.width);
        r.a("height", w.height);
        r.a("inherit", w.inherit);
        r.oa("trackContainer", w.track_container);
        r.a("trackContainerActive", w.track_container_active);
        anim(r, w.animation);
    });
    gated(r, "shader", c.shader, [&](ShaderDoc& s) {
        r.oobj("plugin", s.plugin, [&](ShaderDoc::Plugin& p) {
            r.oobj("pluginRecord", p.record, [&](PluginRecord& rec) { plugin_record(r, rec); });
            named(r, "animation", p.animation);
        });
    });
    gated(r, "georef", c.georef, [&](GeoRefDoc& g) { r.a("empty", g.empty); });
    r.oa("priorityActive", c.priority_active);
    gated(r, "extrusion", c.extrusion, [&](ExtrusionDoc& e) { spline_extrusion(r, e); });
    function_list(r, c.function);
    r.oobj("animation", c.animation, [&](ContainerDoc::AnimationBlock& a) {
        r.a("offset", a.offset);
        channel_obj(r, "active", a.active);
    });
    r.list("children", "container", node.children, [&](ContainerNode& child, std::size_t i) { container_body(r, child, i); });
    r.comps.pop_back();
}

void tree_body(Ar& r, TreeDoc& t) {
    r.list("containers", "container", t.roots, [&](ContainerNode& n, std::size_t i) { container_body(r, n, i); });
    r.list("controlChannels", "controlChannel", t.control_channels, [&](ControlChannel& c, std::size_t) {
        r.a("name", c.name);
        r.a("location", c.location);
    });
}

void light_body(Ar& r, LightDoc& l) {
    posxyz(r, "position", l.position);
    r.obj("rotation", [&] {
        vec3(r, "value", l.rotation.rot);
        anim(r, l.rotation.animation);
    });
    material_obj(r, "color", l.color);
    r.a("type", l.type);
    r.a("active", l.active);
    r.a("cutoff", l.cutoff);
    r.a("exponent", l.exponent);
    r.a("name", l.name);
    for (auto* t : {&l.pos_tracking, &l.rot_tracking}) {
        const char* n = t == &l.pos_tracking ? "posTracking" : "rotTracking";
        r.oobj(n, *t, [&](TrackingRef& x) {
            r.a("location", x.location);
            r.a("active", x.active);
        });
    }
    anim(r, l.animation);
    r.oa("director", l.director);
    r.a("constAttenuation", l.const_attenuation);
    r.a("linearAttenuation", l.linear_attenuation);
    r.a("quadAttenuation", l.quad_attenuation);
}

void camera_body(Ar& r, CameraDoc& c) {
    posxyz(r, "position", c.pos);
    r.a("pan", c.pan);
    r.a("tilt", c.tilt);
    r.a("twist", c.twist);
    r.a("fovy", c.fovy);
    r.a("focalPlaneNear", c.focal_plane_near);
    r.a("focusDistanceOffset", c.focus_distance_offset);
    r.a("focalPlaneInternal", c.focal_plane_internal);
    r.a("focalFStop", c.focal_f_stop);
    r.a("focalRangeNear", c.focal_range_near);
    r.a("focalValueNear", c.focal_value_near);
    r.a("focalPlaneFar", c.focal_plane_far);
    r.a("focalRangeFar", c.focal_range_far);
    r.a("focalValueFar", c.focal_value_far);
    r.a("focalPlane", c.focal_plane);
    r.a("focalBlank", c.focal_blank);
    r.a("focalFalloffNear", c.focal_falloff_near);
    r.a("focalFalloffFar", c.focal_falloff_far);
    r.a("focalMagnitude", c.focal_magnitude);
    r.a("cxPercent", c.cx_percent);
    r.a("cyPercent", c.cy_percent);
    posxyz(r, "direction", c.direction);
    r.oobj("posTracking", c.pos_tracking, [&](TrackingRef& x) {
        r.a("location", x.location);
        r.a("active", x.active);
    });
    r.oobj("rotTracking", c.rot_tracking, [&](CameraDoc::RotTracking& x) {
        r.a("location", x.location);
        r.a("active", x.active);
        r.a("trackFocusActive", x.track_focus_active);
    });
    r.a("projection", c.projection);
    r.a("useExternal", c.use_external);
    r.a("locked", c.locked);
    anim(r, c.animation);
    r.oa("director", c.director);
    farray(r, "ortho", c.ortho, 4);
    r.a("trackingRemoteFocusActive", c.tracking_remote_focus_active);
    r.a("linkFovToFocusBlur", c.link_fov_to_focus_blur);
    r.a("useFrontLensOffset", c.use_front_lens_offset);
}

void stage_body(Ar& r, StageDoc& s) {
    r.a("durationActive", s.duration_active);
    r.a("duration", s.duration);
    r.list("directors", "director", s.directors, [&](DirectorDoc& d, std::size_t) {
        ++r.st->directors;
        r.a("name", d.name);
        r.a("offset", d.offset);
        r.a("scale", d.scale);
        r.a("open", d.open);
        r.a("autoStart", d.auto_start);
        channel_obj(r, "events", d.events);
        r.list("actions", "action", d.actions, [&](ActionDoc& a, std::size_t) {
            r.a("name", a.name);
            channel_obj(r, "events", a.events);
        });
    });
    r.list("devices", "device", s.devices, [&](DeviceDoc& d, std::size_t) {
        r.a("id", d.id);
        r.oa("director", d.director);
        r.list("channels", "channel", d.channels, [&](AnimChannel& c, std::size_t) { channel_body(r, c); });
    });
}

void sound_body(Ar& r, SoundDoc& s) {
    r.alist("channels", "soundChannel", s.channels, [&](SoundChannelDoc& c, std::size_t i) {
        r.note("index", std::to_string(i));
        r.a("channelId", c.channel_id);
        r.a("active", c.active);
        r.a("volume", c.volume);
        r.a("balance", c.balance);
        r.a("clipName", c.clip_name);
        r.a("clipIn", c.clip_in);
        r.a("clipOut", c.clip_out);
        r.a("clipAutorun", c.clip_autorun);
        r.a("dopplerActive", c.doppler_active);
        r.a("dopplerEffect", c.doppler_effect);
        r.a("d3Gain", c.d3_gain);
        r.oobj("d3", c.d3, [&](SoundChannelDoc::D3& d) {
            r.a("container", d.container);
            r.a("active", d.active);
        });
        r.a("d3Attenuation", c.d3_attenuation);
        r.oobj("animation", c.animation, [&](SoundChannelDoc::Animation& a) {
            r.a("channel", a.channel);
            channel_obj(r, "events", a.events);
            channel_obj(r, "balance", a.balance);
            channel_obj(r, "volume", a.volume);
        });
        r.oa("director", c.director);
    });
}

void cgp_body(Ar& r, CgpDoc& s) {
    r.alist("channels", "cgpClipChannel", s.channels, [&](CgpClipChannelDoc& c, std::size_t i) {
        r.note("index", std::to_string(i));
        r.a("channelId", c.channel_id);
        r.a("clipName", c.clip_name);
        r.a("clipIn", c.clip_in);
        r.a("clipOut", c.clip_out);
        r.a("clipAutorun", c.clip_autorun);
        r.oobj("animation", c.animation, [&](CgpClipChannelDoc::Animation& a) {
            r.a("channel", a.channel);
            channel_obj(r, "events", a.events);
        });
        r.oa("director", c.director);
    });
}

void targa_body(Ar& r, TargaDoc& t) {
    r.a("internalKeyer", t.internal_keyer);
    r.a("foregroundPriority", t.foreground_priority);
    r.a("foregroundTarget", t.foreground_target);
    r.a("backgroundTarget", t.background_target);
    r.alist("channels", "targaChannel", t.channels, [&](TargaChannelDoc& c, std::size_t i) {
        r.note("index", std::to_string(i));
        r.a("channelId", c.channel_id);
        r.a("target", c.target);
        r.a("posX", c.pos_x);
        r.a("posY", c.pos_y);
        r.a("sizeX", c.size_x);
        r.a("sizeY", c.size_y);
        r.a("cropLeft", c.crop_left);
        r.a("cropRight", c.crop_right);
        r.a("cropTop", c.crop_top);
        r.a("cropBottom", c.crop_bottom);
        r.a("audioVolume", c.audio_volume);
        r.a("alpha", c.alpha);
        r.a("priority", c.priority);
        r.a("clipNameRelative", c.clip_name_relative);
        r.a("clipIn", c.clip_in);
        r.a("clipOut", c.clip_out);
        r.a("clipAutorun", c.clip_autorun);
        r.a("format", c.format);
        r.oa("alphaMaskImage", c.alpha_mask_image);
        r.oobj("animation", c.animation, [&](TargaChannelDoc::Animation& a) {
            r.a("channel", a.channel);
            r.oobj("events", a.events, [&](AnimChannel& e) { channel_body(r, e); });
            r.alist("floats", "channel", a.floats, [&](AnimChannel& e, std::size_t) { channel_body(r, e); });
            r.a("director", a.director);
        });
    });
}

void scene_body(Ar& r, SceneDoc& s) {
    r.obj("stage", [&] { stage_body(r, s.stage); });
    r.obj("tree", [&] { tree_body(r, s.tree); });
    r.oobj("targa", s.targa, [&](TargaDoc& t) { targa_body(r, t); });
    r.obj("sound", [&] { sound_body(r, s.sound); });
    r.oobj("cgp", s.cgp, [&](CgpDoc& c) { cgp_body(r, c); });
    r.alist("lights", "light", s.lights, [&](LightDoc& l, std::size_t i) {
        r.note("index", std::to_string(i));
        light_body(r, l);
    });
    r.alist("clippers", "clipper", s.clippers, [&](ClipperDoc& c, std::size_t i) {
        r.note("index", std::to_string(i));
        posxyz(r, "position", c.position);
        r.obj("rotation", [&] {
            vec3(r, "value", c.rotation.rot);
            anim(r, c.rotation.animation);
        });
        r.a("active", c.active);
        r.a("show", c.show);
        r.a("reversePlane", c.reverse_plane);
        r.oa("container", c.container);
        r.a("trackContainerActive", c.track_container_active);
    });
    r.alist("cameras", "camera", s.cameras, [&](CameraDoc& c, std::size_t i) {
        r.note("index", std::to_string(i));
        camera_body(r, c);
    });
    r.a("defaultCamera", s.default_camera);
    r.a("alphaClearValue", s.alpha_clear_value);
    material_obj(r, "backgroundColor", s.background_color);
    r.a("frameRate", s.frame_rate);
    r.a("culling", s.culling);
    r.a("zsort", s.zsort);
    r.a("zsortOrderTolerance", s.zsort_order_tolerance);
    r.a("depthBufferState", s.depth_buffer_state);
    r.a("backgroundImageActive", s.background_image_active);
    texture_obj(r, "backgroundImage", s.background_image);
    r.a("layoutType", s.layout_type);
    r.a("layoutNumber", s.layout_number);
    r.alist("videoFormats", "videoFormat", s.video_formats, [&](VideoFormat& v, std::size_t) { r.a("format", v.format); });
    r.oa("miscInfo", s.misc_info);
    function_list(r, s.function);
    r.a("enableShadows", s.enable_shadows);
    r.a("maskInvert", s.mask_invert);
    r.a("useAutoKey", s.use_auto_key);
    posxyz(r, "autoKeyPos", s.auto_key_pos);
    r.a("ramplerAreaActive", s.rampler_area_active);
    r.a("ramplerAreaLeft", s.rampler_area_left);
    r.a("ramplerAreaRight", s.rampler_area_right);
    r.a("ramplerAreaTop", s.rampler_area_top);
    r.a("ramplerAreaBottom", s.rampler_area_bottom);
    r.a("ramplerTimeBegin", s.rampler_time_begin);
    r.a("ramplerTimeEnd", s.rampler_time_end);
    r.a("drawOutputHalfHeight", s.draw_output_half_height);
    r.a("flickerFilter", s.flicker_filter);
    r.a("ringingFilter", s.ringing_filter);
    r.a("drawAntialiasingMode", s.draw_antialiasing_mode);
    r.a("drawDefocusMode", s.draw_defocus_mode);
    r.a("s2vIndex", s.s2v_index);
    r.alist("s2v", "s2vEntry", s.s2v, [&](S2VDoc& e, std::size_t i) {
        r.note("index", std::to_string(i));
        r.a("name", e.name);
        r.a("x", e.x);
        r.a("y", e.y);
        r.a("z", e.z);
        r.a("rot", e.rot);
    });
    r.a("cameraNear", s.camera_near);
    r.a("cameraFar", s.camera_far);
    r.a("cameraAspect", s.camera_aspect);
    r.a("userAspect", s.user_aspect);
    r.uints("sortPriority", s.sort_priority);
    farray(r, "relevantArea", s.relevant_area, 4);
    r.a("useRelevantArea", s.use_relevant_area);
    r.a("cgpChromakeyMode", s.cgp_chromakey_mode);
    r.a("animationStyleNew", s.animation_style_new);
}

// ---- XML text -----------------------------------------------------------------------------------------------------------------------------------------
void escape_into(std::string& out, const std::string& v) {
    for (const char c : v) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\t': out += "&#9;"; break;
            case '\n': out += "&#10;"; break;
            case '\r': out += "&#13;"; break;
            default: out += c;
        }
    }
}

void write_node(std::string& out, const Node& n, int depth) {
    out.append(static_cast<std::size_t>(depth) * 2, ' ');
    out += '<';
    out += n.name;
    for (const auto& [k, v] : n.attrs) {
        out += ' ';
        out += k;
        out += "=\"";
        escape_into(out, v);
        out += '"';
    }
    if (n.children.empty()) {
        out += "/>\n";
        return;
    }
    out += ">\n";
    for (const Node& c : n.children) write_node(out, c, depth + 1);
    out.append(static_cast<std::size_t>(depth) * 2, ' ');
    out += "</" + n.name + ">\n";
}

struct Parser {
    std::string_view s;
    std::size_t i = 0;
    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i; }
    bool starts(const char* t) const { return s.compare(i, std::strlen(t), t) == 0; }
    void skip_misc() {
        for (;;) {
            ws();
            if (starts("<?")) {
                const auto e = s.find("?>", i);
                if (e == std::string_view::npos) fail("unterminated declaration");
                i = e + 2;
            } else if (starts("<!--")) {
                const auto e = s.find("-->", i);
                if (e == std::string_view::npos) fail("unterminated comment");
                i = e + 3;
            } else return;
        }
    }
    std::string name() {
        const std::size_t b = i;
        while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '_' || s[i] == '-' || s[i] == '.' || s[i] == ':')) ++i;
        if (b == i) fail("name expected at offset " + std::to_string(i));
        return std::string(s.substr(b, i - b));
    }
    std::string value() {
        if (i >= s.size() || s[i] != '"') fail("attribute quote expected");
        ++i;
        std::string out;
        while (i < s.size() && s[i] != '"') {
            if (s[i] == '&') {
                const auto e = s.find(';', i);
                if (e == std::string_view::npos) fail("unterminated entity");
                const std::string ent(s.substr(i + 1, e - i - 1));
                if (ent == "amp") out += '&';
                else if (ent == "lt") out += '<';
                else if (ent == "gt") out += '>';
                else if (ent == "quot") out += '"';
                else if (ent == "apos") out += '\'';
                else if (!ent.empty() && ent[0] == '#') {
                    const unsigned long cp = ent[1] == 'x' ? std::strtoul(ent.c_str() + 2, nullptr, 16) : std::strtoul(ent.c_str() + 1, nullptr, 10);
                    append_utf8(out, static_cast<unsigned>(cp));
                } else fail("unknown entity &" + ent + ";");
                i = e + 1;
            } else out += s[i++];
        }
        if (i >= s.size()) fail("unterminated attribute value");
        ++i;
        return out;
    }
    Node element() {
        if (i >= s.size() || s[i] != '<') fail("'<' expected at offset " + std::to_string(i));
        ++i;
        Node n;
        n.name = name();
        for (;;) {
            ws();
            if (starts("/>")) { i += 2; return n; }
            if (i < s.size() && s[i] == '>') { ++i; break; }
            std::string k = name();
            ws();
            if (i >= s.size() || s[i] != '=') fail("'=' expected");
            ++i;
            ws();
            n.attrs.emplace_back(std::move(k), value());
        }
        for (;;) {
            skip_misc();
            if (starts("</")) {
                i += 2;
                if (name() != n.name) fail("mismatched closing tag for <" + n.name + ">");
                ws();
                if (i >= s.size() || s[i] != '>') fail("'>' expected");
                ++i;
                return n;
            }
            if (i >= s.size()) fail("unexpected end inside <" + n.name + ">");
            n.children.push_back(element());
        }
    }
};

}  // namespace

std::string xml_text(const std::string& bytes) { return valid_xml_utf8(bytes) ? bytes : windows1252_to_utf8(bytes); }

Node export_scene(const SceneDoc& scene, Stats& stats) {
    SceneDoc copy = scene;
    Node root;
    root.name = "sceneDoc";
    Ar r;
    r.reading = false;
    r.cur = &root;
    r.st = &stats;
    stats = Stats{};
    scene_body(r, copy);
    return root;
}

SceneDoc import_scene(const Node& root_in, Stats& stats) {
    Node root = root_in;
    root.used.assign(root.attrs.size(), 0);
    root.pos = 0;
    SceneDoc out;
    Ar r;
    r.reading = true;
    r.cur = &root;
    r.st = &stats;
    stats = Stats{};
    scene_body(r, out);
    r.check(&root);
    return out;
}

std::string serialize(const Node& root, bool declaration) {
    std::string out;
    if (declaration) out += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    write_node(out, root, 0);
    return out;
}

Node parse(std::string_view xml) {
    Parser p{xml};
    p.skip_misc();
    Node n = p.element();
    p.skip_misc();
    if (p.i != xml.size()) fail("trailing content");
    return n;
}

}  // namespace videlicet::scene_xml
