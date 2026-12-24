#pragma once
// Symmetric record codec: one function per native Save() serves both directions. In write mode the Io appends
// FE-escaped events through peak::TagWriter (the 006BCED0 / 006BCF40 / 006BCE00 mirror); in read mode it walks the
// linear event stream (tokens and data runs, no tree recovery) and fills the model. A reader mismatch throws
// ParseError with the byte offset and the open-token path, which is what the corpus tool classifies.
#include "videlicet/peak_writer.hpp"
#include "videlicet/scene_doc.hpp"
#include "videlicet/scene_save.hpp"

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace videlicet::scene_save {

struct ParseError : std::runtime_error {
    std::size_t offset;
    std::string path;  // open-token stack, e.g. "0300 0302 0301"
    ParseError(const std::string& what, std::size_t at, std::string stack)
        : std::runtime_error(what), offset(at), path(std::move(stack)) {}
};

namespace detail {

class Io {
public:
    explicit Io(std::span<const std::uint8_t> payload) : reading_(true), in_(payload) {}
    explicit Io(const SaveOptions& options) : reading_(false), options_(&options) {}
    Io() : reading_(false) {}
    const SaveOptions* options() const { return options_; }

    bool reading() const { return reading_; }
    bool writing() const { return !reading_; }

    // ---- structure -------------------------------------------------------------------------
    void open(std::uint16_t token);        // begin that a later close() terminates
    void close(std::uint16_t token);
    void mark(std::uint16_t token);        // begin the native writer never closes (fixed-grammar field)
    void stray_end(std::uint16_t token);   // end token with no begin of its own (save_loop's ~0303)

    // ---- lookahead (read mode) --------------------------------------------------------------
    std::optional<std::uint16_t> peek() const;   // next event is a begin token
    bool peek_end(std::uint16_t token) const;    // next event is the end token of `token`
    bool eof() const { return pos_ >= in_.size(); }
    bool at_data() const;                        // next byte is data (not a token, not EOF)

    // ---- data -------------------------------------------------------------------------------
    void u8(std::uint8_t& v);
    void flag(doc::Flag& v);
    void u16(std::uint16_t& v);
    void i16(std::int16_t& v);
    void u32(std::uint32_t& v);
    void f32(float& v);
    void f64(double& v);
    void str(std::string& v);                    // evFile operator<<(OTC_String): u32 length + bytes
    void vec3(doc::Vec3& v);
    void bytes(std::vector<std::uint8_t>& v, std::size_t count);  // exactly `count` bytes
    void rest(std::vector<std::uint8_t>& v);     // read: remaining data run; write: all bytes
    void raw(std::uint8_t* out, std::size_t count);

    // field helpers: mark + value (never closed) and open + value + close
    void m_u8(std::uint16_t t, std::uint8_t& v) { mark(t); u8(v); }
    void m_flag(std::uint16_t t, doc::Flag& v) { mark(t); flag(v); }
    void m_u32(std::uint16_t t, std::uint32_t& v) { mark(t); u32(v); }
    void m_f32(std::uint16_t t, float& v) { mark(t); f32(v); }
    void m_f64(std::uint16_t t, double& v) { mark(t); f64(v); }
    void m_str(std::uint16_t t, std::string& v) { mark(t); str(v); }
    void m_vec3(std::uint16_t t, doc::Vec3& v) { mark(t); vec3(v); }
    void b_u8(std::uint16_t t, std::uint8_t& v) { open(t); u8(v); close(t); }
    void b_flag(std::uint16_t t, doc::Flag& v) { open(t); flag(v); close(t); }
    void b_u32(std::uint16_t t, std::uint32_t& v) { open(t); u32(v); close(t); }
    void b_f32(std::uint16_t t, float& v) { open(t); f32(v); close(t); }
    void b_f64(std::uint16_t t, double& v) { open(t); f64(v); close(t); }
    void b_str(std::uint16_t t, std::string& v) { open(t); str(v); close(t); }
    void b_vec3(std::uint16_t t, doc::Vec3& v) { open(t); vec3(v); close(t); }

    std::vector<std::uint8_t> finish();
    void expect_eof();
    [[noreturn]] void fail(const std::string& what) const;
    std::size_t offset() const { return pos_; }

private:
    void need_begin(std::uint16_t token);
    std::uint8_t take_byte();
    bool reading_;
    std::span<const std::uint8_t> in_;
    std::size_t pos_ = 0;
    std::vector<std::uint16_t> context_;
    peak::TagWriter out_;
    const SaveOptions* options_ = nullptr;
};

// ---- presence helpers ---------------------------------------------------------------------------
inline bool in(std::optional<std::uint16_t> t, std::initializer_list<std::uint16_t> first) {
    if (!t) return false;
    for (auto f : first) if (f == *t) return true;
    return false;
}

// Optional record. Write: emitted when the model holds it (and gate(value) when a native gate exists).
// Read: emitted when the next begin token is one of `first`.
template <class T, class Fn>
void opt(Io& io, std::optional<T>& value, std::initializer_list<std::uint16_t> first, Fn&& fn) {
    if (io.reading()) {
        if (in(io.peek(), first)) {
            value.emplace();
            fn(*value);
        }
    } else if (value) {
        fn(*value);
    }
}
template <class T, class Gate, class Fn>
void opt_gated(Io& io, std::optional<T>& value, std::initializer_list<std::uint16_t> first, Gate&& gate, Fn&& fn) {
    if (io.reading()) {
        if (in(io.peek(), first)) {
            value.emplace();
            fn(*value);
        }
    } else if (value && gate(*value)) {
        fn(*value);
    }
}
// Repeated records starting with `first`.
template <class T, class Fn>
void list(Io& io, std::vector<T>& values, std::uint16_t first, Fn&& fn) {
    if (io.reading()) {
        while (in(io.peek(), {first})) {
            values.emplace_back();
            fn(values.back());
        }
    } else {
        for (auto& v : values) fn(v);
    }
}

}  // namespace detail
}  // namespace videlicet::scene_save
