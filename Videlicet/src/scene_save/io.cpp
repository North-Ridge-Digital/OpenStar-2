#include "io.hpp"

#include <bit>
#include <cstdio>
#include <cstring>

namespace videlicet::scene_save::detail {

namespace {
std::string hex4(unsigned v) {
    char b[8];
    std::snprintf(b, sizeof b, "%04x", v & 0xffff);
    return b;
}
}  // namespace

void Io::fail(const std::string& what) const {
    std::string stack;
    for (auto t : context_) stack += (stack.empty() ? "" : " ") + hex4(t);
    throw ParseError(what, pos_, stack);
}

// ---- reading primitives ---------------------------------------------------------------------------

std::optional<std::uint16_t> Io::peek() const {
    if (pos_ + 2 >= in_.size() || in_[pos_] != 0xfe || in_[pos_ + 1] == 0xfe || in_[pos_ + 1] >= 0x80) return std::nullopt;
    return static_cast<std::uint16_t>((in_[pos_ + 1] << 8) | in_[pos_ + 2]);
}

bool Io::peek_end(std::uint16_t token) const {
    if (pos_ + 2 >= in_.size() || in_[pos_] != 0xfe) return false;
    const auto complement = static_cast<std::uint16_t>(~token);
    return in_[pos_ + 1] == (complement >> 8) && in_[pos_ + 2] == (complement & 0xff);
}

bool Io::at_data() const {
    if (pos_ >= in_.size()) return false;
    if (in_[pos_] != 0xfe) return true;
    return pos_ + 1 < in_.size() && in_[pos_ + 1] == 0xfe;
}

std::uint8_t Io::take_byte() {
    if (pos_ >= in_.size()) fail("unexpected end of payload inside data");
    const auto b = in_[pos_++];
    if (b != 0xfe) return b;
    if (pos_ >= in_.size() || in_[pos_] != 0xfe) {
        --pos_;
        fail("token inside a fixed-size data field");
    }
    ++pos_;
    return 0xfe;
}

void Io::need_begin(std::uint16_t token) {
    const auto at = peek();
    if (!at || *at != token) {
        std::string found = "data/other";
        if (at) found = "begin " + hex4(*at);
        else if (pos_ + 2 < in_.size() && in_[pos_] == 0xfe && in_[pos_ + 1] >= 0x80)
            found = "end " + hex4(static_cast<std::uint16_t>(~((in_[pos_ + 1] << 8) | in_[pos_ + 2])));
        else if (eof()) found = "end of payload";
        fail("expected begin " + hex4(token) + ", found " + found);
    }
    pos_ += 3;
}

void Io::open(std::uint16_t token) {
    if (writing()) {
        out_.begin(token);
    } else {
        need_begin(token);
        context_.push_back(token);
    }
}

void Io::close(std::uint16_t token) {
    if (writing()) {
        out_.end(token);
        return;
    }
    if (!peek_end(token)) {
        std::string found = "data/begin";
        if (pos_ + 2 < in_.size() && in_[pos_] == 0xfe && in_[pos_ + 1] >= 0x80)
            found = "end " + hex4(static_cast<std::uint16_t>(~((in_[pos_ + 1] << 8) | in_[pos_ + 2])));
        else if (auto b = peek()) found = "begin " + hex4(*b);
        else if (eof()) found = "end of payload";
        fail("expected end " + hex4(token) + ", found " + found);
    }
    pos_ += 3;
    if (!context_.empty()) context_.pop_back();
}

void Io::mark(std::uint16_t token) {
    if (writing()) out_.leaf(token, {});
    else need_begin(token);
}

void Io::stray_end(std::uint16_t token) {
    if (writing()) {
        out_.unchecked_end(token);
        return;
    }
    if (!peek_end(token)) fail("expected stray end " + hex4(token));
    pos_ += 3;
}

// ---- data -------------------------------------------------------------------------------------------

void Io::raw(std::uint8_t* out, std::size_t count) {
    if (writing()) {
        out_.data(std::span<const std::uint8_t>(out, count));
        return;
    }
    for (std::size_t i = 0; i < count; ++i) out[i] = take_byte();
}

void Io::u8(std::uint8_t& v) { raw(&v, 1); }
void Io::flag(doc::Flag& v) { raw(&v.byte, 1); }
void Io::u16(std::uint16_t& v) {
    std::uint8_t b[2] = {std::uint8_t(v), std::uint8_t(v >> 8)};
    raw(b, 2);
    v = static_cast<std::uint16_t>(b[0] | (b[1] << 8));
}
void Io::i16(std::int16_t& v) {
    auto u = static_cast<std::uint16_t>(v);
    u16(u);
    v = static_cast<std::int16_t>(u);
}
void Io::u32(std::uint32_t& v) {
    std::uint8_t b[4] = {std::uint8_t(v), std::uint8_t(v >> 8), std::uint8_t(v >> 16), std::uint8_t(v >> 24)};
    raw(b, 4);
    v = static_cast<std::uint32_t>(b[0]) | (static_cast<std::uint32_t>(b[1]) << 8) | (static_cast<std::uint32_t>(b[2]) << 16) |
        (static_cast<std::uint32_t>(b[3]) << 24);
}
void Io::f32(float& v) {
    auto bits = std::bit_cast<std::uint32_t>(v);
    u32(bits);
    v = std::bit_cast<float>(bits);
}
void Io::f64(double& v) {
    auto bits = std::bit_cast<std::uint64_t>(v);
    std::uint32_t lo = static_cast<std::uint32_t>(bits), hi = static_cast<std::uint32_t>(bits >> 32);
    u32(lo);
    u32(hi);
    v = std::bit_cast<double>(static_cast<std::uint64_t>(lo) | (static_cast<std::uint64_t>(hi) << 32));
}
void Io::vec3(doc::Vec3& v) {
    f32(v.x);
    f32(v.y);
    f32(v.z);
}
void Io::str(std::string& v) {
    std::uint32_t length = static_cast<std::uint32_t>(v.size());
    u32(length);
    if (writing()) {
        out_.data(std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(v.data()), v.size()));
        return;
    }
    if (length > in_.size() - pos_) fail("string length exceeds payload");
    v.resize(length);
    for (std::uint32_t i = 0; i < length; ++i) v[i] = static_cast<char>(take_byte());
}
void Io::bytes(std::vector<std::uint8_t>& v, std::size_t count) {
    if (reading()) v.resize(count);
    else if (v.size() != count) fail("byte field size does not match the grammar");
    raw(v.data(), count);
}
void Io::rest(std::vector<std::uint8_t>& v) {
    if (writing()) {
        out_.data(v);
        return;
    }
    v.clear();
    while (at_data()) v.push_back(take_byte());
}

std::vector<std::uint8_t> Io::finish() { return std::move(out_).finish(); }

void Io::expect_eof() {
    if (!eof()) fail("trailing events after the scene block");
}

}  // namespace videlicet::scene_save::detail
