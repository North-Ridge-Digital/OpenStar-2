#pragma once
// Table driven command handlers. An `Op` is one native command of one object class: the location fields below the object (`path`, joined with '*'),
// the verb, the viz.exe function that implements it (`addr`), its arguments and effect in words (they become the rows of docs/SCENE_EDIT_EVIDENCE.md,
// generated from these tables by `scene_edit_ops_table`), the code that runs it and, for SET commands, `emit`, which formats the current value of the
// property as the argument text of a SET that reproduces it (used by the script generator and checked by round trip).
#include "model.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <optional>
#include <set>

namespace videlicet::scene_edit {

template <class T>
struct Op {
    std::string path, verb;
    std::uint32_t addr = 0;
    std::string args, effect;
    std::function<std::string(SceneEditor::Impl&, T&, const Record&)> run;
    std::function<std::optional<std::string>(const T&)> emit;  // argument text of a SET that reproduces `t`; nullopt = nothing to emit
    bool composite = false;  // the SET writes every member below `path*` (POSITION x y z covers POSITION*X, *Y, *Z): the generator skips the children
};

template <class T>
class Table {
public:
    Table(std::string family, std::uint32_t command_addr) : family_(std::move(family)), command_addr_(command_addr) {}
    const std::string& family() const { return family_; }
    std::uint32_t command_addr() const { return command_addr_; }
    const std::vector<Op<T>>& ops() const { return ops_; }

    Op<T>& add(std::string path, std::string verb, std::uint32_t addr, std::string args, std::string effect,
               std::function<std::string(SceneEditor::Impl&, T&, const Record&)> run) {
        ops_.push_back({std::move(path), std::move(verb), addr, std::move(args), std::move(effect), std::move(run), {}, false});
        return ops_.back();
    }

    // The words the native command function itself compares the first location field with (its whole-word compares, or the first four characters for an S4L
    // switch), and its answer to any other word. A word the native function does not know gets the native error; a word it knows that has no op here stays
    // an explicit stop. Without a word list every unmatched word is a stop.
    void native_words(std::set<std::string> words, std::function<std::string(const std::string& verb)> unknown, bool s4l = false) {
        native_words_ = std::move(words);
        native_unknown_ = std::move(unknown);
        native_s4l_ = s4l;
    }
    bool knows_word(const std::string& word) const {
        if (!native_unknown_) return true;
        if (!native_s4l_) return native_words_.count(word) != 0;
        // S4L 00401620: the first four bytes, the terminating zero included for a shorter word (bytes after it never match a key here)
        for (const auto& w : native_words_)
            if (w.compare(0, 4, word, 0, 4) == 0 && (word.size() >= 4 ? w.size() >= 4 : w.size() == word.size())) return true;
        return false;
    }
    // The native error for `word`, when the native command function does not know it (an empty text from `unknown`: the word reaches code that is not
    // reconstructed, so it stays a stop).
    std::optional<std::string> native_unknown(const std::string& word, const std::string& verb) const {
        if (!native_unknown_ || knows_word(word)) return std::nullopt;
        auto error = native_unknown_(verb);
        if (error.empty()) return std::nullopt;
        return error;
    }

    bool has(const std::string& path) const {
        for (const auto& op : ops_)
            if (op.path == path) return true;
        return false;
    }

    // Runs the op that matches the remaining location fields and the verb. `kind` names the object for the error text.
    std::string run(SceneEditor::Impl& m, T& target, const Record& location, std::size_t at, const std::string& verb, const Record& args) const {
        std::string path;
        for (std::size_t i = at; i < location.fields.size(); ++i) path += (path.empty() ? "" : "*") + location.fields[i];
        std::string verbs;
        for (const auto& op : ops_)
            if (op.path == path) {
                if (op.verb == verb) return op.run(m, target, args);
                verbs += (verbs.empty() ? "" : ", ") + op.verb;
            }
        if (!verbs.empty()) throw CommandError("Location " + (path.empty() ? family_ : path) + " needs command " + verbs);
        if (at < location.fields.size())
            if (const auto error = native_unknown(location.fields[at], verb)) throw CommandError(*error);
        throw Unreconstructed(family_ + " " + (path.empty() ? "" : path + " ") + verb + ": not a command of this object or not reconstructed");
    }

private:
    std::string family_;
    std::uint32_t command_addr_;
    std::vector<Op<T>> ops_;
    std::set<std::string> native_words_;
    std::function<std::string(const std::string&)> native_unknown_;
    bool native_s4l_ = false;
};

// ---- parsing the way the engine does -----------------------------------------------------------------------------------------------
inline double c_atof(const std::string& s) { return std::atof(s.c_str()); }
inline int c_atoi(const std::string& s) { return std::atoi(s.c_str()); }

// "%f" as the engine's _sprintf prints a float member (promoted to double)
inline std::string f6(double v) { return format_float(v); }

// shortest text that reads back (through atof and the member's float conversion) as exactly `v`: 9 significant digits identify any float
inline std::string exact_float(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.9g", static_cast<double>(v));
    return buf;
}
inline std::string exact_double(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

// ---- builders for the usual shapes ------------------------------------------------------------------------------------------------
// A float member written by `SET <value>` (atof of the whole argument text) and answered by GET as "%f".
template <class T>
void add_real(Table<T>& t, const std::string& path, std::uint32_t addr, const std::string& what, std::function<float(const T&)> get, std::function<void(T&, double)> set) {
    t.add(path, "GET", addr, "", "answers " + what + " as %f", [get](SceneEditor::Impl&, T& o, const Record&) { return f6(get(o)); });
    auto& op = t.add(path, "SET", addr, "<float>", "sets " + what, [set](SceneEditor::Impl&, T& o, const Record& a) {
        set(o, c_atof(a.whole));
        return std::string();
    });
    op.emit = [get](const T& o) -> std::optional<std::string> { return exact_float(get(o)); };
}

// An integer / flag member written by `SET <int>` (atoi of the whole argument text).
template <class T>
void add_int(Table<T>& t, const std::string& path, std::uint32_t addr, const std::string& what, std::function<std::int64_t(const T&)> get,
             std::function<void(T&, int)> set) {
    t.add(path, "GET", addr, "", "answers " + what + " as %d", [get](SceneEditor::Impl&, T& o, const Record&) { return std::to_string(get(o)); });
    auto& op = t.add(path, "SET", addr, "<int>", "sets " + what, [set](SceneEditor::Impl&, T& o, const Record& a) {
        set(o, c_atoi(a.whole));
        return std::string();
    });
    op.emit = [get](const T& o) -> std::optional<std::string> { return std::to_string(get(o)); };
}

// Three floats written by `SET x y z` (exactly three fields, else the native "Command SET need ..." error) and answered "%f %f %f".
template <class T>
void add_triple(Table<T>& t, const std::string& path, std::uint32_t addr, const std::string& what, const std::string& error,
                std::function<doc::Vec3(const T&)> get, std::function<void(T&, double, double, double)> set) {
    t.add(path, "GET", addr, "", "answers " + what + " as \"%f %f %f\"", [get](SceneEditor::Impl&, T& o, const Record&) {
        const auto v = get(o);
        return f6(v.x) + " " + f6(v.y) + " " + f6(v.z);
    });
    auto& op = t.add(path, "SET", addr, "<x> <y> <z>", "sets " + what, [set, error](SceneEditor::Impl&, T& o, const Record& a) {
        if (a.num_fields() != 3) throw CommandError(error);
        set(o, c_atof(a[1]), c_atof(a[2]), c_atof(a[3]));
        return std::string();
    });
    op.emit = [get](const T& o) -> std::optional<std::string> {
        const auto v = get(o);
        return exact_float(v.x) + " " + exact_float(v.y) + " " + exact_float(v.z);
    };
    op.composite = true;
}

}  // namespace videlicet::scene_edit
